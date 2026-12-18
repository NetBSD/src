/*	$NetBSD: t_memfd.c,v 1.1 2026/12/18 21:18:00 christos Exp $	*/

/*-
 * Copyright (c) 2026 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Christos Zoulas.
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
__RCSID("$NetBSD: t_memfd.c,v 1.1 2026/12/18 21:18:00 christos Exp $");

#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include <atf-c.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void
drain_and_wait(pid_t pid, int expected_status)
{
	int status;

	ATF_REQUIRE(waitpid(pid, &status, 0) == pid);
	ATF_REQUIRE(WIFEXITED(status));
	ATF_REQUIRE_EQ(WEXITSTATUS(status), expected_status);
}

ATF_TC(memfd_create_errors);
ATF_TC_HEAD(memfd_create_errors, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Verify memfd_create(2) error handling for invalid args");
}

ATF_TC_BODY(memfd_create_errors, tc)
{
#define PREFIX_LEN (sizeof("memfd:") - 1)
	char toolong[NAME_MAX - PREFIX_LEN + 2];
	int fd;

	fd = memfd_create(NULL, 0);
	ATF_REQUIRE_EQ(fd, -1);
	ATF_REQUIRE_EQ(errno, EFAULT);

	fd = memfd_create("badflags", ~0U);
	ATF_REQUIRE_EQ(fd, -1);
	ATF_REQUIRE_EQ(errno, EINVAL);

	memset(toolong, 'a', sizeof(toolong) - 1);
	toolong[sizeof(toolong) - 1] = '\0';

	fd = memfd_create(toolong, 0);
	ATF_REQUIRE_EQ(fd, -1);
	ATF_REQUIRE_EQ(errno, ENAMETOOLONG);
}

ATF_TC(memfd_rw_mmap);
ATF_TC_HEAD(memfd_rw_mmap, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Verify read/write, ftruncate, fstat, and shared mmap coherency");
}

ATF_TC_BODY(memfd_rw_mmap, tc)
{
/*XXX: until the kernel is fixed */
#define MSGSIZE 8192
	const char msg[MSGSIZE] = "netbsd-memfd-test";
	char buf[sizeof(msg)];
	struct stat st;
	void *addr;
	int fd;

	fd = memfd_create("rw_mmap", 0);
	ATF_REQUIRE(fd >= 0);

	ATF_REQUIRE_EQ(fstat(fd, &st), 0);
	ATF_REQUIRE_EQ(st.st_size, 0);

	ATF_REQUIRE_EQ(ftruncate(fd, (off_t)MSGSIZE), 0);
	ATF_REQUIRE_EQ(fstat(fd, &st), 0);
	ATF_REQUIRE_EQ(st.st_size, (off_t)MSGSIZE);

	addr = mmap(NULL, MSGSIZE, PROT_READ | PROT_WRITE, MAP_SHARED,
	    fd, 0);
	ATF_REQUIRE(addr != MAP_FAILED);

	memcpy(addr, msg, MSGSIZE);
	ATF_REQUIRE_EQ(msync(addr, MSGSIZE, MS_SYNC), 0);

	memset(buf, 0, sizeof(buf));
	ATF_REQUIRE_EQ(pread(fd, buf, sizeof(buf), 0), (ssize_t)sizeof(buf));
	ATF_REQUIRE_EQ(memcmp(buf, msg, MSGSIZE), 0);

	ATF_REQUIRE_EQ(munmap(addr, MSGSIZE), 0);
	ATF_REQUIRE_EQ(close(fd), 0);
}

ATF_TC(memfd_cloexec);
ATF_TC_HEAD(memfd_cloexec, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Verify MFD_CLOEXEC sets FD_CLOEXEC and closes across exec");
}

