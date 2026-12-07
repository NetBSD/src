/*	$NetBSD: t_cop.c,v 1.4.28.1 2026/12/07 15:11:05 martin Exp $ */

/*-
 * Copyright (c) 2014 Alexander Nasonov.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE
 * COPYRIGHT HOLDERS OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <sys/cdefs.h>
__RCSID("$NetBSD: t_cop.c,v 1.4.28.1 2026/12/07 15:11:05 martin Exp $");

#include <stdint.h>
#include <string.h>

#define __BPF_PRIVATE
#include <net/bpf.h>
#include <net/bpfjit.h>

#include "../../net/bpf/h_bpf.h"

/* XXX: atf-c.h has collisions with mbuf */
#undef m_type
#undef m_data
#include <atf-c.h>

#include "h_macros.h"

/*
 * Jenkins mix from common/lib/libc/stdlib/mi_vector_hash.c.
 */
#define mix(a, b, c) do {		\
	a -= b; a -= c; a ^= (c >> 13);	\
	b -= c; b -= a; b ^= (a << 8);	\
	c -= a; c -= b; c ^= (b >> 13);	\
	a -= b; a -= c; a ^= (c >> 12);	\
	b -= c; b -= a; b ^= (a << 16);	\
	c -= a; c -= b; c ^= (b >> 5);	\
	a -= b; a -= c; a ^= (c >> 3);	\
	b -= c; b -= a; b ^= (a << 10);	\
	c -= a; c -= b; c ^= (b >> 15);	\
} while (/* CONSTCOND */0)

/*
 * COP functions.
 */
static uint32_t retA(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A);
static uint32_t retBL(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A);
static uint32_t retWL(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A);
static uint32_t retNF(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A);
static uint32_t setARG(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A);
static uint32_t clobber(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A);

/*
 * Clobber registers.
 */
static uint32_t clobber_registers(uint32_t, uint32_t, uint32_t, uint32_t,
    uint32_t, uint32_t, uint32_t, uint32_t);

static uint32_t (*volatile clobber_reg)(uint32_t, uint32_t, uint32_t,
    uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) = &clobber_registers;

static const bpf_copfunc_t copfuncs[] = {
	&retA,
	&retBL,
	&retWL,
	&retNF,
	&setARG,
	&clobber
};

static const bpf_ctx_t ctx = {
	.copfuncs = copfuncs,
	.nfuncs = sizeof(copfuncs) / sizeof(copfuncs[0]),
	.extwords = 0
};

static uint32_t
retA(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A)
{

	return A;
}

static uint32_t
retBL(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A)
{

	return args->buflen;
}

static uint32_t
retWL(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A)
{

	return args->wirelen;
}

static uint32_t
retNF(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A)
{

	return bc->nfuncs;
}

/*
 * COP function with a side effect.
 */
static uint32_t
setARG(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A)
{
	bool *arg = (bool *)args->arg;
	bool old = *arg;

	*arg = true;
	return old;
}

static uint32_t
clobber_registers(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4,
    uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8)
{

	mix(a1, a2, a3);
	mix(a3, a4, a5);
	mix(a5, a6, a7);
	mix(a7, a1, a2);
	return a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8;
}

/*
 * COP function that clobbers registers.
 */
static uint32_t
clobber(const bpf_ctx_t *bc, bpf_args_t *args, uint32_t A)
{
	uint32_t c = 0xf00d4dad;
	uint32_t l = args->buflen;
	uint32_t w = args->wirelen;

	return clobber_reg(c, A, l, A, w, A, c, A);
}

ATF_TC(bpfjit_cop_no_ctx);
ATF_TC_HEAD(bpfjit_cop_no_ctx, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that bpf program with BPF_COP "
	    "instruction isn't valid without a context");
}

ATF_TC_BODY(bpfjit_cop_no_ctx, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_MISC+BPF_COP, 0),
		BPF_STMT(BPF_RET+BPF_K, 7)
	};

	bpfjit_func_t code;

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	ATF_CHECK(!prog_validate(insns, insn_count));

	rump_schedule();
	code = rumpns_bpfjit_generate_code(NULL, insns, insn_count);
	rump_unschedule();
	ATF_CHECK(code == NULL);
}

