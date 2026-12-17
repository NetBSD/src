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
 * Broadcom iProc I2C (SMBus) controller, master only, polled.
 *
 * Specification: timecapsule/docs/features/i2c-controller.md
 *
 * Sources: register layout, init sequence, status codes and protocol
 * numbers from Broadcom's driver in Trusted Firmware-A,
 * drivers/brcm/i2c/i2c.c and include/drivers/brcm/i2c/i2c_regs.h
 * (BSD-3-Clause, commit 1b491eead580).  The FIFO layout for the
 * repeated-start read and the FIFO limits were measured on a BCM53018.
 */

#include <sys/cdefs.h>
__KERNEL_RCSID(0, "$NetBSD$");

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/device.h>
#include <sys/bus.h>
#include <sys/kernel.h>

#include <dev/i2c/i2cvar.h>
#include <dev/fdt/fdtvar.h>

#define	SMB_CFG				0x00
#define	 SMB_CFG_RST			__BIT(31)
#define	 SMB_CFG_SMBEN			__BIT(30)
#define	SMB_TIMGCFG			0x04
#define	 SMB_TIMGCFG_MODE400		__BIT(31)
#define	SMB_MSTRFIFOCTL			0x0c
#define	 SMB_MSTRRXFIFOFLSH		__BIT(31)
#define	 SMB_MSTRTXFIFOFLSH		__BIT(30)
#define	SMB_MSTRCMD			0x30
#define	 SMB_MSTRSTARTBUSYCMD		__BIT(31)
#define	 SMB_MSTRSTS			__BITS(27, 25)
#define	  MSTR_STS_XACT_SUCCESS		 0
#define	  MSTR_STS_LOST_ARB		 1
#define	  MSTR_STS_NACK_FIRST_BYTE	 2
#define	  MSTR_STS_NACK_NON_FIRST_BYTE	 3
#define	  MSTR_STS_TTIMEOUT_EXCEEDED	 4
#define	  MSTR_STS_TX_TLOW_MEXT_EXCEEDED 5
#define	  MSTR_STS_RX_TLOW_MEXT_EXCEEDED 6
#define	 SMB_MSTRSMBUSPROTO		__BITS(12, 9)
#define	  SMBUS_PROT_QUICK_CMD		 0
#define	  SMBUS_PROT_BLK_WR		 7
#define	  SMBUS_PROT_BLK_RD		 8
#define	  SMBUS_PROT_BLK_WR_BLK_RD_PROC_CALL 10
#define	 SMB_MSTRRDBYTECNT		__BITS(7, 0)
#define	SMB_EVTEN			0x38
#define	SMB_EVTSTS			0x3c	/* write 1 to clear */
#define	SMB_MSTRDATAWR			0x40
#define	 SMB_MSTRWRSTS			__BIT(31)	/* last byte */
#define	SMB_MSTRDATARD			0x44
#define	 SMB_MSTRRDDATA			__BITS(7, 0)

/*
 * FIFO entries usable in one transaction: a 64-byte read stalls the
 * controller until the timeout, 63 work (measured).  The TX FIFO is
 * taken to be the same (measured up to 58 entries).  It also holds the
 * address byte: one for a write, two for a repeated-start read.
 */
#define	IPROC_FIFO_USABLE		63
#define	IPROC_MAX_WRITE			(IPROC_FIFO_USABLE - 1)
#define	IPROC_MAX_CMD			(IPROC_FIFO_USABLE - 2)
#define	IPROC_MAX_READ			IPROC_FIFO_USABLE

#define	IPROC_RESET_US			100	/* reset pulse, TF-A */
#define	IPROC_ENABLE_US			50	/* after SMBEN, TF-A minimum */
#define	IPROC_TIMEOUT_POLLS		100000	/* of 1 us each, TF-A */

#define	IPROC_SPEED_STD			100000	/* Hz */
#define	IPROC_SPEED_FAST		400000

#define	IPROC_ADDR_MAX			0x7f
#define	IPROC_ADDR_WR(a)		((uint32_t)(a) << 1)
#define	IPROC_ADDR_RD(a)		(((uint32_t)(a) << 1) | 1)

struct iproci2c_softc {
	device_t		sc_dev;
	bus_space_tag_t		sc_bst;
	bus_space_handle_t	sc_bsh;
	bool			sc_fast;
	struct i2c_controller	sc_ic;
};

static int	iproci2c_match(device_t, cfdata_t, void *);
static void	iproci2c_attach(device_t, device_t, void *);

