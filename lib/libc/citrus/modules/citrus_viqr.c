/* $NetBSD: citrus_viqr.c,v 1.15 2026/12/22 04:57:08 riastradh Exp $ */

/*-
 * Copyright (c)2006 Citrus Project,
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
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 */

/*
 * VIQR: VIetnamese Quoted-Readable, a convention for writing
 * Vietnamese letters using 7-bit ASCII which arose out of Usenet in
 * the early 1990s.
 *
 * Viest-Std Group, _Vietnamese Character Encoding Standardization
 * Report: VISCII and VIQR 1.1 Character Encoding Specification_,
 * September 1992
 * https://vietstd.sourceforge.net/report/rep92.htm
 * https://web.archive.org/web/20250612060714/https://vietstd.sourceforge.net/report/rep92.htm
 *
 * More information:
 *
 * Viet-Std Group, _The VIQR Convention_, 2014-12-17
 * https://vietstd.sourceforge.net/document/viqr.htm
 * https://web.archive.org/web/20251116161959/https://vietstd.sourceforge.net/document/viqr.htm
 *
 * IETF RFC 1456: _Conventions for Encoding the Vietnamese Language,
 * VISCII: VIetnamese Standard Code for Information Interchange, VIQR:
 * VIetnamese Quoted-Readable Specification, Revision 1.1_, May 1993
 * https://www.rfc-editor.org/rfc/rfc1456.html
 *
 * This module does not implement all of VIQR -- it is missing the
 * shift sequences \L, \M, and \V, as well as a number of mnemonics
 * such as dd for đ (LATIN SMALL LETTER D WITH STROKE), and the closure
 * byte <CLS> \x01.
 */

#include <sys/cdefs.h>
#if defined(LIBC_SCCS) && !defined(lint)
__RCSID("$NetBSD: citrus_viqr.c,v 1.15 2026/12/22 04:57:08 riastradh Exp $");
#endif /* LIBC_SCCS and not lint */

#include <sys/queue.h>
#include <sys/types.h>
#include <assert.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <wchar.h>
#include <limits.h>

#include "citrus_namespace.h"
#include "citrus_types.h"
#include "citrus_bcs.h"
#include "citrus_module.h"
#include "citrus_ctype.h"
#include "citrus_stdenc.h"
#include "citrus_viqr.h"

#define ESCAPE	'\\'

/*
 * this table generated from RFC 1456.
 */
static const char *mnemonic_rfc1456[0x100] = {
  NULL , NULL , "A(?", NULL , NULL , "A(~", "A^~", NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , "Y?" , NULL , NULL , NULL ,
  NULL , "Y~" , NULL , NULL , NULL , NULL , "Y." , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  NULL , NULL , NULL , NULL , NULL , NULL , NULL , NULL ,
  "A." , "A('", "A(`", "A(.", "A^'", "A^`", "A^?", "A^.",
  "E~" , "E." , "E^'", "E^`", "E^?", "E^~", "E^.", "O^'",
  "O^`", "O^?", "O^~", "O^.", "O+.", "O+'", "O+`", "O+?",
  "I." , "O?" , "O." , "I?" , "U?" , "U~" , "U." , "Y`" ,
  "O~" , "a('", "a(`", "a(.", "a^'", "a^`", "a^?", "a^.",
  "e~" , "e." , "e^'", "e^`", "e^?", "e^~", "e^.", "o^'",
  "o^`", "o^?", "o^~", "O+~", "O+" , "o^.", "o+`", "o+?",
  "i." , "U+.", "U+'", "U+`", "U+?", "o+" , "o+'", "U+" ,
  "A`" , "A'" , "A^" , "A~" , "A?" , "A(" , "a(?", "a(~",
  "E`" , "E'" , "E^" , "E?" , "I`" , "I'" , "I~" , "y`" ,
  "DD" , "u+'", "O`" , "O'" , "O^" , "a." , "y?" , "u+`",
  "u+?", "U`" , "U'" , "y~" , "y." , "Y'" , "o+~", "u+" ,
  "a`" , "a'" , "a^" , "a~" , "a?" , "a(" , "u+~", "a^~",
  "e`" , "e'" , "e^" , "e?" , "i`" , "i'" , "i~" , "i?" ,
  "dd" , "u+.", "o`" , "o'" , "o^" , "o~" , "o?" , "o." ,
  "u." , "u`" , "u'" , "u~" , "u?" , "y'" , "o+.", "U+~",
};