ATF_TC(bpfjit_cop_ret_A);
ATF_TC_HEAD(bpfjit_cop_ret_A, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test coprocessor function "
	    "that returns a content of the A register");
}

ATF_TC_BODY(bpfjit_cop_ret_A, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_MISC+BPF_COP, 0), // retA
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 13);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_ret_buflen);
ATF_TC_HEAD(bpfjit_cop_ret_buflen, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test coprocessor function "
	    "that returns the buflen argument");
}

ATF_TC_BODY(bpfjit_cop_ret_buflen, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_MISC+BPF_COP, 1), // retBL
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt)
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == sizeof(pkt));

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_ret_wirelen);
ATF_TC_HEAD(bpfjit_cop_ret_wirelen, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test coprocessor function "
	    "that returns the wirelen argument");
}

ATF_TC_BODY(bpfjit_cop_ret_wirelen, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_MISC+BPF_COP, 2), // retWL
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt)
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == sizeof(pkt));

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_ret_nfuncs);
ATF_TC_HEAD(bpfjit_cop_ret_nfuncs, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test coprocessor function "
	    "that returns nfuncs member of the context argument");
}

ATF_TC_BODY(bpfjit_cop_ret_nfuncs, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_MISC+BPF_COP, 3), // retNF
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt)
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == ctx.nfuncs);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_side_effect);
ATF_TC_HEAD(bpfjit_cop_side_effect, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Test that ABC optimization doesn't skip BPF_COP call");
}

ATF_TC_BODY(bpfjit_cop_side_effect, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_LD+BPF_B+BPF_ABS, 0),
		BPF_STMT(BPF_MISC+BPF_COP, 4), // setARG
		BPF_STMT(BPF_LD+BPF_B+BPF_ABS, 99999),
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	bool arg = false;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
		.mem = NULL,
		.arg = &arg
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 0);
	ATF_CHECK(arg == true);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_copx);
ATF_TC_HEAD(bpfjit_cop_copx, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Test BPF_COP call followed by BPF_COPX call");
}

ATF_TC_BODY(bpfjit_cop_copx, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 1),         /* A <- 1    */
		BPF_STMT(BPF_MISC+BPF_COP, 0),       /* retA      */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),       /* X <- A    */
		BPF_STMT(BPF_LD+BPF_B+BPF_ABS, 0),   /* A = P[0]  */
		BPF_STMT(BPF_ALU+BPF_ADD+BPF_X, 1),  /* A = A + X */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),       /* X <- A    */
		BPF_STMT(BPF_MISC+BPF_COPX, 0),      /* retNF     */
		BPF_STMT(BPF_ALU+BPF_ADD+BPF_X, 1),  /* A = A + X */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 2 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 3 + ctx.nfuncs);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_invalid_index);
ATF_TC_HEAD(bpfjit_cop_invalid_index, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Test that out-of-range coprocessor function fails validation");
}

ATF_TC_BODY(bpfjit_cop_invalid_index, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_MISC+BPF_COP, 6), // invalid index
		BPF_STMT(BPF_RET+BPF_K, 27)
	};

	bpfjit_func_t code;
	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_CHECK(code == NULL);
}

ATF_TC(bpfjit_cop_clobber_ldx_txa);
ATF_TC_HEAD(bpfjit_cop_clobber_ldx_txa, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_LDX "
	    "is preserved across BPF_COP and copied to A by BPF_TXA");
}

ATF_TC_BODY(bpfjit_cop_clobber_ldx_txa, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LDX+BPF_IMM, 13), /* X <- 13 */
		BPF_STMT(BPF_MISC+BPF_COP, 5), /* clobber */
		BPF_STMT(BPF_MISC+BPF_TXA, 0), /* A <- X  */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 13);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_clobber_tax_txa);
ATF_TC_HEAD(bpfjit_cop_clobber_tax_txa, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_TAX "
	    "is preserved across BPF_COP and copied to A by BPF_TXA");
}

ATF_TC_BODY(bpfjit_cop_clobber_tax_txa, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),  /* A <- 13 */
		BPF_STMT(BPF_MISC+BPF_TAX, 0), /* X <- A  */
		BPF_STMT(BPF_MISC+BPF_COP, 5), /* clobber */
		BPF_STMT(BPF_MISC+BPF_TXA, 0), /* A <- X  */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 13);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_clobber_ldx_ind);
