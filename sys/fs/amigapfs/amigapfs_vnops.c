/*      $NetBSD: amigapfs_vnops.c,v 1.1 2026/12/18 03:45:20 thorpej Exp $        */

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

#include <sys/cdefs.h>
__KERNEL_RCSID(0, "$NetBSD: amigapfs_vnops.c,v 1.1 2026/12/18 03:45:20 thorpej Exp $");

#include <sys/param.h>
#include <sys/buf.h>
#include <sys/dirent.h>
#include <sys/kauth.h>
#include <sys/kmem.h>
#include <sys/mount.h>
#include <sys/malloc.h>
#include <sys/namei.h>
#include <sys/pool.h>
#include <sys/unistd.h>
#include <sys/vnode.h>

#include <miscfs/genfs/genfs.h>

#include <fs/amigapfs/amigapfs.h>

static uid_t
amigapfs_uid(struct pfs_mount *pmp, struct pfs_node *pn, kauth_cred_t cred)
{
	return (pmp->pm_mountflags & AMIGAPFS_F_EVERYONE)
	    ? kauth_cred_getuid(cred) : pn->pn_uid;
}

static gid_t
amigapfs_gid(struct pfs_mount *pmp, struct pfs_node *pn, kauth_cred_t cred)
{
	return (pmp->pm_mountflags & AMIGAPFS_F_EVERYONE)
	    ? kauth_cred_getgid(cred) : pn->pn_gid;
}

static int
amigapfs_getattr(void *v)
{
	struct vop_getattr_args /* {
		struct vnode *a_vp;
		struct vattr *a_vap;
		kauth_cred_t a_cred;
	} */ *ap = v;

	struct vattr *vap = ap->a_vap;
	struct vnode *vp = ap->a_vp;
	struct pfs_mount *pmp = vp->v_mount->mnt_data;
	struct pfs_node *pn = vp->v_data;

	vattr_null(vap);

	vap->va_fsid = vp->v_mount->mnt_stat.f_fsidx.__fsid_val[0];

	vap->va_uid = amigapfs_uid(pmp, pn, ap->a_cred);
	vap->va_gid = amigapfs_gid(pmp, pn, ap->a_cred);
	vap->va_mode = pn->pn_mode;

	vap->va_atime = pn->pn_mtime;
	vap->va_ctime = pn->pn_mtime;
	vap->va_mtime = pn->pn_mtime;

	vap->va_gen = 0;
	vap->va_flags = 0;
	vap->va_rdev = NODEV;
	vap->va_fileid = pn->pn_fileid;
	vap->va_type = vp->v_type;
	if (vp->v_type == VDIR) {
		vap->va_nlink = 2;
		vap->va_size = pn->pn_fsize;
		vap->va_bytes = pn->pn_fsize;
	} else {
		vap->va_nlink = 1;
		vap->va_size = pn->pn_fsize;
		/*
		 * XXX This calculation doesn't count index blocks or
		 * anode blocks.
		 */
		vap->va_bytes = roundup(vap->va_size, DEV_BSIZE);
	}
	vap->va_blocksize = DEV_BSIZE;

	return 0;
}

static int
amigapfs_read(void *v)
{
	struct vop_read_args /* {
		struct vnode *a_vp;
		struct uio *a_uio;
		int a_ioflag;
		kauth_cred_t a_cred;
	} */ *ap = v;

	struct vnode *vp = ap->a_vp;
	struct pfs_node *pn = vp->v_data;
	struct uio *uio = ap->a_uio;
	int const advice = IO_ADV_DECODE(ap->a_ioflag);
	int error = 0;

	if (vp->v_type != VREG) {
		error = EINVAL;
		goto out;
	}
	if (uio->uio_offset < 0) {
		error = EINVAL;
		goto out;
	}
	if (uio->uio_resid == 0 || uio->uio_offset >= pn->pn_fsize) {
		goto out;
	}

	while (uio->uio_resid > 0) {
		vsize_t bytelen = MIN(pn->pn_fsize - uio->uio_offset,
				      uio->uio_resid);
		if (bytelen == 0) {
			break;
		}
		error = ubc_uiomove(&vp->v_uobj, uio, bytelen, advice,
		    UBC_READ | UBC_PARTIALOK | UBC_VNODE_FLAGS(vp));
		if (error) {
			break;
		}
	}
 out:
	return error;
}

