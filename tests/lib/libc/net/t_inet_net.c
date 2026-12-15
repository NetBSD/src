/*	$NetBSD: t_inet_net.c,v 1.2 2026/12/15 18:02:33 riastradh Exp $	*/

/*
 * SPDX-License-Identifier: ISC
 *
 * Copyright (c) 2025 Lexi Winter <ivy@FreeBSD.org>
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

/*
 * Tests for inet_net_pton() and inet_net_ntop().
 *
 * Derived from FreeBSD git commit
 * 8f4a0d2f7b96099001dbc51e06114df1a0e6d291.
 */

#include <sys/cdefs.h>
__RCSID("$NetBSD: t_inet_net.c,v 1.2 2026/12/15 18:02:33 riastradh Exp $");

#include <sys/types.h>
#include <sys/socket.h>

#include <netinet/in.h>
#include <arpa/inet.h>

#include <atf-c.h>

#include "h_macros.h"

/*
 * inet_net_ntop() and inet_net_pton() for IPv4.
 */
ATF_TC_WITHOUT_HEAD(inet_net_inet4);
ATF_TC_BODY(inet_net_inet4, tc)
{
	/*
	 * Define a list of addresses we want to check.  Each address is passed
	 * to inet_net_pton() to convert it to an in_addr, then we convert the
	 * in_addr back to a string and compare it with the expected value.  We
	 * want to test over-long prefixes here (such as 10.0.0.1/8), so we also
	 * specify what the result is expected to be.
	 */

	struct test_addr {
		const char *input;
		int bits;
		const char *output;
		const char *xfail;
	} test_addrs[] = {
		// Simple prefixes that fall on octet boundaries.
		[0] = { "10.0.0.0/8",	8,	"10/8",		NULL },
		[1] = { "10.1.0.0/16",	16,	"10.1/16",	NULL },
		[2] = { "10.1.2.0/24",	24,	"10.1.2/24",	NULL },
		[3] = { "10.1.2.3/32",	32,	"10.1.2.3/32",	NULL },

		// Simple prefixes with the short-form address.
		[4] = { "10/8",		8,	"10/8",		NULL },
		[5] = { "10.1/16",	16,	"10.1/16",	NULL },
		[6] = { "10.1.2/24",	24,	"10.1.2/24",	NULL },

		// A prefix that doesn't fall on an octet boundary.
		[7] = { "10.1.64/18",	18,	"10.1.64/18",	NULL },

		// An overlong prefix with bits that aren't part of the prefix.
		[8] = { "10.0.0.1/8",	8,	"10/8",		NULL },
		[9] = { "10.0.0.1/16",	16,	"10.0/16",	NULL },
		[10] = { "10.0.0.1/24",	24,	"10.0.0/24",	NULL },
		[11] = { "10.0.0.1/32",	32,	"10.0.0.1/32",	NULL },
	};
	unsigned i;

	for (i = 0; i < __arraycount(test_addrs); i++) {
		const struct test_addr addr = test_addrs[i];

		fprintf(stderr, "test_addrs[%u]: %s, bits %d, expect %s\n",
		    i, addr.input, addr.bits, addr.output);

		if (addr.xfail)
			atf_tc_expect_fail("%s", addr.xfail);

		/*
		 * Convert the input string to an in_addr + bits, and make
		 * sure the result produces the number of bits we expected.
		 */

		struct in_addr in;
		memset(&in, 0, sizeof(in));
		const int bits = inet_net_pton(AF_INET, addr.input,
		    &in, sizeof(in));
		if (bits == -1) {
			atf_tc_fail_nonfatal("inet_net_pton: %s",
			    strerror(errno));
			goto next;
		}
		ATF_CHECK_EQ_MSG(bits, addr.bits, "bits=%d, expected %d",
		    bits, addr.bits);

		/*
		 * Convert the in_addr back to a string
		 */

		/*
		 * XXX: Should there be a constant for the size of the result
		 * buffer?  For now, use ADDRSTRLEN + 3 ("/32") + 1 (NUL).
		 *
		 * Fill the buffer with 'Z', so we can check the result was
		 * properly terminated.
		 */
		char strbuf[INET_ADDRSTRLEN + 3 + 1];
		memset(strbuf, 'Z', sizeof(strbuf));
		char *const str = inet_net_ntop(AF_INET, &in, bits,
		    strbuf, sizeof(strbuf));
		if (str == NULL) {
			atf_tc_fail_nonfatal("inet_net_ntop: %s",
			    strerror(errno));
			goto next;
		}
		ATF_CHECK_MSG(str == strbuf, "str=%p strbuf=%p", str, strbuf);

		/* Make sure the result was NUL-terminated and find the NUL */
		const size_t len = strnlen(strbuf, sizeof(strbuf));
		ATF_CHECK_MSG(len < sizeof(strbuf),
		    "len=%zu sizeof(strbuf)=%zu", len, sizeof(strbuf));
		if (len >= sizeof(strbuf))
			goto next;

		/*
		 * Check the result matches what we expect.
		 */
		ATF_CHECK_MSG(strcmp(strbuf, addr.output) == 0,
		    "strbuf=\"%s\", expected \"%s\"", strbuf, addr.output);

next:		if (addr.xfail)
			atf_tc_expect_pass();
	}
}