ATF_TC_HEAD(bpfjit_cop_clobber_ldx_ind, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_LDX "
	    "is preserved across BPF_COP and used by BPF_LD+BPF_IND");
}

ATF_TC_BODY(bpfjit_cop_clobber_ldx_ind, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LDX+BPF_IMM, 3),      /* X <- 3      */
		BPF_STMT(BPF_MISC+BPF_COP, 5),     /* clobber     */
		BPF_STMT(BPF_LD+BPF_B+BPF_IND, 1), /* A <- P[X+1] */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[5] = { 11, 22, 33, 44, 55 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 55);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_clobber_tax_ind);
ATF_TC_HEAD(bpfjit_cop_clobber_tax_ind, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_TAX "
	    "is preserved across BPF_COP and used by BPF_LD+BPF_IND");
}

ATF_TC_BODY(bpfjit_cop_clobber_tax_ind, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 3),       /* A <- 3      */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),     /* X <- A      */
		BPF_STMT(BPF_MISC+BPF_COP, 5),     /* clobber     */
		BPF_STMT(BPF_LD+BPF_B+BPF_IND, 1), /* A <- P[X+1] */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[5] = { 11, 22, 33, 44, 55 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 55);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_clobber_ldx_jmp);
ATF_TC_HEAD(bpfjit_cop_clobber_ldx_jmp, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_LDX "
	    "is preserved across BPF_COP and used by BPF_JMP+BPF_JEQ");
}

ATF_TC_BODY(bpfjit_cop_clobber_ldx_jmp, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LDX+BPF_IMM, 3),  /* X <- 3  */
		BPF_STMT(BPF_MISC+BPF_COP, 5), /* clobber */
		BPF_STMT(BPF_LD+BPF_IMM, 3),   /* A <- 3  */
		BPF_JUMP(BPF_JMP+BPF_JEQ+BPF_X, 0, 0, 1),
		BPF_STMT(BPF_RET+BPF_A, 0),
		BPF_STMT(BPF_RET+BPF_K, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 3);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_clobber_tax_jmp);
ATF_TC_HEAD(bpfjit_cop_clobber_tax_jmp, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_TAX "
	    "is preserved across BPF_COP and used by BPF_JMP+BPF_JEQ");
}

ATF_TC_BODY(bpfjit_cop_clobber_tax_jmp, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 3),   /* A <- 3  */
		BPF_STMT(BPF_MISC+BPF_TAX, 0), /* X <- A  */
		BPF_STMT(BPF_MISC+BPF_COP, 5), /* clobber */
		BPF_STMT(BPF_LD+BPF_IMM, 3),   /* A <- 3  */
		BPF_JUMP(BPF_JMP+BPF_JEQ+BPF_X, 0, 0, 1),
		BPF_STMT(BPF_RET+BPF_A, 0),
		BPF_STMT(BPF_RET+BPF_K, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 3);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_clobber_ldx_add);
ATF_TC_HEAD(bpfjit_cop_clobber_ldx_add, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_LDX "
	    "is preserved across BPF_COP and used by BPF_ADD+BPF_X");
}

ATF_TC_BODY(bpfjit_cop_clobber_ldx_add, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 17),       /* A <- 17    */
		BPF_STMT(BPF_LDX+BPF_IMM, 13),      /* X <- 13    */
		BPF_STMT(BPF_MISC+BPF_COP, 5),      /* clobber    */
		BPF_STMT(BPF_ALU+BPF_ADD+BPF_X, 0), /* A <- A + X */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == clobber(&ctx, &args, 17) + 13);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_clobber_tax_add);
ATF_TC_HEAD(bpfjit_cop_clobber_tax_add, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_TAX "
	    "is preserved across BPF_COP and used by BPF_ADD+BPF_X");
}

ATF_TC_BODY(bpfjit_cop_clobber_tax_add, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),       /* A <- 13    */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),      /* X <- A     */
		BPF_STMT(BPF_MISC+BPF_COP, 5),      /* clobber    */
		BPF_STMT(BPF_ALU+BPF_ADD+BPF_X, 0), /* A <- A + X */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == clobber(&ctx, &args, 13) + 13);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_clobber_ldx_copx);
