/*      $NetBSD: amigapfs_vfsops.c,v 1.2 2026/12/20 18:06:05 thorpej Exp $        */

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
__KERNEL_RCSID(0, "$NetBSD: amigapfs_vfsops.c,v 1.2 2026/12/20 18:06:05 thorpej Exp $");

#include <sys/param.h>
#include <sys/conf.h>
#include <sys/disk.h>
#include <sys/fcntl.h>
#include <sys/kmem.h>
#include <sys/module.h>
#include <sys/mount.h>
#include <sys/pool.h>
#include <sys/vnode.h>

#include <miscfs/genfs/genfs.h>
#include <miscfs/specfs/specdev.h>

#include <fs/amigapfs/amigapfs.h>

MODULE(MODULE_CLASS_VFS, amigapfs, NULL);

static const struct genfs_ops amigapfs_genfsops = {
	.gop_size = genfs_size,
};

extern int (**amigapfs_vnodeop_p)(void *);

static int
amigapfs_mountfs(struct mount *mp, struct pfs_mount *pmp, struct lwp *l)
{
	struct vnode *devvp = pmp->pm_devvp;
	struct vnode *rvp;
	uint64_t numsecs;
	unsigned int secsize;
	int error;

	error = vinvalbuf(devvp, V_SAVE, l->l_cred, l, 0, 0);
	if (error) {
		return error;
	}

	vn_lock(devvp, LK_EXCLUSIVE | LK_RETRY);
	error = VOP_OPEN(devvp, FREAD, NOCRED);
	if (error) {
		VOP_UNLOCK(devvp);
		return error;
	}

	error = getdisksize(devvp, &numsecs, &secsize);
	if (error) {
		goto fail_locked;
	}

	/* We only support 512-byte disks as of now. */
	if (secsize != DEV_BSIZE) {
		error = EINVAL;
		goto fail_locked;
	}
	VOP_UNLOCK(devvp);


	/* Load the rootblock. */
	error = amigapfs_load_rootblock(pmp);
	if (error) {
		goto fail;
	}

	mp->mnt_stat.f_fsidx.__fsid_val[0] = (long)devvp->v_rdev;
	mp->mnt_stat.f_fsidx.__fsid_val[1] = makefstype("amigapfs");
	mp->mnt_stat.f_fsid = mp->mnt_stat.f_fsidx.__fsid_val[0];
	mp->mnt_stat.f_namemax = pmp->pm_long_names_p ?
	    PFS_MAXNAMELEN_LONG : PFS_MAXNAMELEN;
	mp->mnt_fs_bshift = DEV_BSHIFT;	/* files in DEV_BSIZE units */
	mp->mnt_dev_bshift = DEV_BSHIFT;
	mp->mnt_flag |= MNT_LOCAL;

	/*
	 * Get the root vnode to make sure we can do that, at least.
	 */
	error = VFS_ROOT(mp, LK_EXCLUSIVE, &rvp);
	if (error) {
		goto fail;
	}
	vput(rvp);

	return 0;

 fail:
	vn_lock(devvp, LK_EXCLUSIVE | LK_RETRY);
 fail_locked:
	(void) VOP_CLOSE(devvp, FREAD, NOCRED);
	VOP_UNLOCK(devvp);
	return error;
}

