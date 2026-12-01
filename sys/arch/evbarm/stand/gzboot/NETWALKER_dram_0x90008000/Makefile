#	$NetBSD: Makefile,v 1.1 2026/12/01 12:13:44 hkenken Exp $

S=	${.CURDIR}/../../../../..

PLATFORM= NETWALKER
RELOC= 0x90008000
MAXIMAGESIZE= 0		# concatenate
LOADADDR= 0x90008000

CPPFLAGS+= -DCPU_IMX51
CPUFLAGS= -mcpu=cortex-a8

LDSCRIPT= ${.CURDIR}/ldscript

SRCS+=	netwalker.c nullcom.c

.include "${S}/arch/evbarm/stand/gzboot/Makefile.gzboot"