CFATTACH_DECL_NEW(iproci2c, sizeof(struct iproci2c_softc),
    iproci2c_match, iproci2c_attach, NULL, NULL);

static const struct device_compatible_entry compat_data[] = {
	{ .compat = "brcm,iproc-i2c" },
	DEVICE_COMPAT_EOL
};

#define	RD4(sc, o)	bus_space_read_4((sc)->sc_bst, (sc)->sc_bsh, (o))
#define	WR4(sc, o, v)	bus_space_write_4((sc)->sc_bst, (sc)->sc_bsh, (o), (v))

static void
iproci2c_flush(struct iproci2c_softc *sc)
{
	WR4(sc, SMB_MSTRFIFOCTL, SMB_MSTRRXFIFOFLSH | SMB_MSTRTXFIFOFLSH);
}

/*
 * Reset and enable the controller, as TF-A's iproc_i2c_init(): reset
 * with the block disabled, flush both FIFOs, enable, set the speed,
 * then mask and clear all events (this driver polls).
 */
static void
iproci2c_init(struct iproci2c_softc *sc)
{
	uint32_t v;

	v = RD4(sc, SMB_CFG);
	v |= SMB_CFG_RST;
	v &= ~SMB_CFG_SMBEN;
	WR4(sc, SMB_CFG, v);
	delay(IPROC_RESET_US);
	v &= ~SMB_CFG_RST;
	WR4(sc, SMB_CFG, v);

	iproci2c_flush(sc);

	WR4(sc, SMB_CFG, RD4(sc, SMB_CFG) | SMB_CFG_SMBEN);
	delay(IPROC_ENABLE_US);

	v = RD4(sc, SMB_TIMGCFG) & ~SMB_TIMGCFG_MODE400;
	if (sc->sc_fast)
		v |= SMB_TIMGCFG_MODE400;
	WR4(sc, SMB_TIMGCFG, v);

	WR4(sc, SMB_EVTEN, 0);
	WR4(sc, SMB_EVTSTS, RD4(sc, SMB_EVTSTS));
}

/* Wait until START_BUSY clears; return the last SMB_MSTRCMD value. */
static int
iproci2c_wait(struct iproci2c_softc *sc, uint32_t *cmdp)
{
	uint32_t v;
	u_int n;

	for (n = 0; n < IPROC_TIMEOUT_POLLS; n++) {
		v = RD4(sc, SMB_MSTRCMD);
		if ((v & SMB_MSTRSTARTBUSYCMD) == 0) {
			*cmdp = v;
			return 0;
		}
		delay(1);
	}
	return ETIMEDOUT;
}

