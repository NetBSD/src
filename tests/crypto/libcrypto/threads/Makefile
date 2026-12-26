# $NetBSD: Makefile,v 1.11 2026/12/26 16:12:02 riastradh Exp $

.include <bsd.own.mk>
HELPER_NAME=	threadstest
HELPER_DIR=	threads

CPPFLAGS+=	-DPTHREADS
CFLAGS+=	-pthread

COPTS.threadstest.c+=	-Wno-missing-field-initializers

DPADD+=		${LIBPTHREAD} ${LIBSSL}
LDADD+=		-lpthread -lssl


FILESDIR=	${TESTSDIR}
FILES=			server.pem
FILESNAME_server.pem=	d_server.pem
FILES+=			client.pem
FILESNAME_client.pem=	d_client.pem
FILES+=rsakey.pem
FILES+=default.cnf

FILES+=8489a545.0
FILESDIR_8489a545.0=	${TESTSDIR}/store

HELPER_SRCS=	threadstest.c

.include <bsd.init.mk>

.PATH:		${OPENSSLSRC}/apps
.PATH:		${OPENSSLSRC}/test/recipes/90-test_threads_data
.PATH:		${OPENSSLSRC}/test/recipes/90-test_threads_data/store
LIBCRYPTO!= cd ${OPENSSLSRC}/../lib/libcrypto && ${PRINTOBJDIR}
LDADD_AFTER+=  ${LIBCRYPTO}/libcrypto.a
DPADD_AFTER+=          ${LIBCRYPT}
