/*	$NetBSD$	*/

/*-
 * Copyright (c) 2026 Edwin Amsler <EdwinGuy@Gmail.com>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * SMSC/Microchip EMC1412/EMC1413/EMC1414 temperature sensors: the
 * internal diode and one to three external ones through envsys, the
 * chip's limits as envsys limits, and ALERT# as an optional interrupt.
 *
 * Specification: timecapsule/docs/features/temperature-sensor.md
 *
 * Sources: Microchip's EMC1412 and EMC1413/EMC1414 data sheets; register
 * reads on the AirPort Time Capsule and Extreme.
 */

#include <sys/cdefs.h>
__KERNEL_RCSID(0, "$NetBSD$");

#ifdef _KERNEL_OPT
#include "opt_fdt.h"
#endif

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/device.h>
#include <sys/atomic.h>
#include <sys/workqueue.h>
#include <sys/intr.h>
#include <sys/syslog.h>

#include <dev/i2c/i2cvar.h>
#include <dev/sysmon/sysmonvar.h>

#ifdef FDT
#include <dev/fdt/fdtvar.h>
#endif

#define EMC_NSENS	4
#define EMC_PID		0xfd
#define EMC_MID		0xfe
#define EMC_MID_SMSC	0x5d

static const uint8_t emc_hi[EMC_NSENS] = { 0x00, 0x01, 0x23, 0x2a };
static const uint8_t emc_lo[EMC_NSENS] = { 0x29, 0x10, 0x24, 0x2b };
/* limit registers per channel */
static const uint8_t emc_high[EMC_NSENS]  = { 0x05, 0x07, 0x15, 0x2c };
static const uint8_t emc_low[EMC_NSENS]   = { 0x06, 0x08, 0x16, 0x2d };
static const uint8_t emc_therm[EMC_NSENS] = { 0x20, 0x19, 0x1a, 0x30 };

/* status registers: reading them clears the latched ALERT# */
#define	EMC_STATUS	0x02
#define	EMC_ST_HIGH	0x35
#define	EMC_ST_LOW	0x36
#define	EMC_ST_THERM	0x37
static const uint8_t emc_status[] = { EMC_STATUS, EMC_ST_HIGH, EMC_ST_LOW };

/*
 * Temperature format: high byte = whole degC, low byte bits 7..5 = 1/8 degC.
 * Limit registers hold whole degC.  Range 0..127 degC (config RANGE bit
 * clear, the power-on default).
 */
#define	EMC_FRAC_BITS	3
#define	EMC_FRAC_SHIFT	(8 - EMC_FRAC_BITS)	/* in the low byte */
#define	EMC_TEMP_MAX	127			/* degC */

/* power-on limits (datasheet), used if they can't be read at attach */
#define	EMC_DEF_HIGH	85
#define	EMC_DEF_LOW	0
#define	EMC_DEF_THERM	85

/* envsys temperatures are in microkelvin */
#define	UK_PER_DEGC	1000000
#define	UK_AT_0DEGC	273150000

static const char *emc_desc[EMC_NSENS] = {
	"internal", "external1", "external2", "external3"
};

struct emctemp_softc {
	device_t		sc_dev;
	i2c_tag_t		sc_tag;
	i2c_addr_t		sc_addr;
	struct sysmon_envsys	*sc_sme;
	u_int			sc_nsens;	/* channels on this model */
	envsys_data_t		sc_sens[EMC_NSENS];
	uint8_t			sc_high0[EMC_NSENS];	/* limits at attach */
	uint8_t			sc_low0[EMC_NSENS];
	uint8_t			sc_therm0[EMC_NSENS];

	/* ALERT# */
	void			*sc_ih;
	struct workqueue	*sc_wq;
	struct work		sc_work;
	volatile u_int		sc_work_pending;
	uint8_t			sc_alert[EMC_NSENS];	/* ENVSYS_S* states */
};

static const struct device_compatible_entry compat_data[] = {
	/* .value = channels: internal diode + external diodes */
	{ .compat = "smsc,emc1414",	.value = 4 },
	{ .compat = "smsc,emc1413",	.value = 3 },
	{ .compat = "smsc,emc1412",	.value = 2 },
	DEVICE_COMPAT_EOL
};

