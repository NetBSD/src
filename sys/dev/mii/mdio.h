/*	$NetBSD: mdio.h,v 1.62 2026/12/29 09:21:20 msaitoh Exp $	*/

/*-
 * Copyright (c) 2013 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Masanobu SAITOH.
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
 * THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef _DEV_MII_MDIO_H_
#define _DEV_MII_MDIO_H_

/*
 * IEEE 802.3 Clause 45 definitions.
 * From:
 *	IEEE 802.3-2022
 *
 * Naming policy for macro names:
 *
 * - When using abbreviated names, basically follow the guidelines in IEEE
 *   802.3 1.5 "Abbreviations".
 * - If a macro name ends with both speed and media type, separate them with
 *   an underscore. For example, use XXX_YYY10G_T instead of XXX_YYY10GT.
 * - Other abbreviations:
 *	2P5G:	2.5G
 *	ABLTY:	Ability
 *	BASER:	BASE-R
 *	CAP:	Capability
 *	CTRL:	Control
 *	EXTABLTY: Extended Ability
 *	INDICAT: Indicator or Indication
 *	MGN:	Margin
 *	MULTGT: MultiGBASE-T
 *	RX:	Receive
 *	STAT:	Status
 *	TSYNC:	TimeSync
 *	TX:	Transmit
 */

/*
 * MDIO Manageable Device (MMD) addresses.
 * Table 45-1
 */
#define MDIO_MMD_PMAPMD		1
#define MDIO_MMD_WIS		2
#define MDIO_MMD_PCS		3
#define MDIO_MMD_PHYXS		4
#define MDIO_MMD_DTEXS		5
#define MDIO_MMD_TC		6
#define MDIO_MMD_AN		7
#define MDIO_MMD_SEPPMA1	8
#define MDIO_MMD_SEPPMA2	9
#define MDIO_MMD_SEPPMA3	10
#define MDIO_MMD_SEPPMA4	11
#define MDIO_MMD_OFDM_PMAPMD	12
#define MDIO_MMD_PU		13
#define MDIO_MMD_CL22EXT	29
#define MDIO_MMD_VND1		30
#define MDIO_MMD_VND2		31

/*
 * PMA/PMD registers.
 * Table 45-3
 */
#define MDIO_PMAPMD_CTRL1	0   /* PMA/PMD control 1 */
#define   PMAPMD_CTRL1_RESET	0x8000	/* Reset */
#define   PMAPMD_CTRL1_SPEED0	0x2000	/* Speed selection (LSB) */
#define   PMAPMD_CTRL1_LOWPWR	0x0800	/* Low power */
#define   PMAPMD_CTRL1_SPEED1	0x0040	/* Speed selection (MSB) */
#define   PMAPMD_CTRL1_SPEED2	0x003c	/* Speed selection (over 1G) */
#define   PMAPMD_CTRL1_LOOP_REM	0x0002	/* PMA remote loopback */
#define   PMAPMD_CTRL1_LOOP_LOC	0x0001	/* PMA local loopback */
#define   PMAPMD_CTRL1_SPEED_SEL52 (PMAPMD_CTRL1_SPEED0 | PMAPMD_CTRL1_SPEED1)
#define   PMAPMD_CTRL1_SPEED_MASK  (PMAPMD_CTRL1_SPEED_SEL52 | \
	    PMAPMD_CTRL1_SPEED2)
#define   PMAPMD_CTRL1_SPEED_10	     0
#define   PMAPMD_CTRL1_SPEED_100     PMAPMD_CTRL1_SPEED0
#define   PMAPMD_CTRL1_SPEED_1G	     PMAPMD_CTRL1_SPEED1
#define   PMAPMD_CTRL1_SPEED_400G   (PMAPMD_CTRL1_SPEED_SEL52 | (9 << 2))
#define   PMAPMD_CTRL1_SPEED_200G   (PMAPMD_CTRL1_SPEED_SEL52 | (8 << 2))
#define   PMAPMD_CTRL1_SPEED_5G     (PMAPMD_CTRL1_SPEED_SEL52 | (7 << 2))
#define   PMAPMD_CTRL1_SPEED_2P5G   (PMAPMD_CTRL1_SPEED_SEL52 | (6 << 2))
#define   PMAPMD_CTRL1_SPEED_50G    (PMAPMD_CTRL1_SPEED_SEL52 | (5 << 2))
#define   PMAPMD_CTRL1_SPEED_25G    (PMAPMD_CTRL1_SPEED_SEL52 | (4 << 2))
#define   PMAPMD_CTRL1_SPEED_100G   (PMAPMD_CTRL1_SPEED_SEL52 | (3 << 2))
#define   PMAPMD_CTRL1_SPEED_40G    (PMAPMD_CTRL1_SPEED_SEL52 | (2 << 2))
#define   PMAPMD_CTRL1_SPEED_10PASS (PMAPMD_CTRL1_SPEED_SEL52 | (1 << 2))
#define   PMAPMD_CTRL1_SPEED_10G     PMAPMD_CTRL1_SPEED_SEL52

#define MDIO_PMAPMD_STAT1	1   /* PMA/PMD status 1 */
#define   PMAPMD_STAT1_PIASA	0x0200 /* PMA Ingress AUI Stop Ability */
#define   PMAPMD_STAT1_PEASA	0x0100 /* PMA Egress AUI Stop Ability */
#define   PMAPMD_STAT1_FAULT	0x0080 /* Fault condition detected */
#define   PMAPMD_STAT1_LINK	0x0004 /* Receive Link status */
#define   PMAPMD_STAT1_LOWPWR_ABLTY 0x0002 /* Low Power ability */

#define MDIO_PMAPMD_DEVID1	2   /* PMA/PMD device identifier 1 */
#define MDIO_PMAPMD_DEVID2	3   /*				 2 */
#define MDIO_PMAPMD_SPEED_ABLTY	4   /* PMA/PMD Speed Ability */
#define   PMAPMD_SPEED_ABLTY_400G	0x8000
#define   PMAPMD_SPEED_ABLTY_5G		0x4000
#define   PMAPMD_SPEED_ABLTY_2P5G	0x2000
#define   PMAPMD_SPEED_ABLTY_200G	0x1000
#define   PMAPMD_SPEED_ABLTY_25G	0x0800
#define   PMAPMD_SPEED_ABLTY_10GPASS_XR 0x0400
#define   PMAPMD_SPEED_ABLTY_100G	0x0200
#define   PMAPMD_SPEED_ABLTY_40G	0x0100
#define   PMAPMD_SPEED_ABLTY_10G1G	0x0080 /* 10G downstream 1G upstream */
#define   PMAPMD_SPEED_ABLTY_10M	0x0040
#define   PMAPMD_SPEED_ABLTY_100M	0x0020
#define   PMAPMD_SPEED_ABLTY_1G		0x0010
#define   PMAPMD_SPEED_ABLTY_50G	0x0008
#define   PMAPMD_SPEED_ABLTY_10PASS_TS	0x0004
#define   PMAPMD_SPEED_ABLTY_2BASE_TL	0x0002
#define   PMAPMD_SPEED_ABLTY_10G	0x0001

#define MDIO_PMAPMD_DEVS1	5   /* PMA/PMD devices in package 1 */
#define MDIO_PMAPMD_DEVS2	6   /*				  2 */

#define MDIO_PMAPMD_CTRL2	7   /* PMA/PMD control 2 */
#define   PMAPMD_CTRL2_PIASE		0x0200
#define   PMAPMD_CTRL2_PEASE		0x0100
#define   PMAPMD_CTRL2_TYPE_MASK	0x007f
#define   PMAPMD_CTRL2_TYPE_50G_BR40_U	0x78
#define   PMAPMD_CTRL2_TYPE_50G_BR20_U	0x77
#define   PMAPMD_CTRL2_TYPE_50G_BR10_U	0x76
#define   PMAPMD_CTRL2_TYPE_50G_BR40_D	0x75
#define   PMAPMD_CTRL2_TYPE_50G_BR20_D	0x74
#define   PMAPMD_CTRL2_TYPE_50G_BR10_D	0x73
#define   PMAPMD_CTRL2_TYPE_25G_BR40_U	0x72
#define   PMAPMD_CTRL2_TYPE_25G_BR20_U	0x71
#define   PMAPMD_CTRL2_TYPE_25G_BR10_U	0x70
#define   PMAPMD_CTRL2_TYPE_25G_BR40_D	0x6f
#define   PMAPMD_CTRL2_TYPE_25G_BR20_D	0x6e
#define   PMAPMD_CTRL2_TYPE_25G_BR10_D	0x6d
#define   PMAPMD_CTRL2_TYPE_10G_BR40_U	0x6c
#define   PMAPMD_CTRL2_TYPE_10G_BR20_U	0x6b
#define   PMAPMD_CTRL2_TYPE_10G_BR10_U	0x6a
#define   PMAPMD_CTRL2_TYPE_10G_BR40_D	0x69
#define   PMAPMD_CTRL2_TYPE_10G_BR20_D	0x68
#define   PMAPMD_CTRL2_TYPE_10G_BR10_D	0x67
#define   PMAPMD_CTRL2_TYPE_400G_ER8	0x63
#define   PMAPMD_CTRL2_TYPE_400G_LR4_6	0x62
#define   PMAPMD_CTRL2_TYPE_400G_FR4	0x61
#define   PMAPMD_CTRL2_TYPE_400G_SR4_2	0x60
#define   PMAPMD_CTRL2_TYPE_400G_SR8	0x5f
#define   PMAPMD_CTRL2_TYPE_400G_LR8	0x5c
#define   PMAPMD_CTRL2_TYPE_400G_FR8	0x5b
#define   PMAPMD_CTRL2_TYPE_400G_DR4	0x5a
#define   PMAPMD_CTRL2_TYPE_400G_SR16	0x59
#define   PMAPMD_CTRL2_TYPE_200G_ER4	0x58
#define   PMAPMD_CTRL2_TYPE_200G_LR4	0x55
#define   PMAPMD_CTRL2_TYPE_200G_FR4	0x54
#define   PMAPMD_CTRL2_TYPE_200G_DR4	0x53
#define   PMAPMD_CTRL2_TYPE_200G_SR4	0x52
#define   PMAPMD_CTRL2_TYPE_200G_CR4	0x51
#define   PMAPMD_CTRL2_TYPE_200G_KR4	0x50
#define   PMAPMD_CTRL2_TYPE_100G_ZR	0x4e
#define   PMAPMD_CTRL2_TYPE_100G_LR1	0x4d
#define   PMAPMD_CTRL2_TYPE_100G_FR1	0x4c
#define   PMAPMD_CTRL2_TYPE_100G_DR	0x4b
#define   PMAPMD_CTRL2_TYPE_100G_SR2	0x4a
#define   PMAPMD_CTRL2_TYPE_100G_CR2	0x49
#define   PMAPMD_CTRL2_TYPE_100G_KR2	0x48
#define   PMAPMD_CTRL2_TYPE_50G_ER	0x45
#define   PMAPMD_CTRL2_TYPE_50G_LR	0x44
#define   PMAPMD_CTRL2_TYPE_50G_FR	0x43
#define   PMAPMD_CTRL2_TYPE_50G_SR	0x42
#define   PMAPMD_CTRL2_TYPE_50G_CR	0x41
#define   PMAPMD_CTRL2_TYPE_50G_KR	0x40
#define   PMAPMD_CTRL2_TYPE_BASE_T1	0x3d	/* See 1.2100.3:0 */
#define   PMAPMD_CTRL2_TYPE_5G_KR	0x3c
#define   PMAPMD_CTRL2_TYPE_2P5G_KX	0x3b
#define   PMAPMD_CTRL2_TYPE_25G_SR	0x3a
#define   PMAPMD_CTRL2_TYPE_25G_KR	0x39	/* 25G-KR or 25G-KR-S */
#define   PMAPMD_CTRL2_TYPE_25G_CR	0x38	/* 25G-CR or 25G-CR-S */
#define   PMAPMD_CTRL2_TYPE_25G_T	0x37
#define   PMAPMD_CTRL2_TYPE_25G_ER	0x36
#define   PMAPMD_CTRL2_TYPE_25G_LR	0x35
#define   PMAPMD_CTRL2_TYPE_BASE_H	0x34	/* See 1.900 */
#define   PMAPMD_CTRL2_TYPE_10GPASS_XR_U 0x33
#define   PMAPMD_CTRL2_TYPE_10GPASS_XR_D 0x32
#define   PMAPMD_CTRL2_TYPE_5G_T	0x31
#define   PMAPMD_CTRL2_TYPE_2P5G_T	0x30
#define   PMAPMD_CTRL2_TYPE_100G_SR4	0x2f
#define   PMAPMD_CTRL2_TYPE_100G_CR4	0x2e
#define   PMAPMD_CTRL2_TYPE_100G_KR4	0x2d
#define   PMAPMD_CTRL2_TYPE_100G_KP4	0x2c
#define   PMAPMD_CTRL2_TYPE_100G_ER4	0x2b
#define   PMAPMD_CTRL2_TYPE_100G_LR4	0x2a
#define   PMAPMD_CTRL2_TYPE_100G_SR10	0x29
#define   PMAPMD_CTRL2_TYPE_100G_CR10	0x28
#define   PMAPMD_CTRL2_TYPE_40G_T	0x26
#define   PMAPMD_CTRL2_TYPE_40G_ER4	0x25
#define   PMAPMD_CTRL2_TYPE_40G_FR	0x24
#define   PMAPMD_CTRL2_TYPE_40G_LR4	0x23
#define   PMAPMD_CTRL2_TYPE_40G_SR4	0x22
#define   PMAPMD_CTRL2_TYPE_40G_CR4	0x21
#define   PMAPMD_CTRL2_TYPE_40G_KR4	0x20
#define   PMAPMD_CTRL2_TYPE_10_1G_PRX_U4 0x1f
#define   PMAPMD_CTRL2_TYPE_10G_PR_U4	0x1e
#define   PMAPMD_CTRL2_TYPE_10_1G_PRX_D4 0x1d
#define   PMAPMD_CTRL2_TYPE_10G_PR_D4	0x1c
#define   PMAPMD_CTRL2_TYPE_10G_PR_U3	0x1a
#define   PMAPMD_CTRL2_TYPE_10G_PR_U1	0x19
#define   PMAPMD_CTRL2_TYPE_10_1G_PRX_U3 0x18
#define   PMAPMD_CTRL2_TYPE_10_1G_PRX_U2 0x17
#define   PMAPMD_CTRL2_TYPE_10_1G_PRX_U1 0x16
#define   PMAPMD_CTRL2_TYPE_10G_PR_D3	0x15
#define   PMAPMD_CTRL2_TYPE_10G_PR_D2	0x14
#define   PMAPMD_CTRL2_TYPE_10G_PR_D1	0x13
#define   PMAPMD_CTRL2_TYPE_10_1G_PRX_D3 0x12
#define   PMAPMD_CTRL2_TYPE_10_1G_PRX_D2 0x11
#define   PMAPMD_CTRL2_TYPE_10_1G_PRX_D1 0x10
#define   PMAPMD_CTRL2_TYPE_10_T	0x0f
#define   PMAPMD_CTRL2_TYPE_100_TX	0x0e
#define   PMAPMD_CTRL2_TYPE_1000_KX	0x0d
#define   PMAPMD_CTRL2_TYPE_1000_T	0x0c
#define   PMAPMD_CTRL2_TYPE_10G_KR	0x0b
#define   PMAPMD_CTRL2_TYPE_10G_KX4	0x0a
#define   PMAPMD_CTRL2_TYPE_10G_T	0x09
#define   PMAPMD_CTRL2_TYPE_10G_LRM	0x08
#define   PMAPMD_CTRL2_TYPE_10G_SR	0x07
#define   PMAPMD_CTRL2_TYPE_10G_LR	0x06
#define   PMAPMD_CTRL2_TYPE_10G_ER	0x05
#define   PMAPMD_CTRL2_TYPE_10G_LX4	0x04
#define   PMAPMD_CTRL2_TYPE_10G_SW	0x03
#define   PMAPMD_CTRL2_TYPE_10G_LW	0x02
#define   PMAPMD_CTRL2_TYPE_10G_EW	0x01
#define   PMAPMD_CTRL2_TYPE_10G_CX4	0x00

