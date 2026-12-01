#	$NetBSD: Makefile,v 1.13 2026/12/01 12:13:44 hkenken Exp $

.include <bsd.endian.mk>

SUBDIR=  ADI_BRH_flash_0x00140000

.if ${MACHINE_CPU} == "arm" && ${TARGET_ENDIANNESS} == "1234"
# Little endian platforms
SUBDIR+= GEMINI_dram_0x01600000
SUBDIR+= IQ80310_flash_0x00080000
SUBDIR+= IQ80321_flash_0xf0080000
SUBDIR+= SMDK2410_flash_0x00000000
SUBDIR+= SMDK2800_flash_0x00000000
SUBDIR+= SMDK2800_flash_0x00100000
SUBDIR+= TS7200_flash_0x60660000

.if !empty(MACHINE_ARCH:Mearmv7*)
SUBDIR+= NETWALKER_dram_0x90008000
.endif

.endif

.include <bsd.subdir.mk>
