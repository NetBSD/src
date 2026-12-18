/*	$NetBSD: amigapfs_ondisk.h,v 1.1 2026/12/18 03:45:20 thorpej Exp $	*/

/*-     
 * Copyright (c) 2026 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Jason R. Thorpe.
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

#ifndef _AMIGAPFS_ONDISK_H_
#define _AMIGAPFS_ONDISK_H_

#pragma pack(push, 2)

#define	RB_DNSIZE	32

/*
 * AmigaOS datestamp.  (from 1/1/1978 00:00:00 local)
 */
struct pfs_timestamp {
	uint16_t	days;
	uint16_t	mins;
	uint16_t	ticks;		/* 20000 * (ticks % 50) = useconds */
					/* ticks / 50 = seconds */
};

struct pfs_rootblock {
	uint32_t	rb_disktype;	/* PFS\1, PFS\3 */
	uint32_t	rb_options;	/* option bits; see below */
	uint32_t	rb_datestamp;
	struct pfs_timestamp rb_mtime; 
	uint16_t	rb_prot;	/* ADOS protection */
	int8_t		rb_diskname[RB_DNSIZE]; /* BCPL string */
	uint32_t	rb_last_rsvd;	/* last reserved meta block */
	uint32_t	rb_first_rsvd;	/* first reserved meta block */
	uint32_t	rb_rsvd_free;	/* # free reserved meta blocks */
	uint16_t	rb_rsvd_blksz;	/* byte size of reserved meta block */
	uint16_t	rb_rbclstr;	/* total sector count of rootblock */
	uint32_t	rb_blks_free;	/* # data blocks free */
	uint32_t	rb_always_free;	/* # min free reserved data blks */
	uint32_t	rb_roving_ptr;	/* data block allocation hint */
	uint32_t	rb_deldir;	/* blk number of .deldir */
	uint32_t	rb_disksize;	/* total partition size in sectors */
	uint32_t	rb_extension;	/* blk number of RB extension */
	uint32_t	rb_not_used;

#define	RBS_MAXBITMAPINDEX	4
#define	RBS_MAXINDEX		98
#define	RBL_MAXBITMAPINDEX	103

	union {
		struct {
			uint32_t rbsi_bitmapindex[RBS_MAXBITMAPINDEX + 1];
			uint32_t rbsi_indexblks[RBS_MAXINDEX + 1];
		} rb_small_index;
		struct {
			uint32_t rbsl_bitmapindex[RBL_MAXBITMAPINDEX + 1];
		} rb_large_index;
	};
};

#define	PFS_DISKTYPE_PFS1	0x50465301	/* 'PFS\1' */
#define	PFS_DISKTYPE_PFS2	0x50465302	/* 'PFS\2' */
#define	PFS_DISKTYPE_PFS3	0x50465303	/* 'PFS\3' */

#define	PFS_OPT_HARDDISK	__BIT(0)
#define	PFS_OPT_SPLIT_ANODES	__BIT(1)
#define	PFS_OPT_DIR_EXT		__BIT(2)
#define	PFS_OPT_DELDIR		__BIT(3)
#define	PFS_OPT_DISKSIZE	__BIT(4)
#define	PFS_OPT_RB_EXT		__BIT(5)
#define	PFS_OPT_DATESTAMP	__BIT(6)
#define	PFS_OPT_SUPERIDX	__BIT(7)
#define	PFS_OPT_SUPERDELDIR	__BIT(8)
#define	PFS_OPT_ROVING_EXT	__BIT(9)
#define	PFS_OPT_LONGFN		__BIT(10)
#define	PFS_OPT_LARGEFILE	__BIT(11)
#define	PFS_OPT_STORED_GEOM	__BIT(12)

#define	RBE_MAXSUPERINDEX	15

struct pfs_postponed {
	uint32_t	po_opid;
	uint32_t	po_arg1;
	uint32_t	po_arg2;
	uint32_t	po_arg3;
};

struct pfs_rootblockext {
	uint16_t	rbe_id;			/* 'EX' */
	uint16_t	rbe_not_used_1;
	uint32_t	rbe_ext_options;
	uint32_t	rbe_datestamp;
	uint32_t	rbe_pfs2version;
	struct pfs_timestamp rbe_root_date;
	struct pfs_timestamp rbe_volume_date;
	struct pfs_postponed rbe_postponed;
	uint32_t	rbe_rsvd_roving;
	uint16_t	rbe_roving_bit;
	uint16_t	rbe_cur_anseqnr;
	uint16_t	rbe_deldir_roving;
	uint16_t	rbe_deldir_size;
	uint16_t	rbe_fnsize;
	uint16_t	rbe_not_used2[3];
	uint32_t	rbe_superindex[RBE_MAXSUPERINDEX + 1];
	uint16_t	rbe_dd_uid;
	uint16_t	rbe_dd_gid;
	uint32_t	rbe_dd_prot;
	struct pfs_timestamp rbe_dd_mtime;
	uint16_t	rbe_not_used3;
	uint32_t	rbe_deldir[32];
	uint32_t	rbe_dosenvec[17];
};