#define MDIO_PMAPMD_STAT2	8   /* PMA/PMD status 2 */
#define   PMAPMD_STAT2_DEVPRES		0xc000 /* Device Present */
#define   PMAPMD_STAT2_DEVPRES_RESPOND	2 /*
					   * Device Responding at this address.
					   * Note that a number other than 2
					   * means that there is no device
					   * responding at this address.
					   */
#define   PMAPMD_STAT2_TXFAULT_ABLTY	0x2000 /* Transmit fault ability */
#define   PMAPMD_STAT2_RXFAULT_ABLTY	0x1000 /* Receive fault ability */
#define   PMAPMD_STAT2_TXFAULT		0x0800 /* Transmit fault */
#define   PMAPMD_STAT2_RXFAULT		0x0400 /* Receive fault */
#define   PMAPMD_STAT2_EXTABLTY		0x0200 /* has Extended Abilities */
#define   PMAPMD_STAT2_PMDTXDIS_ABLTY	0x0100 /* PMD TX disable ability */
#define   PMAPMD_STAT2_10G_SR_ABLTY	0x0080 /* PMA/PMD 10GBASE-SR ability */
#define   PMAPMD_STAT2_10G_LR_ABLTY	0x0040 /* PMA/PMD 10GBASE-LR ability */
#define   PMAPMD_STAT2_10G_ER_ABLTY	0x0020 /* PMA/PMD 10GBASE-ER ability */
#define   PMAPMD_STAT2_10G_LX4_ABLTY	0x0010 /* PMA/PMD 10GBASE-LX4 ablty */
#define   PMAPMD_STAT2_10G_SW_ABLTY	0x0008 /* PMA/PMD 10GBASE-SW ability */
#define   PMAPMD_STAT2_10G_LW_ABLTY	0x0004 /* PMA/PMD 10GBASE-LW ability */
#define   PMAPMD_STAT2_10G_EW_ABLTY	0x0002 /* PMA/PMD 10GBASE-EW ability */
#define   PMAPMD_STAT2_PMA_LOOPBACK	0x0001 /* PMA loopback ability */

#define MDIO_PMAPMD_TXDIS	9   /* PMA/PMD transmit disable */
#define   PMAPMD_TXDIS_PMDTX_LANE(x)	(2 << (x)) /* PMD TX disable lane x */
#define   PMAPMD_TXDIS_GLOBAL_PMD	0x0001 /* Global PMD transmit dis. */

#define MDIO_PMAPMD_RXSIGDTCT	10  /* PMD receive signal detect */
#define   PMAPMD_RXSIGDTCT_LANE(x)	(2U << (x)) /* RX Sigdtct. Lane x */
#define   PMAPMD_RXSIGDTCT_GLOBAL_PMD	0x0001 /* Global PMD Receive Signal */

#define MDIO_PMAPMD_EXTABLTY	11  /* PMA/PMD extended ability */
#define   PMAPMD_EXTABLTY_BASE_H	0x8000 /* BASE-H */
#define   PMAPMD_EXTABLTY_2P5G_5G	0x4000 /* 2.5G and 5G */
#define   PMAPMD_EXTABLTY_2HG_4HG	0x2000 /* 200G and 400G */
#define   PMAPMD_EXTABLTY_25G		0x1000 /* 25G */
#define   PMAPMD_EXTABLTY_BASE_T1	0x0800 /* BASE-T1 */
#define   PMAPMD_EXTABLTY_40G_100G	0x0400 /* 40G and 100G */
#define   PMAPMD_EXTABLTY_P2MP		0x0200 /* P2MP */
#define   PMAPMD_EXTABLTY_10_T		0x0100 /* 10BASE-T */
#define   PMAPMD_EXTABLTY_100_TX	0x0080 /* 100BASE-TX */
#define   PMAPMD_EXTABLTY_1000_KX	0x0040 /* 1000BASE-KX */
#define   PMAPMD_EXTABLTY_1000_T	0x0020 /* 1000BASE-T */
#define   PMAPMD_EXTABLTY_10G_KR	0x0010 /* 10GBASE-KR */
#define   PMAPMD_EXTABLTY_10G_KX4	0x0008 /* 10GBASE-KX4 */
#define   PMAPMD_EXTABLTY_10G_T		0x0004 /* 10GBASE-T */
#define   PMAPMD_EXTABLTY_10G_LRM	0x0002 /* 10GBASE-LRM */
#define   PMAPMD_EXTABLTY_10G_CX4	0x0001 /* 10GBASE-CX4 */

#define MDIO_PMAPMD_EXTABLTY_10G_EPON 12  /* 10G-EPON extended ability */

#define MDIO_PMAPMD_EXTABLTY_40G100G 13 /* 40G/100G extended ability */
#define   PMAPMD_EXTABLTY_40G100G_100G_LOOP_REM	0x8000
#define   PMAPMD_EXTABLTY_40G100G_100G_CR4	0x4000
#define   PMAPMD_EXTABLTY_40G100G_100G_KR4	0x2000
#define   PMAPMD_EXTABLTY_40G100G_100G_KP4	0x1000
#define   PMAPMD_EXTABLTY_40G100G_100G_ER4	0x0800
#define   PMAPMD_EXTABLTY_40G100G_100G_LR4	0x0400
#define   PMAPMD_EXTABLTY_40G100G_100G_SR10	0x0200
#define   PMAPMD_EXTABLTY_40G100G_100G_CR10	0x0100
#define   PMAPMD_EXTABLTY_40G100G_100G_SR4	0x0080
#define   PMAPMD_EXTABLTY_40G100G_40G_T		0x0040
#define   PMAPMD_EXTABLTY_40G100G_40G_ER4	0x0020
#define   PMAPMD_EXTABLTY_40G100G_40G_FR	0x0010
#define   PMAPMD_EXTABLTY_40G100G_40G_LR4	0x0008
#define   PMAPMD_EXTABLTY_40G100G_40G_SR4	0x0004
#define   PMAPMD_EXTABLTY_40G100G_40G_CR4	0x0002
#define   PMAPMD_EXTABLTY_40G100G_40G_KR4	0x0001

#define MDIO_PMAPMD_PKGID1	14  /* PMA/PMD package identifier 1 */
#define MDIO_PMAPMD_PKGID2	15  /*				  2 */
#define MDIO_PMAPMD_EEECAP	16  /* PMA/PMD EEE capability */
#define MDIO_PMAPMD_EPOC	17  /* EPoC PMA/PMD ability */
#define MDIO_PMAPMD_EXTABLTY_BASE_T1 18  /* BASE-T1 extended ability */
#define   PMAPMD_EXTABLTY_BASE_T1_10G	0x0040
#define   PMAPMD_EXTABLTY_BASE_T1_5G	0x0020
#define   PMAPMD_EXTABLTY_BASE_T1_2P5G	0x0010
#define   PMAPMD_EXTABLTY_BASE_T1_10_S	0x0008 /* 10BASE-T1S */
#define   PMAPMD_EXTABLTY_BASE_T1_10_L	0x0004 /* 10BASE-T1L */
#define   PMAPMD_EXTABLTY_BASE_T1_1000	0x0002
#define   PMAPMD_EXTABLTY_BASE_T1_100	0x0001

#define MDIO_PMAPMD_EXTABLTY_25G 19  /* 25G PMA/PMD extended ability */
#define   PMAPMD_EXTABLTY_25G_ER	0x0080
#define   PMAPMD_EXTABLTY_25G_LR	0x0040
#define   PMAPMD_EXTABLTY_25G_T		0x0020
#define   PMAPMD_EXTABLTY_25G_SR	0x0010
#define   PMAPMD_EXTABLTY_25G_CR	0x0008
#define   PMAPMD_EXTABLTY_25G_CR_S	0x0004
#define   PMAPMD_EXTABLTY_25G_KR	0x0002
#define   PMAPMD_EXTABLTY_25G_KR_S	0x0001

#define MDIO_PMAPMD_EXTABLTY_50G 20  /* 50G PMA/PMD extended ability */
#define   PMAPMD_EXTABLTY_50G_LR	0x0010
#define   PMAPMD_EXTABLTY_50G_FR	0x0008
#define   PMAPMD_EXTABLTY_50G_SR	0x0004
#define   PMAPMD_EXTABLTY_50G_CR	0x0002
#define   PMAPMD_EXTABLTY_50G_KR	0x0001

#define MDIO_PMAPMD_EXTABLTY_2P5G5G 21  /* 2.5G/5G PMA/PMD extended ability */
#define   PMAPMD_EXTABLTY_2P5G5G_5G_KR	0x0008
#define   PMAPMD_EXTABLTY_2P5G5G_2P5G_KX 0x0004
#define   PMAPMD_EXTABLTY_2P5G5G_5G_T	0x0002
#define   PMAPMD_EXTABLTY_2P5G5G_2P5G_T	0x0001

#define MDIO_PMAPMD_EXTABLTY_BASE_H	  22 /* BASE-H PMA/PMD extended ability */
#define MDIO_PMAPMD_EXTABLTY_200G 23 /* 200G PMA/PMD extended ability */
#define   PMAPMD_EXTABLTY_200G_LOOP_REM	0x8000
#define   PMAPMD_EXTABLTY_200G_ER4	0x0040
#define   PMAPMD_EXTABLTY_200G_LR4	0x0020
#define   PMAPMD_EXTABLTY_200G_FR4	0x0010
#define   PMAPMD_EXTABLTY_200G_DR4	0x0008
#define   PMAPMD_EXTABLTY_200G_SR4	0x0004
#define   PMAPMD_EXTABLTY_200G_CR4	0x0002
#define   PMAPMD_EXTABLTY_200G_KR4	0x0001

#define MDIO_PMAPMD_EXTABLTY_400G 24 /* 400G PMA/PMD extended ability */
#define   PMAPMD_EXTABLTY_400G_LOOP_REM 0x8000
#define   PMAPMD_EXTABLTY_400G_ER8	0x0400
#define   PMAPMD_EXTABLTY_400G_LR4_6	0x0200
#define   PMAPMD_EXTABLTY_400G_FR4	0x0100
#define   PMAPMD_EXTABLTY_400G_SR4P2	0x0080
#define   PMAPMD_EXTABLTY_400G_SR8	0x0040
#define   PMAPMD_EXTABLTY_400G_LR8	0x0020
#define   PMAPMD_EXTABLTY_400G_FR8	0x0010
#define   PMAPMD_EXTABLTY_400G_DR4	0x0008
#define   PMAPMD_EXTABLTY_400G_SR16	0x0004

#define MDIO_PMAPMD_EXTABLTY2	  25 /* PMA/PMD extended ability 2 */
#define   PMAPMD_EXTABLTY2_50G		0x0001	 /* 1.20 exists */

