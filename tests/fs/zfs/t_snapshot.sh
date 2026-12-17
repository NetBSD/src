#	$NetBSD: t_snapshot.sh,v 1.1 2026/12/17 01:34:04 riastradh Exp $
#
# Copyright (c) 2026 The NetBSD Foundation, Inc.
# All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
# ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
# TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
# PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
# BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
# INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
# CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
# POSSIBILITY OF SUCH DAMAGE.
#

server='rump_server -lrumpvfs -lrumpdev_disk -lrumpkern_solaris -lrumpfs_zfs -lrumpdev -lrumpdev_rnd -d key=/dk,hostpath=zfs.img,size=100m'

export RUMP_SERVER=unix://zsuck

cleanup()
{

	if [ -f rump_server.core ]; then
		gdb -batch -ex bt rump_server rump_server.core
	fi
	rump.halt || :
}

atf_test_case snapwritedev cleanup
snapwritedev_head()
{
	atf_set "descr" "write to dev in snapshot"
}
snapwritedev_body()
{

	AVAIL=$( df -m . | awk '{if (int($4) > 0) print $4}' )
	if [ $AVAIL -lt 65 ]; then
		atf_skip "not enough free space in working directory"
	fi

	atf_check -o ignore -e ignore ${server} ${RUMP_SERVER}

	export LD_PRELOAD=/usr/lib/librumphijack.so
	export RUMPHIJACK=blanket=/dev/zfs:/dk:/jippo,sysctl=yes,modctl=yes
	atf_check zpool create jippo /dk
	atf_check mknod /jippo/null c 2 2
	atf_check -o match:'^c.*null' ls -l /jippo
	atf_check sh -c 'echo hello >/jippo/null'
	atf_check zfs snap jippo@now
	atf_check sh -c 'echo hello >/jippo/.zfs/snapshot/now/null'
}
snapwritedev_cleanup()
{

	cleanup
}

atf_init_test_cases()
{

	atf_add_test_case snapwritedev
}
