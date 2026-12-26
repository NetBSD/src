#	$NetBSD: Makefile,v 1.17 2026/12/26 16:03:15 riastradh Exp $

.include <bsd.own.mk>

SUBDIR+= .WAIT heimdal netpgp .WAIT libsaslc

.if (${MKSSH} != "no")
SUBDIR+= openssh
.endif

.include <bsd.subdir.mk>