ATF_TC_HEAD(bpfjit_cop_clobber_ldx_copx, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_LDX "
	    "is preserved across BPF_COP and used as BPF_COPX index");
}

ATF_TC_BODY(bpfjit_cop_clobber_ldx_copx, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LDX+BPF_IMM, 3),   /* X <- 3  */
		BPF_STMT(BPF_MISC+BPF_COP, 5),  /* clobber */
		BPF_STMT(BPF_MISC+BPF_COPX, 0), /* retNF   */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == ctx.nfuncs);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_cop_clobber_tax_copx);
ATF_TC_HEAD(bpfjit_cop_clobber_tax_copx, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_TAX "
	    "is preserved across BPF_COP and used as BPF_COPX index");
}

ATF_TC_BODY(bpfjit_cop_clobber_tax_copx, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 3),    /* A <- 3  */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),  /* X <- A  */
		BPF_STMT(BPF_MISC+BPF_COP, 5),  /* clobber */
		BPF_STMT(BPF_MISC+BPF_COPX, 0), /* retNF   */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == ctx.nfuncs);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_no_ctx);
ATF_TC_HEAD(bpfjit_copx_no_ctx, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that bpf program with BPF_COPX "
	    "instruction isn't valid without a context");
}

ATF_TC_BODY(bpfjit_copx_no_ctx, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_MISC+BPF_COPX, 0),
		BPF_STMT(BPF_RET+BPF_K, 7)
	};

	bpfjit_func_t code;

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	ATF_CHECK(!prog_validate(insns, insn_count));

	rump_schedule();
	code = rumpns_bpfjit_generate_code(NULL, insns, insn_count);
	rump_unschedule();
	ATF_CHECK(code == NULL);
}

ATF_TC(bpfjit_copx_ret_A);
ATF_TC_HEAD(bpfjit_copx_ret_A, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test coprocessor function "
	    "that returns a content of the A register");
}

ATF_TC_BODY(bpfjit_copx_ret_A, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_LDX+BPF_IMM, 0), // retA
		BPF_STMT(BPF_MISC+BPF_COPX, 0),
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 13);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_ret_buflen);
ATF_TC_HEAD(bpfjit_copx_ret_buflen, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test coprocessor function "
	    "that returns the buflen argument");
}

ATF_TC_BODY(bpfjit_copx_ret_buflen, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_LDX+BPF_IMM, 1), // retBL
		BPF_STMT(BPF_MISC+BPF_COPX, 0),
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt)
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == sizeof(pkt));

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_ret_wirelen);
ATF_TC_HEAD(bpfjit_copx_ret_wirelen, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test coprocessor function "
	    "that returns the wirelen argument");
}

ATF_TC_BODY(bpfjit_copx_ret_wirelen, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LDX+BPF_IMM, 2), // retWL
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_MISC+BPF_COPX, 0),
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt)
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == sizeof(pkt));

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_ret_nfuncs);
ATF_TC_HEAD(bpfjit_copx_ret_nfuncs, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test coprocessor function "
	    "that returns nfuncs member of the context argument");
}

ATF_TC_BODY(bpfjit_copx_ret_nfuncs, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_LDX+BPF_IMM, 3), // retNF
		BPF_STMT(BPF_MISC+BPF_COPX, 0),
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt)
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == ctx.nfuncs);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_side_effect);
ATF_TC_HEAD(bpfjit_copx_side_effect, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Test that ABC optimization doesn't skip BPF_COPX call");
}

ATF_TC_BODY(bpfjit_copx_side_effect, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 13),
		BPF_STMT(BPF_LD+BPF_B+BPF_ABS, 0),
		BPF_STMT(BPF_LDX+BPF_IMM, 4), // setARG
		BPF_STMT(BPF_MISC+BPF_COPX, 0),
		BPF_STMT(BPF_LD+BPF_B+BPF_ABS, 99999),
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	bool arg = false;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
		.mem = NULL,
		.arg = &arg
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 0);
	ATF_CHECK(arg == true);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_cop);
