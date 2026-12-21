/*	$NetBSD: types.h,v 1.36 2026/12/21 04:37:30 thorpej Exp $	*/

/*-
 * Copyright (c) 1990 The Regents of the University of California.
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
 * 3. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 *	@(#)types.h	7.9 (Berkeley) 3/9/91
 */
#ifndef	_M68K_TYPES_H_
#define	_M68K_TYPES_H_

#include <sys/cdefs.h>
#include <sys/featuretest.h>
#include <m68k/int_types.h>

#if defined(_KERNEL)
typedef struct label_t {		/* consistent with HP-UX */
	int val[15];
} label_t;
#endif

#if defined(_KERNEL) || defined(_KMEMUSER) || defined(_KERNTYPES) || defined(_STANDALONE)
typedef	unsigned long	vm_offset_t;	/* deprecated */
typedef	unsigned long	vm_size_t;	/* deprecated */

typedef unsigned long	paddr_t;
typedef unsigned long	psize_t;
typedef unsigned long	vaddr_t;
typedef unsigned long	vsize_t;
#define	PRIxPADDR	"lx"
#define	PRIxPSIZE	"lx"
#define	PRIuPSIZE	"lu"
#define	PRIxVADDR	"lx"
#define	PRIxVSIZE	"lx"
#define	PRIuVSIZE	"lu"

typedef int		register_t;
#define	PRIxREGISTER	"x"
#endif

typedef	unsigned char	__cpu_simple_lock_nv_t;
typedef int		__register_t;

#define	__SIMPLELOCK_LOCKED	0x80	/* result of `tas' insn */
#define	__SIMPLELOCK_UNLOCKED	0

/* The m68k does not have strict alignment requirements. */
#define	__NO_STRICT_ALIGNMENT

#define	__HAVE_SYSCALL_INTERN
#define	__HAVE_CPU_DATA_FIRST
#define	__HAVE_COMMON___TLS_GET_ADDR
#define	__HAVE___LWP_GETTCB_FAST
#define	__HAVE___LWP_SETTCB
#define	__HAVE_TLS_VARIANT_I
#define	__HAVE_CPU_STARTUP_PRINT_MACHINE_MODEL

#if defined(_KERNEL)
#define	__HAVE_RAS
#endif

/*
 * 68020+68851 will signal /BERR for an R-M-W cycle that does not have
 * a valid ATC entry with the M bit set.  It's a lot cheaper to simply
 * avoid the R-M-W cycle (CA, CAS2, TAS) on those systems than it is to
 * deal with the extra page fault activity to handle them correctly.
 */
#ifdef _KERNEL
#ifdef _KERNEL_OPT
#include "opt_m68k_arch.h"
#endif
#if !defined(_KERNEL_OPT) || \
    (defined(M68020) && (defined(M68K_MMU_68851) || defined(M68K_MMU_HP)))
#define	__HAVE_M68K_BROKEN_RMC
#endif
#endif /* _KERNEL */

#endif	/* !_M68K_TYPES_H_ */