ATF_TC_BODY(memfd_cloexec, tc)
{
	char fdbuf[32];
	pid_t pid;
	int fd, flags;

	fd = memfd_create("cloexec_test", MFD_CLOEXEC);
	ATF_REQUIRE(fd >= 0);

	flags = fcntl(fd, F_GETFD);
	ATF_REQUIRE(flags >= 0);
	ATF_REQUIRE((flags & FD_CLOEXEC) != 0);

	snprintf(fdbuf, sizeof(fdbuf), "%d", fd);

	pid = fork();
	ATF_REQUIRE(pid >= 0);
	if (pid == 0) {
		execl("/bin/sh", "sh", "-c",
		    "eval \"export fd=$1\"; (exec 0<&$fd) 2>/dev/null "
		    "&& exit 1 || exit 0",
		    "sh", fdbuf, (char *)NULL);
		_exit(127);
	}

	drain_and_wait(pid, 0);
	ATF_REQUIRE_EQ(close(fd), 0);
}

ATF_TC(memfd_clofork);
ATF_TC_HEAD(memfd_clofork, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Verify MFD_CLOFORK closes descriptor in forked child");
}

ATF_TC_BODY(memfd_clofork, tc)
{
	pid_t pid;
	int fd;

	fd = memfd_create("clofork_test", MFD_CLOFORK);
	ATF_REQUIRE(fd >= 0);

	pid = fork();
	ATF_REQUIRE(pid >= 0);
	if (pid == 0) {
		errno = 0;
		if (fcntl(fd, F_GETFD) == -1 && errno == EBADF)
			_exit(0);
		_exit(1);
	}

	drain_and_wait(pid, 0);
	/* Parent descriptor must remain open. */
	ATF_REQUIRE(fcntl(fd, F_GETFD) >= 0);
	ATF_REQUIRE_EQ(close(fd), 0);
}

ATF_TC(memfd_sealing);
ATF_TC_HEAD(memfd_sealing, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Verify sealing requires MFD_ALLOW_SEALING and enforces seals");
}

ATF_TC_BODY(memfd_sealing, tc)
{
	int fd, seals;

	/* Without MFD_ALLOW_SEALING, adding seals should fail. */
	fd = memfd_create("no_seal", 0);
	ATF_REQUIRE(fd >= 0);
	ATF_REQUIRE_EQ(fcntl(fd, F_ADD_SEALS, F_SEAL_SEAL), -1);
	ATF_REQUIRE(errno == EPERM || errno == EINVAL);
	ATF_REQUIRE_EQ(close(fd), 0);

	/* With MFD_ALLOW_SEALING, grow/shrink/seal restrictions apply. */
	fd = memfd_create("sealed", MFD_ALLOW_SEALING);
	ATF_REQUIRE(fd >= 0);
	ATF_REQUIRE_EQ(ftruncate(fd, 4096), 0);

	ATF_REQUIRE_EQ(fcntl(fd, F_ADD_SEALS, F_SEAL_GROW), 0);
	ATF_REQUIRE_EQ(ftruncate(fd, 8192), -1);
	ATF_REQUIRE_EQ(errno, EPERM);
	ATF_REQUIRE_EQ(ftruncate(fd, 2048), 0);

	ATF_REQUIRE_EQ(fcntl(fd, F_ADD_SEALS, F_SEAL_SEAL), 0);
	seals = fcntl(fd, F_GET_SEALS);
	ATF_REQUIRE(seals >= 0);
	ATF_REQUIRE((seals & F_SEAL_SEAL) != 0);

	ATF_REQUIRE_EQ(fcntl(fd, F_ADD_SEALS, F_SEAL_SHRINK), -1);
	ATF_REQUIRE_EQ(errno, EPERM);

	ATF_REQUIRE_EQ(close(fd), 0);
}

ATF_TP_ADD_TCS(tp)
{
	ATF_TP_ADD_TC(tp, memfd_create_errors);
	ATF_TP_ADD_TC(tp, memfd_rw_mmap);
	ATF_TP_ADD_TC(tp, memfd_cloexec);
	ATF_TP_ADD_TC(tp, memfd_clofork);
	ATF_TP_ADD_TC(tp, memfd_sealing);

	return atf_no_error();
}
