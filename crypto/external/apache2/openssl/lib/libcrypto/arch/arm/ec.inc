.PATH.S: ${.PARSEDIR}

.if ${ARM_MAX_ARCH} >= 4
EC_SRCS += ecp_nistz256-armv4.S
ECCPPFLAGS+= -DECP_NISTZ256_ASM
EC_NISTZ = yes
.endif

.include "../../ec.inc"
