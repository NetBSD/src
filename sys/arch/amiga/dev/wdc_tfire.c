/*	$NetBSD: wdc_tfire.c,v 1.1 2026/12/08 05:01:35 thorpej Exp $ */

/*-
 * Copyright (c) 2000, 2003, 2026 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Michael L. Hitch, and by Jason R. Thorpe.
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
 * THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <sys/cdefs.h>
__KERNEL_RCSID(0, "$NetBSD: wdc_tfire.c,v 1.1 2026/12/08 05:01:35 thorpej Exp $");

#include <sys/types.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/device.h>
#include <sys/bus.h>

#include <machine/cpu.h>
#include <machine/intr.h>
#include <sys/bswap.h>

#include <amiga/dev/tfirereg.h>
#include <amiga/dev/tfirevar.h>
#include <amiga/dev/zbusvar.h>

#include <dev/ata/atavar.h>
#include <dev/ic/wdcvar.h>

struct wdc_tfire_softc {
	struct wdc_softc sc_wdcdev;
	struct	ata_channel *sc_chanlist[1];
	struct  ata_channel sc_channel;
	struct wdc_regs sc_wdc_regs;
	struct isr sc_isr;
	struct bus_space_tag sc_ide_iot;

	struct bus_space_tag sc_tf_iot;
	bus_space_handle_t sc_tf_base_ioh;
	bus_space_handle_t sc_tf_intchg_ioh;
	bus_space_handle_t sc_tf_intena_ioh;
};

static int
wdc_tfire_intr(void *arg)
{
	struct wdc_tfire_softc *sc = arg;
	int rv = 0;
	uint8_t intchg;

	intchg = bus_space_read_1(&sc->sc_tf_iot, sc->sc_tf_intchg_ioh, 0);
	if (intchg & 0x80) {
		/*
		 * One could ACK this just like on the Gayle, but there's
		 * little to be gained over just writing a 0 since there
		 * aren't any other actual bits in there.
		 */
		bus_space_write_1(&sc->sc_tf_iot, sc->sc_tf_intchg_ioh, 0, 0);
		rv = wdcintr(&sc->sc_channel);
	}

	return rv;
}

static int
wdc_tfire_match(device_t parent, cfdata_t cfp, void *aux)
{
	const struct tfire_attach_args * const tfa = aux;

	return (strcmp(tfa->tfa_which, "wdc") == 0);
}

static void
wdc_tfire_attach(device_t parent, device_t self, void *aux)
{
	const struct tfire_attach_args * const tfa = aux;
	struct wdc_tfire_softc *sc = device_private(self);
	struct wdc_regs *wdr;
	bus_addr_t ide_base;
	int i;

	aprint_naive("\n");
	aprint_normal("\n");

	sc->sc_wdcdev.sc_atac.atac_dev = self;
	sc->sc_wdcdev.regs = wdr = &sc->sc_wdc_regs;

	switch (tfa->tfa_prod->prodid) {
	case TF_PROD_TF4060:
		aprint_error_dev(self, "my registers!!  halp!!\n");
		return;

	case TF_PROD_TF1260:
	default:
		ide_base = TF12xx_IDE_BASE;
		break;
	}

	sc->sc_ide_iot.absm = &amiga_bus_stride_4swap;
	sc->sc_ide_iot.base = (bus_addr_t) ztwomap(ide_base);
	wdr->cmd_iot = wdr->ctl_iot = &sc->sc_ide_iot;

	if (bus_space_map(wdr->cmd_iot, 0, 0x40, 0,
			  &wdr->cmd_baseioh)) {
		aprint_error_dev(self, "couldn't map registers\n");
		return;
	}

	for (i = 0; i < WDC_NREG; i++) {
		if (bus_space_subregion(wdr->cmd_iot,
		    wdr->cmd_baseioh, i, i == 0 ? 4 : 1,
		    &wdr->cmd_iohs[i]) != 0) {

			bus_space_unmap(wdr->cmd_iot,
			    wdr->cmd_baseioh, 0x40);
			aprint_error_dev(self, "couldn't map registers\n");
			return;
		}
	}

	if (bus_space_subregion(wdr->cmd_iot,
	    wdr->cmd_baseioh, 0x406, 1, &wdr->ctl_ioh)) {
		return;
	}

	sc->sc_tf_iot.absm = &amiga_bus_stride_0x1000;
	sc->sc_tf_iot.base = (bus_addr_t) ztwomap(ide_base);

	if (bus_space_map(&sc->sc_tf_iot, 0, 0x10, 0,
			  &sc->sc_tf_base_ioh)) {
		aprint_error_dev(self, "couldn't map TF CPLD registers\n");
		return;
	}

	if (bus_space_subregion(&sc->sc_tf_iot, sc->sc_tf_base_ioh,
				TF12xx_INTCHG_OFFSET / 0x1000, 1,
				&sc->sc_tf_intchg_ioh) != 0
	 || bus_space_subregion(&sc->sc_tf_iot, sc->sc_tf_base_ioh,
	 			TF12xx_INTENA_OFFSET / 0x1000, 1,
				&sc->sc_tf_intena_ioh) != 0) {
		aprint_error_dev(self, "couldn't map INTCHG or INTENA\n");
		return;
	}

	sc->sc_wdcdev.sc_atac.atac_cap = ATAC_CAP_DATA16;
	sc->sc_wdcdev.sc_atac.atac_pio_cap = 0;
	sc->sc_chanlist[0] = &sc->sc_channel;
	sc->sc_wdcdev.sc_atac.atac_channels = sc->sc_chanlist;
	sc->sc_wdcdev.sc_atac.atac_nchannels = 1;
	sc->sc_wdcdev.wdc_maxdrives = 2;
	sc->sc_channel.ch_channel = 0;
	sc->sc_channel.ch_atac = &sc->sc_wdcdev.sc_atac;

	wdc_init_shadow_regs(wdr);

	sc->sc_isr.isr_intr = wdc_tfire_intr;
	sc->sc_isr.isr_arg = sc;
	sc->sc_isr.isr_ipl = 2;
	add_isr (&sc->sc_isr);

	bus_space_write_1(&sc->sc_tf_iot, sc->sc_tf_intena_ioh, 0, 0x80);

	wdcattach(&sc->sc_channel);
}

CFATTACH_DECL_NEW(wdc_tfire, sizeof(struct wdc_tfire_softc),
    wdc_tfire_match, wdc_tfire_attach, NULL, NULL);
