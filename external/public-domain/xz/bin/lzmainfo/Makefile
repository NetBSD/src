# $NetBSD: Makefile,v 1.2.30.2 2026/12/08 20:28:58 martin Exp $

PROG=	lzmainfo
BINDIR=	/usr/bin
SRCS=	lzmainfo.c

#args.c coder.c file_io.c hardware.c list.c main.c \
#	message.c options.c signals.c suffix.c util.c
SRCS+=	tuklib_exit.c tuklib_cgroup.c tuklib_cpucores.c tuklib_open_stdxxx.c \
	tuklib_mbstr_fw.c tuklib_mbstr_width.c tuklib_mbstr_nonprint.c \
	tuklib_mbstr_wrap.c tuklib_physmem.c tuklib_progname.c

#USETBL=	yes

.include <bsd.init.mk>

CPPFLAGS+=	-DPACKAGE=\"xz\"
CPPFLAGS+=	-DENABLE_NLS -DLOCALEDIR=\"/usr/share/locale\"

DPADD+=	${LIBLZMA} ${LIBINTL} ${LIBPTHREAD}
LDADD+=	-llzma -lintl -lpthread

.PATH:	${XZSRCDIR}/src/common ${XZSRCDIR}/src/lzmainfo

.include <bsd.prog.mk>
