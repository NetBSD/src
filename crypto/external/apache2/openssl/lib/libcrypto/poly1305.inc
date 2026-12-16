#	$NetBSD: poly1305.inc,v 1.1.2.1 2026/12/16 14:13:03 martin Exp $

.PATH.c:	${OPENSSLSRC}/crypto/poly1305

POLY1305_SRCS += \
poly1305.c \

SRCS += ${POLY1305_SRCS}

CPPFLAGS+=${POLY1305CPPFLAGS}

.for cryptosrc in ${POLY1305_SRCS}
CPPFLAGS.${cryptosrc} += -I${OPENSSLSRC}/crypto/poly1305 ${POLY1305CPPFLAGS}
.endfor