typedef struct {
	const char *name;
	wchar_t value;
} mnemonic_def_t;

static const mnemonic_def_t mnemonic_ext[] = {
/* add extra mnemonic here (should be sorted by wchar_t order). */
};
static const size_t mnemonic_ext_size =
	sizeof(mnemonic_ext) / sizeof(mnemonic_def_t);

static const char *
mnemonic_ext_find(wchar_t wc, const mnemonic_def_t *head, size_t n)
{
	const mnemonic_def_t *mid;

	_DIAGASSERT(head != NULL);

	for (; n > 0; n >>= 1) {
		mid = head + (n >> 1);
		if (mid->value == wc) {
			return mid->name;
		} else if (mid->value < wc) {
			head = mid + 1;
			--n;
		}
	}
	return NULL;
}

struct mnemonic_t;
typedef TAILQ_HEAD(mnemonic_list_t, mnemonic_t) mnemonic_list_t;
typedef struct mnemonic_t {
	TAILQ_ENTRY(mnemonic_t) entry;
	int ascii;
	struct mnemonic_t *parent;
	mnemonic_list_t child;
	wchar_t value;
} mnemonic_t;

static mnemonic_t *
mnemonic_list_find(mnemonic_list_t *ml, int ch)
{
	mnemonic_t *m;

	_DIAGASSERT(ml != NULL);

	TAILQ_FOREACH(m, ml, entry) {
		if (m->ascii == ch)
			return m;
	}

	return NULL;
}

static mnemonic_t *
mnemonic_create_internal(mnemonic_t *parent, int ascii, wchar_t value)
{
	mnemonic_t *m;

	_DIAGASSERT((unsigned char)ascii != (unsigned char)ESCAPE);

	m = malloc(sizeof(*m));
	if (m != NULL) {
		m->parent = parent;
		m->ascii = ascii;
		m->value = value;
		TAILQ_INIT(&m->child);
	}

	return m;
}

static mnemonic_t *
mnemonic_create_root(int ascii, wchar_t value)
{

	return mnemonic_create_internal(NULL, ascii, value);
}

static mnemonic_t *
mnemonic_create(mnemonic_t *parent, int ascii, wchar_t value)
{

	_DIAGASSERT(parent != NULL);
	return mnemonic_create_internal(parent, ascii, value);
}

static int
mnemonic_append_child(mnemonic_t *m, const char *s,
	wchar_t value, wchar_t invalid)
{
	int ch;
	mnemonic_t *m0;

	_DIAGASSERT(m != NULL);
	_DIAGASSERT(s != NULL);

	ch = (unsigned char)*s++;
	if (ch == '\0')
		return EINVAL;
	m0 = mnemonic_list_find(&m->child, ch);
	if (m0 == NULL) {
		m0 = mnemonic_create(m, ch, (wchar_t)ch);
		if (m0 == NULL)
			return ENOMEM;
		TAILQ_INSERT_TAIL(&m->child, m0, entry);
	}
	m = m0;
	for (m0 = NULL; (ch = (unsigned char)*s) != '\0'; ++s) {
		m0 = mnemonic_list_find(&m->child, ch);
		if (m0 == NULL) {
			m0 = mnemonic_create(m, ch, invalid);
			if (m0 == NULL)
				return ENOMEM;
			TAILQ_INSERT_TAIL(&m->child, m0, entry);
		}
		m = m0;
	}
	if (m0 == NULL)
		return EINVAL;
	m0->value = value;

	return 0;
}

