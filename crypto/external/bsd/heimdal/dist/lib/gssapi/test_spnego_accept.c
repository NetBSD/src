/*	$NetBSD: test_spnego_accept.c,v 1.1.1.1 2026/12/18 19:46:41 christos Exp $	*/

/*
 * Copyright (c) 2026 Kungliga Tekniska Högskolan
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
 * 3. Neither the name of the Institute nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE INSTITUTE AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE INSTITUTE OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

/*
 * SPNEGO acceptor regression tests (GHSA-3pcr-c632-6c5r).
 *
 * An initiator that sends no optimistic mechanism token, or an incomplete
 * one, and then a negTokenResp without a responseToken must not get
 * GSS_S_COMPLETE: the mechanism never completed, so there is no
 * mechanism context, no source name, and nothing was authenticated.
 *
 * Also check that the mechglue rejects per-message calls and name
 * operations on missing contexts and names instead of crashing.
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <krb5/roken.h>
#include <stdio.h>
#include <gssapi/gssapi.h>
#include <gssapi/gssapi_krb5.h>
#include <gssapi/gssapi_spnego.h>
#include <err.h>

/*
 * InitialContextToken {
 *   thisMech SPNEGO,
 *   negTokenInit {
 *     mechTypes { krb5 },
 *     mechToken 60 7f 06     -- truncated krb5 initial context token
 *   }
 * }
 *
 * The mechglue buffers the truncated token and returns
 * GSS_S_CONTINUE_NEEDED without having chosen a mechanism.
 */
static unsigned char neg_token_init_krb5_truncated[] = {
    0x60, 0x22,
      0x06, 0x06, 0x2b, 0x06, 0x01, 0x05, 0x05, 0x02,
      0xa0, 0x18,
        0x30, 0x16,
          0xa0, 0x0d,
            0x30, 0x0b,
              0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x12, 0x01, 0x02, 0x02,
          0xa2, 0x05,
            0x04, 0x03, 0x60, 0x7f, 0x06
};

/*
 * InitialContextToken {
 *   thisMech SPNEGO,
 *   negTokenInit { mechTypes { krb5 } }    -- no mechToken
 * }
 */
static unsigned char neg_token_init_krb5_no_token[] = {
    0x60, 0x1b,
      0x06, 0x06, 0x2b, 0x06, 0x01, 0x05, 0x05, 0x02,
      0xa0, 0x11,
        0x30, 0x0f,
          0xa0, 0x0d,
            0x30, 0x0b,
              0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x12, 0x01, 0x02, 0x02
};

/* negTokenResp { negState accept-incomplete }  -- no responseToken */
static unsigned char neg_token_resp_no_token[] = {
    0xa1, 0x07,
      0x30, 0x05,
        0xa0, 0x03, 0x0a, 0x01, 0x01
};

/* negTokenResp { }  -- no negState, no responseToken */
static unsigned char neg_token_resp_empty[] = {
    0xa1, 0x02,
      0x30, 0x00
};

/*
 * Returns 1 on failure, 0 on success, -1 if the acceptor rejected the
 * initial token (so the negTokenResp step could not be tested).
 */
static int
test_resp_without_token(unsigned char *init, size_t init_len,
                        unsigned char *resp, size_t resp_len,
                        const char *what)
{
    OM_uint32 major, minor, flags = 0;
    gss_ctx_id_t ctx = GSS_C_NO_CONTEXT;
    gss_buffer_desc in, out = GSS_C_EMPTY_BUFFER;
    gss_name_t src = GSS_C_NO_NAME;
    gss_OID mech = GSS_C_NO_OID;
    int failed = 0;

    in.value = init;
    in.length = init_len;
    major = gss_accept_sec_context(&minor, &ctx, GSS_C_NO_CREDENTIAL, &in,
                                   GSS_C_NO_CHANNEL_BINDINGS, &src, &mech,
                                   &out, &flags, NULL, NULL);
    gss_release_buffer(&minor, &out);
    if (major != GSS_S_CONTINUE_NEEDED) {
        failed = -1;
        goto out;
    }

    in.value = resp;
    in.length = resp_len;
    major = gss_accept_sec_context(&minor, &ctx, GSS_C_NO_CREDENTIAL, &in,
                                   GSS_C_NO_CHANNEL_BINDINGS, &src, &mech,
                                   &out, &flags, NULL, NULL);
    gss_release_buffer(&minor, &out);
    if (major == GSS_S_COMPLETE) {
        warnx("%s: negTokenResp without responseToken was accepted as "
              "GSS_S_COMPLETE (src_name %s)", what,
              src == GSS_C_NO_NAME ? "GSS_C_NO_NAME" : "set");
        failed = 1;
    } else if (!GSS_ERROR(major)) {
        warnx("%s: expected an error, got %#x", what, (unsigned)major);
        failed = 1;
    }

out:
    gss_release_name(&minor, &src);
    if (ctx != GSS_C_NO_CONTEXT)
        gss_delete_sec_context(&minor, &ctx, GSS_C_NO_BUFFER);
    return failed;
}

/*
 * A mechglue context whose mechanism was never chosen (here: an
 * initial token too short to identify a mechanism) must not be usable
 * for per-message calls.
 */