#define MDIO_PMAPMD_EXTABLTY_40G100G2 26 /* 40G/100G Extended Ability 2 */
#define MDIO_PMAPMD_TXDIS_EXT	  27 /* PMD transmit disable extension */
#define MDIO_PMAPMD_RXSIGDTCT_EXT 28 /* PMD receive signal detect ext. */
#define MDIO_PMAPMD_CTRL3	  29 /* PMA/PMD control 3 */
#define MDIO_PMAPMD_10P2B_CTRL	  30 /* 10P/2B PMA/PMD control */
#define MDIO_PMAPMD_10P2B_STAT	  31 /* 10P/2B	       status */
#define MDIO_PMAPMD_10P2B_LPCTRL  32 /* 10P/2B LP PMA/PMD control */
#define MDIO_PMAPMD_10P2B_LPSTAT  33 /*			  status */
#define MDIO_PMAPMD_EXTABLTY_BIDI1 34 /* BiDi PMA/PMD Extended Ability 1 */
#define MDIO_PMAPMD_EXTABLTY_BIDI2 35 /*			       2 */
#define MDIO_PMAPMD_10P2B_LLOSCNT     36 /* 10P/2B link loss counter */
#define MDIO_PMAPMD_10P2B_RXSNRMGN    37 /* 10P/2B RX SNR margin */
#define MDIO_PMAPMD_10P2B_LPRXSNRMGN  38 /* 10P/2B LP RX SNR margin */
#define MDIO_PMAPMD_10P2B_LINEATTN    39 /* 10P/2B line attenuation */
#define MDIO_PMAPMD_10P2B_LPLINEATTN  40 /* 10P/2B LP line attenuation */
#define MDIO_PMAPMD_10P2B_LQTHRES     41 /* 10P/2B line quality thresholds */
#define MDIO_PMAPMD_2B_LPLQTHRES      42 /* 2B LP LQ thresholds */
#define MDIO_PMAPMD_10P_FECCOERRS     43 /* 10P FEC correctable errors count */
#define MDIO_PMAPMD_10P_FECUNCOERRS   44 /* 10P FEC uncorrectable err count */
#define MDIO_PMAPMD_10P_LPFECCOERRS   45 /* 10P LP FEC correctable err count */
#define MDIO_PMAPMD_10P_LPFECUNCOERRS 46 /* 10P LP FEC uncorrectable err cnt */
#define MDIO_PMAPMD_10P_ELECLENGTH    47 /* 10P electrical length */
#define MDIO_PMAPMD_10P_LPELECLENGTH  48 /* 10P LP electrical length */
#define MDIO_PMAPMD_10P_GENCONFIG     49 /* 10P PMA/PMD general config. */
#define MDIO_PMAPMD_10P_PSDCONFIG     50 /* 10P PSD configuration */
#define MDIO_PMAPMD_10P_DSDRCONF1     51 /* 10P downstream data rate conf 1 */
#define MDIO_PMAPMD_10P_DSDRCONF2     52 /*				  2 */
#define MDIO_PMAPMD_10P_DSRSCONF      53 /* 10P downstream ReedSolomon conf */
#define MDIO_PMAPMD_10P_USDR1	      54 /* 10P upstream data rate config 1 */
#define MDIO_PMAPMD_10P_USDR2	      55 /*				  2 */
#define MDIO_PMAPMD_10P_USRSCONF      56 /* 10P upstream ReedSolomon config */
#define MDIO_PMAPMD_10P_TONEGROUP1    57 /* 10P tone group 1 */
#define MDIO_PMAPMD_10P_TONEGROUP2    58 /*		   2 */
#define MDIO_PMAPMD_10P_TONEPARAM1    59 /* 10P tone control parameter 1 */
#define MDIO_PMAPMD_10P_TONEPARAM2    60 /*			       2 */
#define MDIO_PMAPMD_10P_TONEPARAM3    61 /*			       3 */
#define MDIO_PMAPMD_10P_TONEPARAM4    62 /*			       4 */
#define MDIO_PMAPMD_10P_TONEPARAM5    63 /*			       5 */
#define MDIO_PMAPMD_10P_TONECTLACTN   64 /* 10P tone control action */
#define MDIO_PMAPMD_10P_TONESTAT1     65 /* 10P tone status 1 */
#define MDIO_PMAPMD_10P_TONESTAT2     66 /*		    2 */
#define MDIO_PMAPMD_10P_TONESTAT3     67 /*		    3 */
#define MDIO_PMAPMD_10P_OUTINDICAT    68 /* 10P outgoing indicator bits */
#define MDIO_PMAPMD_10P_ININDICAT     69 /* 10P incoming indicator bits */
#define MDIO_PMAPMD_10P_CYCLICEXTCNF  70 /* 10P cyclic extension config. */
#define MDIO_PMAPMD_10P_ATTAINDSDR    71 /* 10P attainable downstream DR */
	/* Values from 72 to 79 are reserved */
#define MDIO_PMAPMD_2B_GENPARAM	      80 /* 2B general parameter */
#define MDIO_PMAPMD_2B_PMDPARAM1      81 /* 2B PMD parameter 1 */
#define MDIO_PMAPMD_2B_PMDPARAM2      82 /*		     2 */
#define MDIO_PMAPMD_2B_PMDPARAM3      83 /*		     3 */
#define MDIO_PMAPMD_2B_PMDPARAM4      84 /*		     4 */
#define MDIO_PMAPMD_2B_PMDPARAM5      85 /*		     5 */
#define MDIO_PMAPMD_2B_PMDPARAM6      86 /*		     6 */
#define MDIO_PMAPMD_2B_PMDPARAM7      87 /*		     7 */
#define MDIO_PMAPMD_2B_PMDPARAM8      88 /*		     8 */
#define MDIO_PMAPMD_2B_CODEVIOERRCNT  89 /* 2B code violation errors counter */
#define MDIO_PMAPMD_2B_LPCODEVIOERR   90 /* 2B LP code violation errors cnt */
#define MDIO_PMAPMD_2B_ERRSECCNT      91 /* 2B errored seconds counter */
#define MDIO_PMAPMD_2B_LPERRSEC	      92 /* 2B LP errored seconds */
#define MDIO_PMAPMD_2B_SESCNT	      93 /* 2B SES Count */
#define MDIO_PMAPMD_2B_LPSESCCNT      94 /* 2B LP SES Count */
#define MDIO_PMAPMD_2B_LOSWCNT	      95 /* 2B LOSW counter */
#define MDIO_PMAPMD_2B_LPLOSW	      96 /* 2B LP LOSW */
#define MDIO_PMAPMD_2B_UNAVSECCNT     97 /* 2B unavailable seconds counter */
#define MDIO_PMAPMD_2B_LPUNAVSECCNT   98 /* 2B LP unavailable seconds count */
#define MDIO_PMAPMD_2B_STATDEFECT     99 /* 2B state defects */
#define MDIO_PMAPMD_2B_LPSTATDEFECT   100 /* 2B LP state defects */
#define MDIO_PMAPMD_2B_NEGOCONSTEL    101 /* 2B negotiated constellation */
#define MDIO_PMAPMD_2B_EXTPMDPARAM1   102 /* 2B extended PMD parameters 1 */
#define MDIO_PMAPMD_2B_EXTPMDPARAM2   103 /*				2 */
#define MDIO_PMAPMD_2B_EXTPMDPARAM3   104 /*				3 */
#define MDIO_PMAPMD_2B_EXTPMDPARAM4   105 /*				4 */
#define MDIO_PMAPMD_2B_EXTPMDPARAM5   106 /*				5 */
#define MDIO_PMAPMD_2B_EXTPMDPARAM6   107 /*				6 */
#define MDIO_PMAPMD_2B_EXTPMDPARAM7   108 /*				7 */
#define MDIO_PMAPMD_2B_EXTPMDPARAM8   109 /*				8 */
	/* Values from 110 to 128 are reserved */
#define MDIO_PMAPMD_MULTGT_STAT	       129 /* MultiGBASE-T status */
#define   PMAPMD_MULTGT_STAT_LP_VALID  0x0001 /* LP information Valid */

#define MDIO_PMAPMD_MULTGT_PASWPOLAR   130 /* MultiGBASE-T pair swap & polar */
#define   PMAPMD_MULTGT_PASWPOLAR_D	__BIT(11) /* Pair D polarity */
#define   PMAPMD_MULTGT_PASWPOLAR_C	__BIT(10) /*	C	   */
#define   PMAPMD_MULTGT_PASWPOLAR_B	__BIT(9)  /*	B	   */
#define   PMAPMD_MULTGT_PASWPOLAR_A	__BIT(8)  /*	A	   */
#define   PMAPMD_MULTGT_PASWPOLAR_MDI	__BITS(1, 0) /* MDI/MDI-X connection */
#define   PMAPMD_MULTGT_PASWPOLAR_MDI_NORMAL 3 /* No crossover */
#define   PMAPMD_MULTGT_PASWPOLAR_MDI_X	     0 /* Pair A/B and C/D crossover */

#define MDIO_PMAPMD_MULTGT_TXPWBOSHRCH 131 /*
					    * MultiGBASE-T power backoff and
					    * PHY short reach setting
					    */
#define MDIO_PMAPMD_MULTGT_TSTMODE     132 /* MultiGBASE-T test mode */
#define MDIO_PMAPMD_SNR_COM_A	       133 /* SNR COM for Channel A */
#define MDIO_PMAPMD_SNR_COM_B	       134 /*			  B */
#define MDIO_PMAPMD_SNR_COM_C	       135 /*			  C */
#define MDIO_PMAPMD_SNR_COM_D	       136 /*			  D */
#define MDIO_PMAPMD_MINMGNA	       137 /* Minimum margin channel A */
#define MDIO_PMAPMD_MINMGNB	       138 /*			     B */
#define MDIO_PMAPMD_MINMGNC	       139 /*			     C */
#define MDIO_PMAPMD_MINMGND	       140 /*			     D */
#define MDIO_PMAPMD_RXSIGPWRA	       141 /* RX signal power channel A */
#define MDIO_PMAPMD_RXSIGPWRB	       142 /*			      B */
#define MDIO_PMAPMD_RXSIGPWRC	       143 /*			      C */
#define MDIO_PMAPMD_RXSIGPWRD	       144 /*			      D */
#define MDIO_PMAPMD_MULTGT_SKEWDLY1    145 /* MultiGBASE-T skew delay 1 */
#define MDIO_PMAPMD_MULTGT_SKEWDLY2    146 /*			      2 */
#define MDIO_PMAPMD_MULTGT_FSTRETSTATCTRL 147 /*
					       * MultiGBASE-T fast retrain
					       * status & control
					       */
#define   PMAPMD_MULTGT_FSTRETSTATCTRL_CNT_LP_MASK 0xf800 /* FSR Count by LP */
#define   PMAPMD_MULTGT_FSTRETSTATCTRL_CNT_LD_MASK 0x07c0 /* FSR Count by LD */
#define   PMAPMD_MULTGT_FSTRETSTATCTRL_ABLTY   0x0010
#define   PMAPMD_MULTGT_FSTRETSTATCTRL_NEGD    0x0008 /* Negotiated */
#define   PMAPMD_MULTGT_FSTRETSTATCTRL_SIGTYPE_MASK 0x0006 /* Signal Type */
#define   PMAPMD_MULTGT_FSTRETSTATCTRL_SIGTYPE_LI   2 /* Link Interruption */
#define   PMAPMD_MULTGT_FSTRETSTATCTRL_SIGTYPE_LF   1 /* Local Fault */
#define   PMAPMD_MULTGT_FSTRETSTATCTRL_SIGTYPE_IDLE 0 /* Idle */
#define   PMAPMD_MULTGT_FSTRETSTATCTRL_EN      0x0001	/* Enable */

	/* Values from 148 to 149 are reserved */

#define MDIO_PMAPMD_BASER_PMDCTRL	150 /* BASE-R PMD control */
#define   PMAPMD_BASER_PMDCTRL_TXEQ_DIS	0x0004	 /* Disable 5GBASE-KX TX Eq. */
#define   PMAPMD_BASER_PMDCTRL_TRAIN_EN 0x0002	 /* Training Enable */
#define   PMAPMD_BASER_PMDCTRL_TRAIN_START 0x0001 /* restart Training */

#define MDIO_PMAPMD_BASER_PMDSTAT	151 /* BASE-R PMD status */
#define MDIO_PMAPMD_BASER_LPCOEFUPDL0	152 /* BASE-R LP coeffici. update ln0*/
#define MDIO_PMAPMD_BASER_LPSTATRPTL0	153 /* BASE-R LP status report lane0 */
#define MDIO_PMAPMD_BASER_LDCOEFFUPDL0	154 /* BASE-R LD coeffici. update ln0*/
#define MDIO_PMAPMD_BASER_LDSTATRPTL0	155 /* BASE-R LD status report lane0 */
#define MDIO_PMAPMD_BASER_STAT2		156 /* BASE-R PMD status 2 */
#define MDIO_PMAPMD_BASER_STAT3		157 /*			 3 */
	/* Values from 158 to 159 are reserved */
#define MDIO_PMAPMD_1000KXCTRL		160 /* 1000BASE-KX/2.5GBASE-KX ctrl */
#define MDIO_PMAPMD_1000KXSTAT		161 /* 1000BASE-KX/2.5GBASE-KX stat */
#define MDIO_PMAPMD_PMAOHCTRL1		162 /* PMA Overhead Control 1 */
#define MDIO_PMAPMD_PMAOHCTRL2		163 /*			    2 */
#define MDIO_PMAPMD_PMAOHCTRL3		164 /*			    3 */
#define MDIO_PMAPMD_PMAOHSTAT1		165 /* PMA Overhead Status 1 */
#define MDIO_PMAPMD_PMAOHSTAT2		166 /*			   2 */
	/* Values from 167 to 169 are reserved */