static int
amigapfs_write(void *v __unused)
{
	return EOPNOTSUPP;
}

static int
amigapfs_strategy(void *v)
{
	struct vop_strategy_args /* {
		struct vnode *a_vp;
		struct buf *a_bp;
	} */ *ap = v;

	struct vnode *vp = ap->a_vp;
	struct buf *bp = ap->a_bp;
	struct pfs_mount *pmp = vp->v_mount->mnt_data;
	int error = 0;

	if (vp->v_type == VBLK || vp->v_type == VCHR) {
		panic("%s: spec", __func__);
	}

	/*
	 * If we don't already know the file system relative block number,
	 * then get it using blockmap.  If blockmap returns the block number
	 * as -1 then we've got a whole in the file.  PFS file systems don't
	 * allow files with holes, so we shouldn't ever see this.
	 */
	if (bp->b_blkno == bp->b_lblkno) {
		error = VOP_BMAP(vp, bp->b_lblkno, NULL, &bp->b_blkno, NULL);
		if (error) {
			bp->b_error = error;
			biodone(bp);
			return error;
		}
	}
 	if (bp->b_blkno < 0) {
		biodone(bp);
		return error;
	}
	return VOP_STRATEGY(pmp->pm_devvp, bp);
}

	/*
	 * XXX Why do we even bother with this at this level?
	 * Shouldn't higher-level code be dealing with clamping
	 * the transfer?
	 */
#define	MAXBLKRUN	(MAXBSIZE >> DEV_BSHIFT)

struct bmap_context {
	daddr_t ctx_bn;
	daddr_t ctx_blkoff;
	daddr_t ctx_resblk;
	int ctx_nblks;
};

static bool
amigapfs_bmap_cb(struct pfs_mount *pmp, uint32_t anode_num,
    struct pfs_anode *anp, void *v)
{
	struct bmap_context *ctx = v;
	uint32_t blk = be32toh(anp->an_blknr);
	uint32_t cnt = be32toh(anp->an_clstrsz);

	if (ctx->ctx_bn >= ctx->ctx_blkoff &&
	    ctx->ctx_bn < ctx->ctx_blkoff + cnt) {
		ctx->ctx_resblk = blk + (ctx->ctx_bn - ctx->ctx_blkoff);
		ctx->ctx_nblks = cnt - (ctx->ctx_resblk - blk);
		return false;
	}
	ctx->ctx_blkoff += ctx->ctx_nblks;

	return true;
}

static int
amigapfs_bmap(void *v)
{
	struct vop_bmap_args /* {
		struct vnode *a_vp;
		daddr_t a_bn;
		struct vnode **a_vpp;
		daddr_t *a_bnp;
		int *a_runp;
	} */ *ap = v;

	struct vnode *vp = ap->a_vp;
	struct pfs_node *pn = vp->v_data;
	struct pfs_mount *pmp = vp->v_mount->mnt_data;
	int error = 0;

	if (ap->a_vpp != NULL) {
		*ap->a_vpp = pmp->pm_devvp;
	}
	if (ap->a_bnp == NULL) {
		return 0;
	}

	struct bmap_context ctx = {
		.ctx_resblk = -1,
		.ctx_nblks = 1,
	};

	/*
	 * Find the anode that describes the requested block
	 * range.
	 *
	 * N.B. data blocks are allocated in sector-size units
	 * on PFS, and that's what we have told the upper layers,
	 * so no scaling of the block number is needed.
	 *
	 * XXX We should implement a cache of the last-found
	 * anode, which would speed up sequential accesses
	 * considerably.
	 */
	error = amigapfs_anode_foreach(pmp, pn->pn_anode,
	    amigapfs_bmap_cb, &ctx);
	if (error) {
		if (error == ESRCH) {
			error = 0;
			KASSERT(ctx.ctx_resblk == -1);
		}
	}
	if (ctx.ctx_nblks > MAXBLKRUN) {
		ctx.ctx_nblks = MAXBLKRUN;
	}
	*ap->a_bnp = ctx.ctx_resblk;
	if (ap->a_runp != NULL) {
		*ap->a_runp = ctx.ctx_nblks - 1;
	}
	return error;
}

static int
amigapfs_print(void *v)
{
	return 0;	/* XXX */
}