static void
mnemonic_destroy(mnemonic_t *m)
{
	mnemonic_t *m0, *n;

	_DIAGASSERT(m != NULL);

	TAILQ_FOREACH_SAFE(m0, &m->child, entry, n)
		mnemonic_destroy(m0);
	free(m);
}

typedef struct {
	size_t mb_cur_max;
	wchar_t invalid;
	mnemonic_t *mroot;
} _VIQREncodingInfo;

typedef struct {
	unsigned char chlen;
	char ch[MB_LEN_MAX];
} _VIQRState;

__CTASSERT(__arraycount(((_VIQRState *)0)->ch) <= CHAR_MAX);

typedef struct {
	_VIQREncodingInfo	ei;
	struct {
		/* for future multi-locale facility */
		_VIQRState	s_mblen;
		_VIQRState	s_mbrlen;
		_VIQRState	s_mbrtowc;
		_VIQRState	s_mbtowc;
		_VIQRState	s_mbsrtowcs;
		_VIQRState	s_mbsnrtowcs;
		_VIQRState	s_wcrtomb;
		_VIQRState	s_wcsrtombs;
		_VIQRState	s_wcsnrtombs;
		_VIQRState	s_wctomb;
	} states;
} _VIQRCTypeInfo;

#define _CEI_TO_EI(_cei_)		(&(_cei_)->ei)
#define _CEI_TO_STATE(_cei_, _func_)	(_cei_)->states.s_##_func_

#define _FUNCNAME(m)			_citrus_VIQR_##m
#define _ENCODING_INFO			_VIQREncodingInfo
#define _CTYPE_INFO			_VIQRCTypeInfo
#define _ENCODING_STATE			_VIQRState
#define _ENCODING_MB_CUR_MAX(_ei_)	(_ei_)->mb_cur_max
#define _ENCODING_IS_STATE_DEPENDENT		1
#define _STATE_NEEDS_EXPLICIT_INIT(_ps_)	0

static __inline void
/*ARGSUSED*/
_citrus_VIQR_init_state(_VIQREncodingInfo * __restrict ei,
	_VIQRState * __restrict psenc)
{
	/* ei may be unused */
	_DIAGASSERT(psenc != NULL);

	psenc->chlen = 0;
}

static __inline void
/*ARGSUSED*/
_citrus_VIQR_pack_state(_VIQREncodingInfo * __restrict ei,
	void *__restrict pspriv, const _VIQRState * __restrict psenc)
{
	/* ei may be unused */
	_DIAGASSERT(pspriv != NULL);
	_DIAGASSERT(psenc != NULL);

	memcpy(pspriv, (const void *)psenc, sizeof(*psenc));
}

static __inline void
/*ARGSUSED*/
_citrus_VIQR_unpack_state(_VIQREncodingInfo * __restrict ei,
	_VIQRState * __restrict psenc, const void * __restrict pspriv)
{
	/* ei may be unused */
	_DIAGASSERT(psenc != NULL);
	_DIAGASSERT(pspriv != NULL);

	memcpy((void *)psenc, pspriv, sizeof(*psenc));
}

