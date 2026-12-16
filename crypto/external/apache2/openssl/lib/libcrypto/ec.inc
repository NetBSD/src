#	$NetBSD: ec.inc,v 1.1.2.1 2026/12/16 14:13:03 martin Exp $

.PATH.c:	${OPENSSLSRC}/crypto/ec

EC_SRCS += \
curve25519.c \
ec2_oct.c \
ec2_smpl.c \
ec_ameth.c \
ec_asn1.c \
ec_backend.c \
ec_check.c \
ec_curve.c \
ec_cvt.c \
ec_deprecated.c \
ec_err.c \
ec_key.c \
ec_kmeth.c \
ec_lib.c \
ec_mult.c \
ec_oct.c \
ec_pmeth.c \
ec_print.c \
ecdh_kdf.c \
ecdh_ossl.c \
ecdsa_ossl.c \
ecdsa_sign.c \
ecdsa_vrf.c \
eck_prn.c \
ecp_mont.c \
ecp_nist.c \
ecp_oct.c \
ecp_smpl.c \
ecx_backend.c \
ecx_key.c \
ecx_meth.c \

# Certain platforms have optimized assembly routines.  These platforms
# can opt into using them by defining EC_NISTZ in their ec.inc files.
#
.if defined(EC_NISTZ)
COPTS.ecp_nistz256.c+=-Wno-error=stack-protector
EC_SRCS+= ecp_nistz256.c
.endif

# Optimized portable-ish C implementations ecp_nistpNNN.c are
# little-endian-only.
#
.include <bsd.endian.mk>
.if ${TARGET_ENDIANNESS} != "1234"      # not little-endian?
EC_NO_NISTP_64_GCC_128=	# defined
.endif

# Optimized portable-ish C implementations ecp_nistpNNN.c require
# __int128_t, which is supported by gcc and clang only on LP64
# targets.^[citation needed]
#
.if !${CRYPTO_MACHINE_CPU:M*64*} && ${CRYPTO_MACHINE_CPU} != "alpha"
EC_NO_NISTP_64_GCC_128=	# defined
.endif

# Optimized portable-ish C implementations ecp_nistpNNN.c of the NIST
# curves.  These are generally expected to work, except on some
# platforms (big-endian or 32-bit).  Individual platforms can also opt
# out by defining EC_NO_NISTP_64_GCC_128 in their ec.inc files.
#
.if defined(EC_NO_NISTP_64_GCC_128)
ECCPPFLAGS+=	-DOPENSSL_NO_EC_NISTP_64_GCC_128
.else
EC_SRCS+= ecp_nistp224.c ecp_nistp256.c ecp_nistp384.c ecp_nistp521.c
EC_SRCS+= ecp_nistputil.c
.endif

SRCS += ${EC_SRCS}

.for cryptosrc in ${EC_SRCS}
CPPFLAGS.${cryptosrc} += -I${OPENSSLSRC}/crypto/ec ${ECCPPFLAGS}
.endfor
