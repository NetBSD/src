/*	$NetBSD: tfire.c,v 1.1 2026/12/08 05:01:35 thorpej Exp $	*/

/*-
 * Copyright (c) 2026 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Jason R. Thorpe.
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

/*
 * Driver for TerribleFire accelerator boards.  This mainly serves as
 * a hook for attaching the on-board ATA interface, but this extra
 * layer may eventually service as a place for hooking up the CPU clock
 * speed registers, fan control, etc.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/device.h>
#include <sys/bus.h>

#include <machine/cpu.h>
#include <machine/intr.h>
#include <machine/bswap.h>

#include <amiga/dev/tfirereg.h>
#include <amiga/dev/tfirevar.h>
#include <amiga/dev/zbusvar.h>

static const struct tfire_product tfire_products[] = {
	/*
	 * TF1230 IDE interface is identical to TF1260's, but I don't
	 * have one to test or fetch the prodict ID from.
	 */
	{ .prodid = TF_PROD_TF1260,	.name = "TF1260" },
#if 0
	/*
	 * The TF4060 IDE interface is different, having registers
	 * to adjust PIO-mode timing.
	 */
	{ .prodid = TF_PROD_TF4060,	.name = "TF4060" },
#endif
	{ 0 },
};

struct tfire_softc {
	device_t	sc_dev;
	device_t	sc_wdc_child;

	const struct tfire_product *sc_prod;
};

static const struct tfire_product *
tfire_lookup(const struct zbus_args * const zap)
{
	if (zap->manid != 5080) {
		return NULL;
	}

	for (const struct tfire_product *tp = tfire_products;
	     tp->name != NULL; tp++) {
		if (zap->prodid == tp->prodid) {
			return tp;
		}
	}

	return NULL;
}

static int
tfire_print(void *aux, const char *pnp)
{
	if (pnp) {
		const struct tfire_attach_args * const tfa = aux;
		aprint_normal("%s at %s", tfa->tfa_which, pnp);
	}
	return UNCONF;
}

static int
tfire_match(device_t parent, cfdata_t match, void *aux)
{
	struct zbus_args * const zap = aux;

	return tfire_lookup(zap) != NULL;
}

static void
tfire_attach(device_t parent, device_t self, void *aux)
{
	struct zbus_args * const zap = aux;
	struct tfire_softc * const sc = device_private(self);
	struct tfire_attach_args tfa;

	sc->sc_dev = self;
	sc->sc_prod = tfire_lookup(zap);

	aprint_naive("\n");
	aprint_normal(": TerribleFire %s Accelerator (%d)\n",
	    sc->sc_prod->name, zap->serno);

	tfa.tfa_prod = sc->sc_prod;

	tfa.tfa_which = "wdc";
	sc->sc_wdc_child = config_found(self, &tfa, tfire_print, CFARGS_NONE);
}

CFATTACH_DECL_NEW(tfire, sizeof(struct tfire_softc),
    tfire_match, tfire_attach, NULL, NULL);