static int
_citrus_VIQR_mbrtowc_priv(_VIQREncodingInfo * __restrict ei,
	wchar_t * __restrict pwc, const char ** __restrict s, size_t n,
	_VIQRState * __restrict psenc, size_t * __restrict nresult)
{
	const char *s0;
	wchar_t wc;
	mnemonic_t *m, *m0;
	size_t i;
	int ch, escape;

	_DIAGASSERT(ei != NULL);
	/* pwc may be null */
	_DIAGASSERT(s != NULL);
	_DIAGASSERT(psenc != NULL);
	_DIAGASSERT(nresult != NULL);

	if (*s == NULL) {
		_citrus_VIQR_init_state(ei, psenc);
		*nresult = (size_t)_ENCODING_IS_STATE_DEPENDENT;
		return 0;
	}
	s0 = *s;

	_DIAGASSERT(psenc->chlen <= sizeof(psenc->ch));

	/*
	 * Consider input formed by concatenating the buffer at
	 * psenc->ch of psenc->chlen bytes with the caller's additional
	 * n bytes.  Pull input from the caller byte by byte into
	 * psenc->ch.  At what point can we determine an unambiguous
	 * output to produce?
	 *
	 * Examples (read backslash literally):
	 *
	 * - "a" -- ambiguous, could be extended to "a'", "a^", "a^'",
	 *   or any of various others
	 * - "a^" -- ambiguous, could be extended to "a^'", "a^`", or
	 *   any of various others
	 * - "\" -- ambiguous, could be extended into any escaped char
	 *
	 * - "a\" -- unambiguously "a" (LATIN SMALL LETTER A) followed
	 *   by a partial escape
	 * - "a^'" -- unambiguously "ấ" (LATIN SMALL LETTER A WITH
	 *   CIRCUMFLEX AND ACUTE)
	 * - "\\" -- unambiguously "\" (an escaped backslash)
	 *
	 * Invariant: psenc->ch[0,psenc->chlen) contains an ambiguous
	 * sequence that can only be determined by at least one more
	 * byte.
	 */
	i = 0;
	m = ei->mroot;
	for (escape = 0;;) {
		_DIAGASSERT(i > 0 || m == ei->mroot);
		_DIAGASSERT(i == 1 || !escape);
		_DIAGASSERT(psenc->chlen < __arraycount(psenc->ch));
		_DIAGASSERT(i <= psenc->chlen);

		/*
		 * When we've exhausted the internal buffer, fetch a
		 * byte of the caller's additional input.  If we've
		 * exhausted that, bail (but keep the state updates so
		 * far).
		 */
		if (i == psenc->chlen) {
			if (n-- < 1) {
				*s = s0;
				*nresult = (size_t)-2;
				return 0;
			}
			_DIAGASSERT(psenc->chlen < __arraycount(psenc->ch));
			psenc->ch[psenc->chlen++] = *s0++;
		}
		_DIAGASSERT(i < psenc->chlen);
		ch = (unsigned char)psenc->ch[i++];

		/*
		 * Check whether we have to escape this character, or
		 * whether this is the start of an escape sequence.
		 * (Mnemonics cannot involve the escape character.)
		 */
		if (escape != 0) {
			/*
			 * We had just "\" before and now we have the
			 * character to escape, so stop here.
			 */
			_DIAGASSERT(i == 2);
			break;
		}
		if (ch == ESCAPE) {
			/*
			 * This is the start of an escape sequence.
			 *
			 * => If we had anything in the buffer already,
			 *    push it out but keep the backslash in.
			 *
			 * => Otherwise, move on to the next byte of
			 *    input -- the character to escape.
			 */
			if (m != ei->mroot) {
				_DIAGASSERT(i >= 2);
				i--;
				break;
			} else {
				_DIAGASSERT(i == 1);
			}
			escape = 1;
			continue;
		}

		/*
		 * Not an escape sequence.  Look for a possible
		 * extension of the prefix we had so far toward a
		 * longer mnemonic.
		 */
		m0 = mnemonic_list_find(&m->child, ch);
		if (m0 == NULL) {
			/*
			 * The prefix we had before ch cannot be
			 * extended by ch toward a mnemonic.  If it had
			 * anything in it (m != ei->mroot), leave ch in
			 * the buffer and back up to the position
			 * before it.  Otherwise (m == ei->mroot), just
			 * yield ch itself as the next character.
			 */
			_DIAGASSERT(i >= 1);
			if (m != ei->mroot) {
				_DIAGASSERT(i >= 2);
				i--;
			}
			break;
		}

		/*
		 * The prefix we had so far can be extended by ch
		 * toward a longer mnemonic.  (All prefixes of the
		 * mnemonics as defined in VIQR are also valid
		 * mnemonics, so there is no chance we need to back up
		 * -- if not, the assertion below could fail.)  But can
		 * it be extended any further to an even longer one?
		 */
		_DIAGASSERT(m0->value != ei->invalid);
		m = m0;
		if (TAILQ_EMPTY(&m->child)) {
			/*
			 * What we have cannot be extended by _any_
			 * byte toward a mnemonic.  Stop here and
			 * eagerly yield what we have -- don't wait for
			 * additional input; it can't change the next
			 * result.
			 */
			break;
		}
	}

	/*
	 * Consume bytes [0,i) of the buffer and leave the rest.
	 */
	_DIAGASSERT(i <= psenc->chlen);
	_DIAGASSERT(psenc->chlen <= sizeof(psenc->ch));
	psenc->chlen -= i;
	memmove(&psenc->ch[0], &psenc->ch[i], psenc->chlen);

	/*
	 * If we didn't find any matching mnemonic, yield the last
	 * (only) byte of input so far.  Otherwise, yield the
	 * mnemonic's value.
	 */
	_DIAGASSERT(m == ei->mroot || m->value != ei->invalid);
	wc = (m == ei->mroot) ? (wchar_t)ch : m->value;
	if (pwc != NULL)
		*pwc = wc;

	/*
	 * Report the number of bytes consumed, or zero if we returned
	 * the null character (silly mbrtowc(3) API), and advance the
	 * caller's pointer (so they can actually find the number of
	 * bytes consumed).
	 */
	*nresult = (size_t)(wc == 0 ? 0 : s0 - *s);
	*s = s0;

	return 0;
}

