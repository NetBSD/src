# $NetBSD: Makefile.inc,v 1.15 2026/12/26 16:12:02 riastradh Exp $

.include <bsd.own.mk>
.include "../Makefile.inc"
TESTSDIR=	${TESTSBASE}/crypto/libcrypto
ATFFILE=	no

.if defined(HELPER_NAME)
HELPER_SRCS?=	${HELPER_NAME}.c

PROG=		h_${HELPER_NAME}
SRCS=		${HELPER_SRCS}
MAN=		# empty
BINDIR=		${TESTSDIR}

CWARNFLAGS.clang+=	-Wno-format
CWARNFLAGS+=-Wno-error=deprecated-declarations

CPPFLAGS+=	-DOPENSSL_FIPS
CPPFLAGS+=	-I${OPENSSLSRC} -I${OPENSSLSRC}/crypto
CPPFLAGS+=	-I${OPENSSLSRC}/include -I${OPENSSLSRC}/../include
CPPFLAGS+=	-I${OPENSSLSRC}/crypto/include
CPPFLAGS+=	-I${OPENSSLSRC}/apps/include
CRYPTODIST=	${NETBSDSRCDIR}/crypto
.include "${NETBSDSRCDIR}/crypto/Makefile.openssl"
.PATH:	${OPENSSLSRC}/test ${OPENSSLSRC}/test/testutil
PROGDPLIBS+=	cryptotest ${OPENSSLSRC}/../lib/libcryptotest
.if ${HELPER_NAME} != "threadstest"
PROGDPLIBS+=	crypto ${OPENSSLSRC}/../lib/libcrypto
.endif
DPADD+=		${LIBCRYPT}
LDADD+=		-lcrypt


.include <bsd.test.mk>
.include <bsd.prog.mk>
.endif
