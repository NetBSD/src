/*	$NetBSD: popreg.h,v 1.1 2026/12/19 07:24:11 tsutsui Exp $	*/

/*-
 * Copyright (c) 2026 Izumi Tsutsui.  All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef _NEWS68K_POPREG_H_
#define _NEWS68K_POPREG_H_

/* NWS-14x0/15x0 POPC (DSC-008) MMIO addresses */
#define POPC_BASE		0xf0fc0000UL
#define POPC_SIZE		0x00040000UL
#define POPC_OTHER_BASE		0xf0f00000UL

/*
 * ROP controller register/aperture offsets from POPC_BASE
 */
#define POPC_STATUS			0x00000000UL
#define  POPC_STATUS_REQ		0x0001
#define  POPC_STATUS_EXEC		0x0002
#define  POPC_STATUS_BUSY		(POPC_STATUS_REQ | POPC_STATUS_EXEC)
#define  POPC_STATUS_IDMASK		0x00c0
#define  POPC_STATUS_ID			0x00c0
#define  POPC_CTL_BMC_ENABLE		0x0001
#define  POPC_CTL_ROM_ENABLE		0x0002

/* Command-address flags: A13 Set Shift / A14 Execute */
#define POPC_ROP_ADDR_FLAG_ROM		0x00001000UL
#define POPC_ROP_ADDR_FLAG_SET_SHIFT	0x00002000UL
#define POPC_ROP_ADDR_FLAG_EXECUTE	0x00004000UL

/* Parameter-addresses: rectangles of COPY, FILL, and HWRITE */
/* y must be in the range 0..POPC_FB_HEIGHT - 1 */
#define POPC_DST_ADDR(y)		(0x00028000UL | (2UL * (y)))
#define POPC_SRC_ADDR(y)		(0x00030000UL | (2UL * (y)))
/* h must be in the range 1..POPC_FB_HEIGHT */
#define POPC_ROP_LIMIT(h)		(0x00038000UL | (2UL * ((h) - 1)))

#define POPC_ROP_READ_PLANE		0x00020000UL
#define POPC_ROP_FUNC_BASE		0x00020010UL
#define POPC_ROP_FUNC(p)		(POPC_ROP_FUNC_BASE | 2UL * (p))
#define POPC_ROP_MASK			0x00020020UL
#define POPC_ROP_MODE			0x00020030UL
#define  POPC_ROP_MODE_COPY		0x03
#define  POPC_ROP_MODE_PCOPY		0x41
#define  POPC_ROP_MODE_XINC		0x04
#define  POPC_ROP_MODE_YINC		0x08
#define  POPC_ROP_MODE_FILL		0x2f
#define  POPC_ROP_MODE_HWRITE		0x8d
#define POPC_ROP_DATA			0x00020050UL
#define POPC_ROP_PLANES			0x00020060UL

#define POPC_CRTC			0x00002000UL
#define POPC_RAMDAC_BASE		0x00004000UL

/* Fixed hardware geometry used by the NEWS-OS/PROM setup */
#define POPC_FB_WIDTH          1024
#define POPC_FB_HEIGHT         1024
#define POPC_VIS_WIDTH         1024
#define POPC_VIS_HEIGHT        768

#define POPC_NPLANES           8
#define POPC_PLANEMASK         0xff

/* KROM glyph and text-cell geometry */
#define POPC_FONT_WIDTH        8
#define POPC_FONT_HEIGHT       16
#define POPC_CELL_WIDTH        12
#define POPC_CELL_HEIGHT       22
#define POPC_GLYPH_XOFFSET     2
#define POPC_GLYPH_YOFFSET     3

#define POPC_TEXT_COLS         80
#define POPC_TEXT_ROWS         33
#define POPC_TEXT_XORIGIN      32
#define POPC_TEXT_YORIGIN      21

#endif /* _NEWS68K_POPREG_H_ */
