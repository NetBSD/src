#	$NetBSD: Makefile.kern.m68k.inc,v 1.6 2026/12/24 16:48:13 thorpej Exp $

# Special make rule to build fpu files in the kernel and avoid passing
# -msoft-float.  Use this with config(1) file, eg:
#   file arch/m68k/m68k/fpu.c compile-with "${M68K_KERN_FPU}"

M68K_KERN_FPU= \
	${CC} ${COPTS.${<:T}} ${CFLAGS:N-msoft-float} ${CPPFLAGS} -c $< -o $@

# Kernel debugging and profiling require the frame pointer.
HAVE_DDB!=	grep '\#define[ 	]*DDB' opt_ddb.h 2>/dev/null || echo no
HAVE_KGDB!=	grep '\#define[ 	]*KGDB' opt_kgdb.h 2>/dev/null || echo no

.if ${HAVE_DDB} != "no" || ${HAVE_KGDB} != "no"
CFLAGS+=	-fno-omit-frame-pointer
.endif

#
# Turn off all unwind tables; they're not terribly useful in our
# kernel environment and add a lot of needless bulk.
#
CFLAGS+=	-fno-unwind-tables

#
# Builds of libkern for the kernel require assym.h.
#
__always_make_kernlib: assym.h
