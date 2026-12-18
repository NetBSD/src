/*	$NetBSD: amigapfs.h,v 1.1 2026/12/18 03:45:20 thorpej Exp $	*/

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

#ifndef _AMIGAPFS_H_
#define _AMIGAPFS_H_

#ifdef _AMIGAPFS_TEST
#include <sys/types.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#include "amigapfs_ondisk.h"
#else
#include <sys/param.h>
#include <sys/time.h>
#include <sys/vnode.h>

#include <fs/amigapfs/amigapfs_ondisk.h>
#endif /* _AMIGAPFS_TEST */

/*
 * The Amiga PFS has a file system object called an "anode", but that's
 * actually an extent descriptor.  The thing that represents a file object
 * is a directory entry, which in turn points to the anode chain for
 * the file.  Directories themselves also have anode chains for their
 * own contents.
 *
 * Alas, anodes are the globally-addressable object type in the file
 * system, but it's not really possible to go back from an anode to
 * its file system object.
 *
 * So, we assign file IDs using the anode # of the enclosing dirblk shifted
 * left 16 bits plus the offset within the block of the directory entry.
 * This works out great for us -- we are a read-only implementation, so
 * files don't move, and anode numbers are limited to 32 bits in Amiga PFS.
 * The dirblk has its first anode # as well as its parent's first anode #,
 * so we are able to walk up to the root if we wish, with a little work.  The
 * root node is treated specially; because the root block is at sector 2, a
 * dir block can't possibly live there, so fileid==2 is treated as a special
 * case (the root directory's anode is at anode 5).
 */

#ifdef _KERNEL
#include <miscfs/genfs/genfs_node.h>

struct pfs_node {
	struct genfs_node	pn_gnode;

	uint64_t		pn_fileid;
	uint64_t		pn_parentid;
	uint64_t		pn_fsize;
	struct timespec		pn_mtime;	/* unix time */
	mode_t			pn_mode;
	uid_t			pn_uid;
	gid_t			pn_gid;

	uint32_t		pn_anode;	/* first anode in chain */

	char *			pn_symlink;
};
#endif /* ! _KERNEL */

#if defined(_KERNEL) || defined(_AMIGAPFS_TEST)
struct pfs_mount {
#ifdef _AMIGAPFS_TEST
	int			pm_devfd;
#else
	struct vnode *		pm_devvp;	/* backing device */
#endif
	size_t			pm_mblksize;	/* size of metadata block */
	daddr_t			pm_first_mblk;	/* first metadata block */
	daddr_t			pm_last_mblk;	/* last metadata block */
	uint32_t		pm_free_dblks;	/* free data blocks */
	uint32_t		pm_nblks;	/* total file system blocks */
	struct timespec		pm_mtime;

	/*
	 * This is either the contents of rbsi_indexblks or
	 * rbe_superindex, swapped into host order.
	 */
	uint32_t		pm_index[RBS_MAXINDEX + 1];
	unsigned int		pm_index_max;

	bool			pm_split_anodes_p;
	bool			pm_superindex_p;
	bool			pm_rb_extended_p;
	bool			pm_dir_extended_p;
	bool			pm_long_names_p;
	bool			pm_large_file_p;

	uintmax_t		pm_mountflags;

	uid_t			pm_uid;		/* uid that mounted FS */
	gid_t			pm_gid;		/* gid that mounted FS */
	mode_t			pm_mode_mask;	/* mode mask bits */
};

#define	AMIGAPFS_UID_DEFAULT	0
#define	AMIGAPFS_GID_DEFAULT	0
#define	AMIGAPFS_MASK_DEFAULT	0755

struct pfs_metablk {
	daddr_t			mblk_num;
	int			mblk_type;
#ifdef _AMIGAPFS_TEST
	void *			mblk_buf;
#else
	struct buf *		mblk_buf;
#endif
	uintptr_t		mblk_lim;
	union {
		void                  *mblk_rawdata;
		struct pfs_mblk_hdr   *mblk_hdr;
		struct pfs_indexblock *mblk_index;
		struct pfs_anodeblock *mblk_anode;
		struct pfs_dirblock   *mblk_dir;

		struct pfs_rootblock  *mblk_rb;
		struct pfs_rootblockext *mblk_rbext;
	};
};
#endif /* _KERNEL || _AMIGAPFS_TEST */

#define	AMIGAPFS_ROOTINO	2	/* completely synthetic */

/*
 * Arguments for mounting amigapfs file systems.
 */
struct amigapfs_args {
	uintmax_t flags;
	char	*fspec;		/* block device containing the file system */
	uid_t	uid;		/* uid ownership of files */
	gid_t	gid;		/* gid ownership of files */
	mode_t	mask;		/* mask to apply to permissions */
};

#define	AMIGAPFS_F_UID		__BIT(0)
#define	AMIGAPFS_F_GID		__BIT(1)
#define	AMIGAPFS_F_MASK		__BIT(3)
#define	AMIGAPFS_F_EVERYONE	__BIT(4)

#ifdef _KERNEL
extern int (**amigapfs_vnodeop_p)(void *);
extern const struct vnodeopv_desc amigapfs_vnodeop_opv_desc;

struct pfs_node *amigapfs_node_alloc(void);
void	amigapfs_node_free(struct pfs_node *);
#endif /* _KERNEL */

#if defined(_KERNEL) || defined(_AMIGAPFS_TEST)
int	amigapfs_metablk_read(struct pfs_mount *, struct pfs_metablk *);
void	amigapfs_metablk_release(struct pfs_mount *, struct pfs_metablk *,
				 bool);

char *	amigapfs_bcpl_to_cstr(const void *, char *, size_t);
bool	amigapfs_bcpl_name_match(const void *, const char *, size_t);

int	amigapfs_load_rootblock(struct pfs_mount *);

uint64_t amigapfs_make_fileid(struct pfs_mount *, uint32_t,
	    const struct pfs_dirblock *, const struct pfs_dirent *);
void	amigapfs_parse_fileid(uint64_t, uint32_t *, uint32_t *);

int	amigapfs_anode_get(struct pfs_mount *, uint32_t, struct pfs_anode *);
int	amigapfs_anode_foreach(struct pfs_mount *, uint32_t,
	    bool (*)(struct pfs_mount *, uint32_t, struct pfs_anode *, void *),
	    void *);

int	amigapfs_softlink_read(struct pfs_mount *, uint32_t, char *, size_t);

int	amigapfs_dirblk_get(struct pfs_mount *, uint32_t, struct pfs_metablk *,
	    struct pfs_anode *);

uint64_t amigapfs_directory_size(struct pfs_mount *, uint32_t);

ssize_t	amigapfs_dirent_offset(struct pfs_mount *,
	    const struct pfs_dirblock *, const struct pfs_dirent *);
int	amigapfs_dirent_foreach(struct pfs_mount *, uint32_t,
	    bool (*)(struct pfs_mount *, uint32_t,
		     struct pfs_dirblock *, struct pfs_dirent *,
		     struct pfs_dirent_extra *, void *),
	    void *, bool);

mode_t	amigapfs_prot_to_unix(uint32_t, bool);
void	amigapfs_time_to_unix(struct timespec *, const struct pfs_timestamp *);
#endif /* _KERNEL || _AMIGAPFS_TEST */

#endif /* _AMIGAPFS_H_ */
