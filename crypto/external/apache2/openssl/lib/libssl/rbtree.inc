#	$NetBSD: rbtree.inc,v 1.1 2026/12/18 14:52:03 christos Exp $

.PATH.c:	${OPENSSLSRC}/crypto/rbtree ${OPENSSLSRC}/crypto/rbtree/arch

RBTREE_SRCS += \
rbtree.c \

SRCS += ${RBTREE_SRCS}

.for cryptosrc in ${RBTREE_SRCS}
CPPFLAGS.${cryptosrc} += -I${OPENSSLSRC}/crypto/rbtree
.endfor