static int
_citrus_VIQR_wcrtomb_priv(_VIQREncodingInfo * __restrict ei,
	char * __restrict s, size_t n, wchar_t wc,
	_VIQRState * __restrict psenc, size_t * __restrict nresult)
{
	mnemonic_t *m;
	int ch, r1, r2, escape;
	const char *p;
	char outbuf[3];
	unsigned i, nout;

	_DIAGASSERT(ei != NULL);
	_DIAGASSERT(s != NULL);
	_DIAGASSERT(psenc != NULL);
	_DIAGASSERT(nresult != NULL);

	/*
	 * Consider encoding the sequence of characters
	 *
	 *	a	^
	 *
	 * successively.  This must yield the bytes "a\^" because "a^"
	 * would represent `â' (LATIN SMALL LETTER A WITH CIRCUMFLEX),
	 * so we have to escape the last byte of output.
	 *
	 * Similarly, encoding the sequence of characters
	 *
	 *	â	'
	 *
	 * successively must yield the bytes "a^\'" because "a^'" would
	 * represent `ấ' (LATIN SMALL LETTER A WITH CIRCUMFLEX AND
	 * ACUTE), so we have to escape the last byte of output.
	 *
	 * To implement this, we record a buffer of the last output
	 * bytes that could be extended to inadvertently form a
	 * mnemonic, so that we can decide whether to escape the next
	 * byte.
	 *
	 * So we have as input:
	 *
	 * - A buffer of recent output bytes psenc->ch[0,psenc->chlen)
	 *   which could inadvertently form a mnemonic if we append the
	 *   wrong byte to it without an escape.
	 *
	 * - A character to output, which might need to be represented
	 *   by a mnemonic itself.
	 *
	 * We assume that the maximum mnemonic length is 3, so we only
	 * need to record the last two bytes.
	 */
	_DIAGASSERT(psenc->chlen <= 2);
	__CTASSERT(2 <= __arraycount(psenc->ch));

	if ((uint32_t)wc <= 0xFF) {
		p = mnemonic_rfc1456[wc & 0xFF];
		if (p != NULL)
			goto mnemonic_found;

		ch = (unsigned int)wc;
		if (psenc->chlen == 0) {
			/*
			 * Nothing buffered to worry about.
			 */
			m = NULL;
		} else {
			/*
			 * We have a prefix buffered that could combine
			 * with the next byte to inadvertently form a
			 * mnemonic.  See whether it actually does.
			 */
			m = ei->mroot;
			for (i = 0; i < psenc->chlen; i++) {
				m = mnemonic_list_find(&m->child,
				    psenc->ch[i]);
				_DIAGASSERT(m != NULL);
				if (m == NULL)
					return EINVAL;
			}
			_DIAGASSERT(m != NULL);
			_DIAGASSERT(m != ei->mroot);
			m = mnemonic_list_find(&m->child, ch);
		}
		if (m != NULL) {
			/*
			 * Previous output would combine with this
			 * character to inadvertently form a mnemonic,
			 * so we have to escape this character.
			 */
			escape = 1;
			outbuf[0] = ESCAPE;
			outbuf[1] = ch;
			nout = 2;
		} else {
			/*
			 * No mnemonic can be formed by this character,
			 * so no need to escape. it
			 */
			escape = 0;
			outbuf[0] = ch;
			nout = 1;
		}
		p = outbuf;
	} else {
		p = mnemonic_ext_find(wc, &mnemonic_ext[0], mnemonic_ext_size);
		if (p == NULL) {
			*nresult = (size_t)-1;
			return EILSEQ;
		} else {
mnemonic_found:
			escape = 0;
			nout = strlen(p);
		}
	}

	/*
	 * If the caller didn't provide enough space, bail.  If they
	 * did, copy out the new bytes, possibly including an escape.
	 */
	if (n < nout)
		goto e2big;
	memcpy(s, p, nout);
	*nresult = nout;

	/*
	 * If we just produced an escape, it can't be extended into a
	 * mnemonic with the next byte no matter what the next byte is,
	 * so don't buffer anything.  Consider, e.g., encoding two D's
	 * in a row, giving "D\D", followed by a third D; in isolation,
	 * DD encodes Đ (LATIN CAPITAL LETTER D WITH STROKE), but in
	 * context, "D\DD" is correct, with no need (though it wouldn't
	 * hurt) to escape the third D because the second one is
	 * already in an escape and so cannot start a mnemonic.
	 */
	if (escape) {
		psenc->chlen = 0;
		return 0;
	}

	/*
	 * If the last byte of output could be extended into a mnemonic
	 * with the next byte, buffer it -- unless it was preceded by
	 * an escape.  In this case, with the mnemonics in VIQR, it is
	 * not possible for the last two bytes to _also_ be extensible,
	 * so we don't have to worry about both cases.
	 */
	r1 = p[nout - 1];
	if ((m = mnemonic_list_find(&ei->mroot->child, r1)) != NULL &&
	    !TAILQ_EMPTY(&m->child)) {
		psenc->ch[0] = r1;
		psenc->chlen = 1;
		return 0;
	}

	/*
	 * If the last two bytes of output could be extended into a
	 * mnemonic with the next byte, buffer them.  All mnemonics are
	 * at most three bytes long, so there is no need to test
	 * further.
	 */
	if (nout >= 2 || psenc->chlen >= 1) {
		r2 = nout >= 2 ? p[nout - 2] : psenc->ch[psenc->chlen - 1];
		if ((m = mnemonic_list_find(&ei->mroot->child, r2)) != NULL &&
		    (m = mnemonic_list_find(&m->child, r1)) != NULL &&
		    !TAILQ_EMPTY(&m->child)) {
			psenc->ch[0] = r2;
			psenc->ch[1] = r1;
			psenc->chlen = 2;
			return 0;
		}
	}

	/*
	 * Next byte can't extend any preceding bytes into a mnemonic,
	 * so no need to record them.
	 */
	psenc->chlen = 0;
	return 0;

e2big:
	*nresult = (size_t)-1;
	return E2BIG;
}