static int
amigapfs_mount(struct mount *mp, const char *path, void *data, size_t *data_len)
{
	struct lwp *l = curlwp;
	struct vnode *devvp = NULL;
	struct amigapfs_args *args = data;
	struct pfs_mount *pmp = NULL;
	int error;
	mode_t accessmode;

	if (args == NULL || *data_len < sizeof(*args)) {
		return EINVAL;
	}

	if (mp->mnt_flag & MNT_GETARGS) {
		pmp = mp->mnt_data;
		if (pmp == NULL) {
			return EIO;
		}
		args->flags = pmp->pm_mountflags;
		args->uid = pmp->pm_uid;
		args->gid = pmp->pm_gid;
		args->mask = pmp->pm_mode_mask;
		args->fspec = NULL;
		*data_len = sizeof(*args);
		return 0;
	}

	if ((mp->mnt_flag & MNT_RDONLY) == 0) {
		return EROFS;
	}

	if ((mp->mnt_flag & MNT_UPDATE) != 0 && args->fspec == NULL) {
		return EOPNOTSUPP;
	}

	/*
	 * Not an update, or updating the name: look up the name and
	 * verify that it refers to a sensible block device.
	 */
	error = namei_simple_user(args->fspec, NSM_FOLLOW_NOEMULROOT, &devvp);
	if (error) {
		return error;
	}

	if (devvp->v_type != VBLK) {
		error = ENOTBLK;
		goto out;
	}
	if (bdevsw_lookup(devvp->v_rdev) == NULL) {
		error = ENXIO;
		goto out;
	}

	/*
	 * If mount by non-root, then verify that user has necessary
	 * permissions on the device.
	 */
	accessmode = VREAD;
	if ((mp->mnt_flag & MNT_RDONLY) == 0) {
		accessmode |= VWRITE;
	}
	vn_lock(devvp, LK_EXCLUSIVE | LK_RETRY);
	error = kauth_authorize_system(l->l_cred, KAUTH_SYSTEM_MOUNT,
	    KAUTH_REQ_SYSTEM_MOUNT_DEVICE, mp, devvp, KAUTH_ARG(accessmode));
	VOP_UNLOCK(devvp);
	if (error) {
		goto out;
	}

	/* MNT_UPDATE? */

	pmp = mp->mnt_data = kmem_zalloc(sizeof(*pmp), KM_SLEEP);
	pmp->pm_devvp = devvp;

	pmp->pm_mountflags = args->flags;
	pmp->pm_uid =
	    (pmp->pm_mountflags & AMIGAPFS_F_UID) ? args->uid
						  : AMIGAPFS_UID_DEFAULT;
	pmp->pm_gid =
	    (pmp->pm_mountflags & AMIGAPFS_F_GID) ? args->gid
						  : AMIGAPFS_GID_DEFAULT;
	pmp->pm_mode_mask =
	    (pmp->pm_mountflags & AMIGAPFS_F_MASK) ? (args->mask & 0777)
						   : AMIGAPFS_MASK_DEFAULT;

	error = amigapfs_mountfs(mp, pmp, l);
	if (error) {
		goto out;
	}
	error = set_statvfs_info(path, UIO_USERSPACE, args->fspec,
	    UIO_USERSPACE, mp->mnt_op->vfs_name, mp, l);
 out:
	if (error) {
		if (devvp != NULL) {
			vrele(devvp);
		}
		if (pmp != NULL) {
			kmem_free(pmp, sizeof(*pmp));
		}
		mp->mnt_data = NULL;
	}
	return error;
}

static int
amigapfs_start(struct mount *mp, int flags)
{
	return 0;
}

static int
amigapfs_unmount(struct mount *mp, int mntflags)
{
	struct pfs_mount *pmp = mp->mnt_data;
	int error, flags = 0;

	if (mntflags & MNT_FORCE) {
		flags |= FORCECLOSE;
	}
	error = vflush(mp, NULLVP, flags);
	if (error) {
		return error;
	}
	if (pmp->pm_devvp->v_type != VBAD) {
		spec_node_setmountedfs(pmp->pm_devvp, NULL);
	}
	vn_lock(pmp->pm_devvp, LK_EXCLUSIVE | LK_RETRY);
	error = VOP_CLOSE(pmp->pm_devvp, FREAD, NOCRED);
	vput(pmp->pm_devvp);
	kmem_free(pmp, sizeof(*pmp));
	mp->mnt_data = NULL;
	mp->mnt_flag &= ~MNT_LOCAL;

	return error;
}

static int
amigapfs_root(struct mount *mp, int lktype, struct vnode **vpp)
{
	struct vnode *nvp;
	int error;

	error = VFS_VGET(mp, AMIGAPFS_ROOTINO, lktype, &nvp);
	if (error) {
		return error;
	}
	*vpp = nvp;
	return 0;
}

static int
amigapfs_statvfs(struct mount *mp, struct statvfs *sbp)
{
	struct pfs_mount *pmp = mp->mnt_data;

	sbp->f_bsize = DEV_BSIZE;
	sbp->f_frsize = DEV_BSIZE;
	sbp->f_iosize = DEV_BSIZE;
	sbp->f_blocks = pmp->pm_nblks;
	sbp->f_bfree = pmp->pm_free_dblks;
	sbp->f_bavail = pmp->pm_free_dblks;
	sbp->f_bresvd = (pmp->pm_last_mblk - pmp->pm_first_mblk) + 1;
	sbp->f_files = 0;
	sbp->f_ffree = 0;
	sbp->f_favail = 0;
	sbp->f_fresvd = 0;
	copy_statvfs_info(sbp, mp);

	return 0;
}