struct readdir_context {
	struct vop_readdir_args *ctx_ap;
	struct dirent *ctx_dp;
	off_t ctx_offset;
	int ctx_ncookies;
	int ctx_cookieidx;
	off_t *ctx_cookies;
	off_t ctx_first_offset;
	ssize_t ctx_first_dirent_offset;
	uint32_t ctx_first_dirblk_anode;
	int ctx_error;
};

/*
 * We have to fake the "." and ".." entries, so that means we need
 * to fudge (and un-fudge) the offsets of everything else.
 */
#define	DIROFF_DOT		0
#define	DIROFF_DOTDOT		1
#define	DIROFF_FUDGE		2

static int
amigapfs_readdir_uiomove(struct readdir_context *ctx)
{
	struct uio *uio = ctx->ctx_ap->a_uio;
	struct dirent *dp = ctx->ctx_dp;

	if (dp->d_reclen > uio->uio_resid) {
		/*
		 * We've exhausted the uio. This is an error
		 * if we haven't even managed a single entry
		 * on this go-around.
		 */
		return ctx->ctx_ncookies ? EJUSTRETURN : EINVAL;
	}
	return uiomove(dp, dp->d_reclen, uio);
}

static bool
amigapfs_readdir_entries_cb(struct pfs_mount *pmp, uint32_t dirblk_anode,
    struct pfs_dirblock *db, struct pfs_dirent *de,
    struct pfs_dirent_extra *dee, void *v)
{
	struct readdir_context *ctx = v;
	struct uio *uio = ctx->ctx_ap->a_uio;

	if (ctx->ctx_offset < uio->uio_offset) {
		ctx->ctx_offset += de->de_next;
		return true;
	}

	/* Offset has to land exactly on an entry. */
	if (uio->uio_offset != ctx->ctx_offset) {
		ctx->ctx_error = EINVAL;
		return false;
	}

	struct dirent *dp = ctx->ctx_dp;
	memset(dp, 0, sizeof(*dp));

	dp->d_fileno = amigapfs_make_fileid(pmp, dirblk_anode, db, de);
	switch (de->de_type) {
	case PFS_ST_LINKFILE:
	case PFS_ST_FILE:
		dp->d_type = DT_REG;
		break;

	case PFS_ST_USERDIR:
	case PFS_ST_LINKDIR:
		dp->d_type = DT_DIR;
		break;

	case PFS_ST_SOFTLINK:
		dp->d_type = DT_LNK;
		break;

	default:
		dp->d_type = DT_UNKNOWN;
		break;
	}

	KASSERT(de->de_bcpl_name < sizeof(dp->d_name));
	(void) amigapfs_bcpl_to_cstr(PFS_DIRENT_BCPL_NAME(de),
	    dp->d_name, sizeof(dp->d_name));
	dp->d_namlen = de->de_bcpl_name;
	dp->d_reclen = _DIRENT_SIZE(dp);

	ctx->ctx_error = amigapfs_readdir_uiomove(ctx);
	if (ctx->ctx_error) {
		return false;
	}

	if (ctx->ctx_ncookies == 0) {
		/*
		 * First entry being being returned for this call.
		 * Remember the dirblk and offset of this first
		 * entry so that we can start here if we need to
		 * compute the cookies.
		 */
		ctx->ctx_first_offset = ctx->ctx_offset + DIROFF_FUDGE;
		ctx->ctx_first_dirblk_anode = dirblk_anode;
		ctx->ctx_first_dirent_offset =
		    amigapfs_dirent_offset(pmp, db, de);
		KASSERT(ctx->ctx_first_dirent_offset >= 0);
	}

	ctx->ctx_ncookies++;
	ctx->ctx_offset += de->de_next;
	uio->uio_offset = ctx->ctx_offset;

	return true;
}
static bool
amigapfs_readdir_cookies_cb(struct pfs_mount *pmp, uint32_t dirblk_anode,
    struct pfs_dirblock *db, struct pfs_dirent *de,
    struct pfs_dirent_extra *dee, void *v)
{
	struct readdir_context *ctx = v;