ATF_TC_HEAD(bpfjit_copx_cop, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Test BPF_COPX call followed by BPF_COP call");
}

ATF_TC_BODY(bpfjit_copx_cop, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LDX+BPF_IMM, 2),        /* X <- 2    */
		BPF_STMT(BPF_MISC+BPF_COPX, 0),      /* retWL     */
		BPF_STMT(BPF_ALU+BPF_ADD+BPF_X, 1),  /* A = A + X */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),       /* X <- A    */
		BPF_STMT(BPF_LD+BPF_B+BPF_ABS, 0),   /* A = P[0]  */
		BPF_STMT(BPF_ALU+BPF_ADD+BPF_X, 1),  /* A = A + X */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),       /* X <- A    */
		BPF_STMT(BPF_MISC+BPF_COP, 3),       /* retNF     */
		BPF_STMT(BPF_ALU+BPF_ADD+BPF_X, 1),  /* A = A + X */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 2 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 5 + ctx.nfuncs);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_invalid_index);
ATF_TC_HEAD(bpfjit_copx_invalid_index, tc)
{
	atf_tc_set_md_var(tc, "descr",
	    "Test that out-of-range BPF_COPX call fails at runtime");
}

ATF_TC_BODY(bpfjit_copx_invalid_index, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LDX+BPF_IMM, 6), // invalid index
		BPF_STMT(BPF_MISC+BPF_COPX, 0),
		BPF_STMT(BPF_RET+BPF_K, 27)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt)
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 0);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_clobber_ldx_txa);
ATF_TC_HEAD(bpfjit_copx_clobber_ldx_txa, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_LDX "
	    "is preserved across BPF_COPX and copied to A by BPF_TXA");
}

ATF_TC_BODY(bpfjit_copx_clobber_ldx_txa, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LDX+BPF_IMM, 5),   /* X <- 5  */
		BPF_STMT(BPF_MISC+BPF_COPX, 0), /* clobber */
		BPF_STMT(BPF_MISC+BPF_TXA, 0),  /* A <- X  */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 5);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_clobber_tax_txa);
ATF_TC_HEAD(bpfjit_copx_clobber_tax_txa, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_TAX "
	    "is preserved across BPF_COPX and copied to A by BPF_TXA");
}

ATF_TC_BODY(bpfjit_copx_clobber_tax_txa, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 5),    /* A <- 5  */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),  /* X <- A  */
		BPF_STMT(BPF_MISC+BPF_COPX, 0), /* clobber */
		BPF_STMT(BPF_MISC+BPF_TXA, 0),  /* A <- X  */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 5);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_clobber_ldx_ind);
ATF_TC_HEAD(bpfjit_copx_clobber_ldx_ind, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_LDX "
	    "is preserved across BPF_COPX and used by BPF_LD+BPF_IND");
}

ATF_TC_BODY(bpfjit_copx_clobber_ldx_ind, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LDX+BPF_IMM, 5),      /* X <- 5      */
		BPF_STMT(BPF_MISC+BPF_COPX, 0),    /* clobber     */
		BPF_STMT(BPF_LD+BPF_B+BPF_IND, 1), /* A <- P[X+1] */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[7] = { 11, 22, 33, 44, 55, 66, 77 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 77);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_clobber_tax_ind);
ATF_TC_HEAD(bpfjit_copx_clobber_tax_ind, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_TAX "
	    "is preserved across BPF_COPX and used by BPF_LD+BPF_IND");
}

ATF_TC_BODY(bpfjit_copx_clobber_tax_ind, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 5),       /* A <- 5      */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),     /* X <- A      */
		BPF_STMT(BPF_MISC+BPF_COPX, 0),    /* clobber     */
		BPF_STMT(BPF_LD+BPF_B+BPF_IND, 1), /* A <- P[X+1] */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[7] = { 11, 22, 33, 44, 55, 66, 77 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 77);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_clobber_ldx_jmp);
ATF_TC_HEAD(bpfjit_copx_clobber_ldx_jmp, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_LDX "
	    "is preserved across BPF_COPX and used by BPF_JMP+BPF_JEQ");
}

