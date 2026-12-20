/*	$NetBSD: types.h,v 1.23 2026/12/20 22:34:33 thorpej Exp $	*/

#ifndef _TYPES_MACHINE_
#define	_TYPES_MACHINE_

#include <m68k/types.h>

#define	__HAVE_LEGACY_INTRCNT

/*
 * 68020+68851 will signal /BERR for an R-M-W cycle that does not have
 * a valid ATC entry with the M bit set.  It's a lot cheaper to simply
 * avoid the R-M-W cycle (CA, CAS2, TAS) on those systems than it is to
 * deal with the extra page fault activity to handle them correctly.
 *
 * XXX Future optimization: if kernel is built without 68020 support,
 * XXX avoidance not required.
 */
#define	__HAVE_M68K_BROKEN_RMC		1	/* XXX 1 */

#endif /* _TYPES_MACHINE_ */