	/*
	 * Check to see if they're still looking for our starting
	 * dir entry.
	 */
	if (ctx->ctx_first_dirblk_anode != 0) {
		/*
		 * We start on the target dirblk, so if we are not
		 * still looking at that dirblk it means we passed
		 * it without finding our target direntry.  If that
		 * happens, break out now so that the caller can
		 * report that something went wrong.
		 */
		if (ctx->ctx_first_dirblk_anode != dirblk_anode) {
			return false;
		}

		ssize_t dirent_offset = amigapfs_dirent_offset(pmp, db, de);
		KASSERT(dirent_offset >= 0);
		if (ctx->ctx_first_dirent_offset != dirent_offset) {
			/* Haven't found the target entry yet. */
			return true;
		}

		/*
		 * Target entry found!  We can now start computing cookies.
		 * ctx_offset is the overall directory offset we will
		 * start computing the cookies from and we will advance it
		 * for each entry.
		 */
		ctx->ctx_first_dirblk_anode = 0;
	}

	/* ctx_offset already accounts for fudge in this case */
	KASSERT(ctx->ctx_cookieidx < ctx->ctx_ncookies);
	ctx->ctx_offset += de->de_next;
	ctx->ctx_cookies[ctx->ctx_cookieidx++] = ctx->ctx_offset;
	return ctx->ctx_cookieidx < ctx->ctx_ncookies;
}

static int
amigapfs_readdir(void *v)
{
	struct vop_readdir_args /* {
		struct vnode *a_vp;
		struct uio *a_uio;
		kauth_cred_t a_cred;
		int *a_eofflag;
		off_t **a_cookies;
		int *a_ncookies;
	} */ *ap = v;

	struct vnode *vp = ap->a_vp;
	struct pfs_node *pn = vp->v_data;
	struct pfs_mount *pmp = vp->v_mount->mnt_data;
	struct uio *uio = ap->a_uio;
	off_t newoff;
	int error;

	if (vp->v_type != VDIR) {
		return ENOTDIR;
	}

	if (uio->uio_offset < 0) {
		return EINVAL;
	}

	struct readdir_context ctx = {
		.ctx_ap = ap,
	};
	ctx.ctx_dp = kmem_zalloc(sizeof(*ctx.ctx_dp), KM_SLEEP);

	while (uio->uio_offset < DIROFF_FUDGE) {
		switch (uio->uio_offset) {
		case DIROFF_DOT:
			ctx.ctx_dp->d_fileno = pn->pn_fileid;
			ctx.ctx_dp->d_namlen = 1;
			strlcpy(ctx.ctx_dp->d_name, ".",
				sizeof(ctx.ctx_dp->d_name));
			break;

		case DIROFF_DOTDOT:
			ctx.ctx_dp->d_fileno = pn->pn_parentid;
			ctx.ctx_dp->d_namlen = 2;
			strlcpy(ctx.ctx_dp->d_name, "..",
				sizeof(ctx.ctx_dp->d_name));
			break;

		default:
			panic("%s: this fudge has nuts!", __func__);
		}
		ctx.ctx_dp->d_type = DT_DIR;
		ctx.ctx_dp->d_reclen = _DIRENT_SIZE(ctx.ctx_dp);
		newoff = uio->uio_offset + 1;
		error = amigapfs_readdir_uiomove(&ctx);
		if (error) {
			return error;
		}
		if (ctx.ctx_ncookies == 0) {
			ctx.ctx_first_offset = newoff - 1;
		}
		ctx.ctx_ncookies++;
		uio->uio_offset = newoff;
	}

	KASSERT(uio->uio_offset >= DIROFF_FUDGE);
	uio->uio_offset -= DIROFF_FUDGE;
	error = amigapfs_dirent_foreach(pmp,
	    pn->pn_anode, amigapfs_readdir_entries_cb, &ctx, false);
	uio->uio_offset += DIROFF_FUDGE;
	if (error == 0) {
		error = ctx.ctx_error;
		if (error == 0) {
			/*
			 * Callback uses return value of 0 to indicate
			 * that the enumeration completed successfully.
			 */
			if (ap->a_eofflag != NULL) {
				*ap->a_eofflag = 1;
			}
		} else if (error == EJUSTRETURN) {
			/*
			 * Callback uses this return value to indicate
			 * that the uio was exhausted before reaching
			 * the end of the directory.
			 */
			error = 0;
		}
	}

	if (error == 0 && ap->a_cookies != NULL && ctx.ctx_ncookies != 0) {
		/*
		 * Caller wants cookies.  Now that we know how many,
		 * allocate the store and go back and compute them.
		 */
		ctx.ctx_offset = ctx.ctx_first_offset;
		ctx.ctx_cookies = malloc(sizeof(off_t) * ctx.ctx_ncookies,
		    M_TEMP, M_WAITOK | M_ZERO);
		ctx.ctx_cookieidx = 0;
		while (ctx.ctx_offset < DIROFF_FUDGE &&
		       ctx.ctx_cookieidx < ctx.ctx_ncookies) {
			ctx.ctx_cookies[ctx.ctx_cookieidx++] =
			    ++ctx.ctx_offset;
		}
		if (ctx.ctx_cookieidx < ctx.ctx_ncookies) {
			error = amigapfs_dirent_foreach(pmp,
			    ctx.ctx_first_dirblk_anode,
			    amigapfs_readdir_cookies_cb, &ctx, false);
		}
		if (error == 0) {
			/*
			 * If we didn't get all the cookies that we
			 * were looking for, then something went
			 * wrong.
			 */
			if (ctx.ctx_cookieidx == ctx.ctx_ncookies) {
				*ap->a_cookies = ctx.ctx_cookies;
				*ap->a_ncookies = ctx.ctx_ncookies;
			} else {
				free(ctx.ctx_cookies, M_TEMP);
				error = EIO;
			}
		}
	}

	kmem_free(ctx.ctx_dp, sizeof(*ctx.ctx_dp));

	return error;
}