ATF_TC_BODY(bpfjit_copx_clobber_ldx_jmp, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LDX+BPF_IMM, 5),   /* X <- 5  */
		BPF_STMT(BPF_MISC+BPF_COPX, 0), /* clobber */
		BPF_STMT(BPF_LD+BPF_IMM, 5),    /* A <- 5  */
		BPF_JUMP(BPF_JMP+BPF_JEQ+BPF_X, 0, 0, 1),
		BPF_STMT(BPF_RET+BPF_A, 0),
		BPF_STMT(BPF_RET+BPF_K, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 5);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_clobber_tax_jmp);
ATF_TC_HEAD(bpfjit_copx_clobber_tax_jmp, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_TAX "
	    "is preserved across BPF_COPX and used by BPF_JMP+BPF_JEQ");
}

ATF_TC_BODY(bpfjit_copx_clobber_tax_jmp, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 5),    /* A <- 5  */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),  /* X <- A  */
		BPF_STMT(BPF_MISC+BPF_COPX, 0), /* clobber */
		BPF_STMT(BPF_LD+BPF_IMM, 5),    /* A <- 5  */
		BPF_JUMP(BPF_JMP+BPF_JEQ+BPF_X, 0, 0, 1),
		BPF_STMT(BPF_RET+BPF_A, 0),
		BPF_STMT(BPF_RET+BPF_K, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == 5);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_clobber_ldx_add);
ATF_TC_HEAD(bpfjit_copx_clobber_ldx_add, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_LDX "
	    "is preserved across BPF_COPX and used by BPF_ADD+BPF_X");
}

ATF_TC_BODY(bpfjit_copx_clobber_ldx_add, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 17),       /* A <- 17    */
		BPF_STMT(BPF_LDX+BPF_IMM, 5),       /* X <- 5     */
		BPF_STMT(BPF_MISC+BPF_COPX, 0),     /* clobber    */
		BPF_STMT(BPF_ALU+BPF_ADD+BPF_X, 0), /* A <- A + X */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == clobber(&ctx, &args, 17) + 5);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_clobber_tax_add);
ATF_TC_HEAD(bpfjit_copx_clobber_tax_add, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_TAX "
	    "is preserved across BPF_COPX and used by BPF_ADD+BPF_X");
}

ATF_TC_BODY(bpfjit_copx_clobber_tax_add, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 5),        /* A <- 5     */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),      /* X <- A     */
		BPF_STMT(BPF_MISC+BPF_COPX, 0),     /* clobber    */
		BPF_STMT(BPF_ALU+BPF_ADD+BPF_X, 0), /* A <- A + X */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) == clobber(&ctx, &args, 5) + 5);

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_clobber_ldx_copx);
ATF_TC_HEAD(bpfjit_copx_clobber_ldx_copx, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_LDX "
	    "is preserved across BPF_COPX and used as BPF_COPX index");
}

ATF_TC_BODY(bpfjit_copx_clobber_ldx_copx, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 17),   /* A <- 17 */
		BPF_STMT(BPF_LDX+BPF_IMM, 5),   /* X <- 5  */
		BPF_STMT(BPF_MISC+BPF_COPX, 0), /* clobber */
		BPF_STMT(BPF_MISC+BPF_COPX, 0), /* clobber */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) ==
	    clobber(&ctx, &args, clobber(&ctx, &args, 17)));

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TC(bpfjit_copx_clobber_tax_copx);
ATF_TC_HEAD(bpfjit_copx_clobber_tax_copx, tc)
{
	atf_tc_set_md_var(tc, "descr", "Test that X set by BPF_TAX "
	    "is preserved across BPF_COPX and used as BPF_COPX index");
}