struct hardlink_context {
	uint64_t ctx_resolved_fileid;
	uint32_t ctx_anode;
	uint32_t ctx_offset;
	uint32_t ctx_canon_anode;
	int ctx_error;
};

static bool
amigapfs_lookup_hardlink_cb(struct pfs_mount *pmp, uint32_t dirblk_anode,
    struct pfs_dirblock *db, struct pfs_dirent *de,
    struct pfs_dirent_extra *dee, void *v)
{
	struct hardlink_context *ctx = v;
	ssize_t dirent_offset;

	/* We require extra fields. */
	if (dee == NULL) {
		return true;
	}

	KASSERT(dirblk_anode == ctx->ctx_anode);
	dirent_offset = amigapfs_dirent_offset(pmp, db, de);
	KASSERT(dirent_offset >= 0);

	if ((ssize_t)ctx->ctx_offset != dirent_offset) {
		return true;
	}

	if (de->de_type != PFS_ST_LINKFILE &&
	    de->de_type != PFS_ST_LINKDIR) {
		return true;
	}

	ctx->ctx_anode = be32toh(de->de_anode);
	ctx->ctx_canon_anode = be32toh(dee->dee_link);
	ctx->ctx_error = 0;
	return false;
}

static bool
amigapfs_resolve_hardlink_cb(struct pfs_mount *pmp, uint32_t dirblk_anode,
    struct pfs_dirblock *db, struct pfs_dirent *de,
    struct pfs_dirent_extra *dee, void *v)
{
	struct hardlink_context *ctx = v;

	if (be32toh(de->de_anode) != ctx->ctx_canon_anode) {
		return true;
	}

	/* Links can't point to links. */
	if (de->de_type == PFS_ST_LINKFILE ||
	    de->de_type == PFS_ST_LINKDIR) {
		ctx->ctx_error = EMLINK;
		return false;
	}

	ctx->ctx_resolved_fileid =
	    amigapfs_make_fileid(pmp, dirblk_anode, db, de);
	ctx->ctx_error = 0;
	return false;
}

static int
amigapfs_resolve_hardlink(struct pfs_mount *pmp, uint64_t *fileidp)
{
	struct pfs_anode link_anode;
	struct hardlink_context ctx = {
		.ctx_error = ENOENT,
	};
	int error;

	/*
	 * Look up the hard link object and extract the "link anode"
	 * and the canonical anode.
	 */
	amigapfs_parse_fileid(*fileidp, &ctx.ctx_anode, &ctx.ctx_offset);
	error = amigapfs_dirent_foreach(pmp, ctx.ctx_anode,
	    amigapfs_lookup_hardlink_cb, &ctx, true);
	if (error == 0) {
		error = ctx.ctx_error;
	}
	if (error) {
		return error;
	}

	/*
	 * ctx_anode now contains the anode number of the "like anode".
	 * Get that anode and extract the directory anode numnber.
	 */
	error = amigapfs_anode_get(pmp, ctx.ctx_anode, &link_anode);
	if (error) {
		return error;
	}

	/*
	 * Now enumerate the directory and compute the file ID for
	 * the canonical object.
	 */
	ctx.ctx_error = ENOENT;
	error = amigapfs_dirent_foreach(pmp, be32toh(link_anode.an_clstrsz),
	    amigapfs_resolve_hardlink_cb, &ctx, false);
	if (error == 0) {
		error = ctx.ctx_error;
	}
	if (error == 0) {
		*fileidp = ctx.ctx_resolved_fileid;
	}

	return error;
}