static int
amigapfs_check_possible(struct vnode *vp, struct pfs_node *pn,
    accmode_t accmode)
{
	/* No writes on anything here, bub! */
	if (accmode & VWRITE) {
		return EROFS;
	}

	return 0;
}

static int
amigapfs_check_permitted(struct vnode *vp, struct pfs_node *pn,
    accmode_t accmode, kauth_cred_t cred)
{
	return kauth_authorize_vnode(cred,
	    KAUTH_ACCESS_ACTION(accmode, vp->v_type, pn->pn_mode),
	    vp, NULL,
	    genfs_can_access(vp, cred, pn->pn_uid, pn->pn_gid,
			     pn->pn_mode, NULL, accmode));
}

static int
amigapfs_access(void *v)
{
	struct vop_access_args /* {
		struct vnode *a_vp;
		accmode_t  a_accmode;
		kauth_cred_t a_cred;
	} */ *ap = v;

	struct vnode *vp = ap->a_vp;
	struct pfs_node *pn = vp->v_data;
	int error;

	error = amigapfs_check_possible(vp, pn, ap->a_accmode);
	if (error == 0) {
		error = amigapfs_check_permitted(vp, pn, ap->a_accmode,
		    ap->a_cred);
	}
	return error;
}

static int
amigapfs_readlink(void *v)
{
	struct vop_readlink_args /* {
		struct vnode *a_vp;
		struct uio *a_uio;
		kauth_cred_t a_cred;
	} */ *ap = v;

	struct vnode *vp = ap->a_vp;
	struct pfs_node *pn = vp->v_data;

	return uiomove(pn->pn_symlink, strlen(pn->pn_symlink), ap->a_uio);
}

static int
amigapfs_inactive(void *v)
{
	struct vop_inactive_v2_args /* {
		struct vnode *a_vp;
		bool *a_recycle;
	} */ *ap = v;

	/*
	 * No need to check for open-unlinked files here because ...
	 * we're read-only!  Don't mark for immediate reclaim; there's
	 * no shame in actually using the vnode cache!
	 */
	*ap->a_recycle = false;

	return 0;
}

static int
amigapfs_reclaim(void *v)
{
	struct vop_reclaim_v2_args /* {
		struct vnode *a_vp;
	} */ *ap = v;

	struct vnode *vp = ap->a_vp;
	struct pfs_node *pn = vp->v_data;

	VOP_UNLOCK(vp);

	if (vp->v_type == VLNK && pn->pn_symlink != NULL) {
		kmem_strfree(pn->pn_symlink);
	}
	genfs_node_destroy(vp);
	mutex_enter(vp->v_interlock);
	vp->v_data = NULL;
	mutex_exit(vp->v_interlock);
	amigapfs_node_free(pn);

	return 0;
}