ATF_TC_BODY(bpfjit_copx_clobber_tax_copx, tc)
{
	static struct bpf_insn insns[] = {
		BPF_STMT(BPF_LD+BPF_IMM, 5),    /* A <- 5  */
		BPF_STMT(BPF_MISC+BPF_TAX, 0),  /* X <- A  */
		BPF_STMT(BPF_MISC+BPF_COPX, 0), /* clobber */
		BPF_STMT(BPF_MISC+BPF_COPX, 0), /* clobber */
		BPF_STMT(BPF_RET+BPF_A, 0)
	};

	bpfjit_func_t code;
	uint8_t pkt[1] = { 0 };
	bpf_args_t args = {
		.pkt = pkt,
		.buflen = sizeof(pkt),
		.wirelen = sizeof(pkt),
	};

	size_t insn_count = sizeof(insns) / sizeof(insns[0]);

	RZ(rump_init());

	rump_schedule();
	code = rumpns_bpfjit_generate_code(&ctx, insns, insn_count);
	rump_unschedule();
	ATF_REQUIRE(code != NULL);

	ATF_CHECK(code(&ctx, &args) ==
	    clobber(&ctx, &args, clobber(&ctx, &args, 5)));

	rump_schedule();
	rumpns_bpfjit_free_code(code);
	rump_unschedule();
}

ATF_TP_ADD_TCS(tp)
{

	/*
	 * For every new test please also add a similar test
	 * to ../../lib/libbpfjit/t_cop.c
	 */
	ATF_TP_ADD_TC(tp, bpfjit_cop_no_ctx);
	ATF_TP_ADD_TC(tp, bpfjit_cop_ret_A);
	ATF_TP_ADD_TC(tp, bpfjit_cop_ret_buflen);
	ATF_TP_ADD_TC(tp, bpfjit_cop_ret_wirelen);
	ATF_TP_ADD_TC(tp, bpfjit_cop_ret_nfuncs);
	ATF_TP_ADD_TC(tp, bpfjit_cop_side_effect);
	ATF_TP_ADD_TC(tp, bpfjit_cop_copx);
	ATF_TP_ADD_TC(tp, bpfjit_cop_invalid_index);
	ATF_TP_ADD_TC(tp, bpfjit_cop_clobber_ldx_txa);
	ATF_TP_ADD_TC(tp, bpfjit_cop_clobber_tax_txa);
	ATF_TP_ADD_TC(tp, bpfjit_cop_clobber_ldx_ind);
	ATF_TP_ADD_TC(tp, bpfjit_cop_clobber_tax_ind);
	ATF_TP_ADD_TC(tp, bpfjit_cop_clobber_ldx_jmp);
	ATF_TP_ADD_TC(tp, bpfjit_cop_clobber_tax_jmp);
	ATF_TP_ADD_TC(tp, bpfjit_cop_clobber_ldx_add);
	ATF_TP_ADD_TC(tp, bpfjit_cop_clobber_tax_add);
	ATF_TP_ADD_TC(tp, bpfjit_cop_clobber_ldx_copx);
	ATF_TP_ADD_TC(tp, bpfjit_cop_clobber_tax_copx);

	ATF_TP_ADD_TC(tp, bpfjit_copx_no_ctx);
	ATF_TP_ADD_TC(tp, bpfjit_copx_ret_A);
	ATF_TP_ADD_TC(tp, bpfjit_copx_ret_buflen);
	ATF_TP_ADD_TC(tp, bpfjit_copx_ret_wirelen);
	ATF_TP_ADD_TC(tp, bpfjit_copx_ret_nfuncs);
	ATF_TP_ADD_TC(tp, bpfjit_copx_side_effect);
	ATF_TP_ADD_TC(tp, bpfjit_copx_cop);
	ATF_TP_ADD_TC(tp, bpfjit_copx_invalid_index);
	ATF_TP_ADD_TC(tp, bpfjit_copx_clobber_ldx_txa);
	ATF_TP_ADD_TC(tp, bpfjit_copx_clobber_tax_txa);
	ATF_TP_ADD_TC(tp, bpfjit_copx_clobber_ldx_ind);
	ATF_TP_ADD_TC(tp, bpfjit_copx_clobber_tax_ind);
	ATF_TP_ADD_TC(tp, bpfjit_copx_clobber_ldx_jmp);
	ATF_TP_ADD_TC(tp, bpfjit_copx_clobber_tax_jmp);
	ATF_TP_ADD_TC(tp, bpfjit_copx_clobber_ldx_add);
	ATF_TP_ADD_TC(tp, bpfjit_copx_clobber_tax_add);
	ATF_TP_ADD_TC(tp, bpfjit_copx_clobber_ldx_copx);
	ATF_TP_ADD_TC(tp, bpfjit_copx_clobber_tax_copx);

	return atf_no_error();
}