static int
amigapfs_vget(struct mount *mp, ino_t ino, int lktype, struct vnode **vpp)
{
	uint64_t key;
	struct vnode *vp;
	int error;

	*vpp = NULL;

	/*
	 * Hard links are a little funky.  We can have hard links to
	 * files *and* directories.
	 *
	 * It works like this:
	 *
	 * - The anode number in the direntry for a LINK points to a
	 *   "link anode".  The clstrsz field in this link anode is
	 *   actually the anode number of the directory containing
	 *   the canonical entry.
	 *
	 * - The direntry extension for a LINK contains a "link" field
	 *   that contains the anode number of the canonical entry,
	 *   thus allowing us to match them up.
	 *
	 * By having the extra "link anode", it allows any number of
	 * hard links to refer to another object in the same directory.
	 * Hard links cannot refer to another hard link object.
	 *
	 * We need to avoid instantiating vnodes for hard links, so
	 * amigapfs_loadvnode() returns EFTYPE when it encounters
	 * a hard link object, which vcache_get() in turn returns to
	 * us.  When we see this, we go off and resolve the hard link
	 * to the canonical object, and then re-do the vcache_get()
	 * (and amigapfs_loadvnode()) dance.
	 *
	 * The upshot of this is that we can end up returning an
	 * object with a different file ID than what we were asked
	 * to look up.  But this should only happen via the lookup
	 * path; any file ID that we expose to the outside world
	 * will refer to a non-LINK object.
	 */

	key = ino;
	error = vcache_get(mp, &key, sizeof(key), &vp);
	if (__predict_false(error == EFTYPE)) {
		struct pfs_mount *pmp = mp->mnt_data;
		error = amigapfs_resolve_hardlink(pmp, &key);
		if (error == 0) {
			error = vcache_get(mp, &key, sizeof(key), &vp);
		} else if (error == ESRCH) {
			error = ENOENT;
		}
	}
	if (error) {
		return error;
	}
	error = vn_lock(vp, lktype);
	if (error) {
		vrele(vp);
		return error;
	}
	*vpp = vp;
	return 0;
}

struct symlink_context {
	char *ctx_rawbuf;	/* input */
	size_t ctx_rawbuflen;

	char *ctx_base;		/* output */
	char *ctx_cursor;

	int ctx_error;
};

static void
symlink_putchar(struct symlink_context *ctx, char c)
{
	if (ctx->ctx_base != NULL) {
		*ctx->ctx_cursor = c;
	}
	ctx->ctx_cursor++;
}

static void
symlink_putstr(struct symlink_context *ctx, const char *cp)
{
	while (*cp != '\0') {
		symlink_putchar(ctx, *cp++);
	}
}

static size_t
amigapfs_softlink_to_unix(struct symlink_context *ctx)
{
	/* We have ensured NUL-termination. */
	char *cp = ctx->ctx_rawbuf;

	/*
	 * Symlinks are translated as follows:
	 *
	 * - Leading ":" is translated to "/".
	 *
	 * - Leading "/"s are translated to "../", like so:
	 *
	 *	"/foo" -> "../foo"
	 *	"///bar -> "../../../bar"
	 *
	 * - Two or more adjance slashes become "/../", i.e.
	 *
	 *	"foo//bar" -> "foo/../bar"
	 *	"foo///bar" -> "foo/../../bar"
	 *
	 * - Assigned names followed by a ":" are translated like so:
	 *
	 *	"Workbench:S" -> "/Workbench/S"
	 *	"Work:Games/Lemmings" -> "/Work/Games/Lemmings"
	 *
	 * ":" are only allowed once and as in the first and last cases.
	 */

	/*
	 * Check for the two special cases at the beginning of the
	 * symlink.
	 */
	if (*cp == ':') {
		symlink_putchar(ctx, '/');
		cp++;
	} else if (*cp == '/') {
		do {
			symlink_putstr(ctx, "../");
			cp++;
		} while (*cp == '/');
	} else {
		/*
		 * Look for pattern "foo:some/path".  If we find a
		 * ":" before a "/", then we make the substitution
		 * so it looks like "/foo/some/path".
		 *
		 * N.B. "foo:/bar" is not a valid path name in
		 * AmigaOS, so if we encounter that particular
		 * bogus pattern, we intentionally do not
		 * translate it.
		 */
		for (char *scp = cp; *scp != '/' && *scp != '\0'; scp++) {
			if (scp[0] == ':' && scp[1] != '/') {
				symlink_putchar(ctx, '/');
				scp[0] = '/';
				break;
			}
		}
	}

	bool slash = false;
	while (*cp != '\0') {
		if (*cp == '/') {
			if (slash) {
				symlink_putstr(ctx, "../");
			} else {
				symlink_putchar(ctx, '/');
				slash = true;
			}
		} else {
			symlink_putchar(ctx, *cp);
			slash = false;
		}
		cp++;
	}
	symlink_putchar(ctx, '\0');

	return (size_t)(ctx->ctx_cursor - ctx->ctx_base);
}

