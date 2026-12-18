/*	$NetBSD: test_cfx.c,v 1.1.1.4 2026/12/18 19:46:42 christos Exp $	*/

/*
 * Copyright (c) 2006 Kungliga Tekniska Högskolan
 * (Royal Institute of Technology, Stockholm, Sweden).
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of KTH nor the names of its contributors may be
 *    used to endorse or promote products derived from this software without
 *    specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY KTH AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL KTH OR ITS CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "gsskrb5_locl.h"

/*
 * Check that the clear-text EC field of a sealed wrap token cannot move
 * the encrypted copy of the token header outside the buffers the IOV API
 * was given.
 *
 * _gssapi_unwrap_cfx_iov() takes the encrypted header copy to be at
 * header.length - k5hsize - k5tsize - EC - 16 in the HEADER/DATA layout,
 * or at the start of the TRAILER buffer with length EC + 16 in the
 * HEADER/DATA/TRAILER layout, and reads EC + 16 bytes from there before
 * the HMAC is verified.  Neither of the buffer-length checks that precede
 * this accounts for EC, so an attacker-chosen EC is an out-of-bounds read
 * of up to 64 KiB + 16 bytes.
 *
 * For each layout an honest token must verify, and the same token with
 * only EC changed must be rejected as GSS_S_DEFECTIVE_TOKEN.
 */

static gsskrb5_ctx
iov_ctx(krb5_context context, krb5_crypto crypto, int local)
{
    gsskrb5_ctx ctx;
    krb5_error_code ret;

    ctx = calloc(1, sizeof(*ctx));
    if (ctx == NULL)
	krb5_errx(context, 1, "calloc");

    HEIMDAL_MUTEX_init(&ctx->ctx_id_mutex);
    ctx->more_flags = IS_CFX | (local ? LOCAL : 0);
    ctx->crypto = crypto;

    ret = krb5_auth_con_init(context, &ctx->auth_context);
    if (ret)
	krb5_err(context, 1, ret, "krb5_auth_con_init");

    return ctx;
}

static void
iov_ctx_free(krb5_context context, gsskrb5_ctx ctx)
{
    krb5_auth_con_free(context, ctx->auth_context);
    HEIMDAL_MUTEX_destroy(&ctx->ctx_id_mutex);
    free(ctx);
}

static void
iov_buf_copy(krb5_context context, gss_buffer_desc *dst,
	     const gss_buffer_desc *src)
{
    dst->length = src->length;
    dst->value = malloc(src->length ? src->length : 1);
    if (dst->value == NULL)
	krb5_errx(context, 1, "malloc");
    memcpy(dst->value, src->value, src->length);
}

/*
 * Unwrap a copy of the wrapped buffers in wiov with the clear-text EC
 * field of the header copy set to ec.  The decrypted copy of the DATA
 * buffer is returned in *plain when the token verified.
 */

static OM_uint32
iov_unwrap_copy(krb5_context context, gsskrb5_ctx acceptor,
		const gss_iov_buffer_desc *wiov, uint16_t ec,
		OM_uint32 *minor, gss_buffer_desc *plain)
{
    gss_iov_buffer_desc iov[3];
    gss_cfx_wrap_token token;
    OM_uint32 major;
    int conf;
    int i;

    /* unwrap decrypts in place, so work on copies of the wrapped buffers */
    memset(iov, 0, sizeof(iov));
    for (i = 0; i < 3; i++) {
	iov[i].type = GSS_IOV_BUFFER_TYPE(wiov[i].type);
	iov_buf_copy(context, &iov[i].buffer, &wiov[i].buffer);
    }

    token = (gss_cfx_wrap_token)iov[0].buffer.value;
    token->EC[0] = (ec >> 8) & 0xff;
    token->EC[1] = ec & 0xff;

    major = _gssapi_unwrap_cfx_iov(minor, acceptor, context,
				   &conf, NULL, iov, 3);

    if (major == GSS_S_COMPLETE)
	*plain = iov[1].buffer;
    else
	free(iov[1].buffer.value);
    free(iov[0].buffer.value);
    free(iov[2].buffer.value);

    return major;
}