static int	emctemp_match(device_t, cfdata_t, void *);
static void	emctemp_attach(device_t, device_t, void *);

CFATTACH_DECL_NEW(emctemp, sizeof(struct emctemp_softc),
    emctemp_match, emctemp_attach, NULL, NULL);

static int
emctemp_read(struct emctemp_softc *sc, uint8_t reg, uint8_t *val)
{
	return iic_smbus_read_byte(sc->sc_tag, sc->sc_addr, reg, val, 0);
}

static int
emctemp_write(struct emctemp_softc *sc, uint8_t reg, uint8_t val)
{
	return iic_smbus_write_byte(sc->sc_tag, sc->sc_addr, reg, val, 0);
}

static void
emctemp_clear_status(struct emctemp_softc *sc)
{
	uint8_t v;
	u_int n;

	for (n = 0; n < __arraycount(emc_status); n++)
		emctemp_read(sc, emc_status[n], &v);
}

#define	DEGC_TO_UK(c)	((int32_t)(c) * UK_PER_DEGC + UK_AT_0DEGC)

static uint8_t
emctemp_uk_to_reg(int32_t uk)
{
	int c = (uk - UK_AT_0DEGC) / UK_PER_DEGC;

	return c < 0 ? 0 : c > EMC_TEMP_MAX ? EMC_TEMP_MAX : c;
}

static void
emctemp_get_limits(struct sysmon_envsys *sme, envsys_data_t *edata,
    sysmon_envsys_lim_t *limits, uint32_t *props)
{
	struct emctemp_softc *sc = sme->sme_cookie;
	const int i = edata->sensor;
	uint8_t v;

	*props &= ~(PROP_CRITMAX | PROP_WARNMAX | PROP_WARNMIN);

	if (iic_acquire_bus(sc->sc_tag, 0))
		return;
	if (emctemp_read(sc, emc_therm[i], &v) == 0) {
		limits->sel_critmax = DEGC_TO_UK(v);
		*props |= PROP_CRITMAX;
	}
	if (emctemp_read(sc, emc_high[i], &v) == 0) {
		limits->sel_warnmax = DEGC_TO_UK(v);
		*props |= PROP_WARNMAX;
	}
	if (emctemp_read(sc, emc_low[i], &v) == 0 && v != 0) {
		limits->sel_warnmin = DEGC_TO_UK(v);
		*props |= PROP_WARNMIN;
	}
	iic_release_bus(sc->sc_tag, 0);
}

static void
emctemp_set_limits(struct sysmon_envsys *sme, envsys_data_t *edata,
    sysmon_envsys_lim_t *limits, uint32_t *props)
{
	struct emctemp_softc *sc = sme->sme_cookie;
	const int i = edata->sensor;

	if (iic_acquire_bus(sc->sc_tag, 0))
		return;
	if (limits == NULL) {		/* restore the values found at attach */
		emctemp_write(sc, emc_therm[i], sc->sc_therm0[i]);
		emctemp_write(sc, emc_high[i], sc->sc_high0[i]);
		emctemp_write(sc, emc_low[i], sc->sc_low0[i]);
	} else {
		if (*props & PROP_CRITMAX)
			emctemp_write(sc, emc_therm[i],
			    emctemp_uk_to_reg(limits->sel_critmax));
		if (*props & PROP_WARNMAX)
			emctemp_write(sc, emc_high[i],
			    emctemp_uk_to_reg(limits->sel_warnmax));
		if (*props & PROP_WARNMIN)
			emctemp_write(sc, emc_low[i],
			    emctemp_uk_to_reg(limits->sel_warnmin));
	}
	emctemp_clear_status(sc);
	iic_release_bus(sc->sc_tag, 0);
}

static int
emctemp_match(device_t parent, cfdata_t cf, void *aux)
{
	struct i2c_attach_args *ia = aux;
	int match_result;

	if (iic_use_direct_match(ia, cf, compat_data, &match_result))
		return match_result;
	return 0;	/* no indirect probing */
}

