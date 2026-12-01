/*	$NetBSD: netwalker.c,v 1.1 2026/12/01 12:13:44 hkenken Exp $	*/

/*
 * Copyright (c) 2026  Genetec Corporation.  All rights reserved.
 * Written by Hashimoto Kenichi for Genetec Corporation.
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
 * THIS SOFTWARE IS PROVIDED BY GENETEC CORPORATION ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL GENETEC CORPORATION
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * Board initialization routines for the Netwalker.
 */

#include <sys/types.h>
#include <lib/libsa/stand.h>
#include <arch/arm/imx/imx51reg.h>
#include <arch/arm/imx/imxwdogreg.h>

#include "board.h"

void
mem_init(void)
{
	setheap((void *)(CSD0DDR_BASE + CSDDDR_SIZE - BOARD_HEAP_SIZE),
	    (void *)(CSD0DDR_BASE + CSDDDR_SIZE - 1));
}

void
board_init(void)
{

	mem_init();

	*(volatile uint16_t *)(WDOG1_BASE + IMX_WDOG_WMCR) = 0;
}

void
board_fini(void)
{

}

