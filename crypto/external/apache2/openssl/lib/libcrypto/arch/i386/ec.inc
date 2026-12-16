.PATH.S: ${.PARSEDIR}
EC_SRCS += \
ecp_nistz256-x86.S

ECCPPFLAGS+= -DECP_NISTZ256_ASM

EC_NISTZ = yes
.include "../../ec.inc"