static void
emctemp_refresh(struct sysmon_envsys *sme, envsys_data_t *edata)
{
	struct emctemp_softc *sc = sme->sme_cookie;
	int i = edata->sensor;
	uint8_t hi, lo;

	if (iic_acquire_bus(sc->sc_tag, 0)) {
		edata->state = ENVSYS_SINVALID;
		return;
	}
	if (emctemp_read(sc, emc_hi[i], &hi) ||
	    emctemp_read(sc, emc_lo[i], &lo)) {
		iic_release_bus(sc->sc_tag, 0);
		edata->state = ENVSYS_SINVALID;
		return;
	}
	iic_release_bus(sc->sc_tag, 0);

	/* 1/8 degC steps -> microkelvin */
	edata->value_cur = (int)(((uint32_t)hi << EMC_FRAC_BITS) |
	    (lo >> EMC_FRAC_SHIFT)) * (UK_PER_DEGC >> EMC_FRAC_BITS) +
	    UK_AT_0DEGC;
	edata->state = ENVSYS_SVALID;
}

#ifdef FDT
/*
 * ALERT#: read the latched status (re-arms the pin), set each sensor's state
 * from it and deliver state changes to envsys.
 */
static void
emctemp_alert_work(struct work *wk, void *arg)
{
	struct emctemp_softc *sc = arg;
	uint8_t high = 0, low = 0, therm = 0, v;
	int i, state;

	atomic_swap_uint(&sc->sc_work_pending, 0);

	if (iic_acquire_bus(sc->sc_tag, 0))
		return;
	emctemp_read(sc, EMC_STATUS, &v);
	emctemp_read(sc, EMC_ST_HIGH, &high);
	emctemp_read(sc, EMC_ST_LOW, &low);
	emctemp_read(sc, EMC_ST_THERM, &therm);
	iic_release_bus(sc->sc_tag, 0);

	for (i = 0; i < sc->sc_nsens; i++) {
		if (therm & __BIT(i))
			state = ENVSYS_SCRITOVER;
		else if (high & __BIT(i))
			state = ENVSYS_SWARNOVER;
		else if (low & __BIT(i))
			state = ENVSYS_SWARNUNDER;
		else
			state = ENVSYS_SVALID;
		/* envsys only passes on changes (and sees clears itself) */
		sysmon_envsys_refresh_sensor(sc->sc_sme, &sc->sc_sens[i]);
		sc->sc_sens[i].state = state;
		sysmon_envsys_sensor_event(sc->sc_sme, &sc->sc_sens[i],
		    PENVSYS_EVENT_LIMITS);
		if (state == sc->sc_alert[i])
			continue;
		sc->sc_alert[i] = state;
		if (state != ENVSYS_SVALID)
			log(LOG_WARNING, "%s: %s: %s limit exceeded (ALERT#)\n",
			    device_xname(sc->sc_dev), emc_desc[i],
			    state == ENVSYS_SCRITOVER ? "THERM" :
			    state == ENVSYS_SWARNOVER ? "high" : "low");
	}
}

static int
emctemp_alert_intr(void *arg)
{
	struct emctemp_softc *sc = arg;

	if (atomic_swap_uint(&sc->sc_work_pending, 1) == 0)
		workqueue_enqueue(sc->sc_wq, &sc->sc_work, NULL);
	return 1;
}