#define MDIO_PMAPMD_BASER_FECABLTY	170 /* BASE-R FEC ability */
#define   PMAPMD_BASER_FEC_ERRINDICAT	0x0002 /* FEC Error Indication */
#define   PMAPMD_BASER_FEC_FEC		0x0001 /* FEC function */

#define MDIO_PMAPMD_BASER_FECCTRL	171 /* BASE-R FEC control */
	/* Bitmap is the same as MDIO_PMAPMD_BASER_FECABLTY(1.170) */

#define MDIO_PMAPMD_BASER_FECCOBLCNTL	172 /* BASE-R FEC correct. blks cntL */
#define MDIO_PMAPMD_BASER_FECCOBLCNTH	173 /*				cntH */
#define MDIO_PMAPMD_BASER_FECUNCOBLCNTL	174 /* BASE-R FEC uncorr. blks cnt L */
#define MDIO_PMAPMD_BASER_FECUNCOBLCNTH	175 /*                         cnt H */
	/* Values from 176 to 178 are reserved */
#define MDIO_PMAPMD_CAUI4C2MRECCTLE	179 /* CAUI-4 C2M recommended CTLE */
#define MDIO_PMAPMD_CAUI4C2CTERDIL0	180 /* CAUI-4 C2C TxEq RxDir lane 0 */
#define MDIO_PMAPMD_CAUI4C2CTERDIL1	181 /*				  1 */
#define MDIO_PMAPMD_CAUI4C2CTERDIL2	182 /*				  2 */
#define MDIO_PMAPMD_CAUI4C2CTERDIL3	183 /*				  3 */
#define MDIO_PMAPMD_CAUI4C2CTETDEL0	184 /* CAUI-4 C2C TxEq TxDet lane 0 */
#define MDIO_PMAPMD_CAUI4C2CTETDEL1	185 /*				  1 */
#define MDIO_PMAPMD_CAUI4C2CTETDEL2	186 /*				  2 */
#define MDIO_PMAPMD_CAUI4C2CTETDEL3	187 /*				  3 */
	/* Values from 188 to 199 are reserved */
#define MDIO_PMAPMD_RSFECCTRL		200 /* RS-FEC Control */
#define MDIO_PMAPMD_RSFECSTAT		201 /* RS-FEC Status */
#define MDIO_PMAPMD_RSFECCORRCWCNTL	202 /* RS-FEC correct. codeword cntL */
#define MDIO_PMAPMD_RSFECCORRCWCNTH	203 /*				   H */
#define MDIO_PMAPMD_RSFECUNCORRCWCNTL	204 /* RS-FEC uncorre. codeword cntL */
#define MDIO_PMAPMD_RSFECUNCORRCWCNTH	205 /*				   H */
#define MDIO_PMAPMD_RSFECLMAP		206 /* RS-FEC Lane Mapping */
	/* Values from 207 to 209 are reserved */
#define MDIO_PMAPMD_RSFECSMBLERRCNTL(x)	    /* RS-FEC Symbol Error CntLow */ \
					(210 + ((x) * 2)) /* lane 0 to 3 */
#define MDIO_PMAPMD_RSFECSMBLERRCNTH(x)	    /* RS-FEC Symbol Error CntHigh */ \
					(211 + ((x) * 2)) /* lane 0 to 3 */
	/* Values from 218 to 229 are reserved */
#define MDIO_PMAPMD_RSFECBIPERRCNT(x)	    /* RS-FEC BIP Error Counter */ \
					(230 + (x)) /* lane 0 to 19 */
#define MDIO_PMAPMD_RSFECPCSLMAP(x)	    /* RS-FEC PCS Lane Mapping */ \
					(250 + (x)) /* lane 0 to 19 */
	/* Values from 270 to 279 are reserved */
#define MDIO_PMAPMD_RSFECPCSALGNSTAT1	280 /* RS-FEC PCS Alignment Status 1 */
#define MDIO_PMAPMD_RSFECPCSALGNSTAT2	281 /*				   2 */
#define MDIO_PMAPMD_RSFECPCSALGNSTAT3	282 /*				   3 */
#define MDIO_PMAPMD_RSFECPCSALGNSTAT4	283 /*				   4 */
	/* Values from 284 to 299 are reserved */
#define MDIO_PMAPMD_BASER_FECCORBLKCNTL(x)  /* BASE-R FEC Corr. Blk. Cnt L */ \
					(300 + ((x) * 2)) /* lane0 to 19 */
#define MDIO_PMAPMD_BASER_FECCORBLKCNTH(x)  /* BASE-R FEC Corr. Blk. Cnt H */ \
					(301 + ((x) * 2)) /* lane0 to 19 */
	/* Values from 340 to 399 are reserved */
#define MDIO_PMAPMD_2HG4HGAUI_CTLE(x)	/* [24]00GAUI-{8,16} recomm. CTLE */ \
					(400 + (x)) /* lane0 to 7 */
#define MDIO_PMAPMD_4HGAUI_CTLE2(x)	/* 400GAUI-16 recomm. CTLE */ \
					(408 + (x)) /* lane8 to 15 */
	/* Values from 416 to 499 are reserved */
#define MDIO_PMAPMD_50G4HGAUI_TXREQRXDIR(x) /* {5,10,20,40}0GAUI-n TX eq. */ \
					(500 + (x)) /* RX dir. lane0 to 15 */
#define MDIO_PMAPMD_50G4HGAUI_TXREQTXDIR(x) /* {5,10,20,40}0GAUI-n TX eq. */ \
					(500 + (x)) /* TX dir. lane0 to 15 */
	/* Values from 532 to 599 are reserved */
#define MDIO_PMAPMD_PREC_CTL_TXO      600 /* PMA precoder control TX output */
#define MDIO_PMAPMD_PREC_CTL_TXI      601 /*			  TX input */
#define MDIO_PMAPMD_PREC_CTL_RXO      602 /*			  RX output */
#define MDIO_PMAPMD_PREC_CTL_RXI      603 /*			  RX input */
#define MDIO_PMAPMD_PREC_REQ_FLAG     604 /* PMA precoder request flag */
#define MDIO_PMAPMD_PREC_REQ_RXI_STAT 605 /* PMA precoder req. RX input stat */
#define MDIO_PMAPMD_PREC_REQ_TXI_STAT 606 /*		       TX input stat */
	/* Values from 607 to 649 are reserved */
					/* RS-FEC degraded SER registers */
#define MDIO_PMAPMD_RSFEC_DEG_SER_ACTTL	650   /* Activate threshold L */
#define MDIO_PMAPMD_RSFEC_DEG_SER_ACTTH	651   /*		    H */
#define MDIO_PMAPMD_RSFEC_DEG_SER_DEACTTL 652 /* Deactivate threshold L */
#define MDIO_PMAPMD_RSFEC_DEG_SER_DEACTTH 653 /*		      H */
	/* Values from 656 to 699 are reserved */
#define MDIO_PMAPMD_BASER_FECUNCORBLKCNTL(x) /* BASE-R FEC UnCorr. Blk. CntL*/ \
					(700 + ((x) * 2)) /* lane0 to 19 */
#define MDIO_PMAPMD_BASER_FECUNCORBLKCNTH(x) /* BASE-R FEC UnCorr. Blk. CntH*/ \
					(701 + ((x) * 2)) /* lane0 to 19 */
	/* Values from 740 to 799 are reserved */
#define MDIO_PMAPMD_TX_OPTCHAN_CTRL	800 /* TX optical channel control */
#define MDIO_PMAPMD_TX_OPTCHAN_ABLTY1	801 /*			  ability 1 */
#define MDIO_PMAPMD_TX_OPTCHAN_ABLTY2	802 /*			  ability 2 */
#define MDIO_PMAPMD_TX_OPTCHAN_ABLTY3	803 /*			  ability 3 */
	/* Values from 804 to 819 are reserved */
#define MDIO_PMAPMD_RX_OPTCHAN_CTRL	820 /* RX optical channel control */
#define MDIO_PMAPMD_RX_OPTCHAN_ABLTY1	821 /*			  ability 1 */
#define MDIO_PMAPMD_RX_OPTCHAN_ABLTY2	822 /*			  ability 2 */
#define MDIO_PMAPMD_RX_OPTCHAN_ABLTY3	823 /*			  ability 3 */
	/* Values from 824 to 899 are reserved */
#define MDIO_PMAPMD_BASEH_CTRL		900 /* BASE-H PMA/PMD control */
	/* Values from 901 to 999 are reserved */
#define MDIO_PMAPMD_EXTABLTY_NX25GEPON1	1000 /* Nx25G-EPON PMA/PMD ext. abi1 */
#define MDIO_PMAPMD_EXTABLTY_NX25GEPON2	1001 /*		  extended ability 2 */
#define MDIO_PMAPMD_EXTABLTY_NX25GEPON3	1002 /*				   3 */
	/* Values from 1003 to 1099 are reserved */
#define MDIO_PMAPMD_BASER_LPCOEFUPD(x)	    /* BASE-R LP coefficient update */\
					(1100 + (x)) /* lane0 to 9 */
	/* Values from 1110 to 1119 are reserved */
#define MDIO_PMAPMD_BASER_PAM4_LP_CTL(x) /* BASE-R PAM4 PMD training LP CTL*/ \
					(1120 + (x)) /* lane0 to 3 */
	/* Values from 1124 to 1199 are reserved */
#define MDIO_PMAPMD_BASER_LPSTATRPT(x)	    /* BASE-R LP status report */ \
					(1200 + (x)) /* lane0 to 9 */
	/* Values from 1210 to 1219 are reserved */
#define MDIO_PMAPMD_BASER_PAM4_LP_STA(x) /* BASE-R PAM4 PMD training LP STA*/ \
					(1220 + (x)) /* lane0 to 3 */
	/* Values from 1224 to 1299 are reserved */
#define MDIO_PMAPMD_BASER_LDCOEFUPD(x)	    /* BASE-R LD coefficient update */\
					(1300 + (x)) /* lane0 to 9 */
	/* Values from 1310 to 1319 are reserved */
#define MDIO_PMAPMD_BASER_PAM4_LD_CTL(x) /* BASE-R PAM4 PMD training LD CTL*/ \
					(1320 + (x)) /* lane0 to 3 */
	/* Values from 1324 to 1399 are reserved */
#define MDIO_PMAPMD_BASER_LDSTATRPT(x)	    /* BASE-R LD status report */ \
					(1400 + (x)) /* lane0 to 9 */
	/* Values from 1410 to 1419 are reserved */
#define MDIO_PMAPMD_BASER_PAM4_LD_STA(x) /* BASE-R PAM4 PMD training LD STA*/ \
					(1420 + (x)) /* lane0 to 3 */
	/* Values from 1424 to 1449 are reserved */
#define MDIO_PMAPMD_PMDTRAINPATTERN(x)	    /* PMD training pattern */	\
					(1450 + (x)) /* lane0 to 3 */
	/* Values from 1454 to 1499 are reserved */
#define MDIO_PMAPMD_TSTPAT		1500 /* Test-pattern ability */
#define MDIO_PMAPMD_PRBSPATTSTCTRL	1501 /* PRBS pattern testing control */
	/* Values from 1502 to 1509 are reserved */
#define MDIO_PMAPMD_SQWVTSTCTRL		1510 /* Square wave testing control */
	/* Value 1511 is reserved */
	/* Values from 1513 to 1599 are reserved */
#define MDIO_PMAPMD_PRBSTXERRCNT(x)	     /* PRBS Tx Error Counter */ \
					(1600 + (x)) /* lane0 to 15 */
	/* Values from 1616 to 1699 are reserved */
#define MDIO_PMAPMD_PRBSRXERRCNT(x)	     /* PRBS Rx Error Counter */ \
					(1700 + (x)) /* lane0 to 15 */
	/* Values from 1716 to 1799 are reserved */
#define MDIO_PMAPMD_TSYNC_CAP	    1800 /* TimeSync PMA/PMD capability */
#define MDIO_PMAPMD_TSYNC_TXMAXDLYL 1801 /* TimeSync PMA/PMD TX MAX delay L */
#define MDIO_PMAPMD_TSYNC_TXMAXDLYH 1802 /*				  H */
#define MDIO_PMAPMD_TSYNC_TXMINDLYL 1803 /*		     TX MIN delay L */
#define MDIO_PMAPMD_TSYNC_TXMINDLYH 1804 /*				  H */
#define MDIO_PMAPMD_TSYNC_RXMAXDLYL 1805 /*		     RX MAX delay L */
#define MDIO_PMAPMD_TSYNC_RXMAXDLYH 1806 /*				  H */
#define MDIO_PMAPMD_TSYNC_RXMINDLYL 1807 /*		     RX MIN delay L */
#define MDIO_PMAPMD_TSYNC_RXMINDLYH 1808 /*				  H */
	/* Values from 1809 to 1899 are reserved */
	/* Values from 1902 to 1906 are reserved */
	/* Values from 1959 to 2099 are reserved */