static char *
amigapfs_softlink_intern(struct pfs_mount *pmp, uint32_t anode_num,
    uint64_t fsize)
{
	/*
	 * Data for symbolic links lives in a regular data stream just
	 * like regular files.
	 *
	 * We process the symlink contents in three steps:
	 *
	 * - Allocate a temporary buffer and read in the raw
	 *   symlink contents.
	 *
	 * - Pass over the raw contents to compute the length of
	 *   the translated symlink, and allocate a buffer for
	 *   the translated copy.
	 *
	 * - Pass over the contents again, writing the translated
	 *   copy into the new buffer.
	 *
	 * We don't return an error.  Instead, if an error occurs, we
	 * simply have a zero-length symlink to nowhere.
	 *
	 * Got it?  Good!
	 */
	struct symlink_context ctx = { 0 };
	size_t translated_size;
	int error;

	/*
	 * Realistically speaking, we can only have a MAXPATHLEN-1 long
	 * symlink, and it can grow with the translation we apply later,
	 * so clamp the total size we read from disk to MAXPATHLEN bytes.
	 */
	if (fsize > MAXPATHLEN) {
		fsize = MAXPATHLEN;
	}

	/* Allocate one more byte than needed to ensure NUL termination. */
	ctx.ctx_rawbuflen = fsize + 1;
	ctx.ctx_rawbuf = kmem_zalloc(ctx.ctx_rawbuflen, KM_SLEEP);

	error = amigapfs_softlink_read(pmp, anode_num, ctx.ctx_rawbuf, fsize);
	if (error) {
		kmem_free(ctx.ctx_rawbuf, ctx.ctx_rawbuflen);
		return kmem_strdupsize("", NULL, KM_SLEEP);
	}

	translated_size = amigapfs_softlink_to_unix(&ctx);
	ctx.ctx_base = kmem_alloc(translated_size, KM_SLEEP);
	amigapfs_softlink_to_unix(&ctx);
	kmem_free(ctx.ctx_rawbuf, ctx.ctx_rawbuflen);

	return ctx.ctx_base;
}

static int
amigapfs_make_node(struct pfs_mount *pmp, struct vnode *vp,
    struct pfs_node *pn, uint32_t dirblk_anode, struct pfs_dirblock *db,
    struct pfs_dirent *de, struct pfs_dirent_extra *dee)
{
	mode_t mode;

	switch (de->de_type) {
	case PFS_ST_LINKFILE:
	case PFS_ST_LINKDIR:
		/*
		 * Don't instantiate vnodes for LINK objects.
		 * amigapfs_vget() will notices this error
		 * code, resolve the hard link to the canonical
		 * object, and try again.
		 */
		return EFTYPE;

	case PFS_ST_FILE:
		pn->pn_fsize = be32toh(de->de_fsize);
		vp->v_type = VREG;
		break;

	case PFS_ST_USERDIR:
		vp->v_type = VDIR;
		break;

	case PFS_ST_SOFTLINK:
		pn->pn_fsize = be32toh(de->de_fsize);
		vp->v_type = VLNK;
		break;

	default:
		return EINVAL;
	}

	pn->pn_anode = be32toh(de->de_anode);

	if (dee != NULL) {
		KASSERT(pmp->pm_dir_extended_p);
		if (pmp->pm_large_file_p && vp->v_type == VREG) {
			pn->pn_fsize |=
			    ((uint64_t)be16toh(dee->dee_fsizex)) << 32;
		}
		pn->pn_uid = be16toh(dee->dee_uid);
		pn->pn_gid = be16toh(dee->dee_gid);
		mode =
		    amigapfs_prot_to_unix(de->de_prot | be32toh(dee->dee_prot),
					  vp->v_type == VDIR);
	} else {
		pn->pn_uid = pmp->pm_uid;
		pn->pn_gid = pmp->pm_gid;
		mode = amigapfs_prot_to_unix(de->de_prot, vp->v_type == VDIR);
		/*
		 * Reflect the OWN field down into GRP and OTH, then
		 * modify with the mask set at mount time.
		 */
		mode |= (mode & 0700) >> 3;	/* GRP */
		mode |= (mode & 0700) >> 6;	/* OTH */
		mode &= pmp->pm_mode_mask;
	}
	pn->pn_mode = mode;
	amigapfs_time_to_unix(&pn->pn_mtime, &de->de_mtime);

	return 0;
}

struct vget_context {
	struct vnode *ctx_vp;
	struct pfs_node *ctx_pn;
	uint32_t ctx_targ_anode;
	uint32_t ctx_targ_offset;
	uint32_t ctx_base_anode;
	uint32_t ctx_parent_anode;
	int ctx_error;
};