static void
test_unwrap_iov_ec(krb5_context context, krb5_crypto crypto, int with_trailer)
{
    static const uint8_t msg[] = "the quick brown fox jumps over the lazy dog";
    const char *layout = with_trailer ? "HEADER/DATA/TRAILER" : "HEADER/DATA";
    static const uint16_t bad_ec[] = { 0x4000, 0xffff, 1 };
    uint8_t buf[sizeof(msg) - 1];
    gss_iov_buffer_desc wiov[3];
    gss_buffer_desc plain;
    gsskrb5_ctx initiator, acceptor;
    OM_uint32 major, minor;
    int conf;
    size_t i;

    initiator = iov_ctx(context, crypto, 1);
    acceptor = iov_ctx(context, crypto, 0);

    /* honest sealed token: HEADER and (optionally) TRAILER are allocated */
    memset(wiov, 0, sizeof(wiov));
    wiov[0].type = GSS_IOV_BUFFER_TYPE_HEADER | GSS_IOV_BUFFER_FLAG_ALLOCATE;
    wiov[1].type = GSS_IOV_BUFFER_TYPE_DATA;
    /* the wrap encrypts the DATA buffer in place */
    memcpy(buf, msg, sizeof(buf));
    wiov[1].buffer.value = buf;
    wiov[1].buffer.length = sizeof(buf);
    if (with_trailer)
	wiov[2].type = GSS_IOV_BUFFER_TYPE_TRAILER | GSS_IOV_BUFFER_FLAG_ALLOCATE;
    else
	wiov[2].type = GSS_IOV_BUFFER_TYPE_EMPTY;

    major = _gssapi_wrap_cfx_iov(&minor, initiator, context, 1, &conf, wiov, 3);
    if (major != GSS_S_COMPLETE)
	krb5_errx(context, 1, "%s layout: wrap: major %#x minor %u",
		  layout, (unsigned)major, (unsigned)minor);
    if (!conf)
	krb5_errx(context, 1, "%s layout: wrap not sealed", layout);

    major = iov_unwrap_copy(context, acceptor, wiov, 0, &minor, &plain);
    if (major != GSS_S_COMPLETE)
	krb5_errx(context, 1, "%s layout: honest token: major %#x minor %u",
		  layout, (unsigned)major, (unsigned)minor);
    if (plain.length != sizeof(msg) - 1 ||
	memcmp(plain.value, msg, sizeof(msg) - 1) != 0)
	krb5_errx(context, 1, "%s layout: honest token: plaintext mismatch",
		  layout);
    free(plain.value);

    /* same token, only the clear-text EC differs */
    for (i = 0; i < sizeof(bad_ec)/sizeof(bad_ec[0]); i++) {
	major = iov_unwrap_copy(context, acceptor, wiov, bad_ec[i], &minor, &plain);
	if (major != GSS_S_DEFECTIVE_TOKEN)
	    krb5_errx(context, 1, "%s layout: EC %#x: major %#x minor %u, "
		      "expected GSS_S_DEFECTIVE_TOKEN",
		      layout, (unsigned)bad_ec[i], (unsigned)major,
		      (unsigned)minor);
    }

    gss_release_buffer(&minor, &wiov[0].buffer);
    gss_release_buffer(&minor, &wiov[2].buffer);

    iov_ctx_free(context, initiator);
    iov_ctx_free(context, acceptor);
}

struct range {
    size_t lower;
    size_t upper;
};

struct range tests[] = {
    { 0, 1040 },
    { 2040, 2080 },
    { 4080, 5000 },
    { 8180, 8292 },
    { 9980, 10010 }
};

static void
test_range(const struct range *r, int integ,
	   krb5_context context, krb5_crypto crypto)
{
    krb5_error_code ret;
    size_t size, rsize;
    struct gsskrb5_ctx ctx;

    for (size = r->lower; size < r->upper; size++) {
	size_t cksumsize;
	uint16_t padsize;
	OM_uint32 minor;
	OM_uint32 max_wrap_size;

	ctx.crypto = crypto;

	ret = _gssapi_wrap_size_cfx(&minor,
				    &ctx,
				    context,
				    integ,
				    0,
				    size,
				    &max_wrap_size);
	if (ret)
	    krb5_errx(context, 1, "_gsskrb5cfx_max_wrap_length_cfx: %d", ret);
	if (max_wrap_size == 0)
	    continue;

	ret = _gsskrb5cfx_wrap_length_cfx(context,
					  crypto,
					  integ,
					  0,
					  max_wrap_size,
					  &rsize, &cksumsize, &padsize);
	if (ret)
	    krb5_errx(context, 1, "_gsskrb5cfx_wrap_length_cfx: %d", ret);

	if (size < rsize)
	    krb5_errx(context, 1,
		      "size (%d) < rsize (%d) for max_wrap_size %d",
		      (int)size, (int)rsize, (int)max_wrap_size);
    }
}

