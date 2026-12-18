#	$NetBSD: rbtree.inc,v 1.1 2026/12/18 03:41:07 christos Exp $

.PATH.c:	${OPENSSLSRC}/crypto/rbtree ${OPENSSLSRC}/crypto/rbtree/arch

RBTREE_SRCS += \
rbtree.c \

SRCS += ${RBTREE_SRCS}

.for cryptosrc in ${RBTREE_SRCS}
CPPFLAGS.${cryptosrc} += -I${OPENSSLSRC}/crypto/rbtree
.endfor

