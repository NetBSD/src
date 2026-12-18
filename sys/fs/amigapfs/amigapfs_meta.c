/*      $NetBSD: amigapfs_meta.c,v 1.1 2026/12/18 03:45:20 thorpej Exp $        */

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

#ifdef _AMIGAPFS_TEST
#include <sys/endian.h>
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>

#undef KASSERT
#define	KASSERT(x)	assert(x)

#undef DEV_BSIZE
#define	DEV_BSIZE	512

#undef __BIT
#define	__BIT(x)	(1U << (x))

#undef MIN
#define	MIN(x, y)	((x) < (y) ? (x) : (y))

#include "amigapfs.h"

#else

#include <sys/param.h>
#include <sys/buf.h>
#include <sys/endian.h>
#include <sys/errno.h>
#include <sys/systm.h>

#include <fs/amigapfs/amigapfs.h>
#endif /* _AMIGAPFS_TEST */

char *
amigapfs_bcpl_to_cstr(const void *v, char *buf, size_t bufsize)
{
	const uint8_t *cp = v;
	uint8_t len = *cp++;

	if (len > bufsize - 1) {
		len = bufsize - 1;
	}
	memcpy(buf, cp, len);
	buf[len] = 0;

	return buf;
}

static uint8_t
amigapfs_toupper(uint8_t ch)
{
	if ((ch >= 'a' && ch <= 'z') ||
	    (ch >= 0xe0 && ch <= 0xfe && ch != 0xf7)) {
		ch -= ('a' - 'A');
	}
	return ch;
}

bool
amigapfs_bcpl_name_match(const void *bcpl_str, const char *name, size_t len)
{
	const uint8_t *cp = bcpl_str;

	if (*cp++ == len) {
		while (len--) {
			if (amigapfs_toupper(*cp++) !=
			    amigapfs_toupper(*name++)) {
				return false;
			}
		}
		return true;
	}
	return false;
}

/*
 * amigapfs_metablk_type_valid_p --
 *
 *	Returns true if a meta block type is a valid one.
 */
static bool
amigapfs_metablk_type_valid_p(int type)
{
	switch (type) {
	case PFS_BLKID_ANODE:
	case PFS_BLKID_INDEX:
	case PFS_BLKID_DIR:
	case PFS_BLKID_EXTENSION:
	case PFS_BLKID_SUPERINDEX:
		return true;
	
	default:
		return false;
	}
}

#ifdef _AMIGAPFS_TEST
static int
amigapfs_read_blkdev(struct pfs_mount *pmp, void *buf, size_t len, off_t blk)
{
	ssize_t rv;
	int error = 0;

	rv = pread(pmp->pm_devfd, buf, len, blk * DEV_BSIZE);
	if (rv != len) {
		if (rv < 0) {
			error = errno;
		} else {
			error = EINVAL;
		}
	}
	return error;
}
#endif

/*
 * amigapfs_metablk_read --
 *
 *	Read a PFS meta block.  Caller specifies the block number
 *	and expeced type and provides the context for us to fill
 *	in.
 *
 *	Returns:
 *	0		Success.
 *	EFTYPE		Meta block has wrong type.
 *	other error	...if something else went wrong.
 */
