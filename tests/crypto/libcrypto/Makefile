# $NetBSD: Makefile,v 1.20 2026/12/26 16:12:02 riastradh Exp $

.include <bsd.own.mk>

SUBDIR+=bf bn cast conf des dh dsa ec ecdsa engine evp hmac \
	rc2 rc4 rsa srp threads

SUBDIR+=idea mdc2
SUBDIR+=rc5

TESTSDIR=	${TESTSBASE}/crypto/libcrypto

TESTS_C+=		t_sha512trunc
DPADD.t_sha512trunc+=	${LIBCRYPTO}
LDADD.t_sha512trunc+=	-lcrypto

TESTS_SH+=	t_ciphers
TESTS_SH+=	t_hashes
TESTS_SH+=	t_libcrypto
TESTS_SH+=	t_pubkey

.include <bsd.test.mk>
