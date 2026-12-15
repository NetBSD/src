/*	$NetBSD: inet_net_ntop.c,v 1.7 2026/12/15 18:03:16 riastradh Exp $	*/
/*	$OpenBSD: inet_net_ntop.c,v 1.9 2019/07/03 03:24:04 deraadt Exp $	*/

/*
 * Copyright (c) 2012 by Gilles Chehade <gilles@openbsd.org>
 * Copyright (c) 1996,1999 by Internet Software Consortium.
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND INTERNET SOFTWARE CONSORTIUM DISCLAIMS
 * ALL WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL INTERNET SOFTWARE
 * CONSORTIUM BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL
 * DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR
 * PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS
 * ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
 * SOFTWARE.
 */

#include "namespace.h"

#include <sys/cdefs.h>
__RCSID("$NetBSD: inet_net_ntop.c,v 1.7 2026/12/15 18:03:16 riastradh Exp $");

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#undef assert
#define	assert	_DIAGASSERT

#ifdef __weak_alias
__weak_alias(inet_net_ntop,_inet_net_ntop)
#endif

static char *inet_net_ntop_ipv4(const u_char *, int, char *, size_t);
static char *inet_net_ntop_ipv6(const u_char *, int, char *, size_t);

/*
 * char *
 * inet_net_ntop(af, src, bits, dst, size)
 *	convert network number from network to presentation format.
 *	generates CIDR style result always.
 * return:
 *	pointer to dst, or NULL if an error occurred (check errno).
 * author:
 *	Paul Vixie (ISC), July 1996
 */
char *
inet_net_ntop(int af, const void *src, int bits, char *dst, size_t size)
{
	switch (af) {
	case AF_INET:
		return (inet_net_ntop_ipv4(src, bits, dst, size));
	case AF_INET6:
		return (inet_net_ntop_ipv6(src, bits, dst, size));
	default:
		errno = EAFNOSUPPORT;
		return (NULL);
	}
}

/*
 * static char *
 * inet_net_ntop_ipv4(src, bits, dst, size)
 *	convert IPv4 network number from network to presentation format.
 *	generates CIDR style result always.
 * return:
 *	pointer to dst, or NULL if an error occurred (check errno).
 * note:
 *	network byte order assumed.  this means 192.5.5.240/28 has
 *	0b11110000 in its fourth octet.
 * author:
 *	Paul Vixie (ISC), July 1996
 */
static char *
inet_net_ntop_ipv4(const u_char *src, int bits, char *dst, size_t size)
{
	char *odst = dst;
	u_int m;
	int b;
	char *ep;
	int advance;

	ep = dst + size;
	if (ep <= dst)
		goto emsgsize;

	if (bits < 0 || bits > 32) {
		errno = EINVAL;
		return (NULL);
	}
	if (bits == 0) {
		assert(ep >= dst);
		if ((size_t)(ep - dst) < sizeof "0")
			goto emsgsize;
		*dst++ = '0';
		*dst = '\0';
	}

	/* Format whole octets. */
	for (b = bits / 8; b > 0; b--) {
		assert(ep >= dst);
		if ((size_t)(ep - dst) < sizeof "255.")
			goto emsgsize;
		advance = snprintf(dst, (size_t)(ep - dst), "%u", *src++);
		if (advance <= 0 || advance >= ep - dst)
			goto emsgsize;
		dst += advance;
		if (b > 1) {
			if (dst + 1 >= ep)
				goto emsgsize;
			*dst++ = '.';
			*dst = '\0';
		}
	}

	/* Format partial octet. */
	b = bits % 8;
	if (b > 0) {
		if ((size_t)(ep - dst) < sizeof ".255")
			goto emsgsize;
		if (dst != odst)
			*dst++ = '.';
		m = ((1 << b) - 1) << (8 - b);
		advance = snprintf(dst, (size_t)(ep - dst), "%u", *src & m);
		if (advance <= 0 || advance >= ep - dst)
			goto emsgsize;
		dst += advance;
	}

	/* Format CIDR /width. */
	if ((size_t)(ep - dst) < sizeof "/32")
		goto emsgsize;
	advance = snprintf(dst, (size_t)(ep - dst), "/%u", bits);
	if (advance <= 0 || advance >= ep - dst)
		goto emsgsize;
	dst += advance;
	return (odst);

 emsgsize:
	errno = EMSGSIZE;
	return (NULL);
}

static char *
inet_net_ntop_ipv6(const u_char *src, int bits, char *dst, size_t size)
{
	struct in6_addr in6;
	int	ret;
	char	buf[sizeof("xxxx:xxxx:xxxx:xxxx:xxxx:xxxx:255:255:255:255/128")];

	if (bits < 0 || bits > 128) {
		errno = EINVAL;
		return (NULL);
	}

	/*
	 * Zero the host part of the address.
	 */
	memcpy(&in6, src, sizeof(in6));
	if (bits % 8)
		in6.s6_addr[bits/8] &= __BITS(7, 8 - (bits % 8));
	if (bits/8 < 15)
		memset(&in6.s6_addr[bits/8 + 1], 0, 16 - bits/8 - 1);

	/*
	 * Format the address normally.
	 *
	 * Note that for embedded IPv4 networks, e.g. with IPv4-mapped
	 * addresses like ::ffff:192.0.2.1, this does _not_ compact the
	 * network part the way that inet_net_ntop(AF_INET, ...) would:
	 * where 192.0.0.0/16 is compacted to 192.0/16,
	 * ::ffff:192.0.0.0/112 is written as such, not as
	 * `::ffff:192.0/112'.  If we tried to do that, we might have
	 * trouble with, e.g., 1.0.0.0/8, which would become
	 * `::ffff:1/104' which means something different!
	 */
	if (inet_ntop(AF_INET6, &in6, buf, size) == NULL) {
		if (errno == ENOSPC)
			errno = EMSGSIZE;
		return (NULL);
	}

	ret = snprintf(dst, size, "%s/%d", buf, bits);
	if ((size_t)ret >= size) {
		errno = EMSGSIZE;
		return (NULL);
	}

	return (dst);
}