int
amigapfs_metablk_read(struct pfs_mount *pmp, struct pfs_metablk *mblk)
{
	int error;
#ifdef _AMIGAPFS_TEST
	ssize_t rv;
#endif

	KASSERT(mblk->mblk_type == 0 ||
		amigapfs_metablk_type_valid_p(mblk->mblk_type));
	KASSERT(mblk->mblk_buf == NULL);
	KASSERT(mblk->mblk_hdr == NULL);

	if (mblk->mblk_num == 0) {
		/* Unallocated. */
		return ESRCH;
	}

	/* Bounds check to metadata area. */
	if (pmp->pm_last_mblk != 0 &&
	    (mblk->mblk_num < pmp->pm_first_mblk ||
	     mblk->mblk_num > pmp->pm_last_mblk)) {
		return EINVAL;
	}

#ifdef _AMIGAPFS_TEST
	mblk->mblk_buf = malloc(pmp->pm_mblksize);
	if (mblk->mblk_buf == NULL) {
		return ENOMEM;
	}
	error = amigapfs_read_blkdev(pmp,
				     mblk->mblk_buf,
				     pmp->pm_mblksize,
				     mblk->mblk_num);
	if (error) {
		amigapfs_metablk_release(pmp, mblk, true);
		return error;
	}
	mblk->mblk_rawdata = mblk->mblk_buf;
#else
	error = bread(pmp->pm_devvp,
		      mblk->mblk_num,
		      pmp->pm_mblksize,
		      0,
		      &mblk->mblk_buf);
	if (error) {
		return error;
	}
	mblk->mblk_rawdata = mblk->mblk_buf->b_data;
#endif
	mblk->mblk_lim = (uintptr_t)mblk->mblk_hdr + pmp->pm_mblksize;

	if (mblk->mblk_type != 0 &&
	    be16toh(mblk->mblk_hdr->mb_id) != mblk->mblk_type) {
		amigapfs_metablk_release(pmp, mblk, true);
		return EFTYPE;
	}

	return 0;
}

/*
 * amigapfs_metablk_release --
 *
 *	Release a previously read meta block.
 */
void
amigapfs_metablk_release(struct pfs_mount *pmp, struct pfs_metablk *mblk,
    bool inval)
{
	(void)pmp;
	if (mblk->mblk_buf != NULL) {
#ifdef _AMIGAPFS_TEST
		(void)inval;
		free(mblk->mblk_buf);
#else
		brelse(mblk->mblk_buf, inval ? BC_INVAL : 0);
#endif
		mblk->mblk_buf = NULL;
	}
	mblk->mblk_rawdata = NULL;
	mblk->mblk_lim = 0;
}

struct softlink_context {
	char *ctx_buf;
	size_t ctx_resid;
	int ctx_error;
};

static bool
amigapfs_softlink_read_cb(struct pfs_mount *pmp, uint32_t anode_num,
    struct pfs_anode *anp, void *v)
{
	struct softlink_context *ctx = v;
#ifndef _AMIGAPFS_TEST
	struct buf *bp;
#endif
	uint32_t blk = be32toh(anp->an_blknr);
	uint32_t blkcnt = be32toh(anp->an_clstrsz);
	size_t cnt;

	for (; ctx->ctx_resid != 0 && blkcnt != 0; blk++, blkcnt--) {
		cnt = MIN(DEV_BSIZE, ctx->ctx_resid);
#ifdef _AMIGAPFS_TEST
		ctx->ctx_error =
		    amigapfs_read_blkdev(pmp, ctx->ctx_buf, cnt, blk);
#else
		ctx->ctx_error = bread(pmp->pm_devvp, blk, DEV_BSIZE, 0, &bp);
#endif
		if (ctx->ctx_error) {
			return false;
		}
#ifndef _AMIGAPFS_TEST
		memcpy(ctx->ctx_buf, bp->b_data, cnt);
#endif
		ctx->ctx_buf += cnt;
		ctx->ctx_resid -= cnt;
#ifndef _AMIGAPFS_TEST
		brelse(bp, BC_INVAL);
#endif
	}

	return ctx->ctx_resid != 0;
}

/*
 * amigapfs_softlink_read --
 *
 *	Read a soft link into the provided buffer.
 *
 *	(Really, this can read-from-zero any object that has a data
 *	stream anode in its direntry, but we only use it for softlinks.)
 */
int
amigapfs_softlink_read(struct pfs_mount *pmp, uint32_t anode_num,
    char *buf, size_t resid)
{
	struct softlink_context ctx = {
		.ctx_buf = buf,
		.ctx_resid = resid,
	};
	int error;

	error = amigapfs_anode_foreach(pmp, anode_num,
	    amigapfs_softlink_read_cb, &ctx);
	if (error == 0) {
		error = ctx.ctx_error;
	}

	return error;
}