#define MDIO_PMAPMD_BASE_T1_CTRL    2000 /* BASE-T1 PMA/PMD control */
#define   PMAPMD_BASE_T1_CTRL_MASTER	0x4000 /* MASTER-SLAVE config value */
#define   PMAPMD_BASE_T1_CTRL_TYPE_MASK	0x000f /* Type selection */
#define   PMAPMD_BASE_T1_CTRL_TYPE_10G_T1  6
#define   PMAPMD_BASE_T1_CTRL_TYPE_5G_T1   5
#define   PMAPMD_BASE_T1_CTRL_TYPE_2P5G_T1 4
#define   PMAPMD_BASE_T1_CTRL_TYPE_10_T1S  3
#define   PMAPMD_BASE_T1_CTRL_TYPE_10_T1L  2
#define   PMAPMD_BASE_T1_CTRL_TYPE_1000_T1 1
#define   PMAPMD_BASE_T1_CTRL_TYPE_100_T1  0

	/* Value 2101 is reserved */
	/* Values from 2103 to 2199 are reserved */
	/* Values from 2207 to 2209 are reserved */
	/* Values from 2218 to 2245 are reserved */
	/* Values from 2248 to 2249 are reserved */
	/* Values from 2270 to 2275 are reserved */
	/* Values from 2288 to 2293 are reserved */
	/* Values from 2300 to 2303 are reserved */
	/* Values from 2318 to 32767 are reserved */
	/* Values from 32768 to 65535 are vendor specific */

/*
 * WIS registers.
 * Table 45-213
 */
#define MDIO_WIS_CTRL1		0   /* WIS control 1 */
#define MDIO_WIS_STAT1		1   /* WIS status 1 */
#define MDIO_WIS_DEVID1		2   /* WIS device identifier 1 */
#define MDIO_WIS_DEVID2		3   /*			     2 */
#define MDIO_WIS_SPEED_ABLTY	4   /* WIS Speed Ability */
#define MDIO_WIS_DEVS1		5   /* WIS devices in package 1 */
#define MDIO_WIS_DEVS2		6   /*			      2 */
#define MDIO_WIS_10GCTRL2	7   /* 10G WIS control 2 */
#define MDIO_WIS_10GSTAT2	8   /* 10G WIS status 2 */
#define MDIO_WIS_10GTSTERRCNT	9   /* 10G WIS test-pattern error counter */
	/* Values from 10 to 13 are reserved */
#define MDIO_WIS_PKGID1		14  /* WIS package identifier 1 */
#define MDIO_WIS_PKGID2		15  /*			      2 */
	/* Values from 16 to 32 are reserved */
#define MDIO_WIS_10GSTAT3	33  /* 10G WIS status 3 */
	/* Values from 34 to 36 are reserved */
#define MDIO_WIS_10GFARENDPBERRCNT 37 /* 10G WIS far end path block errcnt */
	/* Value 38 is reserved */
#define MDIO_WIS_J1_TX(x)	    /* 10G WIS J1 Transmit */		      \
				(39 + ((x) / 2)) /* 0to15. L8=even, H8=odd */

#define MDIO_WIS_J1_RX(x)	    /* 10G WIS J1 Receive */		      \
				(47 + ((x) / 2)) /* 0to15. L8=even, H8=odd */
#define MDIO_WIS_FARENDLBIPERR1	55  /* 10G WIS far end line BIP errors 1 */
#define MDIO_WIS_FARENDLBIPERR2	56  /*				       2 */
#define MDIO_WIS_LBIPERR1	57  /* 10G WIS line BIP errors 1 */
#define MDIO_WIS_LBIPERR2	58  /*			       2 */
#define MDIO_WIS_PBERRCNT	59  /* 10G WIS path block error count */
#define MDIO_WIS_SECBIPERRCNT	60  /* 10G WIS section BIP error count */
	/* Values from 61 to 63 are reserved */
#define MDIO_WIS_J0_TX(x)	    /* 10G WIS J0 Transmit */		      \
				(64 + ((x) / 2)) /* 0to15. L8=even, H8=odd */

#define MDIO_WIS_J0_RX(x)	    /* 10G WIS J0 Receive */		      \
				(72 + ((x) / 2)) /* 0to15. L8=even, H8=odd */
	/* Values from 80 to 1799 are reserved */
#define MDIO_WIS_TSYNC_CAP	1800 /* TimeSync WIS capability */
#define MDIO_WIS_TSYNC_TXMAXDLYL 1801 /* TimeSync WIS TX MAX delay L */
#define MDIO_WIS_TSYNC_TXMAXDLYH 1802 /*			   H */
#define MDIO_WIS_TSYNC_TXMINDLYL 1803 /*		 MIN delay L */
#define MDIO_WIS_TSYNC_TXMINDLYH 1804 /*			   H */
#define MDIO_WIS_TSYNC_RXMAXDLYL 1805 /*	      RX MAX delay L */
#define MDIO_WIS_TSYNC_RXMAXDLYH 1806 /*			   H */
#define MDIO_WIS_TSYNC_RXMINDLYL 1807 /*		 MIN delay L */
#define MDIO_WIS_TSYNC_RXMINDLYH 1808 /*			   H */
	/* Values from 1809 to 32767 are reserved */
	/* Values from 32768 to 65535 are vendor specific */

/*
 * PCS registers.
 * Table 45-233
 */
#define MDIO_PCS_CTRL1		0   /* PCS control 1 */
#define   PCS_CTRL1_RESET	0x8000	/* Reset */
#define   PCS_CTRL1_LOOP	0x4000	/* Loopback */
#define   PCS_CTRL1_SPEED0	0x2000	/* Speed selection */
#define   PCS_CTRL1_LOWPWR	0x0800	/* Low Power */
#define   PCS_CTRL1_CLKSTOP_LPI	0x0400	/* Clock Stop during LPI */
#define   PCS_CTRL1_SPEED1	0x0040	/* Speed selection */
#define   PCS_CTRL1_SPEED2	0x003c	/* Speed selection */
#define   PCS_CTRL1_SPEED_SEL52 (PCS_CTRL1_SPEED0 | PCS_CTRL1_SPEED1)
#define   PCS_CTRL1_SPEED_MASK  (PCS_CTRL1_SPEED_SEL52 | PCS_CTRL1_SPEED2)
#define   PCS_CTRL1_SPEED_25G10G (PCS_CTRL1_SPEED_SEL52 | (11 << 2))
#define   PCS_CTRL1_SPEED_400G	 (PCS_CTRL1_SPEED_SEL52 | (10 << 2))
#define   PCS_CTRL1_SPEED_200G	 (PCS_CTRL1_SPEED_SEL52 | (9 << 2))
#define   PCS_CTRL1_SPEED_5G	 (PCS_CTRL1_SPEED_SEL52 | (8 << 2))
#define   PCS_CTRL1_SPEED_2P5G	 (PCS_CTRL1_SPEED_SEL52 | (7 << 2))
#define   PCS_CTRL1_SPEED_50G	 (PCS_CTRL1_SPEED_SEL52 | (6 << 2))
#define   PCS_CTRL1_SPEED_25G	 (PCS_CTRL1_SPEED_SEL52 | (5 << 2))
#define   PCS_CTRL1_SPEED_100G	 (PCS_CTRL1_SPEED_SEL52 | (4 << 2))
#define   PCS_CTRL1_SPEED_40G	 (PCS_CTRL1_SPEED_SEL52 | (3 << 2))
#define   PCS_CTRL1_SPEED_10G1G	 (PCS_CTRL1_SPEED_SEL52 | (2 << 2))
#define   PCS_CTRL1_SPEED_10PASS (PCS_CTRL1_SPEED_SEL52 | (1 << 2))
#define   PCS_CTRL1_SPEED_10G	  PCS_CTRL1_SPEED_SEL52

#define MDIO_PCS_STAT1		1   /* PCS status 1 */
#define    PCS_STAT1_TX_LPI_RCVD    0x0800 /* TX LPI Received */
#define    PCS_STAT1_RX_LPI_RCVD    0x0400 /* RX	      */
#define    PCS_STAT1_TX_LPI_INDICAT 0x0200 /* TX LPI Indication */
#define    PCS_STAT1_RX_LPI_INDICAT 0x0100 /* RX		*/
#define    PCS_STAT1_FAULT	    0x0080 /* Fault condition detected */
#define    PCS_STAT1_CLKSTOP_LPI    0x0040 /* Clock Stop capable */
#define    PCS_STAT1_LINK	    0x0004 /* Link up */
#define    PCS_STAT1_LOWPWR_ABLTY   0x0002

#define MDIO_PCS_DEVID1		2   /* PCS device identifier 1 */
#define MDIO_PCS_DEVID2		3   /*			     2 */
#define MDIO_PCS_SPEED_ABLTY	4   /* PCS Speed Ability */
#define   PCS_SPEED_ABLTY_400G	0x0200
#define   PCS_SPEED_ABLTY_200G	0x0100
#define   PCS_SPEED_ABLTY_5G	0x0080
#define   PCS_SPEED_ABLTY_2P5G	0x0040
#define   PCS_SPEED_ABLTY_50G	0x0020
#define   PCS_SPEED_ABLTY_25G	0x0010
#define   PCS_SPEED_ABLTY_100G	0x0008
#define   PCS_SPEED_ABLTY_40G	0x0004
#define   PCS_SPEED_ABLTY_10P2B	0x0002 /* 10P/2B PCS */
#define   PCS_SPEED_ABLTY_10G	0x0001

#define MDIO_PCS_DEVS1		5   /* PCS devices in package 1 */
#define MDIO_PCS_DEVS2		6   /*			      2 */
#define MDIO_PCS_CTRL2		7   /* PCS control 2 */
#define   PCS_CTRL2_TYPE_MASK	0x001f /* PCS Type selection */
#define   PCS_CTRL2_TYPE_25G_PQ	0x13
#define   PCS_CTRL2_TYPE_25G10G_PQ 0x12
#define   PCS_CTRL2_TYPE_25G_PQ_TX 0x11
#define   PCS_CTRL2_TYPE_25G_PQ_RX 0x10
#define   PCS_CTRL2_TYPE_5G_R	0x0f
#define   PCS_CTRL2_TYPE_2P5G_X	0x0e
#define   PCS_CTRL2_TYPE_400G_R	0x0d
#define   PCS_CTRL2_TYPE_200G_R	0x0c
#define   PCS_CTRL2_TYPE_5G_T	0x0b
#define   PCS_CTRL2_TYPE_2P5G_T	0x0a
#define   PCS_CTRL2_TYPE_25G_T	0x09
#define   PCS_CTRL2_TYPE_50G_R	0x08
#define   PCS_CTRL2_TYPE_25G_R	0x07
#define   PCS_CTRL2_TYPE_40G_T	0x06
#define   PCS_CTRL2_TYPE_100G_R	0x05
#define   PCS_CTRL2_TYPE_40G_R	0x04
#define   PCS_CTRL2_TYPE_10G_T	0x03
#define   PCS_CTRL2_TYPE_10G_W	0x02
#define   PCS_CTRL2_TYPE_10G_X	0x01
#define   PCS_CTRL2_TYPE_10G_R	0x00

#define MDIO_PCS_STAT2		8   /* PCS Status 2 */
#define   PCS_STAT2_DEVPRES	0xc000 /* Device Present */
#define   PCS_STAT2_DEVPRES_RESPOND	2 /*
					   * Device Responding at this address.
					   * Note that a number other than 2
					   * means that there is no device
					   * responding at this address.
					   */
#define   PCS_STAT2_5G_T_ABLTY	0x2000 /* PCS 5GBASE-T Ability */
#define   PCS_STAT2_2P5G_T_ABLTY 0x1000 /* PCS 2.5GBASE-T Ability */
#define   PCS_STAT2_TXFAULT	0x0800 /* PCS Transmit Fault */
#define   PCS_STAT2_RXFAULT	0x0400 /* PCS Receive Fault */
#define   PCS_STAT2_25G_T_ABLTY	0x0200 /* PCS 25GBASE-T Ability */
#define   PCS_STAT2_50G_R_ABLTY	0x0100 /* PCS 50GBASE-R Ability */
#define   PCS_STAT2_25G_R_ABLTY	0x0080 /* PCS 25GBASE-R Ability */
#define   PCS_STAT2_40G_T_ABLTY	0x0040 /* PCS 40GBASE-T Ability */
#define   PCS_STAT2_100G_R_ABLTY 0x0020 /* PCS 100GBASE-R Ability */
#define   PCS_STAT2_40G_R_ABLTY	0x0010 /* PCS 40GBASE-R Ability */
#define   PCS_STAT2_10G_T_ABLTY	0x0008 /* PCS 10GBASE-T Ability */
#define   PCS_STAT2_10G_W_ABLTY	0x0004 /* PCS 10GBASE-W Ability */
#define   PCS_STAT2_10G_X_ABLTY	0x0002 /* PCS 10GBASE-X Ability */
#define   PCS_STAT2_10G_R_ABLTY	0x0001 /* PCS 10GBASE-R Ability */

#define MDIO_PCS_STAT3		9   /* PCS Status 3 */
#define   PCS_STAT3_25G_PQ	0x0080
#define   PCS_STAT3_25G10G_PQ	0x0040
#define   PCS_STAT3_25G_PQ_RX	0x0020
#define   PCS_STAT3_25G_PQ_TX	0x0010
#define   PCS_STAT3_5G_R	0x0008
#define   PCS_STAT3_2P5G_X	0x0004
#define   PCS_STAT3_400G_R	0x0002
#define   PCS_STAT3_200G_R	0x0001

	/* Values from 10 to 13 are reserved */