static int
amigapfs_pathconf(void *v)
{
	struct vop_pathconf_args /* {
		struct vnode *a_vp;
		int a_name;
		register_t *a_retval;
	} */ *ap = v;
	int error = 0;

	switch (ap->a_name) {
	case _PC_LINK_MAX:
		*ap->a_retval = LINK_MAX;
		break;

	case _PC_NAME_MAX:
		*ap->a_retval = ap->a_vp->v_mount->mnt_stat.f_namemax;
		break;

	case _PC_PATH_MAX:
		*ap->a_retval = PATH_MAX;
		break;

	case _PC_CHOWN_RESTRICTED:
		*ap->a_retval = 1;
		break;

	case _PC_NO_TRUNC:
		*ap->a_retval = 1;
		break;

	case _PC_SYNC_IO:
		*ap->a_retval = 1;
		break;

	case _PC_FILESIZEBITS:
		*ap->a_retval = 32;
		break;

	default:
		error = genfs_pathconf(ap);
		break;
	}

	return error;
}

struct lookup_context {
	struct componentname *ctx_cnp;
	uint64_t ctx_fileid;
	int ctx_error;
};

static bool
amigapfs_lookup_cb(struct pfs_mount *pmp, uint32_t dirblk_anode,
    struct pfs_dirblock *db, struct pfs_dirent *de,
    struct pfs_dirent_extra *dee, void *v)
{
	struct lookup_context *ctx = v;

	if (amigapfs_bcpl_name_match(PFS_DIRENT_BCPL_NAME(de),
				     ctx->ctx_cnp->cn_nameptr,
				     ctx->ctx_cnp->cn_namelen)) {
		ctx->ctx_fileid =
		    amigapfs_make_fileid(pmp, dirblk_anode, db, de);
		ctx->ctx_error = 0;
		return false;
	}
	return true;
}

static int
amigapfs_lookup(void *v)
{
	struct vop_lookup_v2_args /* {
		struct vnode *a_dvp;
		struct vnode **a_vpp;
		struct componentname *a_cnp;
	} */ *ap = v;

	struct componentname *cnp = ap->a_cnp;
	struct vnode **vpp = ap->a_vpp;
	struct vnode *dvp = ap->a_dvp;
	struct pfs_mount *pmp = dvp->v_mount->mnt_data;
	struct pfs_node *dpn = dvp->v_data;
	struct vnode *found_vp;
	bool last_cn_p = !!(cnp->cn_flags & ISLASTCN);
	bool dotdot_p = !!(cnp->cn_flags & ISDOTDOT);
	struct lookup_context ctx = {
		.ctx_cnp = cnp,
		.ctx_error = ENOENT,
	};
	int error;

	*vpp = NULLVP;

	/*
	 * Check searchability in the directory.
	 */
	error = VOP_ACCESS(dvp, VEXEC, cnp->cn_cred);
	if (error) {
		return error;
	}

	switch (cnp->cn_nameiop) {
	case DELETE:
	case RENAME:
		if (last_cn_p) {
			return EROFS;
		}
		break;
	default:
		break;
	}

	/* Check the name cache. */
	if (cache_lookup(dvp, cnp->cn_nameptr, cnp->cn_namelen,
			 cnp->cn_nameiop, cnp->cn_flags, NULL, &found_vp)) {
		*vpp = found_vp;
		return found_vp == NULLVP ? ENOENT : 0;
	}

	if (cnp->cn_namelen == 1 && cnp->cn_nameptr[0] == '.') {
		found_vp = dvp;
		goto found;
	}

	if (dotdot_p) {
		if (dvp->v_vflag & VV_ROOT) {
			found_vp = dvp;
			goto found;
		}
		ctx.ctx_fileid = dpn->pn_parentid;
		goto found_fileid;
	}

	/*
	 * Enumerate the directory looking for the target entry.
	 *
	 * If we find a hard link entry, those will be resolved
	 * in vget.
	 */
	error = amigapfs_dirent_foreach(pmp, dpn->pn_anode,
	    amigapfs_lookup_cb, &ctx, false);
	if (error == 0) {
		error = ctx.ctx_error;
		if (error == ENOENT) {
			/* Insert a negative entry. */
			cache_enter(dvp, NULLVP, cnp->cn_nameptr,
				    cnp->cn_namelen, cnp->cn_flags);
		}
	}
	if (error) {
		return error;
	}

 found_fileid:
	KASSERT(ctx.ctx_fileid != 0);
	if (dotdot_p) {
		VOP_UNLOCK(dvp); /* preserve reference count. (not vput) */
	}
	error = VFS_VGET(dvp->v_mount, (ino_t)ctx.ctx_fileid,
	    LK_EXCLUSIVE, &found_vp);
	if (dotdot_p) {
		vn_lock(dvp, LK_EXCLUSIVE | LK_RETRY);
	}
	if (error) {
		return error;
	}

 found:
	if (found_vp == dvp) {
		vref(dvp);
	}
	if (found_vp != dvp) {
		VOP_UNLOCK(found_vp);
	}
	cache_enter(dvp, found_vp, cnp->cn_nameptr, cnp->cn_namelen,
		    cnp->cn_flags);
	*vpp = found_vp;

	return 0;
}

