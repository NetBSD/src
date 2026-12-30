/*	$NetBSD: pmap.h,v 1.48 2026/12/30 22:35:45 thorpej Exp $	*/

#ifndef _AMIGA_PMAP_H_
#define	_AMIGA_PMAP_H_

/*
 * On the Amiga, the loader (boot block or loadbsd) may load us into
 * the start of chipmem ($00000000) or into the start of the "best"
 * fastmem memory segment.  In the chipmem case, the kernel will be
 * physically relocated up into fastmem later and reloff will be 0.
 * In the fastmem case, reloff will be the address of the fastmem
 * segment.
 *
 * This leaves us in a tricky spot -- we need to be able to convert
 * VA <-> [PA where the kernel ultimately runs], but if we've been initially
 * loaded in to chipram, we don't have that information readily available
 * in arguments that have been passed to pmap_bootstrap1() because reloff
 * will be 0 (kernel running VA==PA until being physically relocated).
 *
 * So, for the VA <-> PA translations, we're forced to access a global
 * variable that contains the ultimate destination of the kernel image
 * (and thus the physical base of the kernel address space).  This is
 * initialized before pmap_bootstrap1() is called.
 */
extern u_long boot_fphystart;
#define	PMAP_BOOTSTRAP_FPHYSTART	\
	(*(u_long *)PMAP_BOOTSTRAP_RELOC_GLOB(&boot_fphystart))

#define	PMAP_BOOTSTRAP_VA_TO_PA(va)	\
	((((vaddr_t)(va)) - VM_MIN_KERNEL_ADDRESS) + PMAP_BOOTSTRAP_FPHYSTART)

#define	PMAP_BOOTSTRAP_PA_TO_VA(pa)	\
	(VM_MIN_KERNEL_ADDRESS + (((paddr_t)(pa)) - PMAP_BOOTSTRAP_FPHYSTART))

#ifdef __HAVE_NEW_PMAP_68K
#include <m68k/pmap_68k.h>
#else
#define	VM_KERNEL_PT_PAGES		((vsize_t)10)
#include <m68k/pmap_motorola.h>
#endif /* __HAVE_NEW_PMAP_68K */

#endif /* _AMIGA_PMAP_H_ */