static int
/* ARGSUSED */
_citrus_VIQR_put_state_reset(_VIQREncodingInfo * __restrict ei,
	char * __restrict s, size_t n, _VIQRState * __restrict psenc,
	size_t * __restrict nresult)
{
	/* ei may be unused */
	_DIAGASSERT(s != NULL);
	_DIAGASSERT(psenc != NULL);
	_DIAGASSERT(nresult != NULL);

	switch (psenc->chlen) {
	case 0: case 1:
		break;
	default:
		return EINVAL;
	}
	*nresult = 0;
	psenc->chlen = 0;

	return 0;
}

static __inline int
/*ARGSUSED*/
_citrus_VIQR_stdenc_wctocs(_VIQREncodingInfo * __restrict ei,
	_csid_t * __restrict csid, _index_t * __restrict idx, wchar_t wc)
{
	/* ei may be unused */
	_DIAGASSERT(csid != NULL);
	_DIAGASSERT(idx != NULL);

	*csid = 0;
	*idx = (_index_t)wc;

	return 0;
}

static __inline int
/*ARGSUSED*/
_citrus_VIQR_stdenc_cstowc(_VIQREncodingInfo * __restrict ei,
	wchar_t * __restrict pwc, _csid_t csid, _index_t idx)
{
	/* ei may be unused */
	_DIAGASSERT(pwc != NULL);

	if (csid != 0)
		return EILSEQ;
	*pwc = (wchar_t)idx;

	return 0;
}