/*
 * amigapfs_load_rootblock --
 *
 *	Load the root block (and root block extension, if present)
 *	and initialize various parameters in the mount based on
 *	its contents.
 */
int
amigapfs_load_rootblock(struct pfs_mount *pmp)
{
	int i, error;

	struct pfs_metablk mblk = {
		/* root block has different ID field. */
		.mblk_num = PFS_BLK_ROOTBLOCK,
	};

	/* Default to the smallest metadata block size. */
	pmp->pm_mblksize = PFS_MBLK_SIZE_DEFAULT;

	error = amigapfs_metablk_read(pmp, &mblk);
	if (error) {
		return error;
	}

	const struct pfs_rootblock *rb = mblk.mblk_rb;

	error = EFTYPE;
	switch (be32toh(rb->rb_disktype)) {
	case PFS_DISKTYPE_PFS1:
	case PFS_DISKTYPE_PFS2:
	case PFS_DISKTYPE_PFS3:
		break;
	default:
		goto out;
	}

	amigapfs_time_to_unix(&pmp->pm_mtime, &rb->rb_mtime);

	uint32_t const options = be32toh(rb->rb_options);
	pmp->pm_split_anodes_p = !!(options & PFS_OPT_SPLIT_ANODES);
	pmp->pm_superindex_p   = !!(options & PFS_OPT_SUPERIDX);
	pmp->pm_rb_extended_p  = !!(options & PFS_OPT_RB_EXT);
	pmp->pm_dir_extended_p = !!(options & PFS_OPT_DIR_EXT);
	pmp->pm_long_names_p   = !!(options & PFS_OPT_LONGFN);
	pmp->pm_large_file_p   = !!(options & PFS_OPT_LARGEFILE);

	/* superindex requires rb_extended */
	if (pmp->pm_superindex_p && !pmp->pm_rb_extended_p) {
		goto out;
	}

	/* largefile requires dir_extended */
	if (pmp->pm_large_file_p && !pmp->pm_dir_extended_p) {
		goto out;
	}

	pmp->pm_mblksize = be16toh(rb->rb_rsvd_blksz);
	if ((pmp->pm_mblksize % DEV_BSIZE) != 0) {
		goto out;
	}
	pmp->pm_first_mblk = be32toh(rb->rb_first_rsvd);
	pmp->pm_last_mblk  = be32toh(rb->rb_last_rsvd);
	pmp->pm_free_dblks = be32toh(rb->rb_blks_free);
	pmp->pm_nblks      = be32toh(rb->rb_disksize);

	/*
	 * If we're not using the superindex, then internalize
	 * the first-level anode index.
	 */
	if (! pmp->pm_superindex_p) {
		for (i = 0; i <= RBS_MAXINDEX; i++) {
			pmp->pm_index[i] =
			    be32toh(rb->rb_small_index.rbsi_indexblks[i]);
		}
		pmp->pm_index_max = RBS_MAXINDEX;
	}

	if (pmp->pm_rb_extended_p) {
		mblk.mblk_type = PFS_BLKID_EXTENSION;
		mblk.mblk_num = be32toh(rb->rb_extension);
		amigapfs_metablk_release(pmp, &mblk, true);
		error = amigapfs_metablk_read(pmp, &mblk);
		if (error) {
			goto out;
		}
		const struct pfs_rootblockext *rbe = mblk.mblk_rbext;
		if (pmp->pm_superindex_p) {
			for (i = 0; i <= RBE_MAXSUPERINDEX; i++) {
				pmp->pm_index[i] =
				    be32toh(rbe->rbe_superindex[i]);
			}
			pmp->pm_index_max = RBE_MAXSUPERINDEX;
		}
	}
	error = 0;	/* looks good! */

 out:
	amigapfs_metablk_release(pmp, &mblk, true);
	return error == ESRCH ? EFTYPE : error;
}

