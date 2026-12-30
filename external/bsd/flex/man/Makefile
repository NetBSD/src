#	$NetBSD: Makefile,v 1.3 2026/12/30 08:31:44 kre Exp $

.include <bsd.own.mk>

.include "${.CURDIR}/../Makefile.inc"

DIST=	${IDIST}/../doc
EDIST=	${IDIST}/../examples/manual
.PATH:	${DIST}

TEXINFO=	flex.texi
INFOFLAGS=	-I${DIST} -I${EDIST}

.include <bsd.info.mk>
