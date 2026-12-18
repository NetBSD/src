/*	$NetBSD: types.h,v 1.22 2026/12/18 16:31:30 thorpej Exp $	*/

#ifndef _TYPES_MACHINE_
#define	_TYPES_MACHINE_

#include <m68k/types.h>

#define	__HAVE_LEGACY_INTRCNT

/*
 * 68020-based Macs don't do indivisible R-M-W cycles (used by CAS, CAS2,
 * and TAS) correctly; /BERR is signaled, so we need to avoid them.
 *
 * XXX Future optimization: if kernel is built without 68020 support,
 * XXX avoidance not required.
 */
#define	__HAVE_M68K_BROKEN_RMC		1	/* XXX 1 */

#endif /* _TYPES_MACHINE_ */
