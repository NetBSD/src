/* $NetBSD: mount_amigapfs.c,v 1.1 2026/12/18 03:45:19 thorpej Exp $ */

/*
 * Copyright (c) 1994 Christopher G. Demetriou
 * All rights reserved.
 * 
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *          This product includes software developed for the
 *          NetBSD Project.  See http://www.NetBSD.org/ for
 *          information about NetBSD.
 * 4. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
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
 * 
 * <<Id: LICENSE,v 1.2 2000/06/14 15:57:33 cgd Exp>>
 */

#include <sys/cdefs.h>
#ifndef lint
__RCSID("$NetBSD: mount_amigapfs.c,v 1.1 2026/12/18 03:45:19 thorpej Exp $");
#endif /* not lint */

#include <sys/param.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <assert.h>
#include <err.h>
#include <grp.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <amigapfs/amigapfs.h>

#include <mntopts.h>
#include <errno.h>

#include "mountprog.h"

static const struct mntopt mopts[] = {
	MOPT_STDOPTS,
	MOPT_GETARGS,
	MOPT_NULL,
};

int	mount_amigapfs(int argc, char **argv);
__dead static void	usage(void);

#ifndef MOUNT_NOMAIN
int
main(int argc, char **argv)
{
	return mount_amigapfs(argc, argv);
}
#endif

static void
set_uid(struct amigapfs_args *args, uid_t uid)
{
	if ((args->flags & AMIGAPFS_F_UID) == 0) {
		args->uid = uid;
		args->flags |= AMIGAPFS_F_UID;
	}
}

static void
set_gid(struct amigapfs_args *args, gid_t gid)
{
	if ((args->flags & AMIGAPFS_F_GID) == 0) {
		args->gid = gid;
		args->flags |= AMIGAPFS_F_GID;
	}
}

static void
set_mask(struct amigapfs_args *args, mode_t mask)
{
	if ((args->flags & AMIGAPFS_F_MASK) == 0) {
		args->mask = mask;
		args->flags |= AMIGAPFS_F_MASK;
	}
}

int
mount_amigapfs(int argc, char **argv)
{
	struct amigapfs_args args = { 0 };
	struct stat sb;
	mntoptparse_t mp;
	int c, mntflags = 0, saved_errno;
	char *dev, *dir, canon_dir[MAXPATHLEN], canon_dev[MAXPATHLEN];

	while ((c = getopt(argc, argv, "eu:g:m:o:")) != -1) {
		switch (c) {
		case 'e':
			args.flags |= AMIGAPFS_F_EVERYONE;
			break;
		case 'u':
			set_uid(&args, a_uid(optarg));
			break;
		case 'g':
			set_uid(&args, a_gid(optarg));
			break;
		case 'm':
			set_mask(&args, a_mask(optarg));
			break;
		case 'o':
			mp = getmntopts(optarg, mopts, &mntflags, 0);
			if (mp == NULL)
				err(1, "getmntopts");
			freemntopts(mp);
			break;
		case '?':
		default:
			usage();
			break;
		}
	}

	if (optind + 2 != argc)
		usage();

	dev = argv[optind];
	dir = argv[optind + 1];

	pathadj(dev, canon_dev);
	dev = canon_dev;

	pathadj(dir, canon_dir);
	dir = canon_dir;

	args.fspec = dev;
	if (stat(dir, &sb) == -1) {
		err(1, "stat %s", dir);
	}
	set_uid(&args, sb.st_uid);
	set_gid(&args, sb.st_gid);
	set_mask(&args, sb.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO));

	if (mount(MOUNT_AMIGAPFS, dir, mntflags, &args, sizeof args) == -1) {
		saved_errno = errno;
		if (saved_errno != EROFS) {
			err(1, "%s on %s", dev, dir);
		}
	} else {
		saved_errno = 0;
	}

	if (mntflags & MNT_GETARGS) {
		assert(saved_errno != EROFS);
		printf("flags=0x%llx uid=%d, gid=%d, mask=0%o\n",
		    (unsigned long long)args.flags, args.uid, args.gid,
		    args.mask);
		exit(0);
	}

	if (saved_errno) {
		assert(saved_errno == EROFS);
		mntflags |= MNT_RDONLY;
		if (mount(MOUNT_AMIGAPFS, dir, mntflags, &args,
			  sizeof args) == -1) {
			err(1, "%s on %s", dev, dir);
		}
	}

	exit(0);
}

static void
usage(void)
{

	fprintf(stderr, "usage: mount_amigapfs [-o options] [-e] [-u user] [-g group] [-m mask] bdev dir\n");
	exit(1);
}