static void
_citrus_VIQR_encoding_module_uninit(_VIQREncodingInfo *ei)
{
	_DIAGASSERT(ei != NULL);

	mnemonic_destroy(ei->mroot);
}

static int
/*ARGSUSED*/
_citrus_VIQR_encoding_module_init(_VIQREncodingInfo * __restrict ei,
	const void * __restrict var, size_t lenvar)
{
	int errnum;
	const char *s;
	size_t i, n;
	const mnemonic_def_t *p;

	_DIAGASSERT(ei != NULL);
	/* var may be unused */

	ei->mb_cur_max = 1;
	ei->invalid = (wchar_t)-1;
	ei->mroot = mnemonic_create_root('\0', ei->invalid);
	if (ei->mroot == NULL)
		return ENOMEM;
	for (i = 0; i < sizeof(mnemonic_rfc1456) / sizeof(const char *); ++i) {
		s = mnemonic_rfc1456[i];
		if (s == NULL)
			continue;
		n = strlen(s);
		_DIAGASSERT(n <= MB_LEN_MAX);
		if (ei->mb_cur_max < n)
			ei->mb_cur_max = n;
		errnum = mnemonic_append_child(ei->mroot,
		    s, (wchar_t)i, ei->invalid);
		if (errnum != 0) {
			_citrus_VIQR_encoding_module_uninit(ei);
			return errnum;
		}
	}
	for (i = 0; i < mnemonic_ext_size; ++i) {
		p = &mnemonic_ext[i];
		_DIAGASSERT(p != NULL && p->name != NULL);
		n = strlen(p->name);
		_DIAGASSERT(n <= MB_LEN_MAX);
		if (ei->mb_cur_max < n)
			ei->mb_cur_max = n;
		errnum = mnemonic_append_child(ei->mroot,
		    p->name, p->value, ei->invalid);
		if (errnum != 0) {
			_citrus_VIQR_encoding_module_uninit(ei);
			return errnum;
		}
	}

	return 0;
}

static __inline int
/*ARGSUSED*/
_citrus_VIQR_stdenc_get_state_desc_generic(_VIQREncodingInfo * __restrict ei,
	_VIQRState * __restrict psenc, int * __restrict rstate)
{
	/* ei may be unused */
	_DIAGASSERT(psenc != NULL);
	_DIAGASSERT(rstate != NULL);

	*rstate = (psenc->chlen == 0)
	    ? _STDENC_SDGEN_INITIAL
	    : _STDENC_SDGEN_INCOMPLETE_CHAR;

	return 0;
}

/* ----------------------------------------------------------------------
 * public interface for ctype
 */

_CITRUS_CTYPE_DECLS(VIQR);
_CITRUS_CTYPE_DEF_OPS(VIQR);

#include "citrus_ctype_template.h"

/* ----------------------------------------------------------------------
 * public interface for stdenc
 */

_CITRUS_STDENC_DECLS(VIQR);
_CITRUS_STDENC_DEF_OPS(VIQR);

#include "citrus_stdenc_template.h"
