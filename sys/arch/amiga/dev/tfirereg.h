/*	$NetBSD: tfirereg.h,v 1.1 2026/12/08 05:01:35 thorpej Exp $	*/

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

#ifndef _AMIGA_DEV_TFIREREG_H_
#define	_AMIGA_DEV_TFIREREG_H_

#define	TF_PROD_TF1260		131
#define	TF_PROD_TF4060		148

/*
 * The TF12xx relies on the incomplete Gayle address decoding on
 * the A1200 to plop itself down into a hole in the Gayle address
 * space at $DA4000.
 */
#define	TF12xx_IDE_BASE		0xDA4000

/*
 * The TF12xx also has some Gayle-like registers, but puts them
 * elsewhere.  The Verilog for the TF1230 sez that the base
 * "Gayle" registers are at $DAC000.
 *
 *	2     2 . 1     1 . 1     1
 *	3     0 . 9     6 . 5     2
 *	---------------------------
 *	1 1 0 1 . 1 0 1 0 . 1 1 0 0
 *
 * There is then the STAT register, the INTCHG register, and the INTENA
 * register.  The INTCHG register is a FF that latches the IDE INT line,
 * as on the Gayle, and on the TF1230 anyway, that is what is reflected
 * out the INT2 line.  Rumor has it that the TF1260 doesn't have the FF
 * and just reflects the IDE INT output to INT2.
 *
 * STAT   -> A18=0 A13=0 A12=0	$DAC000
 * INTCHG -> A18=0 A13=0 A12=1	$DAD000
 * INTENA -> A18=0 A13=1 A12=0	$DAE000
 *
 * It appears that the TF4060, which uses the autoconfig'd Zorro address,
 * uses the same offsets for these registers as taken from the IDE base:
 *
 * STAT   -> $8000
 * INTCHG -> $9000
 * INTENA -> $A000
 *
 * These emulated Gayle registers internally only have a single bit in
 * or out, which is connected to D31, which is $80 when performing 1-byte
 * access.
 */
#define	TF12xx_STAT_OFFSET	0x8000
#define	TF12xx_INTCHG_OFFSET	0x9000
#define	TF12xx_INTENA_OFFSET	0xa000

#endif /* _AMIGA_DEV_TFIREREG_H_ */