#define MDIO_PCS_PKGID1		14  /* PCS package identifier 1 */
#define MDIO_PCS_PKGID2		15  /*			      2 */
	/* Values from 16 to 19 are reserved */
#define MDIO_PCS_EEECTRLCAP1	20  /* EEE Control and Capability 1 */
#define   PCS_EEECTRLCAP1_50G_R_FW  0x4000 /* Support Fast Wake */
#define   PCS_EEECTRLCAP1_100G_R_DS 0x2000 /* Support Deep Sleep */
#define   PCS_EEECTRLCAP1_100G_R_FW 0x1000
#define   PCS_EEECTRLCAP1_25G_R_DS  0x0800
#define   PCS_EEECTRLCAP1_25G_R_FW  0x0400
#define   PCS_EEECTRLCAP1_40G_R_DS  0x0200
#define   PCS_EEECTRLCAP1_40G_R_FW  0x0100
#define   PCS_EEECTRLCAP1_40G_T	    0x0080
#define   PCS_EEECTRLCAP1_10G_KR    0x0040
#define   PCS_EEECTRLCAP1_10G_KX4   0x0020
#define   PCS_EEECTRLCAP1_1000_KX   0x0010
#define   PCS_EEECTRLCAP1_10G_T	    0x0008
#define   PCS_EEECTRLCAP1_1000_T    0x0004
#define   PCS_EEECTRLCAP1_100_TX    0x0002
#define   PCS_EEECTRLCAP1_LPI_FW    0x0001 /* Fast Wake is used for LPI */

#define MDIO_PCS_EEECTRLCAP2	21  /* EEE Control and Capability 2 */
#define   PCS_EEECTRLCAP2_5G_KR	    0x0100
#define   PCS_EEECTRLCAP2_2P5G_KX   0x0080
#define   PCS_EEECTRLCAP2_400G_R_FW 0x0040
#define   PCS_EEECTRLCAP2_200G_R_FW 0x0008
#define   PCS_EEECTRLCAP2_25G_T	    0x0004
#define   PCS_EEECTRLCAP2_5G_T	    0x0002
#define   PCS_EEECTRLCAP2_2P5G_T    0x0001

#define MDIO_PCS_EEEWKERRCNT	22  /* EEE wake error counter */
	/* Value 23 is reserved */
#define MDIO_PCS_10GXSTAT	24  /* 10G-X PCS status */
#define MDIO_PCS_10GXSTSCTRL	25  /* 10G-X PCS test control */
	/* Values from 26 to 31 are reserved */
#define MDIO_PCS_BASER_MULTGT_STAT1 32 /* BASE-R & MultiGBASE-T PCS status 1 */
#define   PCS_BASER_MULTGT_STAT1_LINK	0x1000 /* Link up */
#define   PCS_BASER_MULTGT_STAT1_PRBS9	0x0008 /* 10G-R PRBS9 testing ablty. */
#define   PCS_BASER_MULTGT_STAT1_PRBS31	0x0004 /*	PRBS31		     */
#define   PCS_BASER_MULTGT_STAT1_HIBER	0x0002 /* High BER */
#define   PCS_BASER_MULTGT_STAT1_LOCK	0x0001 /* Block Lock */

#define MDIO_PCS_BASER_MULTGT_STAT2 33 /* BASE-R & MultiGBASE-T PCS status 2 */
#define   PCS_BASER_MULTGT_STAT2_LOCK_LL   0x8000 /* Block Lock (LL) */
#define   PCS_BASER_MULTGT_STAT2_BER_LH	   0x4000 /* High BER (LH) */
#define   PCS_BASER_MULTGT_STAT2_BERCNT	   0x3f00 /* BER Counter */
#define   PCS_BASER_MULTGT_STAT2_EBLOCKCNT 0x00ff /* Errored Blocks Counter */

#define MDIO_PCS_BASER_TPSEEDA(x)   /* BASE-R PCS test pattern seed A */ \
				(34 + (x)) /* 0 to 3 */
#define MDIO_PCS_BASER_TPSEEDB(x)   /* BASE-R PCS test pattern seed B */ \
				(38 + (x)) /* 0 to 3 */
#define MDIO_PCS_BASER_TPCTRL	42  /* BASE-R PCS test pattern control */
#define MDIO_PCS_BASER_TPERRCNT	43  /* BASE-R PCS test pattern error counter */
#define MDIO_PCS_BERHIORDERCNT	44  /* BER high order counter */
#define MDIO_PCS_ERRBHIORDERCNT	45  /* Errored blocks high order counter */
	/* Values from 46 to 49 are reserved */
#define MDIO_PCS_MLBRPCSALGNSTAT1 50 /* Multi-lane BASE-R PCS Align. stat 1 */
#define MDIO_PCS_MLBRPCSALGNSTAT2 51 /*					  2 */
#define MDIO_PCS_MLBRPCSALGNSTAT3 52 /*					  3 */
#define MDIO_PCS_MLBRPCSALGNSTAT4 53 /*					  4 */
	/* Values from 54 to 59 are reserved */
#define MDIO_PCS_10P2B_CAP	   60 /* 10P/2B capability */
#define MDIO_PCS_10P2B_CTRL	   61 /* 10P/2B PCS control */
#define MDIO_PCS_10P2B_PMEAVAIL1   62 /* 10P/2B PME available 1 */
#define MDIO_PCS_10P2B_PMEAVAIL2   63 /*		      2 */
#define MDIO_PCS_10P2B_PMEAGGRG1   64 /*	    aggregate 1 */
#define MDIO_PCS_10P2B_PMEAGGRG2   65 /*		      2 */
#define MDIO_PCS_10P2B_PAFRXERRCNT 66 /* 10P/2B PAF RX error counter */
#define MDIO_PCS_10P2B_PAFSMLFRCNT 67 /* 10P/2B PAF small fragment counter */
#define MDIO_PCS_10P2B_PAFLARFLCNT 68 /* 10P/2B PAF large fragment counter */
#define MDIO_PCS_10P2B_PAFOVFLCNT  69 /* 10P/2B PAF overflow counter */
#define MDIO_PCS_10P2B_PAFBADFLCNT 70 /* 10P/2B PAF bad fragments counter */
#define MDIO_PCS_10P2B_PAFLSTFLCNT 71 /* 10P/2B PAF lost fragments counter */
#define MDIO_PCS_10P2B_PAFLSTSTFLCNT 72 /* 10P/2B PAF lost starts of fr. cnt */
#define MDIO_PCS_10P2B_PAFLSTENFLCNT 73 /* 10P/2B PAF lost ends of fr. count */
#define MDIO_PCS_10GPRFECABLTY	    74 /* 10G-PR & 10/1G-PRX FEC ability */
#define MDIO_PCS_10GPRFECCTRL	    75 /* 10G-PR & 10/1G-PRX FEC control */
#define MDIO_PCS_10GPRCOFECCOCNT1   76 /* 10(/1)G-PR(X) corrected FECcodecnt1*/
#define MDIO_PCS_10GPRCOFECCOCNT2   77 /* 10(/1)G-PR(X) corrected FECcodecnt2*/
#define MDIO_PCS_10GPRUNCOFECCOCNT1 78 /* 10(/1)G-PR(X)uncorrected FECcdecnt1*/
#define MDIO_PCS_10GPRUNCOFECCOCNT2 79 /* 10(/1)G-PR(X)uncorrected FECcdecnt2*/
#define MDIO_PCS_10GPRBERMONTMRCTRL 80 /* 10(/1)G-PR(X) BER monitor tmr ctrl */
#define MDIO_PCS_10GPRBERMONSTAT    81 /* 10(/1)G-PR(X) BER monitor status */
#define MDIO_PCS_10GPRBERMONTHRCTRL 82 /* 10(/1)G-PR(X) BER mntr thresh ctrl */
	/* Values from 135 to 199 are reserved */
#define MDIO_PCS_BIPERRCNT(x)	    /* BIP Error Counter */	\
				(200 + (x)) /* lane 0 to 19 */
	/* Values from 220 to 399 are reserved */
#define MDIO_PCS_PCSLMAP(x)	    /* PCS Lane Mapping */	\
				(400 + (x)) /* lane 0 to 19 */
	/* Values from 420 to 499 are reserved */
	/* Values from 523 to 599 are reserved */
	/* Values from 632 to 799 are reserved */
	/* Values from 812 to 1799 are reserved */
#define MDIO_PCS_TSYNC_CAP	 1800 /* TimeSync PCS capability */
#define MDIO_PCS_TSYNC_TXMAXDLYL 1801 /* TimeSync PCS TX MAX delay L */
#define MDIO_PCS_TSYNC_TXMAXDLYH 1802 /*			   H */
#define MDIO_PCS_TSYNC_TXMINDLYL 1803 /*		 MIN delay L */
#define MDIO_PCS_TSYNC_TXMINDLYH 1804 /*			   H */
#define MDIO_PCS_TSYNC_RXMAXDLYL 1805 /*	      RX MAX delay L */
#define MDIO_PCS_TSYNC_RXMAXDLYH 1806 /*			   H */
#define MDIO_PCS_TSYNC_RXMINDLYL 1807 /*		 MIN delay L */
#define MDIO_PCS_TSYNC_RXMINDLYH 1808 /*			   H */
	/* Values from 1809 to 2277 are reserved */
#define MDIO_PCS_10_T1L_CTRL	 2278 /* 10BASE-T1L PCS Control */
#define MDIO_PCS_10_T1L_STAT	 2279 /* 10BASE-T1L PCS Status */
	/* Values from 2280 to 2290 are reserved */
#define MDIO_PCS_10_T1S_CTRL	 2291 /* 10BASE-T1S PCS Control */
#define MDIO_PCS_10_T1S_STAT	 2292 /* 10BASE-T1S PCS Status */
#define MDIO_PCS_10_T1S_DIAG_1	 2293 /* 10BASE-T1S PCS Diagnostic 1 */
#define MDIO_PCS_10_T1S_DIAG_2	 2294 /* 10BASE-T1S PCS Diagnostic 2 */
	/* Values from 2295 to 2303 are reserved */
#define MDIO_PCS_1000_T1_CTRL	 2304 /* 1000BASE-T1 PCS Control */
#define MDIO_PCS_1000_T1_STAT1	 2305 /* 1000BASE-T1 PCS Status 1 */
#define MDIO_PCS_1000_T1_STAT2	 2306 /* 1000BASE-T1 PCS Status 2 */
	/* Value 2307 is reserved */
#define MDIO_PCS_BASE_T1_OAM_TX	    2308 /* BASE-T1 OAM Transmit */
#define MDIO_PCS_BASE_T1_OAM_MSG_01 2309 /* BASE-T1 OAM Message 0 & 1 */
#define MDIO_PCS_BASE_T1_OAM_MSG_23 2310
#define MDIO_PCS_BASE_T1_OAM_MSG_45 2311
#define MDIO_PCS_BASE_T1_OAM_MSG_67 2312
#define MDIO_PCS_BASE_T1_OAM_RX	    2313 /* BASE-T1 OAM Receive */
#define MDIO_PCS_BASE_T1_OAM_MSG_LP_01 2314 /* LP BASE-T1 OAM Message 0 & 1 */
#define MDIO_PCS_BASE_T1_OAM_MSG_LP_23 2315
#define MDIO_PCS_BASE_T1_OAM_MSG_LP_45 2316
#define MDIO_PCS_BASE_T1_OAM_MSG_LP_67 2317
#define MDIO_PCS_MULTGT1_OAM_MSG_01 2318 /* MultiGBASE-T1 OAM Message 0 & 1 */
#define MDIO_PCS_MULTGT1_OAM_MSG_23 2319
#define MDIO_PCS_MULTGT1_OAM_MSG_45 2320
#define MDIO_PCS_MULTGT1_OAM_MSG_67 2321
#define MDIO_PCS_MULTGT1_CTRL	    2322 /* MultiGBASE-T1 PCS Control */
#define MDIO_PCS_MULTGT1_STAT1	    2323 /* MultiGBASE-T1 PCS Status 1 */
#define MDIO_PCS_MULTGT1_STAT2	    2324 /* MultiGBASE-T1 PCS Status 2 */
	/* Values from 2325 to 32767 are reserved */
	/* Values from 32768 to 65535 are vendor specific */

/*
 * PHY XS registers.
 * Table 45-314
 */
#define MDIO_PHYXS_CTRL1	0   /* PHY XS control 1 */
#define   PHYXS_CTRL1_RESET	0x8000	/* Reset */
#define   PHYXS_CTRL1_LOOP	0x4000	/* Loopback */
#define   PHYXS_CTRL1_SPEED0	0x2000	/* Speed selection */
#define   PHYXS_CTRL1_LOWPWR	0x0800	/* Low Power */
#define   PHYXS_CTRL1_CLKSTOP_LPI 0x0400	/* Clock Stop during LPI */
#define   PHYXS_CTRL1_XAUISTOP_LPI 0x0200 /* XAUI Stop during LPI */
#define   PHYXS_CTRL1_SPEED1	0x0040	/* Speed selection */
#define   PHYXS_CTRL1_SPEED2	0x003c	/* Speed selection */
#define   PHYXS_CTRL1_SPEED_SEL52 (PHYXS_CTRL1_SPEED0 | PHYXS_CTRL1_SPEED1)
#define   PHYXS_CTRL1_SPEED_MASK  (PHYXS_CTRL1_SPEED_SEL52 | PHYXS_CTRL1_SPEED2)
#define   PHYXS_CTRL1_SPEED_400G  (PHYXS_CTRL1_SPEED_SEL52 | (10 << 2))
#define   PHYXS_CTRL1_SPEED_200G  (PHYXS_CTRL1_SPEED_SEL52 | (9 << 2))
#define   PHYXS_CTRL1_SPEED_10G    PHYXS_CTRL1_SPEED_SEL52

