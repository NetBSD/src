.PATH.S: ${.PARSEDIR}
EC_SRCS += \
ecp_nistz256-sparcv9.S
ECCPPFLAGS+= -DECP_NISTZ256_ASM
EC_NISTZ = yes
COPTS.bn_exp.c+=-Wno-error=stack-protector
.include "../../ec.inc"