const struct vnodeopv_entry_desc amigapfs_vnodeop_entries[] = {
	{ &vop_default_desc, vn_default_error },
	{ &vop_parsepath_desc, genfs_parsepath },	/* parsepath */
	{ &vop_lookup_desc, amigapfs_lookup },		/* lookup */
	{ &vop_create_desc, genfs_eopnotsupp },		/* create */
	{ &vop_mknod_desc, genfs_eopnotsupp },		/* mknod */
	{ &vop_open_desc, genfs_nullop },		/* open */
	{ &vop_close_desc, genfs_nullop },		/* close */
	{ &vop_access_desc, amigapfs_access },		/* access */
	{ &vop_accessx_desc, genfs_accessx },		/* accessx */
	{ &vop_getattr_desc, amigapfs_getattr },	/* getattr */
	{ &vop_setattr_desc, genfs_eopnotsupp },	/* setattr */
	{ &vop_read_desc, amigapfs_read },		/* read */
	{ &vop_write_desc, amigapfs_write },		/* write */
	{ &vop_fallocate_desc, genfs_eopnotsupp },	/* fallocate */
	{ &vop_fdiscard_desc, genfs_eopnotsupp },	/* fdiscard */
	{ &vop_fcntl_desc, genfs_fcntl },		/* fcntl */
	{ &vop_ioctl_desc, genfs_enoioctl },		/* ioctl */
	{ &vop_poll_desc, genfs_poll },			/* poll */
	{ &vop_kqfilter_desc, genfs_kqfilter },		/* kqfilter */
	{ &vop_revoke_desc, genfs_revoke },		/* revoke */
	{ &vop_mmap_desc, genfs_mmap },			/* mmap */
	{ &vop_fsync_desc, genfs_nullop },		/* fsync */
	{ &vop_seek_desc, genfs_seek },			/* seek */
	{ &vop_remove_desc, genfs_eopnotsupp },		/* remove */
	{ &vop_link_desc, genfs_erofs_link },		/* link */
	{ &vop_rename_desc, genfs_eopnotsupp },		/* rename */
	{ &vop_mkdir_desc, genfs_eopnotsupp },		/* mkdir */
	{ &vop_rmdir_desc, genfs_eopnotsupp },		/* rmdir */
	{ &vop_symlink_desc, genfs_erofs_symlink },	/* symlink */
	{ &vop_readdir_desc, amigapfs_readdir },	/* readdir */
	{ &vop_readlink_desc, amigapfs_readlink },	/* readlink */
	{ &vop_abortop_desc, genfs_abortop },		/* abortop */
	{ &vop_inactive_desc, amigapfs_inactive },	/* inactive */
	{ &vop_reclaim_desc, amigapfs_reclaim },	/* reclaim */
	{ &vop_lock_desc, genfs_lock },			/* lock */
	{ &vop_unlock_desc, genfs_unlock },		/* unlock */
	{ &vop_bmap_desc, amigapfs_bmap },		/* bmap */
	{ &vop_strategy_desc, amigapfs_strategy },	/* strategy */
	{ &vop_print_desc, amigapfs_print },		/* print */
	{ &vop_islocked_desc, genfs_islocked },		/* islocked */
	{ &vop_pathconf_desc, amigapfs_pathconf },	/* pathconf */
	{ &vop_advlock_desc, genfs_einval },		/* advlock */
	{ &vop_bwrite_desc, genfs_eopnotsupp },		/* bwrite */
	{ &vop_getpages_desc, genfs_getpages },		/* getpages */
	{ &vop_putpages_desc, genfs_putpages },		/* putpages */
	{ NULL, NULL }
};

int (**amigapfs_vnodeop_p)(void *);

const struct vnodeopv_desc amigapfs_vnodeop_opv_desc =
	{ &amigapfs_vnodeop_p, amigapfs_vnodeop_entries };