#define MDIO_PHYXS_STAT1	1   /* PHY XS status 1 */
#define MDIO_PHYXS_DEVID1	2   /* PHY XS device identifier 1 */
#define MDIO_PHYXS_DEVID2	3   /*				2 */
#define MDIO_PHYXS_SPEED_ABLTY	4   /* PHY XS Speed Ability */
#define MDIO_PHYXS_DEVS1	5   /* PHY XS devices in package 1 */
#define MDIO_PHYXS_DEVS2	6   /*				 2 */
	/* Value 7 is reserved */
#define MDIO_PHYXS_STAT2	8   /* PHY XS status 2 */
#define   PHYXS_STAT2_DEVPRES		0xc000 /* Device Present */
#define   PHYXS_STAT2_DEVPRES_RESPOND	2 /*
					   * Device Responding at this address.
					   * Note that a number other than 2
					   * means that there is no device
					   * responding at this address.
					   */
#define   PHYXS_STAT2_TXFAULT		0x0800 /* Transmit Fault */
#define   PHYXS_STAT2_RXFAULT		0x0400 /* Receive Fault */

	/* Values from 9 to 13 are reserved */

#define MDIO_PHYXS_PKGID1	14  /* PHY XS package identifier 1 */
#define MDIO_PHYXS_PKGID2	15  /*				 2 */
	/* Values from 16 to 19 are reserved */
#define MDIO_PHYXS_EEECAP	20  /* EEE capability */
	/* Value 21 is reserved */
#define MDIO_PHYXS_EEEWKERRCNT	22  /* EEE wake error counter */
	/* Value 23 is reserved */
#define MDIO_PHYXS_10GXGXSLNSTAT 24 /* 10G PHY XGXS lane status */
#define   PHYXS_10GXGXSLNSTAT_ALIGNED	0x1000	/* TX Lanes Aligned */
#define   PHYXS_10GXGXSLNSTAT_TST	0x0800	/* Pattern Testing ability */
#define   PHYXS_10GXGXSLNSTAT_LOOPBACK	0x0400	/* Loopback ability */
#define   PHYXS_10GXGXSLNSTAT_SYNC_LANE(x) (1U << (x))	/* Lane X Sync */

#define MDIO_PHYXS_10GXGXSTSCTRL 25 /* 10G PHY XGXS test control */
	/* Values from 26 to 31 are reserved */
	/* Values from 33 to 41 are reserved */
	/* Values from 43 to 49 are reserved */
	/* Value 51 is reserved */
	/* Value 54 is reserved */
	/* Values from 415 to 599 are reserved */
	/* Values from 632 to 799 are reserved */
	/* Values from 812 to 1799 are reserved */
#define MDIO_PHYXS_TSYNC_CSP	   1800 /* TimeSync PHY XS capability */
#define MDIO_PHYXS_TSYNC_TXMAXDLYL 1801 /* TimeSync PHY XS TX MAX delay L */
#define MDIO_PHYXS_TSYNC_TXMAXDLYH 1802 /*				H */
#define MDIO_PHYXS_TSYNC_TXMINDLYL 1803 /*		      MIN delay L */
#define MDIO_PHYXS_TSYNC_TXMINDLYH 1804 /*				H */
#define MDIO_PHYXS_TSYNC_RXMAXDLYL 1805 /*		   RX MAX delay L */
#define MDIO_PHYXS_TSYNC_RXMAXDLYH 1806 /*				H */
#define MDIO_PHYXS_TSYNC_RXMINDLYL 1807 /*		      MIN delay L */
#define MDIO_PHYXS_TSYNC_RXMINDLYH 1808 /*				H */
	/* Values from 1809 to 32767 are reserved */
	/* Values from 32768 to 65535 are vendor specific */

/*
 * DTE XS registers.
 * Table 45-339
 */
#define MDIO_DTEXS_CTRL1	0   /* DTE XS control 1 */
#define MDIO_DTEXS_STAT1	1   /* DTE XS status 1 */
#define MDIO_DTEXS_DEVID1	2   /* DTE XS device identifier 1 */
#define MDIO_DTEXS_DEVID2	3   /*				2 */
#define MDIO_DTEXS_SPEED_ABLTY	4   /* DTE XS Speed Ability */
#define MDIO_DTEXS_DEVS1	5   /* DTE XS devices in package 1 */
#define MDIO_DTEXS_DEVS2	6   /*				 2 */
	/* Value 7 is reserved */
#define MDIO_DTEXS_STAT2	8   /* DTE XS status 2 */
	/* Values from 9 to 13 are reserved */
#define MDIO_DTEXS_PKGID1	14  /* DTE XS package identifier 1 */
#define MDIO_DTEXS_PKGID2	15  /*				 2 */
	/* Values from 16 to 19 are reserved */
#define MDIO_DTEXS_EEECAP	20  /* EEE capability */
	/* Value 21 is reserved */
#define MDIO_DTEXS_EEEWKERRCNT	22  /* EEE wake error counter */
	/* Value 23 is reserved */
#define MDIO_DTEXS_10GXGXSLNSTAT 24 /* 10G DTE XGXS lane status */
#define MDIO_DTEXS_10GXGXSTSCTRL 25 /* 10G DTE XGXS test control */
	/* Values from 26 to 31 are reserved */
	/* Values from 33 to 41 are reserved */
	/* Values from 43 to 49 are reserved */
	/* Value 51 is reserved */
	/* Value 54 is reserved */
	/* Values from 415 to 599 are reserved */
	/* Values from 632 to 799 are reserved */
	/* Values from 812 to 1799 are reserved */
#define MDIO_DTEXS_TSYNC_CAP	   1800 /* TimeSync DTE XS capability */
#define MDIO_DTEXS_TSYNC_TXMAXDLYL 1801 /* TimeSync DTE XS TX MAX delay L */
#define MDIO_DTEXS_TSYNC_TXMAXDLYH 1802 /*				H */
#define MDIO_DTEXS_TSYNC_TXMINDLYL 1803 /*		      MIN delay L */
#define MDIO_DTEXS_TSYNC_TXMINDLYH 1804 /*				H */
#define MDIO_DTEXS_TSYNC_RXMAXDLYL 1805 /*		   RX MAX delay L */
#define MDIO_DTEXS_TSYNC_RXMAXDLYH 1806 /*				H */
#define MDIO_DTEXS_TSYNC_RXMINDLYL 1807 /*		      MIN delay L */
#define MDIO_DTEXS_TSYNC_RXMINDLYH 1808 /*				H */
	/* Values from 1809 to 32767 are reserved */
	/* Values from 32768 to 65535 are vendor specific */

/*
 * Transmission Convergence(TC) registers.
 * Table 45-364
 */
#define MDIO_TC_CTRL1		0   /* TC control 1 */
	/* Value 1 is reserved */
#define MDIO_TC_DEVID1		2   /* TC device identifier 1 */
#define MDIO_TC_DEVID2		3   /*			    2 */
#define MDIO_TC_SPEED_ABLTY	4   /* TC Speed Ability */
#define MDIO_TC_DEVS1		5   /* TC devices in package 1 */
#define MDIO_TC_DEVS2		6   /*			     2 */
	/* Values from 7 to 13 are reserved */
#define MDIO_TC_PKGID1		14  /* TC package identifier 1 */
#define MDIO_TC_PKGID2		15  /*			     2 */
#define MDIO_TC_10P2B_AGGDCCTRL	16  /* 10P/2B aggregation discovery control */
#define MDIO_TC_10P2B_AGGDCSTAT	17  /* 10P/2B aggregation&discovery status */
#define MDIO_TC_10P2B_AGGDCCODE1 18 /* 10P/2B aggregation discovery code 1 */
#define MDIO_TC_10P2B_AGGDCCODE2 19 /*					 2 */
#define MDIO_TC_10P2B_AGGDCCODE3 20 /*					 3 */
#define MDIO_TC_10P2B_LPPMEAGGCTRL 21 /* 10P/2B LP PME aggregate control */
#define MDIO_TC_10P2B_LPPMEAGGDAT1 22 /* 10P/2B LP PME aggregate data 1 */
#define MDIO_TC_10P2B_LPPMEAGGDAT2 23 /*			      2 */
#define MDIO_TC_10P2B_CRCERRCNT	   24 /* 10P/2B TC CRC error counter */
#define MDIO_TC_10P2B_TPSCOVIOCNT1 25 /* 10P/2B TPS-TC coding violat. cnt. 1 */
#define MDIO_TC_10P2B_TPSCOVIOCNT2 26 /*				   2 */
#define MDIO_TC_10P2B_INDICAT	   27 /* 10P/2B TC indications */
	/* Values from 28 to 1799 are reserved */
#define MDIO_TC_TSYNC_CAP	1800 /* TimeSync TC capability */
#define MDIO_TC_TSYNC_TXMAXDLYL	1801 /* TimeSync TC TX MAX delay L */
#define MDIO_TC_TSYNC_TXMAXDLYH	1802 /*				 H */
#define MDIO_TC_TSYNC_TXMINDLYL	1803 /*		       MIN delay L */
#define MDIO_TC_TSYNC_TXMINDLYH	1804 /*				 H */
#define MDIO_TC_TSYNC_RXMAXDLYL	1805 /*		    RX MAX delay L */
#define MDIO_TC_TSYNC_RXMAXDLYH	1806 /*				 H */
#define MDIO_TC_TSYNC_RXMINDLYL	1807 /*		       MIN delay L */
#define MDIO_TC_TSYNC_RXMINDLYH	1808 /*				 H */
	/* Values from 1809 to 32767 are reserved */
	/* Values from 32768 to 65535 are vendor specific */

/*
 * Auto-Negotiation registers.
 * Table 45-378
 */
#define MDIO_AN_CTRL1		0   /* AN control 1 */
#define   AN_CTRL1_ANRESET	0x8000 /* AN reset */
#define   AN_CTRL1_XNP		0x2000 /* eXtended Next Page */
#define   AN_CTRL1_AUTOEN	0x1000 /* Auto-Negotiation enable */
#define   AN_CTRL1_STARTNEG	0x0200 /* Restart Auto-Negotiation */

#define MDIO_AN_STAT1		1   /* AN status 1 */
#define   AN_STAT1_PDF		0x0200 /* Parallel Detection Fault */
#define   AN_STAT1_XNP		0x0080 /* eXtended Next Page is used */
#define   AN_STAT1_PAGE_RCV	0x0040 /* Page Received */
#define   AN_STAT1_AN_COMP	0x0020 /* Autonegotiation Complete */
#define   AN_STAT1_RF		0x0010 /* Remote Fault */
#define   AN_STAT1_AN		0x0008 /* Autonegotiation capable */
#define   AN_STAT1_LINK		0x0004 /* Link status */
#define   AN_STAT1_LP_AN	0x0001 /* LP Autonegotiation capable */

#define MDIO_AN_DEVID1		2   /* AN device identifier 1 */
#define MDIO_AN_DEVID2		3   /*			    2 */
	/* Value 4 is reserved */
#define MDIO_AN_DEVS1		5   /* AN devices in package 1 */
#define MDIO_AN_DEVS2		6   /*			     2 */
	/* Values from 7 to 13 are reserved */
#define MDIO_AN_PKGID1		14  /* AN package identifier 1 */
#define MDIO_AN_PKGID2		15  /*			     2 */

#define MDIO_AN_ADVERT1		16  /* AN advertisement 1 */
#define   AN_ADVERT1_NP		0x8000  /* Next Page */
#define   AN_ADVERT1_ACK	0x4000  /* Ack. */
#define   AN_ADVERT1_RF		0x2000  /* Remote Fault */
#define   AN_ADVERT1_TA		0x1fe0  /* Technology Ability (28.2.1.2(28B.2)) */
#define   AN_ADVERT1_PAUSE_ASYM	0x0800
#define   AN_ADVERT1_PAUSE_SYM	0x0400
#define   AN_ADVERT1_T4		0x0200
#define   AN_ADVERT1_TX_FD	0x0100
#define   AN_ADVERT1_TX		0x0080
#define   AN_ADVERT1_10_FD	0x0040
#define   AN_ADVERT1_10		0x0020
#define   AN_ADVERT1_SELECT	0x001f  /* Selector (73.6(28A)) */

#define MDIO_AN_ADVERT2		17  /* AN advertisement 2 */
#define MDIO_AN_ADVERT3		18  /*			3 */
#define MDIO_AN_LPBPABLTY1	19  /* AN LP base page ability 1 */
#define MDIO_AN_LPBPABLTY2	20  /*			       2 */
#define MDIO_AN_LPBPABLTY3	21  /*			       3 */
#define MDIO_AN_XNP_TX1		22  /* AN XNP Transmit 1 */
#define MDIO_AN_XNP_TX2		23  /*		       2 */
#define MDIO_AN_XNP_TX3		24  /*		       3 */
#define MDIO_AN_LPXNPABLTY1	25  /* AN LP XNP ability 1 */
#define MDIO_AN_LPXNPABLTY2	26  /*			 2 */
#define MDIO_AN_LPXNPABLTY3	27  /*			 3 */
	/* Values from 28 to 31 are reserved */