static int
iproci2c_exec(void *priv, i2c_op_t op, i2c_addr_t addr, const void *cmdbuf,
    size_t cmdlen, void *buf, size_t len, int flags)
{
	struct iproci2c_softc * const sc = priv;
	const uint8_t * const cmd = cmdbuf;
	uint8_t * const data = buf;
	uint32_t mstrcmd, v;
	size_t i, n;
	int error;

	if (addr > IPROC_ADDR_MAX || !I2C_OP_STOP_P(op))
		return ENOTSUP;

	/* A transfer left running means the controller is stuck. */
	if (iproci2c_wait(sc, &v) != 0) {
		iproci2c_init(sc);
		if (iproci2c_wait(sc, &v) != 0)
			return EBUSY;
	}
	iproci2c_flush(sc);

	if (I2C_OP_WRITE_P(op)) {
		/*
		 * Address(W), then the command and data bytes, the last one
		 * marked.  The controller sends the FIFO as it is: "block
		 * write" adds no byte count of its own.
		 */
		n = cmdlen + len;
		if (n > IPROC_MAX_WRITE)
			return EINVAL;
		WR4(sc, SMB_MSTRDATAWR, IPROC_ADDR_WR(addr));
		for (i = 0; i < n; i++) {
			v = i < cmdlen ? cmd[i] : data[i - cmdlen];
			if (i == n - 1)
				v |= SMB_MSTRWRSTS;
			WR4(sc, SMB_MSTRDATAWR, v);
		}
		mstrcmd = __SHIFTIN(n == 0 ? SMBUS_PROT_QUICK_CMD :
		    SMBUS_PROT_BLK_WR, SMB_MSTRSMBUSPROTO);
	} else if (len == 0) {
		/*
		 * No quick command with the read bit: a device that acks it
		 * starts sending data, and if its first bit is 0 it holds SDA
		 * low, so the controller can't send the stop and the bus
		 * hangs (measured with a DS1307).
		 */
		return ENOTSUP;
	} else if (cmdlen != 0) {
		/*
		 * Write the command bytes, repeated start, read len bytes:
		 * address(W), command bytes, address(R) marked last.
		 */
		if (cmdlen > IPROC_MAX_CMD || len > IPROC_MAX_READ)
			return EINVAL;
		WR4(sc, SMB_MSTRDATAWR, IPROC_ADDR_WR(addr));
		for (i = 0; i < cmdlen; i++)
			WR4(sc, SMB_MSTRDATAWR, cmd[i]);
		WR4(sc, SMB_MSTRDATAWR, IPROC_ADDR_RD(addr) | SMB_MSTRWRSTS);
		mstrcmd = __SHIFTIN(SMBUS_PROT_BLK_WR_BLK_RD_PROC_CALL,
		    SMB_MSTRSMBUSPROTO) | __SHIFTIN(len, SMB_MSTRRDBYTECNT);
	} else {
		/* Read len bytes: address(R). */
		if (len > IPROC_MAX_READ)
			return EINVAL;
		WR4(sc, SMB_MSTRDATAWR, IPROC_ADDR_RD(addr));
		mstrcmd = __SHIFTIN(SMBUS_PROT_BLK_RD, SMB_MSTRSMBUSPROTO) |
		    __SHIFTIN(len, SMB_MSTRRDBYTECNT);
	}

	WR4(sc, SMB_MSTRCMD, mstrcmd | SMB_MSTRSTARTBUSYCMD);

	if (iproci2c_wait(sc, &v) != 0) {
		iproci2c_init(sc);
		return ETIMEDOUT;
	}

	switch (__SHIFTOUT(v, SMB_MSTRSTS)) {
	case MSTR_STS_XACT_SUCCESS:
		error = 0;
		break;
	case MSTR_STS_LOST_ARB:
		error = EAGAIN;
		break;
	case MSTR_STS_NACK_FIRST_BYTE:
	case MSTR_STS_NACK_NON_FIRST_BYTE:
		error = ENXIO;
		break;
	case MSTR_STS_TTIMEOUT_EXCEEDED:
	case MSTR_STS_TX_TLOW_MEXT_EXCEEDED:
	case MSTR_STS_RX_TLOW_MEXT_EXCEEDED:
		error = ETIMEDOUT;
		break;
	default:
		/* 7 is not defined. */
		iproci2c_init(sc);
		return EIO;
	}
	if (error != 0) {
		iproci2c_flush(sc);
		return error;
	}

	/* The whole read is in the RX FIFO now. */
	if (!I2C_OP_WRITE_P(op)) {
		for (i = 0; i < len; i++)
			data[i] = __SHIFTOUT(RD4(sc, SMB_MSTRDATARD),
			    SMB_MSTRRDDATA);
	}
	return 0;
}

static int
iproci2c_match(device_t parent, cfdata_t cf, void *aux)
{
	struct fdt_attach_args * const faa = aux;

	return of_compatible_match(faa->faa_phandle, compat_data);
}

static void
iproci2c_attach(device_t parent, device_t self, void *aux)
{
	struct iproci2c_softc * const sc = device_private(self);
	struct fdt_attach_args * const faa = aux;
	const int phandle = faa->faa_phandle;
	bus_addr_t addr;
	bus_size_t size;
	uint32_t freq;

	sc->sc_dev = self;
	sc->sc_bst = faa->faa_bst;
	if (fdtbus_get_reg(phandle, 0, &addr, &size) != 0 ||
	    bus_space_map(sc->sc_bst, addr, size, 0, &sc->sc_bsh) != 0) {
		aprint_error(": couldn't map registers\n");
		return;
	}

	/* The controller has two speeds: 100 and 400 kHz. */
	if (of_getprop_uint32(phandle, "clock-frequency", &freq) != 0)
		freq = IPROC_SPEED_STD;
	sc->sc_fast = freq >= IPROC_SPEED_FAST;

	iproci2c_init(sc);

	aprint_naive("\n");
	aprint_normal(": iProc I2C, %u Hz, polled\n",
	    sc->sc_fast ? IPROC_SPEED_FAST : IPROC_SPEED_STD);

	iic_tag_init(&sc->sc_ic);
	sc->sc_ic.ic_cookie = sc;
	sc->sc_ic.ic_exec = iproci2c_exec;
	fdtbus_register_i2c_controller(&sc->sc_ic, phandle);
	fdtbus_attach_i2cbus(self, phandle, &sc->sc_ic, iicbus_print);
}