static bool
amigapfs_vget_cb(struct pfs_mount *pmp, uint32_t dirblk_anode,
    struct pfs_dirblock *db, struct pfs_dirent *de,
    struct pfs_dirent_extra *dee, void *v)
{
	struct vget_context * const ctx = v;
	ssize_t dirent_offset;

	KASSERT(dirblk_anode == ctx->ctx_targ_anode);

	dirent_offset = amigapfs_dirent_offset(pmp, db, de);
	KASSERT(dirent_offset >= 0);

	if ((size_t)dirent_offset != ctx->ctx_targ_offset) {
		/* Not the droid we're looking for. */
		return true;
	}

	/* Great success! */
	ctx->ctx_base_anode = be32toh(db->db_anodenr);
	ctx->ctx_parent_anode = be32toh(db->db_parent);
	ctx->ctx_error = amigapfs_make_node(pmp, ctx->ctx_vp, ctx->ctx_pn,
	    dirblk_anode, db, de, dee);
	return false;
}

static bool
amigapfs_resolve_parent_cb(struct pfs_mount *pmp, uint32_t dirblk_anode,
    struct pfs_dirblock *db, struct pfs_dirent *de,
    struct pfs_dirent_extra *dee, void *v)
{
	struct vget_context * const ctx = v;

	switch (de->de_type) {
	case PFS_ST_USERDIR:
		if (ctx->ctx_base_anode != be32toh(de->de_anode)) {
			/* nope, not yet! */
			return true;
		}
		/* found it! */
		break;
	
	default:
		/* nope, a parent must be a directory. */
		return true;
	}

	ctx->ctx_pn->pn_parentid =
	    amigapfs_make_fileid(pmp, dirblk_anode, db, de);
	ctx->ctx_error = 0;
	return false;
}

static int
amigapfs_loadvnode(struct mount *mp, struct vnode *vp,
    const void *key, size_t key_len, const void **new_key)
{
	struct pfs_mount *pmp = mp->mnt_data;
	struct pfs_node *pn;
	int error;

	pn = amigapfs_node_alloc();

	/*
	 * Our vnode cache lookup key is structured like so:
	 *
	 *	bits 63-32: anode # if dir block that contains entry
	 *	bits 31-0:  offset of entry within dir block entry area
	 *		    (0 == first entry)
	 *
	 * We have a special case for the root directory, which has
	 * a fixed anode # and whose various other information is taken
	 * from the rootblock itself.  We use the classical Unix root
	 * inode number 2 for the root directory, since it is not otherwise
	 * a valid file ID.
	 */

	KASSERT(key_len == sizeof(pn->pn_fileid));
	memcpy(&pn->pn_fileid, key, key_len);

	if (pn->pn_fileid == AMIGAPFS_ROOTINO) {
		vp->v_type      = VDIR;
		vp->v_vflag    |= VV_ROOT;
		pn->pn_mtime    = pmp->pm_mtime;
		pn->pn_mode     = 0777 & pmp->pm_mode_mask;
		pn->pn_uid      = pmp->pm_uid;
		pn->pn_gid      = pmp->pm_gid;
		pn->pn_anode    = PFS_ANODE_ROOTDIR;
		pn->pn_parentid = AMIGAPFS_ROOTINO;
	} else {
		struct vget_context ctx = {
			.ctx_vp = vp,
			.ctx_pn = pn,
			.ctx_error = ENOENT,
		};
		amigapfs_parse_fileid(pn->pn_fileid,
		    &ctx.ctx_targ_anode, &ctx.ctx_targ_offset);
		error = amigapfs_dirent_foreach(pmp,
		    ctx.ctx_targ_anode, amigapfs_vget_cb, &ctx, true);
		if (error == 0) {
			error = ctx.ctx_error;
		}
		if (error) {
			goto fail;
		}

		/*
		 * Now resolve our parent's file ID.  When we found our
		 * own entry, we also got the anode number for the first
		 * block of the directory our entry was in, i.e. the first
		 * block of our parent directory (base_anode).  If base_anode
		 * is PFS_ANODE_ROOTDIR, then our parent is the root
		 * directory (AMIGAPFS_ROOTINO).  Easy!
		 *
		 * Otherwise, we need to find our parent in *its* parent.
		 * We got that information in parent_anode, which is the
		 * anode for the first block of that grandparent.  We
		 * enumerate the grandparent, looking for an entry that
		 * has our base_anode.
		 */
		if (ctx.ctx_base_anode == PFS_ANODE_ROOTDIR) {
			pn->pn_parentid = AMIGAPFS_ROOTINO;
		} else {
			ctx.ctx_error = ESRCH;	/* distinct from ENOENT */
			error = amigapfs_dirent_foreach(pmp,
			    ctx.ctx_parent_anode, amigapfs_resolve_parent_cb,
			    &ctx, false);
			if (error == 0) {
				error = ctx.ctx_error;
			}
			if (error) {
				goto fail;
			}
		}
	}

	switch (vp->v_type) {
	case VDIR:
		pn->pn_fsize = amigapfs_directory_size(pmp, pn->pn_anode);
		break;
	
	case VLNK:
		pn->pn_symlink = amigapfs_softlink_intern(pmp,
		    pn->pn_anode, pn->pn_fsize);
		pn->pn_fsize = strlen(pn->pn_symlink);
		break;

	default:
		break;
	}

	vp->v_tag = VT_AMIGAPFS;
	vp->v_op = amigapfs_vnodeop_p;
	vp->v_data = pn;
	genfs_node_init(vp, &amigapfs_genfsops);
	uvm_vnp_setsize(vp, pn->pn_fsize);
	*new_key = &pn->pn_fileid;
	return 0;

 fail:
	amigapfs_node_free(pn);
	return error;
}