/*
 * amigapfs_anode_get --
 *
 *	Get a pointer to a PFS anode.  Fills in the pfs_metablk
 *	that hold the anode block reference for release later.
 */
int
amigapfs_anode_get(struct pfs_mount *pmp, uint32_t anode_num,
    struct pfs_anode *anode_out)
{
	int error;

	uint32_t const index_per_mblk =
	    (pmp->pm_mblksize - sizeof(struct pfs_indexblock)) /
	    sizeof(uint32_t);

	uint32_t const anodes_per_mblk =
	    (pmp->pm_mblksize - sizeof(struct pfs_anodeblock)) /
	    sizeof(struct pfs_anode);

	/*
	 * First, calculate the logical anode block number and the
	 * entry in that block that contains the anode we're looking
	 * for.
	 */
	uint32_t anode_lblk_num;
	uint32_t anode_offset;

	if (pmp->pm_split_anodes_p) {
		anode_lblk_num = anode_num >> 16;
		anode_offset   = anode_num & 0xffff;
		if (anode_offset >= anodes_per_mblk) {
			return ESRCH;
		}
	} else {
		anode_lblk_num = anode_num / anodes_per_mblk;
		anode_offset   = anode_num % anodes_per_mblk;
	}

	struct pfs_metablk mblk = { 0 };

	/*
	 * Now compute the logical index block number and the
	 * entry in that block that contains the index entry
	 * we're looking for.
	 */
	uint32_t index_lblk_num = anode_lblk_num / index_per_mblk;
	uint32_t index_offset   = anode_lblk_num % index_per_mblk;

	if (pmp->pm_superindex_p) {
		/*
		 * One more indirection in this case.
		 */
		uint32_t super_lblk_num = index_lblk_num / index_per_mblk;
		uint32_t super_offset   = index_lblk_num % index_per_mblk;
		if (super_lblk_num > pmp->pm_index_max) {
			return ESRCH;
		}
		mblk.mblk_num = pmp->pm_index[super_lblk_num];
		mblk.mblk_type = PFS_BLKID_SUPERINDEX;
		error = amigapfs_metablk_read(pmp, &mblk);
		if (error) {
			goto out;
		}
		mblk.mblk_num =
		    be32toh(mblk.mblk_index->ib_index[super_offset]);
		amigapfs_metablk_release(pmp, &mblk, false);
	} else {
		if (index_lblk_num > pmp->pm_index_max) {
			return ESRCH;
		}
		mblk.mblk_num = pmp->pm_index[index_lblk_num];
	}
	mblk.mblk_type = PFS_BLKID_INDEX;
	error = amigapfs_metablk_read(pmp, &mblk);
	if (error) {
		goto out;
	}
	mblk.mblk_num = be32toh(mblk.mblk_index->ib_index[index_offset]);
	amigapfs_metablk_release(pmp, &mblk, false);

	mblk.mblk_type = PFS_BLKID_ANODE;
	error = amigapfs_metablk_read(pmp, &mblk);
	if (error == 0) {
		*anode_out = mblk.mblk_anode->ab_anodes[anode_offset];
		amigapfs_metablk_release(pmp, &mblk, false);
	}
 out:
	return error == EFTYPE ? ESRCH : error;
}

/*
 * amigapfs_anode_foreach --
 *
 *	Enumerate an anode chain.
 */
int
amigapfs_anode_foreach(struct pfs_mount *pmp, uint32_t anode_num,
    bool (*cb)(struct pfs_mount *, uint32_t, struct pfs_anode *, void *),
    void *v)
{
	struct pfs_anode anode;
	int error;

	while (anode_num != PFS_ANODE_EOF) {
		error = amigapfs_anode_get(pmp, anode_num, &anode);
		if (error) {
			return error;
		}
		if (! (*cb)(pmp, anode_num, &anode, v)) {
			return 0;
		}
		anode_num = be32toh(anode.an_next);
	}
	return 0;
}