static int
test_mechless_context(void)
{
    OM_uint32 major, minor, flags = 0;
    gss_ctx_id_t ctx = GSS_C_NO_CONTEXT;
    gss_buffer_desc in, out = GSS_C_EMPTY_BUFFER;
    unsigned char truncated[] = { 0x60, 0x7f, 0x06 };
    int failed = 0;

    in.value = truncated;
    in.length = sizeof(truncated);
    major = gss_accept_sec_context(&minor, &ctx, GSS_C_NO_CREDENTIAL, &in,
                                   GSS_C_NO_CHANNEL_BINDINGS, NULL, NULL,
                                   &out, &flags, NULL, NULL);
    gss_release_buffer(&minor, &out);
    if (major != GSS_S_CONTINUE_NEEDED || ctx == GSS_C_NO_CONTEXT) {
        /* Nothing to test if the token wasn't buffered */
        if (ctx != GSS_C_NO_CONTEXT)
            gss_delete_sec_context(&minor, &ctx, GSS_C_NO_BUFFER);
        return 0;
    }

    in.value = rk_UNCONST("x");
    in.length = 1;
    major = gss_wrap(&minor, ctx, 0, GSS_C_QOP_DEFAULT, &in, NULL, &out);
    if (major != GSS_S_NO_CONTEXT) {
        warnx("gss_wrap on a mechanism-less context: %#x", (unsigned)major);
        failed = 1;
    }
    gss_release_buffer(&minor, &out);
    major = gss_get_mic(&minor, ctx, GSS_C_QOP_DEFAULT, &in, &out);
    if (major != GSS_S_NO_CONTEXT) {
        warnx("gss_get_mic on a mechanism-less context: %#x",
              (unsigned)major);
        failed = 1;
    }
    gss_release_buffer(&minor, &out);

    gss_delete_sec_context(&minor, &ctx, GSS_C_NO_BUFFER);
    return failed;
}

static int
test_null_names(void)
{
    OM_uint32 major, minor;
    gss_buffer_desc buf = GSS_C_EMPTY_BUFFER;
    gss_name_t name = GSS_C_NO_NAME;
    int failed = 0;
    int equal = 1;

    major = gss_export_name(&minor, GSS_C_NO_NAME, &buf);
    if (major != GSS_S_BAD_NAME) {
        warnx("gss_export_name(GSS_C_NO_NAME): %#x", (unsigned)major);
        failed = 1;
    }
    gss_release_buffer(&minor, &buf);

    major = gss_localname(&minor, GSS_C_NO_NAME, GSS_KRB5_MECHANISM, &buf);
    if (major != GSS_S_BAD_NAME) {
        warnx("gss_localname(GSS_C_NO_NAME): %#x", (unsigned)major);
        failed = 1;
    }
    gss_release_buffer(&minor, &buf);

    major = gss_canonicalize_name(&minor, GSS_C_NO_NAME, GSS_KRB5_MECHANISM,
                                  &name);
    if (major != GSS_S_BAD_NAME) {
        warnx("gss_canonicalize_name(GSS_C_NO_NAME): %#x", (unsigned)major);
        failed = 1;
    }
    gss_release_name(&minor, &name);

    major = gss_duplicate_name(&minor, GSS_C_NO_NAME, &name);
    if (major != GSS_S_BAD_NAME) {
        warnx("gss_duplicate_name(GSS_C_NO_NAME): %#x", (unsigned)major);
        failed = 1;
    }
    gss_release_name(&minor, &name);

    major = gss_compare_name(&minor, GSS_C_NO_NAME, GSS_C_NO_NAME, &equal);
    if (major != GSS_S_BAD_NAME || equal) {
        warnx("gss_compare_name(GSS_C_NO_NAME, GSS_C_NO_NAME): %#x",
              (unsigned)major);
        failed = 1;
    }

    return failed;
}

int
main(int argc, char **argv)
{
    int failed = 0;

    {
        static struct {
            const char *what;
            unsigned char *init;
            size_t init_len;
            unsigned char *resp;
            size_t resp_len;
        } t[] = {
            { "no mechToken, accept-incomplete",
              neg_token_init_krb5_no_token,
              sizeof(neg_token_init_krb5_no_token),
              neg_token_resp_no_token, sizeof(neg_token_resp_no_token) },
            { "no mechToken, empty",
              neg_token_init_krb5_no_token,
              sizeof(neg_token_init_krb5_no_token),
              neg_token_resp_empty, sizeof(neg_token_resp_empty) },
            { "truncated mechToken, accept-incomplete",
              neg_token_init_krb5_truncated,
              sizeof(neg_token_init_krb5_truncated),
              neg_token_resp_no_token, sizeof(neg_token_resp_no_token) },
            { "truncated mechToken, empty",
              neg_token_init_krb5_truncated,
              sizeof(neg_token_init_krb5_truncated),
              neg_token_resp_empty, sizeof(neg_token_resp_empty) },
        };
        size_t i, tested = 0;
        int r;

        for (i = 0; i < sizeof(t)/sizeof(t[0]); i++) {
            r = test_resp_without_token(t[i].init, t[i].init_len,
                                        t[i].resp, t[i].resp_len,
                                        t[i].what);
            if (r > 0)
                failed = 1;
            if (r >= 0)
                tested++;
        }
        if (tested == 0) {
            warnx("the acceptor rejected every initial token");
            failed = 1;
        }
    }
    failed |= test_mechless_context();
    failed |= test_null_names();

    if (failed)
        errx(1, "SPNEGO acceptor tests failed");
    return 0;
}