static int
amigapfs_fhtovp(struct mount *mp, struct fid *fhp, int lktype,
    struct vnode **vpp)
{
	return EINVAL;
}

static int
amigapfs_vptofh(struct vnode *vp, struct fid *fhp, size_t *fh_size)
{
	return EINVAL;
}

static int
amigapfs_sync(struct mount *mp, int waitfor, kauth_cred_t uc)
{
	return 0;
}

static struct pool amigapfs_node_pool;

static void
amigapfs_init(void)
{
	pool_init(&amigapfs_node_pool, sizeof(struct pfs_node), 0, 0, 0,
	    "pfsnpool", &pool_allocator_nointr, IPL_NONE);
}

static void
amigapfs_done(void)
{
	pool_destroy(&amigapfs_node_pool);
}

struct pfs_node *
amigapfs_node_alloc(void)
{
	struct pfs_node *pn =  pool_get(&amigapfs_node_pool, PR_WAITOK);
	memset(pn, 0, sizeof(*pn));
	return pn;
}

void
amigapfs_node_free(struct pfs_node *pn)
{
	pool_put(&amigapfs_node_pool, pn);
}

static const struct vnodeopv_desc *amigapfs_vnodeopv_descs[] = {
	&amigapfs_vnodeop_opv_desc,
	NULL,
};

static struct vfsops amigapfs_vfsops = {
	.vfs_name = "amigapfs",
	.vfs_min_mount_data = sizeof(struct amigapfs_args),
	.vfs_mount = amigapfs_mount,
	.vfs_start = amigapfs_start,
	.vfs_unmount = amigapfs_unmount,
	.vfs_root = amigapfs_root,
	.vfs_quotactl = (void *)eopnotsupp,
	.vfs_statvfs = amigapfs_statvfs,
	.vfs_sync = amigapfs_sync,
	.vfs_vget = amigapfs_vget,
	.vfs_loadvnode = amigapfs_loadvnode,
	.vfs_fhtovp = amigapfs_fhtovp,
	.vfs_vptofh = amigapfs_vptofh,
	.vfs_init = amigapfs_init,
	.vfs_done = amigapfs_done,
	.vfs_snapshot = (void *)eopnotsupp,
	.vfs_extattrctl = vfs_stdextattrctl,
	.vfs_suspendctl = genfs_suspendctl,
	.vfs_renamelock_enter = genfs_renamelock_enter,
	.vfs_renamelock_exit = genfs_renamelock_exit,
	.vfs_fsync = (void *)eopnotsupp,
	.vfs_opv_descs = amigapfs_vnodeopv_descs
};

static int
amigapfs_modcmd(modcmd_t cmd, void *arg)
{
	int error;

	switch (cmd) {
	case MODULE_CMD_INIT:
		error = vfs_attach(&amigapfs_vfsops);
		break;

	case MODULE_CMD_FINI:
		error = vfs_detach(&amigapfs_vfsops);
		break;

	default:
		error = ENOTTY;
		break;
	}

	return error;
}