/*
 * amigapfs_dirblk_get --
 *
 *	Get a directory block.  Caller provides the pfs_metablk
 *	storage and is repsonsible for releasing it.  Caller also
 *	provides anode storage because it probably needs the 'next'
 *	pointer.
 */
int
amigapfs_dirblk_get(struct pfs_mount *pmp, uint32_t anode_num,
    struct pfs_metablk *dir_mblk, struct pfs_anode *anp)
{
	int error;

	error = amigapfs_anode_get(pmp, anode_num, anp);
	if (error) {
		return error;
	}

	dir_mblk->mblk_num = be32toh(anp->an_blknr);
	dir_mblk->mblk_type = PFS_BLKID_DIR;

	if (dir_mblk->mblk_num == 0) {
		return ESRCH;
	}

	return amigapfs_metablk_read(pmp, dir_mblk);
}

static inline struct pfs_dirent *
amigapfs_dirent_first(struct pfs_metablk *dir_mblk)
{
	return (struct pfs_dirent *)dir_mblk->mblk_dir->db_entries;
}

static struct pfs_dirent *
amigapfs_dirent_next(struct pfs_metablk *dir_mblk, struct pfs_dirent *de)
{
	uintptr_t nxt = (uintptr_t)de + de->de_next;
	if (de->de_next == 0 || nxt >= dir_mblk->mblk_lim) {
		return NULL;
	}
	return (struct pfs_dirent *)nxt;
}

static struct pfs_dirent_extra *
amigapfs_dirent_extra(struct pfs_metablk *dir_mblk, struct pfs_dirent *de)
{
	uintptr_t nxt = (uintptr_t)de + de->de_next;
	uintptr_t extra = (((uintptr_t)de
	    + PFS_DIRENT_BCPL_NAME(de)[0] + 1
	    + PFS_DIRENT_BCPL_FILENOTE(de)[0] + 1) + 1) & ~1UL;

	if (extra + sizeof(struct pfs_dirent_extra) >= dir_mblk->mblk_lim ||
	    extra <= nxt) {
		return NULL;
	}

	return (struct pfs_dirent_extra *)extra;
}

/*
 * amigapfs_dirent_foreach --
 *
 *	Enumerate a directory, invoking the callback for each entry.
 *	Callback returns true to continue enumeration.
 *
 *	N.B. the caller may request we just look at a single dirblock.
 *	This is used when instantiating a vnode.
 */
int
amigapfs_dirent_foreach(struct pfs_mount *pmp, uint32_t anode_num,
    bool (*cb)(struct pfs_mount *, uint32_t,
	       struct pfs_dirblock *, struct pfs_dirent *,
	       struct pfs_dirent_extra *, void *),
    void *ctx, bool oneblk)
{
	struct pfs_metablk dir_mblk = { 0 };
	struct pfs_anode anode;
	struct pfs_dirent *de, *next_de;
	int error;
	bool cont;

 next_anode:
	error = amigapfs_dirblk_get(pmp, anode_num, &dir_mblk, &anode);
	if (error) {
		return error == ESRCH ? 0 : error;
	}

	for (cont = true, de = amigapfs_dirent_first(&dir_mblk);
	     cont && (next_de = amigapfs_dirent_next(&dir_mblk, de)) != NULL;
	     de = next_de) {
		struct pfs_dirent_extra *dee =
		    (pmp->pm_dir_extended_p
		     ? amigapfs_dirent_extra(&dir_mblk, de)
		     : NULL);
		cont = (*cb)(pmp, anode_num, dir_mblk.mblk_dir, de, dee, ctx);
	}

	amigapfs_metablk_release(pmp, &dir_mblk, false);
	if (cont && !oneblk) {
		anode_num = be32toh(anode.an_next);
		if (anode_num != PFS_ANODE_EOF) {
			goto next_anode;
		}
	}

	return 0;
}

struct dirsize_context {
	uint64_t ctx_size;
};

static bool
amigapfs_dirsize_cb(struct pfs_mount *pmp, uint32_t anode_num,
    struct pfs_anode *anp, void *v)
{
	struct dirsize_context *ctx = v;

