/*	$NetBSD: types.h,v 1.26 2026/12/20 22:34:33 thorpej Exp $	*/

#ifndef _HP300_TYPES_H_
#define	_HP300_TYPES_H_

#include <m68k/types.h>

#define	__HAVE_DEVICE_REGISTER
#define	__HAVE_MM_MD_KERNACC
#define	__HAVE_BUS_SPACE_8

/*
 * 68020+68851 will signal /BERR for an R-M-W cycle that does not have
 * a valid ATC entry with the M bit set.  It's a lot cheaper to simply
 * avoid the R-M-W cycle (CA, CAS2, TAS) on those systems than it is to
 * deal with the extra page fault activity to handle them correctly.
 *
 * Furthermore, it's not clear that we can even handle the extra page
 * fault activity on the HP MMU; if it behaves like the 68851, we would
 * need to have the equivalent of a PLOADW.
 *
 * XXX Future optimization: if kernel is built without 68020 support,
 * XXX avoidance not required.
 */
#define	__HAVE_M68K_BROKEN_RMC		1	/* XXX 1 */

#endif /* !_HP300_TYPES_H_ */
