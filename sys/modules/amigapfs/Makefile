#	$NetBSD: Makefile,v 1.1 2026/12/18 06:00:28 thorpej Exp $

.include "../Makefile.inc"

.PATH:	${S}/fs/amigapfs

KMOD=	amigapfs
SRCS=	amigapfs_meta.c amigapfs_vfsops.c amigapfs_vnops.c

WARNS=	3

.include <bsd.kmodule.mk>
