/*	$NetBSD: pmap.h,v 1.47 2026/12/24 22:44:43 thorpej Exp $	*/

#ifdef __HAVE_NEW_PMAP_68K
#include <m68k/pmap_68k.h>
#else
#define	VM_KERNEL_PT_PAGES		((vsize_t)10)
#include <m68k/pmap_motorola.h>
#endif /* __HAVE_NEW_PMAP_68K */