static void
test_special(krb5_context context, krb5_crypto crypto,
	     int integ, size_t testsize)
{
    krb5_error_code ret;
    size_t rsize;
    OM_uint32 max_wrap_size;
    size_t cksumsize;
    uint16_t padsize;
    struct gsskrb5_ctx ctx;
    OM_uint32 minor;

    ctx.crypto = crypto;

    ret = _gssapi_wrap_size_cfx(&minor,
				&ctx,
				context,
				integ,
				0,
				testsize,
				&max_wrap_size);
    if (ret)
      krb5_errx(context, 1, "_gsskrb5cfx_max_wrap_length_cfx: %d", ret);
    if (ret)
	krb5_errx(context, 1, "_gsskrb5cfx_max_wrap_length_cfx: %d", ret);

    ret = _gsskrb5cfx_wrap_length_cfx(context,
				      crypto,
				      integ,
				      0,
				      max_wrap_size,
				      &rsize, &cksumsize, &padsize);
    if (ret)
	krb5_errx(context, 1, "_gsskrb5cfx_wrap_length_cfx: %d", ret);

    if (testsize < rsize)
	krb5_errx(context, 1,
		  "testsize (%d) < rsize (%d) for max_wrap_size %d",
		  (int)testsize, (int)rsize, (int)max_wrap_size);
}




int
main(int argc, char **argv)
{
    static const krb5_enctype enctypes[] = {
	KRB5_ENCTYPE_AES256_CTS_HMAC_SHA1_96,
	KRB5_ENCTYPE_AES256_CTS_HMAC_SHA384_192
    };
    krb5_keyblock keyblock;
    krb5_error_code ret;
    krb5_context context;
    krb5_crypto crypto;
    int i, e;

    ret = krb5_init_context(&context);
    if (ret)
	errx(1, "krb5_context_init: %d", ret);

    ret = krb5_generate_random_keyblock(context,
					KRB5_ENCTYPE_AES256_CTS_HMAC_SHA1_96,
					&keyblock);
    if (ret)
	krb5_err(context, 1, ret, "krb5_generate_random_keyblock");

    ret = krb5_crypto_init(context, &keyblock, 0, &crypto);
    if (ret)
	krb5_err(context, 1, ret, "krb5_crypto_init");

    test_special(context, crypto, 1, 60);
    test_special(context, crypto, 0, 60);

    for (i = 0; i < sizeof(tests)/sizeof(tests[0]); i++) {
	test_range(&tests[i], 1, context, crypto);
	test_range(&tests[i], 0, context, crypto);
    }

    krb5_free_keyblock_contents(context, &keyblock);
    krb5_crypto_destroy(context, crypto);

    /* the EC check is independent of the enctype; the two enctypes use
     * different decrypt paths (EVP CTS cursor vs iov_coalesce) */
    for (e = 0; e < sizeof(enctypes)/sizeof(enctypes[0]); e++) {
	ret = krb5_generate_random_keyblock(context, enctypes[e], &keyblock);
	if (ret)
	    krb5_err(context, 1, ret, "krb5_generate_random_keyblock");

	ret = krb5_crypto_init(context, &keyblock, 0, &crypto);
	if (ret)
	    krb5_err(context, 1, ret, "krb5_crypto_init");

	/* "header" or "trailer" runs one layout only */
	if (argc < 2 || strcmp(argv[1], "header") == 0)
	    test_unwrap_iov_ec(context, crypto, 0);
	if (argc < 2 || strcmp(argv[1], "trailer") == 0)
	    test_unwrap_iov_ec(context, crypto, 1);

	krb5_free_keyblock_contents(context, &keyblock);
	krb5_crypto_destroy(context, crypto);
    }

    krb5_free_context(context);

    return 0;
}