/*
 * inet_net_ntop() and inet_net_pton() for IPv6.
 */
ATF_TC_WITHOUT_HEAD(inet_net_inet6);
ATF_TC_BODY(inet_net_inet6, tc)
{
	/*
	 * Define a list of addresses we want to check.  Each address is
	 * passed to inet_net_pton() to convert it to an in6_addr, then we
	 * convert the in6_addr back to a string and compare it with the
	 * expected value.  We want to test over-long prefixes here (such
	 * as 2001:db8::1/32), so we also specify what the result is
	 * expected to be.
	 */

	struct test_addr {
		const char *input;
		int bits;
		const char *output;
		const char *xfail;
	} test_addrs[] = {
		// A prefix with a trailing ::
		[0] = { "2001:db8::/32",	32,	"2001:db8::/32",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },

		// A prefix with a leading ::.  Note that the output is
		// different from the input because inet_ntop() renders
		// this prefix with an IPv4 suffix for legacy reasons.
		[1] = { "::ffff:0:0/96",	96,	"::ffff:0.0.0.0/96",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },

		// The same prefix but with the IPv4 legacy form as input.
		[2] = { "::ffff:0.0.0.0/96",	96,	"::ffff:0.0.0.0/96",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },

		// A prefix with an infix ::.
		[3] = { "2001:db8::1/128",	128,	"2001:db8::1/128",
		    NULL },

		// A prefix with bits set which are outside the prefix;
		// these should be silently ignored.
		[4] = { "2001:db8:1:1:1:1:1:1/32", 32, "2001:db8::/32",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },

		// As above but with infix ::.
		[5] = { "2001:db8::1/32",	32,	"2001:db8::/32",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },

		// A prefix with only ::, commonly used to represent the
		// entire address space.
		[6] = { "::/0",			0,	"::/0",
		    NULL },

		// A single address with no ::.
		[7] = { "2001:db8:1:1:1:1:1:1/128", 128,
		    "2001:db8:1:1:1:1:1:1/128",
		    NULL },

		// A prefix with no ::.
		[8] = { "2001:db8:1:1:0:0:0:0/64", 64, "2001:db8:1:1::/64",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },

		// A prefix which isn't on a 16-bit boundary.
		[9] = { "2001:db8:c000::/56",	56,	"2001:db8:c000::/56",
		    NULL },

		// A prefix which isn't on a nibble boundary.
		[10] = { "2001:db8:c100::/57",	57,	"2001:db8:c100::/57",
		    NULL },

		// An address without a prefix length, which should be treated
		// as a /128.
		[11] = { "2001:db8::",	128,	"2001:db8::/128",
		    NULL },
		[12] = { "2001:db8::1",	128,	"2001:db8::1/128",
		    NULL },

		// Test vectors provided in FreeBSD PR bin/289198.
		// https://bugs.freebsd.org/bugzilla/show_bug.cgi?id=289198
		[13] = { "fe80::1/64",	64,	"fe80::/64",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[14] = { "fe80::f000:74ff:fe54:bed2/64",
					64,	"fe80::/64",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[15] = { "ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff/64",
					64,	"ffff:ffff:ffff:ffff::/64",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[16] = { "ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff", 128,
		    "ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff/128",
		    NULL },

		[17] = { "::1:2:3:4:5:6:7/16", 16, "::/16", NULL },
		[18] = { "::1:2:3:4:5:6/16", 16, "::/16", NULL },
		[19] = { "::1:2:3:4:5/16", 16, "::/16", NULL },
		[20] = { "::1:2:3:4/16", 16, "::/16", NULL },
		[21] = { "::1:2:3/16", 16, "::/16", NULL },
		[22] = { "::1:2/16", 16, "::/16",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[23] = { "::1/16", 16, "::/16", NULL },
		[24] = { "::/16", 16, "::/16", NULL },
		[25] = { "1:2:3:4:5:6:7:8/16", 16, "1::/16",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[26] = { "1::1:2:3:4:5:6/16", 16, "1::/16",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[27] = { "1::1:2:3:4:5/16", 16, "1::/16",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[28] = { "1::1:2:3:4/16", 16, "1::/16",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[29] = { "1::1:2:3/16", 16, "1::/16",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[30] = { "1::1:2/16", 16, "1::/16",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[31] = { "1::1/16", 16, "1::/16",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton" },
		[32] = { "1::/16", 16, "1::/16", NULL },
	};
	unsigned i;

	for (i = 0; i < __arraycount(test_addrs); i++) {
		const struct test_addr addr = test_addrs[i];

		fprintf(stderr, "test_addrs[%u]: %s, bits %d, expect %s\n",
		    i, addr.input, addr.bits, addr.output);

		if (addr.xfail)
			atf_tc_expect_fail("%s", addr.xfail);

		/*
		 * Convert the input string to an in6_addr + bits, and make
		 * sure the result produces the number of bits we expected.
		 */

		struct in6_addr in6;
		memset(&in6, 0, sizeof(in6));
		errno = 0;
		const int bits = inet_net_pton(AF_INET6, addr.input,
		    &in6, sizeof(in6));
		if (bits == -1) {
			atf_tc_fail_nonfatal("inet_net_pton: %s",
			    strerror(errno));
			goto next;
		}
		ATF_CHECK_EQ_MSG(bits, addr.bits, "bits=%d, expected %d",
		    bits, addr.bits);

		/*
		 * Convert the in6_addr back to a string
		 */

		/*
		 * XXX: Should there be a constant for the size of the result
		 * buffer?  For now, use ADDRSTRLEN + 4 ("/128") + 1 (NUL).
		 *
		 * Fill the buffer with 'Z', so we can check the result was
		 * properly terminated.
		 */
		char strbuf[INET6_ADDRSTRLEN + 4 + 1];
		memset(strbuf, 'Z', sizeof(strbuf));
		char *const str = inet_net_ntop(AF_INET6, &in6, bits,
		    strbuf, sizeof(strbuf));
		if (str == NULL) {
			atf_tc_fail_nonfatal("inet_net_ntop: %s",
			    strerror(errno));
			goto next;
		}
		ATF_CHECK_EQ_MSG(str, strbuf, "str=%p strbuf=%p", str, strbuf);

		/* Make sure the result was NUL-terminated and find the NUL */
		const size_t len = strnlen(strbuf, sizeof(strbuf));
		ATF_CHECK_MSG(len < sizeof(strbuf),
		    "len=%zu sizeof(strbuf)=%zu", len, sizeof(strbuf));
		if (len >= sizeof(strbuf))
			goto next;

		/*
		 * Check the result matches what we expect.  Use a temporary
		 * string here instead of std::ranges::equal because this
		 * means ATF can print the mismatch.
		 */
		ATF_CHECK_MSG(strcmp(strbuf, addr.output) == 0,
		    "strbuf=\"%s\", expected \"%s\"", strbuf, addr.output);

next:		if (addr.xfail)
			atf_tc_expect_pass();
	}
}

ATF_TC_WITHOUT_HEAD(inet_net_pton_invalid);
ATF_TC_BODY(inet_net_pton_invalid, tc)
{
	int ret;
	struct in_addr addr4;
	const char str4[] = "10.0.0.0";
	struct in6_addr addr6;
	const char str6[] = "2001:db8::";
	unsigned i;

	/* Passing an address which is too short should be an error */
	ret = inet_net_pton(AF_INET6, str6, &addr6, sizeof(addr6) - 1);
	ATF_CHECK_EQ(ret, -1);

	ret = inet_net_pton(AF_INET, str4, &addr4, sizeof(addr4) - 1);
	ATF_CHECK_EQ(ret, -1);

	/* Test some generally invalid addresses. */
	static const struct {
		const char *input;
		const char *xfail;
	} invalid4[] = {
		// Prefix length too big
		[0] = { "10.0.0.0/33", NULL },
		// Prefix length is negative
		[1] = { "10.0.0.0/-1", NULL },
		// Prefix length is not a number
		[2] = { "10.0.0.0/foo", NULL },
		// Input is not a network prefix
		[3] = { "this is not an IP address", NULL },
	};

	for (i = 0; i < __arraycount(invalid4); i++) {
		fprintf(stderr, "invalid4[%u]: %s\n", i, invalid4[i].input);
		if (invalid4[i].xfail)
			atf_tc_expect_fail("%s", invalid4[i].xfail);
		ret = inet_net_pton(AF_INET, invalid4[i].input, &addr4,
		    sizeof(addr4));
		ATF_CHECK_EQ_MSG(ret, -1,
		    "inet_net_pton failed to fail on invalid4[i] = %s",
		    invalid4[i].input);
		if (invalid4[i].xfail)
			atf_tc_expect_pass();
	}

	static const struct {
		const char *input;
		const char *xfail;
	} invalid6[] = {
		// Prefix length too big
		[0] = { "2001:db8::/129", NULL },
		// Prefix length is negative
		[1] = { "2001:db8::/-1", NULL },
		// Prefix length is not a number
		[2] = { "2001:db8::/foo", NULL },
		// Input is not a network prefix
		[3] = { "this is not an IP address", NULL },
		// :: is one or more group of zeroes, not zero or more
		[4] = { "1::2:3:4:5:6:7:8/16",
		    "PR lib/59741: issues in inet_cidr_ntop/pton, inet_net_ntop/pton"},
		// Too many groups
		[5] = { "1:2:3:4:5:6:7:8:9/16", NULL },
		[6] = { ":2:3:4:5:6:7:8:9/16", NULL },
		[7] = { "1:2:3:4:5:6:7:8:/16", NULL },
	};

	for (i = 0; i < __arraycount(invalid6); i++) {
		fprintf(stderr, "invalid6[%u]: %s\n", i, invalid6[i].input);
		if (invalid6[i].xfail)
			atf_tc_expect_fail("%s", invalid6[i].xfail);
		ret = inet_net_pton(AF_INET6, invalid6[i].input, &addr6,
		    sizeof(addr6));
		ATF_CHECK_EQ_MSG(ret, -1,
		    "inet_net_pton failed to fail on invalid6[i] = %s",
		    invalid6[i].input);
		if (invalid6[i].xfail)
			atf_tc_expect_pass();
	}
}

ATF_TC_WITHOUT_HEAD(inet_net_ntop_invalid);
ATF_TC_BODY(inet_net_ntop_invalid, tc)
{
	struct in_addr addr4 = {};
	struct in6_addr addr6 = {};
	char strbuf[INET6_ADDRSTRLEN + 4 + 1];

	/*
	 * Passing a buffer which is too small should not overrun the buffer.
	 * Test this by initialising the buffer to 'Z', and only providing
	 * part of it to the function.
	 */

	memset(strbuf, 'Z', sizeof(strbuf));
	ATF_CHECK_ERRNO(EMSGSIZE,
	    inet_net_ntop(AF_INET6, &addr6, 128, strbuf, 1) == NULL);
	ATF_CHECK_EQ(strbuf[1], 'Z');

	memset(strbuf, 'Z', sizeof(strbuf));
	ATF_CHECK_ERRNO(EMSGSIZE,
	    inet_net_ntop(AF_INET, &addr4, 32, strbuf, 1) == NULL);
	ATF_CHECK_EQ(strbuf[1], 'Z');

	/* Check that invalid prefix lengths return an error */

	ATF_CHECK_ERRNO(EINVAL,
	    inet_net_ntop(AF_INET6, &addr6, 129, strbuf,
		sizeof(strbuf)) == NULL);
	ATF_CHECK_ERRNO(EINVAL,
	    inet_net_ntop(AF_INET6, &addr6, -1, strbuf,
		sizeof(strbuf)) == NULL);

	ATF_CHECK_ERRNO(EINVAL,
	    inet_net_ntop(AF_INET, &addr4, 33, strbuf,
		sizeof(strbuf)) == NULL);
	ATF_CHECK_ERRNO(EINVAL,
	    inet_net_ntop(AF_INET, &addr4, -1, strbuf,
		sizeof(strbuf)) == NULL);
}

ATF_TP_ADD_TCS(tp)
{

	ATF_TP_ADD_TC(tp, inet_net_inet4);
	ATF_TP_ADD_TC(tp, inet_net_inet6);
	ATF_TP_ADD_TC(tp, inet_net_pton_invalid);
	ATF_TP_ADD_TC(tp, inet_net_ntop_invalid);

	return atf_no_error();
}
