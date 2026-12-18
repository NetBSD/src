#	$NetBSD: Makefile,v 1.1 2026/12/18 03:45:19 thorpej Exp $

.include <bsd.own.mk>

PROG=	mount_amigapfs
SRCS=	mount_amigapfs.c fattr.c pathadj.c
MAN=	mount_amigapfs.8

MOUNT=	${NETBSDSRCDIR}/sbin/mount
CPPFLAGS+= -I${NETBSDSRCDIR}/sys -I${MOUNT}
.PATH:	${MOUNT}

DPADD+=${LIBUTIL}
LDADD+=-lutil

.include <bsd.prog.mk>