static void
emctemp_alert_init(struct emctemp_softc *sc, int phandle)
{
	char intrstr[128];
	int i;

	if (phandle <= 0 || (!of_hasprop(phandle, "interrupts") &&
	    !of_hasprop(phandle, "interrupts-extended")))
		return;
	if (!fdtbus_intr_str(phandle, 0, intrstr, sizeof(intrstr)))
		strlcpy(intrstr, "?", sizeof(intrstr));
	for (i = 0; i < sc->sc_nsens; i++)
		sc->sc_alert[i] = ENVSYS_SVALID;

	if (workqueue_create(&sc->sc_wq, device_xname(sc->sc_dev),
	    emctemp_alert_work, sc, PRI_NONE, IPL_VM, WQ_MPSAFE) != 0) {
		aprint_error_dev(sc->sc_dev, "couldn't create workqueue\n");
		return;
	}
	sc->sc_ih = fdtbus_intr_establish_xname(phandle, 0, IPL_VM,
	    FDT_INTR_MPSAFE, emctemp_alert_intr, sc, device_xname(sc->sc_dev));
	if (sc->sc_ih == NULL) {
		aprint_error_dev(sc->sc_dev,
		    "couldn't establish ALERT# interrupt on %s\n", intrstr);
		return;
	}
	aprint_normal_dev(sc->sc_dev, "ALERT# on %s\n", intrstr);

	/* pick up (and re-arm) an alert latched before we attached */
	emctemp_alert_intr(sc);
}
#endif /* FDT */

static void
emctemp_attach(device_t parent, device_t self, void *aux)
{
	struct emctemp_softc *sc = device_private(self);
	struct i2c_attach_args *ia = aux;
	uint8_t pid = 0, mid = 0;
	int i;

	sc->sc_dev = self;
	sc->sc_tag = ia->ia_tag;
	sc->sc_addr = ia->ia_addr;
	{
		const struct device_compatible_entry *dce =
		    iic_compatible_lookup(ia, compat_data);
		sc->sc_nsens = dce != NULL ? dce->value : EMC_NSENS;
	}

	if (iic_acquire_bus(sc->sc_tag, 0) == 0) {
		emctemp_read(sc, EMC_PID, &pid);
		emctemp_read(sc, EMC_MID, &mid);
		iic_release_bus(sc->sc_tag, 0);
	}
	aprint_naive("\n");
	aprint_normal(": EMC141x temperature sensor, %u channels "
	    "(product 0x%02x, mfr 0x%02x)\n", sc->sc_nsens, pid, mid);
	if (mid != EMC_MID_SMSC)
		aprint_error_dev(self, "unexpected manufacturer id\n");

	/* Remember the limits found, for "envstat -S" */
	for (i = 0; i < sc->sc_nsens; i++) {
		sc->sc_high0[i] = EMC_DEF_HIGH;
		sc->sc_low0[i] = EMC_DEF_LOW;
		sc->sc_therm0[i] = EMC_DEF_THERM;
	}
	if (iic_acquire_bus(sc->sc_tag, 0) == 0) {
		for (i = 0; i < sc->sc_nsens; i++) {
			emctemp_read(sc, emc_high[i], &sc->sc_high0[i]);
			emctemp_read(sc, emc_low[i], &sc->sc_low0[i]);
			emctemp_read(sc, emc_therm[i], &sc->sc_therm0[i]);
		}
		iic_release_bus(sc->sc_tag, 0);
	}

	sc->sc_sme = sysmon_envsys_create();
	sc->sc_sme->sme_name = device_xname(self);
	sc->sc_sme->sme_cookie = sc;
	sc->sc_sme->sme_refresh = emctemp_refresh;
	sc->sc_sme->sme_get_limits = emctemp_get_limits;
	sc->sc_sme->sme_set_limits = emctemp_set_limits;

	for (i = 0; i < sc->sc_nsens; i++) {
		sc->sc_sens[i].units = ENVSYS_STEMP;
		sc->sc_sens[i].state = ENVSYS_SINVALID;
		sc->sc_sens[i].flags = ENVSYS_FMONLIMITS;
		strlcpy(sc->sc_sens[i].desc, emc_desc[i],
		    sizeof(sc->sc_sens[i].desc));
		if (sysmon_envsys_sensor_attach(sc->sc_sme, &sc->sc_sens[i]))
			goto fail;
	}
	if (sysmon_envsys_register(sc->sc_sme)) {
		aprint_error_dev(self, "unable to register with sysmon\n");
		goto fail;
	}

#ifdef FDT
	if (ia->ia_cookietype == I2C_COOKIE_OF)
		emctemp_alert_init(sc, (int)ia->ia_cookie);
#endif
	return;
fail:
	sysmon_envsys_destroy(sc->sc_sme);
	sc->sc_sme = NULL;
}