/* common header in every meta block */
struct pfs_mblk_hdr {
	uint16_t	mb_id;
	uint16_t	mb_not_used;
	uint32_t	mb_datestamp;
	uint32_t	mb_seqnr;
};

struct pfs_bitmapblock {		/* 'BM' */
	struct pfs_mblk_hdr bb_hdr;
	uint32_t	bb_bitmap[];
};

struct pfs_indexblock {			/* 'AI' or 'BI' */
	struct pfs_mblk_hdr ib_hdr;
	int32_t		ib_index[];
};

struct pfs_anode {
	uint32_t	an_clstrsz;
	uint32_t	an_blknr;
	uint32_t	an_next;
};

struct pfs_anodeblock {			/* 'AB' */
	struct pfs_mblk_hdr ab_hdr;
	uint32_t	ab_not_used;
	struct pfs_anode ab_anodes[];
};

struct pfs_dirblock {			/* 'DB' */
	struct pfs_mblk_hdr db_hdr;
	uint32_t	db_anodenr;	/* anode for first block of dir */
	uint32_t	db_parent;	/* anode for parent dir */
	uint8_t		db_entries[];
};

struct pfs_dirent {
	uint8_t		de_next;
	int8_t		de_type;
	uint32_t	de_anode;
	uint32_t	de_fsize;	/* file size */
	struct pfs_timestamp de_mtime;
	uint8_t		de_prot;	/* ADOS prot bits */
	uint8_t		de_bcpl_name;	/* BCPL string length byte */
	uint8_t		de_namebytes[2];/* first char of name + pad */
};

#define	PFS_DIRENT_BCPL_NAME(de)	\
	((uint8_t *)(&(de)->de_bcpl_name))
#define	PFS_DIRENT_BCPL_FILENOTE(de)	\
	((uint8_t *)(&(de)->de_bcpl_name) + (de)->de_bcpl_name + 1)

#define	PFS_MAXNAMELEN_LONG	107
#define	PFS_MAXNAMELEN		31

#define	PFS_ST_ROLLOVER		-5
#define	PFS_ST_LINKFILE		-4	/* hard link to file */
#define	PFS_ST_FILE		-3	/* regular file */
#define	PFS_ST_USERDIR		2	/* regular directory */
#define	PFS_ST_SOFTLINK		3	/* symbolic link */
#define	PFS_ST_LINKDIR		4	/* hard link to directory */

#define	PFS_FIBF_nDELETE	__BIT(0) /* active low!! */
#define	PFS_FIBF_nEXEC		__BIT(1) /* active low!! */
#define	PFS_FIBF_nWRITE		__BIT(2) /* active low!! */
#define	PFS_FIBF_nREAD		__BIT(3) /* active low!! */
#define	PFS_FIBF_ARCHIVE	__BIT(4)
#define	PFS_FIBF_PURE		__BIT(5)
#define	PFS_FIBF_SCRIPT		__BIT(6)
#define	PFS_FIBF_HOLD		__BIT(7)
/* muFS extensions */
#define	PFS_FIBF_GRP_DELETE	__BIT(8)
#define	PFS_FIBF_GRP_EXEC	__BIT(9)
#define	PFS_FIBF_GRP_WRITE	__BIT(10)
#define	PFS_FIBF_GRP_READ	__BIT(11)
#define	PFS_FIBF_OTH_DELETE	__BIT(12)
#define	PFS_FIBF_OTH_EXEC	__BIT(13)
#define	PFS_FIBF_OTH_WRITE	__BIT(14)
#define	PFS_FIBF_OTH_READ	__BIT(15)

#define	PFS_PROT_OWN_SHIFT	1
#define	PFS_PROT_GRP_SHIFT	9
#define	PFS_PROT_OTH_SHIFT	13

struct pfs_dirent_extra {
	uint32_t	dee_link;
	uint16_t	dee_uid;
	uint16_t	dee_gid;
	uint32_t	dee_prot;
	uint32_t	dee_virtsize;
	uint32_t	dee_rollptr;
	uint16_t	dee_fsizex;	/* bits 32-47 of size */
};

#define	PFS_BLKID_ANODE		0x4142		/* 'AB' */
#define	PFS_BLKID_INDEX		0x4942		/* 'IB' */
#define	PFS_BLKID_BITMAP	0x424d		/* 'BM' */
#define	PFS_BLKID_BITMAPINDEX	0x4d49		/* 'MI' */
#define	PFS_BLKID_DIR		0x4442		/* 'DB' */
#define	PFS_BLKID_DELDIR	0x4444		/* 'DD' */
#define	PFS_BLKID_EXTENSION	0x4558		/* 'EX' */
#define	PFS_BLKID_SUPERINDEX	0x5342		/* 'SB' */

/* Fixed anode numbers */
#define	PFS_ANODE_EOF		0
/*				1-4	reserved */
#define	PFS_ANODE_ROOTDIR	5

/* Fixed block numbers */
#define	PFS_BLK_ROOTBLOCK	2

/* Default metadata blocks size */
#define	PFS_MBLK_SIZE_DEFAULT	1024

#pragma pack(pop)

#endif /* _AMIGAPFS_ONDISK_H_ */