	/* All dirblks are supposed to be a single metadata block. */
	ctx->ctx_size += pmp->pm_mblksize;
	return true;
}

/*
 * amigapfs_directory_size --
 *
 *	Compute the size of a directory by counting its dirblocks.
 *
 *	N.B. We just chase the anode chain, and don't bother
 *	actually reading in the dirblks and we ignore errors.
 */
uint64_t
amigapfs_directory_size(struct pfs_mount *pmp, uint32_t anode_num)
{
	struct dirsize_context ctx = { 0 };

	(void) amigapfs_anode_foreach(pmp, anode_num,
	    amigapfs_dirsize_cb, &ctx);

	return ctx.ctx_size;
}

/*
 * amigapfs_dirent_offset --
 *
 *	Compute the offet of a dirent within a dirblock's
 *	entry region.
 *
 *	Returns -1 if it's not.
 */
ssize_t
amigapfs_dirent_offset(struct pfs_mount *pmp,
		       const struct pfs_dirblock *db,
		       const struct pfs_dirent *de)
{
	uintptr_t base = (uintptr_t)&db->db_entries[0];
	uintptr_t ent  = (uintptr_t)de;

	if (ent < base || ent > base + pmp->pm_mblksize) {
		return -1;
	}
	return (ssize_t)(ent - base);
}

/*
 * amigapfs_make_fileid --
 *
 *	Make a 64-bit file ID out of the directory block's anode #
 *	and the offset of the entry within that block.
 */
uint64_t
amigapfs_make_fileid(struct pfs_mount *pmp,
		     uint32_t dirblk_anode,
		     const struct pfs_dirblock *db,
		     const struct pfs_dirent *de)
{
	uint64_t fileid = dirblk_anode;
	ssize_t ent_offset = amigapfs_dirent_offset(pmp, db, de);

	KASSERT(ent_offset >= 0);
	fileid = (fileid << 32) | ent_offset;

	return fileid;
}

/*
 * amigapfs_parse_fileid --
 *
 *	Do the reverse of amigapfs_make_fileid(), breaking it down
 *	into its constituent parts.
 */
void
amigapfs_parse_fileid(uint64_t fileid,
		      uint32_t *dirblk_anodep,
		      uint32_t *dirent_offp)
{
	if (dirblk_anodep != NULL) {
		*dirblk_anodep = (uint32_t)(fileid >> 32);
	}
	if (dirent_offp != NULL) {
		*dirent_offp   = (uint32_t)(fileid);
	}
}

/*
 * amigapfs_prot_to_unix --
 *
 *	Convert AmigaOS protection bits to rough Unix equivalents.
 */
mode_t
amigapfs_prot_to_unix(uint32_t prot, bool dir_p)
{
	mode_t own, grp, oth;

	/* OWN prot is active-low. */
	own = ((prot >> PFS_PROT_OWN_SHIFT) & 7) ^ 7;
	grp =  (prot >> PFS_PROT_GRP_SHIFT) & 7;
	oth =  (prot >> PFS_PROT_OTH_SHIFT) & 7;

	if (dir_p) {
		/* mirror R bit into X bit */
		own |= own >> 2;
		grp |= grp >> 2;
		oth |= oth >> 2;
	}

	return (own << 6) | (grp << 3) | oth;
}

/*
 * amigapfs_time_to_unix --
 *
 *	Convert an AmigaOS file time stamp to a timespec in Unix time.
 */
void
amigapfs_time_to_unix(struct timespec *ts, const struct pfs_timestamp *pt)
{
	time_t       days  = be16toh(pt->days);
	unsigned int mins  = be16toh(pt->mins);
	unsigned int ticks = be16toh(pt->ticks);
	unsigned int secs;

	days += 2922;		/* Amiga Epoch -> Unix Epoch */
	secs = (mins * 60) + (ticks / 50);

	ts->tv_sec  = days * 86400 + secs;
	ts->tv_nsec = (ticks % 50) * (1000000000 / 50);
}