#define MDIO_AN_MULTGT_ANCTRL	32  /* MultiGBASE-T AN control */
#define   AN_MULTGT_ANCTRL_MS_MANU	0x8000 /* MASTER-SLAVE manual enable */
#define   AN_MULTGT_ANCTRL_MASTER	0x4000 /* MASTER-SLAVE config value */
#define   AN_MULTGT_ANCTRL_MULTIPORT	0x2000 /* Port type */
#define   AN_MULTGT_ANCTRL_10G_T	0x1000
#define   AN_MULTGT_ANCTRL_40G_T	0x0800
#define   AN_MULTGT_ANCTRL_25G_T	0x0400
#define   AN_MULTGT_ANCTRL_25G_T_FR	0x0200 /* Fast retrain (25G) */
#define   AN_MULTGT_ANCTRL_5G_T		0x0100
#define   AN_MULTGT_ANCTRL_2P5G_T	0x0080
#define   AN_MULTGT_ANCTRL_5G_T_FR	0x0040 /* Fast retrain (5G) */
#define   AN_MULTGT_ANCTRL_2P5G_T_FR	0x0020 /* Fast retrain (2.5G) */
				/* Value 0x0010 is reserved */
#define   AN_MULTGT_ANCTRL_40G_T_FR	0x0008 /* Fast retrain (40G) */
#define   AN_MULTGT_ANCTRL_10G_T_PTRR	0x0004 /* (deprecated) */
#define   AN_MULTGT_ANCTRL_10G_T_FR	0x0002 /* Fast retrain (10G) */
#define   AN_MULTGT_ANCTRL_10G_T_LT	0x0001 /* Loop timing */
#define   AN_MULTGT_ANCTRL_ABILITIES_2P5G_T				\
	(AN_MULTGT_ANCTRL_2P5G_T | AN_MULTGT_ANCTRL_2P5G_T_FR)
#define   AN_MULTGT_ANCTRL_ABILITIES_5G_T				\
	(AN_MULTGT_ANCTRL_5G_T | AN_MULTGT_ANCTRL_5G_T_FR)
#define   AN_MULTGT_ANCTRL_ABILITIES_10G_T				\
	(AN_MULTGT_ANCTRL_10G_T | AN_MULTGT_ANCTRL_10G_T_FR)
#define   AN_MULTGT_ANCTRL_ABILITIES_25G_T				\
	(AN_MULTGT_ANCTRL_25G_T | AN_MULTGT_ANCTRL_25G_T_FR)
#define   AN_MULTGT_ANCTRL_ABILITIES_40G_T				\
	(AN_MULTGT_ANCTRL_40G_T | AN_MULTGT_ANCTRL_40G_T_FR)
#define   AN_MULTGT_ANCTRL_ABILITIES_SPEED				\
	(AN_MULTGT_ANCTRL_ABILITIES_2P5G_T |				\
	    AN_MULTGT_ANCTRL_ABILITIES_5G_T |				\
	    AN_MULTGT_ANCTRL_ABILITIES_10G_T |				\
	    AN_MULTGT_ANCTRL_ABILITIES_25G_T |				\
	    AN_MULTGT_ANCTRL_ABILITIES_40G_T)

#define MDIO_AN_MULTGT_ANSTAT	33  /* MultiGBASE-T AN status */
#define   AN_MULTGT_ANSTAT_MS_FAULT	0x8000 /* Master/Slave config Fault */
#define   AN_MULTGT_ANSTAT_MS_RES	0x4000 /* M/S config Resolution */
#define   AN_MULTGT_ANSTAT_LRS		0x2000 /* Local Receive Status */
#define   AN_MULTGT_ANSTAT_RRS		0x1000 /* Remote Receive Status */
#define   AN_MULTGT_ANSTAT_LP_10G_T	0x0800
#define   AN_MULTGT_ANSTAT_LP_LT_ABLTY	0x0400 /* LP Loop Timing Ability */
#define   AN_MULTGT_ANSTAT_LP_PTRR	0x0200 /* (deprecated) */
#define   AN_MULTGT_ANSTAT_LP_40G_T	0x0100
#define   AN_MULTGT_ANSTAT_LP_25G_T	0x0080
#define   AN_MULTGT_ANSTAT_LP_5G_T	0x0040
#define   AN_MULTGT_ANSTAT_LP_2P5G_T	0x0020
#define   AN_MULTGT_ANSTAT_LP_5G_T_FR	0x0010 /* LP Fast Retrain (5G) */
#define   AN_MULTGT_ANSTAT_LP_2P5G_T_FR	0x0008 /* LP Fast Retrain (2.5G) */
#define   AN_MULTGT_ANSTAT_LP_25G_T_FR	0x0004 /* LP Fast Retrain (25G) */
#define   AN_MULTGT_ANSTAT_LP_10G_T_FR	0x0002 /* LP Fast Retrain (10G) */
#define   AN_MULTGT_ANSTAT_LP_40G_T_FR	0x0001 /* LP Fast Retrain (40G) */

	/* Values from 34 to 47 are reserved */
#define MDIO_AN_BP_BASER_COSTAT	48  /* BP Ethernet BASE-R copper status */
#define   AN_BP_BASER_COSTAT_5G_KR	0x8000
#define   AN_BP_BASER_COSTAT_2P5G_KX	0x4000
#define   AN_BP_BASER_COSTAT_25G_KRCR	0x2000
#define   AN_BP_BASER_COSTAT_25G_KRCR_S	0x1000
#define   AN_BP_BASER_COSTAT_100G_CR4	0x0800
#define   AN_BP_BASER_COSTAT_100G_KR4	0x0400
#define   AN_BP_BASER_COSTAT_100G_KP4	0x0200
#define   AN_BP_BASER_COSTAT_100G_CR10	0x0100
#define   AN_BP_BASER_COSTAT_RS_FEC	0x0080 /* RS-FEC negotiated */
#define   AN_BP_BASER_COSTAT_40G_CR4	0x0040
#define   AN_BP_BASER_COSTAT_40G_KR4	0x0020
#define   AN_BP_BASER_COSTAT_R_FEC	0x0010 /* BASE-R FEC negotiated */
#define   AN_BP_BASER_COSTAT_10G_KR	0x0008
#define   AN_BP_BASER_COSTAT_10G_KX4	0x0004
#define   AN_BP_BASER_COSTAT_1000_KX	0x0002
#define   AN_BP_BASER_COSTAT_BP_AN	0x0001 /* BP AN ability */

#define MDIO_AN_BP_BASER_COSTAT2 49 /* BP Ethernet BASE-R copper status 2 */
#define   AN_BP_BASER_COSTAT2_200G_KRCR4 0x0004
#define   AN_BP_BASER_COSTAT2_100G_KRCR2 0x0002
#define   AN_BP_BASER_COSTAT2_50G_KRCR	 0x0001
	/* Values from 50 to 59 are reserved */

#define MDIO_AN_EEEADVERT	60  /* EEE advertisement 1 */
#define   AN_EEEADVERT_25G_R	0x4000	/* 25GBASE-R */
#define   AN_EEEADVERT_100G_CR4	0x2000	/* 100GBASE-CR4 */
#define   AN_EEEADVERT_100G_KR4	0x1000	/* 100GBASE-KR4 */
#define   AN_EEEADVERT_100G_KP4	0x0800	/* 100GBASE-KP4 */
#define   AN_EEEADVERT_100G_CR10 0x0400	/* 100GBASE-CR10 */
#define   AN_EEEADVERT_40G_T	0x0200	/* 40GBASE-T */
#define   AN_EEEADVERT_40G_CR4	0x0100	/* 40GBASE-CR4 */
#define   AN_EEEADVERT_40G_KR4	0x0080	/* 40GBASE-KR4 */
#define   AN_EEEADVERT_10G_KR	0x0040	/* 10GBASE-KR */
#define   AN_EEEADVERT_10G_KX4	0x0020	/* 10GBASE-KX4 */
#define   AN_EEEADVERT_1000_KX	0x0010	/* 1000BASE-KX */
#define   AN_EEEADVERT_10G_T	0x0008	/* 10GBASE-T */
#define   AN_EEEADVERT_1000_T	0x0004	/* 1000BASE-T */
#define   AN_EEEADVERT_100_TX	0x0002	/* 100BASE-TX */
#define   AN_EEEADVERT_25G_T	0x0001	/* 25GBASE-T */

#define MDIO_AN_EEELPABLTY	61  /* EEE LP ability 1 */
	/* bitmap is the same as MDIO_AN_EEEADVERT(7.60) */

#define MDIO_AN_EEEADVERT2	62  /* EEE advertisement 2 */
#define   AN_EEEADVERT2_5G_KR	0x0008
#define   AN_EEEADVERT2_2P5G_KX	0x0004
#define   AN_EEEADVERT2_5G_T	0x0002
#define   AN_EEEADVERT2_2P5G_T	0x0001

#define MDIO_AN_EEELPABLTY2	63  /* EEE LP ability 2 */
	/* Bitmap is the same as MDIO_AN_EEEADVERT2(7.62). */

#define MDIO_AN_MULTGT_ANCTRL2	64  /* MultiGBASE-T AN control 2 */
#define   AN_MULTGT_ANCSR2_THPBR_2P5G	0x0008
#define   AN_MULTGT_ANCSR2_THPBR_5G	0x0004
#define   AN_MULTGT_ANCSR2_THPBR_25G	0x0002
#define   AN_MULTGT_ANCSR2_THPBR_40G	0x0001

#define MDIO_AN_MULTGT_ANSTAT2	65  /* MultiGBASE-T AN status 2 */
	/* Bitmap is the same as MDIO_AN_MULTGT_ANCTRL2(7.64). */

	/* Values from 66 to 511 are reserved */
#define MDIO_AN_BASE_T1_CTRL	 512 /* BASE-T1 AN Control */
#define MDIO_AN_BASE_T1_STAT	 513 /* BASE-T1 AN Status */
#define MDIO_AN_BASE_T1_ADV_0	 514 /* BASE-T1 AN Advertisement 0 */
#define MDIO_AN_BASE_T1_ADV_1	 515
#define MDIO_AN_BASE_T1_ADV_2	 516
#define MDIO_AN_BASE_T1_LP_BPA_0 517 /* BASE-T1 AN LP Base Page Ability 0 */
#define MDIO_AN_BASE_T1_LP_BPA_1 518
#define MDIO_AN_BASE_T1_LP_BPA_2 519
#define MDIO_AN_BASE_T1_NP_TX_0	 520 /* BASE-T1 AN Next Page Transmit 0 */
#define MDIO_AN_BASE_T1_NP_TX_1	 521
#define MDIO_AN_BASE_T1_NP_TX_2	 522
#define MDIO_AN_BASE_T1_LP_NPA_0 523 /* BASE-T1 AN LP Next Page Ability 0 */
#define MDIO_AN_BASE_T1_LP_NPA_1 524
#define MDIO_AN_BASE_T1_LP_NPA_2 525
#define MDIO_AN_10_T1_CTRL	 526 /* 10BASE-T1 AN Control */
#define MDIO_AN_10_T1_STAT	 527 /* 10BASE-T1 AN Status */
	/* Values from 528 to 32767 are reserved */
	/* Values from 32768 to 65535 are vendor specific */

/*
 * OFDM PMA/PMD registers.
 * Table 45-403
 */

/*
 * Power Unit registers.
 * Table 45-410
 */

/*
 * Clause 22 extension registers.
 * Table 45-416
 */
	/* Values from 0 to 4 are reserved */
#define MDIO_CL22E_DEVS1	5   /* Clause 22 ext. devices in package 1 */
#define MDIO_CL22E_DEVS2	6   /*					 2 */
#define MDIO_CL22E_FECCAP	7   /* FEC capability */
#define MDIO_CL22E_FECCTRL	8   /* FEC control */
#define MDIO_CL22E_FECBHCVIOCNT	9   /* FEC buffer head coding violation cnt. */
#define MDIO_CL22E_FECCOBLCNT	10  /* FEC corrected blocks counter */
#define MDIO_CL22E_FECUNCOBLCNT	11  /* FEC uncorrected blocks counter */
	/* Values from 12 to 32767 are reserved */

/*
 * Vendor specific MMD 1 registers.
 * Table 45-422
 */
	/* Values from 0 to 1 are vendor specific */
#define MDIO_VND1_DEVID1	2   /* Vendor specific MMD 1 device ident. 1 */
#define MDIO_VND1_DEVID2	3   /*					   2 */
	/* Values from 4 to 7 are vendor specific */
#define MDIO_VND1_STAT	8   /* Vendor specific MMD 1 status */
	/* Values from 9 to 13 are vendor specific */
#define MDIO_VND1_PKGID1	14  /* Vendor specific MMD 1 package ident 1 */
#define MDIO_VND1_PKGID2	15  /*					   2 */
	/* Values from 16 to 65535 are vendor specific */

/*
 * Vendor specific MMD 2 registers.
 * Table 45-424
 */
	/* Values from 0 to 1 are vendor specific */
#define MDIO_VND2_DEVID1	2   /* Vendor specific MMD 2 device ident. 1 */
#define MDIO_VND2_DEVID2	3   /*					   2 */
	/* Values from 4 to 7 are vendor specific */
#define MDIO_VND2_STAT	8   /* Vendor specific MMD 2 status */
	/* Values from 9 to 13 are vendor specific */
#define MDIO_VND2_PKGID1	14  /* Vendor specific MMD 2 package ident 1 */
#define MDIO_VND2_PKGID2	15  /*					   2 */
	/* Values from 16 to 65535 are vendor specific */

#endif /* _DEV_MII_MDIO_H_ */
