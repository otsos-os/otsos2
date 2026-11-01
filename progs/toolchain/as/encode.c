/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * The instruction encoder.
 *
 * Every instruction the assembler knows is a row in one table: its form (the
 * shape of its operands), its opcode bytes, the ModRM digit it uses as an extra
 * opcode, its mandatory prefix and the operand size it implies.  REX, ModRM,
 * SIB, displacement and immediate are built here and nowhere else, so an
 * instruction that is in the table accepts a register, a memory reference or an
 * immediate without any per instruction code.
 *
 * Encoding happens in two steps.  First the whole shape of the instruction is
 * decided - operand size, the exact opcode bytes, whether the branch is short,
 * whether the immediate fits in a byte, whether "mov" has to become "movabs" -
 * and only then are the bytes written, once, in order.  That order matters
 * because a PC relative field is measured from the end of the instruction, so
 * how long the instruction is has to be known before the field is filled in.
 *
 * Anything that cannot be resolved here - a symbol that is not defined yet, or
 * one in another section - leaves a fixup behind, which the assembler turns into
 * a relocation.
 */

#include "encode.h"

#include <stdio.h>
#include <string.h>

#define ENC_F_NO_IMM8		0x01	/* no short immediate form */
#define ENC_F_BYTE_ALT		0x02	/* opcode + 1 when size != 1 */
#define ENC_F_NO_REX		0x04	/* never emit REX */
#define ENC_F_FORCE_REXW	0x08	/* always emit REX.W */
#define ENC_F_MEM_ONLY		0x10	/* the r/m operand must be memory */
#define ENC_F_REG_ONLY		0x20	/* the r/m operand must be a register */
#define ENC_F_SHORT_REG		0x40	/* push/pop: the 0x50/0x58 form */
#define ENC_F_ACC_IMM		0x0100	/* an accumulator immediate form */
#define ENC_F_TEST_IMM		0x0200	/* test: 0xA8/0xA9 as well */
#define ENC_F_MOV_REG_IMM	0x0400	/* mov $imm, %reg: 0xB0/0xB8 */

enum enc_form {
	ENC_FORM_NONE = 0,	/* no operands */
	ENC_FORM_IMM8,		/* opcode + imm8: int $3 */
	ENC_FORM_REL,		/* relative branch: jmp, call, jcc */
	ENC_FORM_RM_R,		/* op r/m, r */
	ENC_FORM_R_RM,		/* op r, r/m (including the 0F forms) */
	ENC_FORM_RM_GROUP,	/* /digit with one r/m operand */
	ENC_FORM_RM_IMM,	/* /digit with an immediate */
	ENC_FORM_RM_IMM8,	/* /digit with a mandatory imm8: shifts */
	ENC_FORM_RM_CL,		/* /digit with the count in %cl */
	ENC_FORM_R_RM_IMM,	/* imul r, r/m, imm */
	ENC_FORM_MOVABS		/* mov r64, imm64 */
};

typedef struct enc_insn {
	const char	*name;
	uint8_t		form;
	uint8_t		opcode[3];
	uint8_t		opcode_len;
	uint8_t		reg_field;	/* /digit, 0xff when unused */
	uint8_t		prefix;		/* mandatory legacy prefix or 0 */
	uint8_t		def_size;	/* 0 = from the operands */
	uint8_t		src_size;	/* r/m size when it differs, else 0 */
	uint16_t	flags;
} enc_insn_t;

#define ENC_MAX_INSN	400
#define ENC_RM_MAX	8

static enc_insn_t	enc_table[ENC_MAX_INSN];
static char		enc_names[ENC_MAX_INSN][16];
static int		enc_table_count;
static int		enc_table_ready;

typedef struct enc_reg {
	const char	*name;
	uint8_t		reg;
	uint8_t		size;
	uint8_t		high8;
} enc_reg_t;

static const enc_reg_t enc_regs[] = {
	{ "al", 0, 1, 0 }, { "cl", 1, 1, 0 }, { "dl", 2, 1, 0 },
	{ "bl", 3, 1, 0 }, { "ah", 4, 1, 1 }, { "ch", 5, 1, 1 },
	{ "dh", 6, 1, 1 }, { "bh", 7, 1, 1 },
	{ "spl", 4, 1, 0 }, { "bpl", 5, 1, 0 }, { "sil", 6, 1, 0 },
	{ "dil", 7, 1, 0 },
	{ "r8b", 8, 1, 0 }, { "r9b", 9, 1, 0 }, { "r10b", 10, 1, 0 },
	{ "r11b", 11, 1, 0 }, { "r12b", 12, 1, 0 }, { "r13b", 13, 1, 0 },
	{ "r14b", 14, 1, 0 }, { "r15b", 15, 1, 0 },
	{ "ax", 0, 2, 0 }, { "cx", 1, 2, 0 }, { "dx", 2, 2, 0 },
	{ "bx", 3, 2, 0 }, { "sp", 4, 2, 0 }, { "bp", 5, 2, 0 },
	{ "si", 6, 2, 0 }, { "di", 7, 2, 0 },
	{ "r8w", 8, 2, 0 }, { "r9w", 9, 2, 0 }, { "r10w", 10, 2, 0 },
	{ "r11w", 11, 2, 0 }, { "r12w", 12, 2, 0 }, { "r13w", 13, 2, 0 },
	{ "r14w", 14, 2, 0 }, { "r15w", 15, 2, 0 },
	{ "eax", 0, 4, 0 }, { "ecx", 1, 4, 0 }, { "edx", 2, 4, 0 },
	{ "ebx", 3, 4, 0 }, { "esp", 4, 4, 0 }, { "ebp", 5, 4, 0 },
	{ "esi", 6, 4, 0 }, { "edi", 7, 4, 0 },
	{ "r8d", 8, 4, 0 }, { "r9d", 9, 4, 0 }, { "r10d", 10, 4, 0 },
	{ "r11d", 11, 4, 0 }, { "r12d", 12, 4, 0 }, { "r13d", 13, 4, 0 },
	{ "r14d", 14, 4, 0 }, { "r15d", 15, 4, 0 },
	{ "rax", 0, 8, 0 }, { "rcx", 1, 8, 0 }, { "rdx", 2, 8, 0 },
	{ "rbx", 3, 8, 0 }, { "rsp", 4, 8, 0 }, { "rbp", 5, 8, 0 },
	{ "rsi", 6, 8, 0 }, { "rdi", 7, 8, 0 },
	{ "r8", 8, 8, 0 }, { "r9", 9, 8, 0 }, { "r10", 10, 8, 0 },
	{ "r11", 11, 8, 0 }, { "r12", 12, 8, 0 }, { "r13", 13, 8, 0 },
	{ "r14", 14, 8, 0 }, { "r15", 15, 8, 0 },
	{ "rip", 0, 0, 0 },
	{ NULL, 0, 0, 0 }
};

static const struct {
	const char	*name;
	uint8_t		cc;
} enc_conditions[] = {
	{ "o", 0x0 }, { "no", 0x1 }, { "b", 0x2 }, { "c", 0x2 },
	{ "nae", 0x2 }, { "ae", 0x3 }, { "nb", 0x3 }, { "nc", 0x3 },
	{ "e", 0x4 }, { "z", 0x4 }, { "ne", 0x5 }, { "nz", 0x5 },
	{ "be", 0x6 }, { "na", 0x6 }, { "a", 0x7 }, { "nbe", 0x7 },
	{ "s", 0x8 }, { "ns", 0x9 }, { "p", 0xa }, { "pe", 0xa },
	{ "np", 0xb }, { "po", 0xb }, { "l", 0xc }, { "nge", 0xc },
	{ "ge", 0xd }, { "nl", 0xd }, { "le", 0xe }, { "ng", 0xe },
	{ "g", 0xf }, { "nle", 0xf },
	{ NULL, 0 }
};

static const uint8_t enc_op_ret[] = { 0xc3 };
static const uint8_t enc_op_leave[] = { 0xc9 };
static const uint8_t enc_op_nop[] = { 0x90 };
static const uint8_t enc_op_jmp[] = { 0xeb };
static const uint8_t enc_op_call[] = { 0xe8 };
static const uint8_t enc_op_mov_store[] = { 0x88 };
static const uint8_t enc_op_mov_load[] = { 0x8a };
static const uint8_t enc_op_mov_imm[] = { 0xc6 };
static const uint8_t enc_op_test_store[] = { 0x84 };
static const uint8_t enc_op_test_imm[] = { 0xf6 };
static const uint8_t enc_op_xchg[] = { 0x86 };
static const uint8_t enc_op_lea[] = { 0x8d };
static const uint8_t enc_op_movslq[] = { 0x63 };
static const uint8_t enc_op_group3[] = { 0xf6 };
static const uint8_t enc_op_incdec[] = { 0xfe };
static const uint8_t enc_op_push[] = { 0xff };
static const uint8_t enc_op_pop[] = { 0x8f };
static const uint8_t enc_op_shift1[] = { 0xd0 };
static const uint8_t enc_op_shift_cl[] = { 0xd2 };
static const uint8_t enc_op_shift_imm[] = { 0xc0 };
static const uint8_t enc_op_imul3[] = { 0x69 };
static const uint8_t enc_op_imul2[] = { 0x0f, 0xaf };
static const uint8_t enc_op_movzx_b[] = { 0x0f, 0xb6 };
static const uint8_t enc_op_movzx_w[] = { 0x0f, 0xb7 };
static const uint8_t enc_op_movsx_b[] = { 0x0f, 0xbe };
static const uint8_t enc_op_movsx_w[] = { 0x0f, 0xbf };
static const uint8_t enc_op_bsf[] = { 0x0f, 0xbc };
static const uint8_t enc_op_bsr[] = { 0x0f, 0xbd };
static const uint8_t enc_op_bswap[] = { 0x0f, 0xc8 };
static const uint8_t enc_op_popcnt[] = { 0x0f, 0xb8 };
static const uint8_t enc_op_xadd[] = { 0x0f, 0xc0 };
static const uint8_t enc_op_cmpxchg[] = { 0x0f, 0xb0 };
static const uint8_t enc_op_nopmulti[] = { 0x0f, 0x1f };
static const uint8_t enc_op_int[] = { 0xcd };

/*
 * The encoding plan: everything about the instruction that has to be known
 * before the first byte is written.
 */
typedef struct enc_plan {
	int		size;		/* operand size in bytes */
	int		imm_short;	/* 0x83/0x6B: ModRM plus a byte */
	int		opcode_len;
	uint8_t		opcode[3];	/* final opcode, prefixes resolved */
	uint8_t		prefix;		/* mandatory prefix, 0 when none */
	int		prefix_66;	/* an operand size prefix is needed */
	int		rex_w, rex_r, rex_x, rex_b, have_rex;
	int		reg_field;	/* what goes into ModRM.reg */
	int		rm_index;	/* operand index of the r/m, or -1 */
	int		has_rm;
	int		rm_len;
	size_t		rm_disp;	/* displacement offset in rm_bytes */
	uint8_t		rm_bytes[ENC_RM_MAX];
	int		imm_size;	/* 0, 1, 2, 4 or 8 */
	int64_t		imm;
	int		imm_sym;	/* symbol index or -1 */
	int64_t		imm_addend;
	int		rel;		/* the form is a relative branch */
	int		rel_short;
	int		movabs;
	int		total;		/* total instruction length */
} enc_plan_t;

static void	enc_add(const char *name, int form, const uint8_t *opcode,
		    int opcode_len, int reg_field, int prefix, int def_size,
		    int src_size, int flags);
static void	enc_build_table(void);
static const enc_insn_t *enc_select(const char *name, const enc_operand *ops,
		    int count, int *size_out);
static int	enc_operand_size(const enc_insn_t *insn, const enc_operand *ops,
		    int count, int hint, int *size_out);
static int	enc_form_matches(int form, const enc_operand *ops, int count);
static int	enc_plan(const enc_insn_t *insn, const enc_operand *ops,
		    int count, size_t here, int size_hint, enc_plan_t *plan,
		    char *err, size_t err_size);
static int	enc_write(emit_buf *buf, const enc_plan_t *plan,
		    const enc_operand *ops, enc_fixup *fixups,
		    int *fixup_count);

static void
enc_add(const char *name, int form, const uint8_t *opcode, int opcode_len,
    int reg_field, int prefix, int def_size, int src_size, int flags)
{
	enc_insn_t	*insn;

	if (enc_table_count >= ENC_MAX_INSN) {
		return;
	}
	insn = &enc_table[enc_table_count];
	memset(insn, 0, sizeof(*insn));
	/* The families are built in a loop, so every row needs its own name. */
	if (strlen(name) >= sizeof(enc_names[0])) {
		return;
	}
	strcpy(enc_names[enc_table_count], name);
	insn->name = enc_names[enc_table_count];
	enc_table_count++;
	insn->form = (uint8_t)form;
	if (opcode_len > 3) {
		opcode_len = 3;
	}
	if (opcode_len > 0) {
		memcpy(insn->opcode, opcode, (size_t)opcode_len);
	}
	insn->opcode_len = (uint8_t)opcode_len;
	insn->reg_field = (uint8_t)reg_field;
	insn->prefix = (uint8_t)prefix;
	insn->def_size = (uint8_t)def_size;
	insn->src_size = (uint8_t)src_size;
	insn->flags = (uint16_t)flags;
}

/*
 * The whole instruction set the assembler knows, as table rows.
 *
 * The arithmetic, logic and shift families take their operand size from the
 * mnemonic suffix or from their register operands, so they carry no default
 * size; the sign and zero extending moves carry both sizes, because in them the
 * two operands have different widths.
 */
static void
enc_build_table(void)
{
	static const struct {
		const char	*name;
		uint8_t		store;
		uint8_t		load;
		uint8_t		digit;
	} alu[] = {
		{ "add", 0x00, 0x02, 0 }, { "or", 0x08, 0x0a, 1 },
		{ "adc", 0x10, 0x12, 2 }, { "sbb", 0x18, 0x1a, 3 },
		{ "and", 0x20, 0x22, 4 }, { "sub", 0x28, 0x2a, 5 },
		{ "xor", 0x30, 0x32, 6 }, { "cmp", 0x38, 0x3a, 7 },
		{ NULL, 0, 0, 0 }
	};
	static const struct {
		const char	*name;
		uint8_t		digit;
	} shifts[] = {
		{ "rol", 0 }, { "ror", 1 }, { "rcl", 2 }, { "rcr", 3 },
		{ "shl", 4 }, { "sal", 4 }, { "shr", 5 }, { "sar", 7 },
		{ NULL, 0 }
	};
	uint8_t	op[3];
	char	name[16];
	int	i, cc, len;

	if (enc_table_ready) {
		return;
	}
	enc_table_ready = 1;

	/* No operands, or an implied one. */
	enc_add("ret", ENC_FORM_NONE, enc_op_ret, 1, 0xff, 0, 0, 0, 0);
	enc_add("retq", ENC_FORM_NONE, enc_op_ret, 1, 0xff, 0, 0, 0, 0);
	enc_add("leave", ENC_FORM_NONE, enc_op_leave, 1, 0xff, 0, 0, 0, 0);
	enc_add("nop", ENC_FORM_NONE, enc_op_nop, 1, 0xff, 0, 0, 0,
	    ENC_F_NO_REX);
	enc_add("hlt", ENC_FORM_NONE, (const uint8_t[]){ 0xf4 }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("cli", ENC_FORM_NONE, (const uint8_t[]){ 0xfa }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("sti", ENC_FORM_NONE, (const uint8_t[]){ 0xfb }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("int3", ENC_FORM_NONE, (const uint8_t[]){ 0xcc }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("pushfq", ENC_FORM_NONE, (const uint8_t[]){ 0x9c }, 1, 0xff,
	    0, 0, 0, 0);
	enc_add("popfq", ENC_FORM_NONE, (const uint8_t[]){ 0x9d }, 1, 0xff, 0,
	    0, 0, 0);
	enc_add("clc", ENC_FORM_NONE, (const uint8_t[]){ 0xf8 }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("stc", ENC_FORM_NONE, (const uint8_t[]){ 0xf9 }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("cld", ENC_FORM_NONE, (const uint8_t[]){ 0xfc }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("std", ENC_FORM_NONE, (const uint8_t[]){ 0xfd }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("sahf", ENC_FORM_NONE, (const uint8_t[]){ 0x9e }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("lahf", ENC_FORM_NONE, (const uint8_t[]){ 0x9f }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("movsb", ENC_FORM_NONE, (const uint8_t[]){ 0xa4 }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("movsw", ENC_FORM_NONE, (const uint8_t[]){ 0x66, 0xa5 }, 2,
	    0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("movsl", ENC_FORM_NONE, (const uint8_t[]){ 0xa5 }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("movsq", ENC_FORM_NONE, (const uint8_t[]){ 0x48, 0xa5 }, 2,
	    0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("stosb", ENC_FORM_NONE, (const uint8_t[]){ 0xaa }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("stosq", ENC_FORM_NONE, (const uint8_t[]){ 0x48, 0xab }, 2,
	    0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("lodsb", ENC_FORM_NONE, (const uint8_t[]){ 0xac }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("lodsq", ENC_FORM_NONE, (const uint8_t[]){ 0x48, 0xad }, 2,
	    0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("rep", ENC_FORM_NONE, (const uint8_t[]){ 0xf3 }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("repe", ENC_FORM_NONE, (const uint8_t[]){ 0xf3 }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("repz", ENC_FORM_NONE, (const uint8_t[]){ 0xf3 }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("repne", ENC_FORM_NONE, (const uint8_t[]){ 0xf2 }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("repnz", ENC_FORM_NONE, (const uint8_t[]){ 0xf2 }, 1, 0xff, 0,
	    0, 0, ENC_F_NO_REX);
	enc_add("syscall", ENC_FORM_NONE, (const uint8_t[]){ 0x0f, 0x05 }, 2,
	    0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("cpuid", ENC_FORM_NONE, (const uint8_t[]){ 0x0f, 0xa2 }, 2,
	    0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("rdtsc", ENC_FORM_NONE, (const uint8_t[]){ 0x0f, 0x31 }, 2,
	    0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("rdmsr", ENC_FORM_NONE, (const uint8_t[]){ 0x0f, 0x32 }, 2,
	    0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("wrmsr", ENC_FORM_NONE, (const uint8_t[]){ 0x0f, 0x30 }, 2,
	    0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("ud2", ENC_FORM_NONE, (const uint8_t[]){ 0x0f, 0x0b }, 2,
	    0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("endbr64", ENC_FORM_NONE,
	    (const uint8_t[]){ 0x0f, 0x1e, 0xfa }, 3, 0xff, 0xf3, 0, 0,
	    ENC_F_NO_REX);
	enc_add("pause", ENC_FORM_NONE, enc_op_nop, 1, 0xff, 0xf3, 0, 0,
	    ENC_F_NO_REX);
	enc_add("lfence", ENC_FORM_NONE, (const uint8_t[]){ 0x0f, 0xae, 0xe8 },
	    3, 0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("sfence", ENC_FORM_NONE, (const uint8_t[]){ 0x0f, 0xae, 0xf8 },
	    3, 0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("mfence", ENC_FORM_NONE, (const uint8_t[]){ 0x0f, 0xae, 0xf0 },
	    3, 0xff, 0, 0, 0, ENC_F_NO_REX);
	enc_add("swapgs", ENC_FORM_NONE, (const uint8_t[]){ 0x0f, 0x01, 0xf8 },
	    3, 0xff, 0, 0, 0, ENC_F_NO_REX);

	/* Sign extension of the accumulator, selected by the size. */
	enc_add("cltq", ENC_FORM_NONE, (const uint8_t[]){ 0x98 }, 1, 0xff, 0,
	    8, 0, 0);
	enc_add("cdqe", ENC_FORM_NONE, (const uint8_t[]){ 0x98 }, 1, 0xff, 0,
	    8, 0, 0);
	enc_add("cwtl", ENC_FORM_NONE, (const uint8_t[]){ 0x98 }, 1, 0xff, 0,
	    4, 0, 0);
	enc_add("cwde", ENC_FORM_NONE, (const uint8_t[]){ 0x98 }, 1, 0xff, 0,
	    4, 0, 0);
	enc_add("cbtw", ENC_FORM_NONE, (const uint8_t[]){ 0x98 }, 1, 0xff, 0,
	    2, 0, 0);
	enc_add("cbw", ENC_FORM_NONE, (const uint8_t[]){ 0x98 }, 1, 0xff, 0,
	    2, 0, 0);
	enc_add("cqto", ENC_FORM_NONE, (const uint8_t[]){ 0x99 }, 1, 0xff, 0,
	    8, 0, 0);
	enc_add("cqo", ENC_FORM_NONE, (const uint8_t[]){ 0x99 }, 1, 0xff, 0,
	    8, 0, 0);
	enc_add("cltd", ENC_FORM_NONE, (const uint8_t[]){ 0x99 }, 1, 0xff, 0,
	    4, 0, 0);
	enc_add("cdq", ENC_FORM_NONE, (const uint8_t[]){ 0x99 }, 1, 0xff, 0,
	    4, 0, 0);
	enc_add("cwtd", ENC_FORM_NONE, (const uint8_t[]){ 0x99 }, 1, 0xff, 0,
	    2, 0, 0);
	enc_add("cwd", ENC_FORM_NONE, (const uint8_t[]){ 0x99 }, 1, 0xff, 0,
	    2, 0, 0);

	enc_add("int", ENC_FORM_IMM8, enc_op_int, 1, 0xff, 0, 0, 0,
	    ENC_F_NO_REX);

	/* Relative branches. */
	enc_add("jmp", ENC_FORM_REL, enc_op_jmp, 1, 0xff, 0, 0, 0, 0);
	enc_add("call", ENC_FORM_REL, enc_op_call, 1, 0xff, 0, 0, 0, 0);
	enc_add("callq", ENC_FORM_REL, enc_op_call, 1, 0xff, 0, 0, 0, 0);

	/* The arithmetic and logic families, in both directions. */
	for (i = 0; alu[i].name != NULL; i++) {
		op[0] = alu[i].store;
		enc_add(alu[i].name, ENC_FORM_RM_R, op, 1, 0xff, 0, 0, 0,
		    ENC_F_BYTE_ALT);
		op[0] = alu[i].load;
		enc_add(alu[i].name, ENC_FORM_R_RM, op, 1, 0xff, 0, 0, 0,
		    ENC_F_BYTE_ALT);
		op[0] = 0x80;
		enc_add(alu[i].name, ENC_FORM_RM_IMM, op, 1, alu[i].digit, 0,
		    0, 0, ENC_F_BYTE_ALT | ENC_F_ACC_IMM);
	}

	/* mov, test, xchg and the absolute move. */
	enc_add("mov", ENC_FORM_RM_R, enc_op_mov_store, 1, 0xff, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("mov", ENC_FORM_R_RM, enc_op_mov_load, 1, 0xff, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("mov", ENC_FORM_RM_IMM, enc_op_mov_imm, 1, 0, 0, 0, 0,
	    ENC_F_NO_IMM8 | ENC_F_BYTE_ALT | ENC_F_MOV_REG_IMM);
	enc_add("test", ENC_FORM_RM_R, enc_op_test_store, 1, 0xff, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("test", ENC_FORM_RM_IMM, enc_op_test_imm, 1, 0, 0, 0, 0,
	    ENC_F_NO_IMM8 | ENC_F_BYTE_ALT | ENC_F_TEST_IMM);
	enc_add("xchg", ENC_FORM_RM_R, enc_op_xchg, 1, 0xff, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("movabs", ENC_FORM_MOVABS, (const uint8_t[]){ 0xb8 }, 1, 0xff,
	    0, 8, 0, 0);
	enc_add("movabsq", ENC_FORM_MOVABS, (const uint8_t[]){ 0xb8 }, 1,
	    0xff, 0, 8, 0, 0);

	/* lea and the widening moves. */
	enc_add("lea", ENC_FORM_R_RM, enc_op_lea, 1, 0xff, 0, 0, 0,
	    ENC_F_MEM_ONLY);
	enc_add("leaq", ENC_FORM_R_RM, enc_op_lea, 1, 0xff, 0, 0, 0,
	    ENC_F_MEM_ONLY);
	enc_add("leal", ENC_FORM_R_RM, enc_op_lea, 1, 0xff, 0, 0, 0,
	    ENC_F_MEM_ONLY);
	enc_add("movslq", ENC_FORM_R_RM, enc_op_movslq, 1, 0xff, 0, 8, 4, 0);
	enc_add("movsxd", ENC_FORM_R_RM, enc_op_movslq, 1, 0xff, 0, 8, 4, 0);
	enc_add("movzbl", ENC_FORM_R_RM, enc_op_movzx_b, 2, 0xff, 0, 4, 1, 0);
	enc_add("movzbw", ENC_FORM_R_RM, enc_op_movzx_b, 2, 0xff, 0, 2, 1, 0);
	enc_add("movzbq", ENC_FORM_R_RM, enc_op_movzx_b, 2, 0xff, 0, 8, 1, 0);
	enc_add("movzwl", ENC_FORM_R_RM, enc_op_movzx_w, 2, 0xff, 0, 4, 2, 0);
	enc_add("movzwq", ENC_FORM_R_RM, enc_op_movzx_w, 2, 0xff, 0, 8, 2, 0);
	enc_add("movsbl", ENC_FORM_R_RM, enc_op_movsx_b, 2, 0xff, 0, 4, 1, 0);
	enc_add("movsbw", ENC_FORM_R_RM, enc_op_movsx_b, 2, 0xff, 0, 2, 1, 0);
	enc_add("movsbq", ENC_FORM_R_RM, enc_op_movsx_b, 2, 0xff, 0, 8, 1, 0);
	enc_add("movswl", ENC_FORM_R_RM, enc_op_movsx_w, 2, 0xff, 0, 4, 2, 0);
	enc_add("movswq", ENC_FORM_R_RM, enc_op_movsx_w, 2, 0xff, 0, 8, 2, 0);

	/* The unary group. */
	enc_add("inc", ENC_FORM_RM_GROUP, enc_op_incdec, 1, 0, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("dec", ENC_FORM_RM_GROUP, enc_op_incdec, 1, 1, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("not", ENC_FORM_RM_GROUP, enc_op_group3, 1, 2, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("neg", ENC_FORM_RM_GROUP, enc_op_group3, 1, 3, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("mul", ENC_FORM_RM_GROUP, enc_op_group3, 1, 4, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("imul", ENC_FORM_RM_GROUP, enc_op_group3, 1, 5, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("div", ENC_FORM_RM_GROUP, enc_op_group3, 1, 6, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("idiv", ENC_FORM_RM_GROUP, enc_op_group3, 1, 7, 0, 0, 0,
	    ENC_F_BYTE_ALT);
	enc_add("push", ENC_FORM_RM_GROUP, enc_op_push, 1, 6, 0, 0, 0,
	    ENC_F_SHORT_REG);
	enc_add("pushq", ENC_FORM_RM_GROUP, enc_op_push, 1, 6, 0, 8, 0,
	    ENC_F_SHORT_REG);
	enc_add("pop", ENC_FORM_RM_GROUP, enc_op_pop, 1, 0, 0, 0, 0,
	    ENC_F_SHORT_REG);
	enc_add("popq", ENC_FORM_RM_GROUP, enc_op_pop, 1, 0, 0, 8, 0,
	    ENC_F_SHORT_REG);
	enc_add("call", ENC_FORM_RM_GROUP, enc_op_push, 1, 2, 0, 8, 0, 0);
	enc_add("callq", ENC_FORM_RM_GROUP, enc_op_push, 1, 2, 0, 8, 0, 0);
	enc_add("jmp", ENC_FORM_RM_GROUP, enc_op_push, 1, 4, 0, 8, 0, 0);
	enc_add("bswap", ENC_FORM_RM_GROUP, enc_op_bswap, 2, 0xff, 0, 0, 0,
	    ENC_F_REG_ONLY);

	/* Two and three operand multiply, bit scans, exchange and compare. */
	enc_add("imul", ENC_FORM_R_RM, enc_op_imul2, 2, 0xff, 0, 0, 0, 0);
	enc_add("imul", ENC_FORM_R_RM_IMM, enc_op_imul3, 1, 0xff, 0, 0, 0, 0);
	enc_add("bsf", ENC_FORM_R_RM, enc_op_bsf, 2, 0xff, 0, 0, 0, 0);
	enc_add("bsr", ENC_FORM_R_RM, enc_op_bsr, 2, 0xff, 0, 0, 0, 0);
	enc_add("popcnt", ENC_FORM_R_RM, enc_op_popcnt, 2, 0xff, 0xf3, 0, 0,
	    0);
	enc_add("xadd", ENC_FORM_RM_R, enc_op_xadd, 2, 0xff, 0, 0, 0, 0);
	enc_add("cmpxchg", ENC_FORM_RM_R, enc_op_cmpxchg, 2, 0xff, 0, 0, 0, 0);

	/* Shifts and rotates: by one, by %cl, or by an immediate. */
	for (i = 0; shifts[i].name != NULL; i++) {
		enc_add(shifts[i].name, ENC_FORM_RM_GROUP, enc_op_shift1, 1,
		    shifts[i].digit, 0, 0, 0, ENC_F_BYTE_ALT);
		enc_add(shifts[i].name, ENC_FORM_RM_CL, enc_op_shift_cl, 1,
		    shifts[i].digit, 0, 0, 0, ENC_F_BYTE_ALT);
		enc_add(shifts[i].name, ENC_FORM_RM_IMM8, enc_op_shift_imm, 1,
		    shifts[i].digit, 0, 0, 0, ENC_F_BYTE_ALT);
	}

	/* Multi byte nop, for alignment. */
	enc_add("nopl", ENC_FORM_RM_GROUP, enc_op_nopmulti, 2, 0, 0, 0, 0, 0);
	enc_add("nopw", ENC_FORM_RM_GROUP, enc_op_nopmulti, 2, 0, 0, 0, 0, 0);

	/* Conditional branches, setcc and cmovcc: one family per condition. */
	for (cc = 0; enc_conditions[cc].name != NULL; cc++) {
		len = (int)strlen(enc_conditions[cc].name);
		if (len + 5 >= (int)sizeof(name)) {
			continue;
		}
		name[0] = 'j';
		memcpy(name + 1, enc_conditions[cc].name, (size_t)len + 1);
		op[0] = (uint8_t)(0x70 + enc_conditions[cc].cc);
		enc_add(name, ENC_FORM_REL, op, 1, 0xff, 0, 0, 0, 0);

		memcpy(name, "set", 3);
		memcpy(name + 3, enc_conditions[cc].name, (size_t)len + 1);
		op[0] = 0x0f;
		op[1] = (uint8_t)(0x90 + enc_conditions[cc].cc);
		enc_add(name, ENC_FORM_RM_GROUP, op, 2, 0xff, 0, 1, 0, 0);

		memcpy(name, "cmov", 4);
		memcpy(name + 4, enc_conditions[cc].name, (size_t)len + 1);
		op[0] = 0x0f;
		op[1] = (uint8_t)(0x40 + enc_conditions[cc].cc);
		enc_add(name, ENC_FORM_R_RM, op, 2, 0xff, 0, 0, 0, 0);
	}
}

int
enc_parse_register(const char *name, int *reg, int *size, int *high8)
{
	const char	*n;
	int		i;

	if (!name) {
		return (-1);
	}
	n = name;
	if (*n == '%') {
		n++;
	}
	for (i = 0; enc_regs[i].name != NULL; i++) {
		if (strcmp(enc_regs[i].name, n) != 0) {
			continue;
		}
		if (reg) {
			*reg = enc_regs[i].reg;
		}
		if (size) {
			*size = enc_regs[i].size;
		}
		if (high8) {
			*high8 = enc_regs[i].high8;
		}
		return (enc_regs[i].size == 0 ? 1 : 0);
	}
	return (-1);
}

static int
enc_size_suffix(char c, int *size)
{
	if (c == 'b') {
		*size = 1;
		return (0);
	}
	if (c == 'w') {
		*size = 2;
		return (0);
	}
	if (c == 'l') {
		*size = 4;
		return (0);
	}
	if (c == 'q') {
		*size = 8;
		return (0);
	}
	return (-1);
}

static const enc_insn_t *
enc_lookup(const char *name)
{
	int	i;

	for (i = 0; i < enc_table_count; i++) {
		if (strcmp(enc_table[i].name, name) == 0) {
			return (&enc_table[i]);
		}
	}
	return (NULL);
}

static int
enc_form_matches(int form, const enc_operand *ops, int count)
{
	int	reg_or_mem0, reg_or_mem1;

	/*
	 * Operands are written the way the assembly language writes them: the
	 * source first, "op source, destination".  The r/m operand of every
	 * form is therefore the destination.
	 */
	reg_or_mem0 = ops[0].kind == ENC_OP_REG || ops[0].kind == ENC_OP_MEM ||
	    (ops[0].kind == ENC_OP_SYM && ops[0].indirect);
	reg_or_mem1 = ops[1].kind == ENC_OP_REG || ops[1].kind == ENC_OP_MEM ||
	    (ops[1].kind == ENC_OP_SYM && ops[1].indirect);
	switch (form) {
	case ENC_FORM_NONE:
		return (count == 0);
	case ENC_FORM_IMM8:
		return (count == 1 && ops[0].kind == ENC_OP_IMM);
	case ENC_FORM_REL:
		return (count == 1 && (ops[0].kind == ENC_OP_REL ||
		    (ops[0].kind == ENC_OP_SYM && ops[0].has_sym &&
		    !ops[0].indirect)));
	case ENC_FORM_RM_R:
		return (count == 2 && ops[0].kind == ENC_OP_REG && reg_or_mem1);
	case ENC_FORM_R_RM:
		return (count == 2 && reg_or_mem0 && ops[1].kind == ENC_OP_REG);
	case ENC_FORM_RM_GROUP:
		return (count == 1 && reg_or_mem0);
	case ENC_FORM_RM_IMM:
	case ENC_FORM_RM_IMM8:
		return (count == 2 && ops[0].kind == ENC_OP_IMM && reg_or_mem1);
	case ENC_FORM_RM_CL:
		return (count == 2 && ops[0].kind == ENC_OP_REG &&
		    ops[0].reg == 1 && ops[0].size == 1 && reg_or_mem1);
	case ENC_FORM_R_RM_IMM:
		return (count == 3 && ops[0].kind == ENC_OP_IMM && reg_or_mem1 &&
		    ops[2].kind == ENC_OP_REG);
	case ENC_FORM_MOVABS:
		return (count == 2 && ops[0].kind == ENC_OP_IMM &&
		    ops[1].kind == ENC_OP_REG && ops[1].size == 8);
	default:
		return (0);
	}
}

/*
 * Picks the table row and the operand size.  A mnemonic may have several rows -
 * "shl" has one for each shape of its second operand - so the shape decides,
 * and a size suffix on the mnemonic overrides what the operands say.
 */
static const enc_insn_t *
enc_select(const char *name, const enc_operand *ops, int count, int *size_out)
{
	const enc_insn_t	*insn;
	char			base[16];
	size_t			len;
	int			suffix_size, i;

	*size_out = 0;
	len = strlen(name);
	suffix_size = 0;
	if (len >= 2 && len < sizeof(base) &&
	    enc_size_suffix(name[len - 1], &suffix_size) == 0) {
		memcpy(base, name, len - 1);
		base[len - 1] = '\0';
		for (i = 0; i < enc_table_count; i++) {
			insn = &enc_table[i];
			if (strcmp(insn->name, base) != 0 ||
			    !enc_form_matches(insn->form, ops, count)) {
				continue;
			}
			if (insn->def_size != 0 &&
			    insn->def_size != suffix_size) {
				continue;
			}
			*size_out = suffix_size;
			return (insn);
		}
	}
	for (i = 0; i < enc_table_count; i++) {
		insn = &enc_table[i];
		if (strcmp(insn->name, name) != 0 ||
		    !enc_form_matches(insn->form, ops, count)) {
			continue;
		}
		if (insn->def_size != 0) {
			*size_out = insn->def_size;
		}
		return (insn);
	}
	return (NULL);
}

int
enc_mnemonic_known(const char *mnemonic)
{
	char	base[16];
	size_t	len;
	int	size;

	enc_build_table();
	if (enc_lookup(mnemonic) != NULL) {
		return (1);
	}
	len = strlen(mnemonic);
	if (len < 2 || len >= sizeof(base)) {
		return (0);
	}
	if (enc_size_suffix(mnemonic[len - 1], &size) != 0) {
		return (0);
	}
	memcpy(base, mnemonic, len - 1);
	base[len - 1] = '\0';
	return (enc_lookup(base) != NULL);
}

static int
enc_operand_size(const enc_insn_t *insn, const enc_operand *ops, int count,
    int hint, int *size_out)
{
	int	src_index, size, i;

	/*
	 * A widening move has a source operand of its own width, and a shift by
	 * %cl has a count that is always a byte; in every other instruction all
	 * register operands have the size of the operation.
	 */
	src_index = -1;
	if (insn->src_size != 0) {
		if (insn->form == ENC_FORM_R_RM) {
			src_index = 0;
		} else if (insn->form == ENC_FORM_R_RM_IMM) {
			src_index = 1;
		}
	} else if (insn->form == ENC_FORM_RM_CL) {
		src_index = 0;
	}
	size = insn->def_size != 0 ? insn->def_size : hint;
	if (size == 0) {
		for (i = 0; i < count; i++) {
			if (ops[i].kind != ENC_OP_REG || ops[i].size == 0 ||
			    i == src_index) {
				continue;
			}
			size = ops[i].size;
			break;
		}
	}
	if (size == 0) {
		return (-1);
	}
	for (i = 0; i < count; i++) {
		int	want;

		if (ops[i].kind != ENC_OP_REG || ops[i].size == 0) {
			continue;
		}
		if (i == src_index && insn->form == ENC_FORM_RM_CL) {
			continue;
		}
		want = (i == src_index) ? insn->src_size : size;
		if (ops[i].size != want) {
			return (-1);
		}
	}
	*size_out = size;
	return (0);
}

/*
 * Builds the ModRM (and SIB and displacement) bytes of one r/m operand,
 * reporting where its displacement starts.  A symbol in a displacement is only
 * reachable through %rip, which is what a bare symbol or "symbol(%rip)" means.
 */
static int
enc_rm_bytes(enc_plan_t *plan, const enc_operand *rm, char *err,
    size_t err_size)
{
	int	mod, rm_field, base, index, scale, need_sib, len;
	int32_t	disp;

	len = 0;
	if (rm->kind == ENC_OP_REG) {
		if (rm->high8 && (plan->rex_w || plan->rex_r || plan->rex_x ||
		    plan->rex_b || rm->reg > 7)) {
			snprintf(err, err_size, "a high byte register cannot be "
			    "used with a REX prefix");
			return (-1);
		}
		if (!rm->high8 && rm->size == 1 && rm->reg >= 4 && rm->reg <= 7) {
			/*
			 * %spl, %bpl, %sil and %dil are only themselves when
			 * a REX prefix is present.
			 */
			plan->have_rex = 1;
		}
		if (rm->reg > 7) {
			plan->rex_b = 1;
		}
		plan->rm_bytes[len++] = (uint8_t)(0xc0 |
		    ((plan->reg_field & 7) << 3) | (rm->reg & 7));
		return (len);
	}
	if (rm->kind != ENC_OP_MEM) {
		snprintf(err, err_size, "operand is neither a register nor "
		    "memory");
		return (-1);
	}
	base = rm->base;
	index = rm->index;
	scale = rm->scale ? rm->scale : 1;
	disp = (int32_t)rm->value;
	if (rm->rip) {
		plan->rm_bytes[len++] = (uint8_t)(((plan->reg_field & 7) << 3) |
		    0x05);
		plan->rm_disp = (size_t)len;
		len += 4;
		return (len);
	}
	/* An absolute address is the SIB form with no base and no index. */
	if (rm->has_sym && index >= 0) {
		snprintf(err, err_size, "a symbolic memory operand cannot also "
		    "have an index register");
		return (-1);
	}
	need_sib = (index >= 0 || base < 0 || (base & 7) == 4);
	if (base < 0) {
		mod = 0;
		rm_field = 4;
	} else if (disp == 0 && (base & 7) != 5) {
		mod = 0;
		rm_field = need_sib ? 4 : (base & 7);
	} else if (disp >= -128 && disp <= 127) {
		mod = 1;
		rm_field = need_sib ? 4 : (base & 7);
	} else {
		mod = 2;
		rm_field = need_sib ? 4 : (base & 7);
	}
	if (base >= 0 && (base > 7)) {
		plan->rex_b = 1;
	}
	plan->rm_bytes[len++] = (uint8_t)((mod << 6) |
	    ((plan->reg_field & 7) << 3) | rm_field);
	if (need_sib) {
		int	idx_field, scale_bits;

		if (index >= 0) {
			idx_field = index & 7;
			if (index > 7) {
				plan->rex_x = 1;
			}
		} else {
			idx_field = 4;
		}
		scale_bits = (scale == 8) ? 3 : (scale == 4) ? 2 :
		    (scale == 2) ? 1 : 0;
		plan->rm_bytes[len++] = (uint8_t)((scale_bits << 6) |
		    (idx_field << 3) | (base < 0 ? 5 : (base & 7)));
	}
	if (base < 0 || mod == 2) {
		plan->rm_disp = (size_t)len;
		len += 4;
	} else if (mod == 1) {
		plan->rm_disp = (size_t)len;
		plan->rm_bytes[len++] = (uint8_t)(disp & 0xff);
	}
	return (len);
}

static int
enc_plan(const enc_insn_t *insn, const enc_operand *ops, int count,
    size_t here, int size_hint, enc_plan_t *plan, char *err, size_t err_size)
{
	const enc_operand	*rm;
	int			reg_side, rm_side, i;

	memset(plan, 0, sizeof(*plan));
	plan->imm_sym = -1;
	plan->reg_field = insn->reg_field == 0xff ? 0 : insn->reg_field;
	plan->rm_index = -1;
	reg_side = -1;
	rm_side = -1;
	switch (insn->form) {
	case ENC_FORM_RM_R:
		reg_side = 0;
		rm_side = 1;
		break;
	case ENC_FORM_R_RM:
		rm_side = 0;
		reg_side = 1;
		break;
	case ENC_FORM_R_RM_IMM:
		rm_side = 1;
		reg_side = 2;
		break;
	case ENC_FORM_RM_GROUP:
		rm_side = 0;
		break;
	case ENC_FORM_RM_IMM:
	case ENC_FORM_RM_IMM8:
	case ENC_FORM_RM_CL:
		rm_side = 1;
		break;
	case ENC_FORM_MOVABS:
		reg_side = 1;
		break;
	default:
		break;
	}
	plan->has_rm = rm_side >= 0;

	/* Operand size. */
	if (insn->form == ENC_FORM_MOVABS) {
		plan->size = 8;
	} else if (insn->form == ENC_FORM_NONE || insn->form == ENC_FORM_IMM8 ||
	    insn->form == ENC_FORM_REL) {
		plan->size = insn->def_size;
	} else if (enc_operand_size(insn, ops, count, size_hint,
	    &plan->size) != 0) {
		snprintf(err, err_size, "cannot tell the operand size; use a "
		    "size suffix or a register operand");
		return (-1);
	}
	if (plan->size == 0) {
		plan->size = 4;
	}

	/* Registers in the ModRM.reg field and the REX bits they imply. */
	if (reg_side >= 0 && ops[reg_side].kind == ENC_OP_REG) {
		if (!ops[reg_side].high8 && ops[reg_side].size == 1 &&
		    ops[reg_side].reg >= 4 && ops[reg_side].reg <= 7) {
			/*
			 * %spl, %bpl, %sil and %dil only mean themselves when a
			 * REX prefix is there; without it the encoding names
			 * %ah, %ch, %dh and %bh.
			 */
			plan->have_rex = 1;
		}
		plan->reg_field = ops[reg_side].reg;
		if (plan->reg_field > 7) {
			plan->rex_r = 1;
			plan->reg_field &= 7;
		}
		if (ops[reg_side].high8) {
			plan->reg_field &= 7;
		}
	}
	/* The r/m operand. */
	if (plan->has_rm) {
		int	len;

		plan->rm_index = rm_side;
		rm = &ops[rm_side];
		if ((insn->flags & ENC_F_MEM_ONLY) != 0 &&
		    rm->kind != ENC_OP_MEM) {
			snprintf(err, err_size, "'%s' needs a memory operand",
			    insn->name);
			return (-1);
		}
		if ((insn->flags & ENC_F_REG_ONLY) != 0 &&
		    rm->kind != ENC_OP_REG) {
			snprintf(err, err_size, "'%s' needs a register operand",
			    insn->name);
			return (-1);
		}
		len = enc_rm_bytes(plan, rm, err, err_size);
		if (len < 0) {
			return (-1);
		}
		plan->rm_len = len;
	}

	/* Opcode, including the substitutions the plan may require. */
	plan->prefix = insn->prefix;
	plan->opcode_len = insn->opcode_len;
	for (i = 0; i < insn->opcode_len; i++) {
		plan->opcode[i] = insn->opcode[i];
	}
	if (insn->form == ENC_FORM_REL) {
		/*
		 * A relative branch is encoded short when the target is close
		 * enough, which is why the assembler may have to run more than
		 * once: a short branch moves everything behind it.
		 */
		int64_t	disp;

		plan->rel = 1;
		disp = ops[0].value - (int64_t)(here + 1);
		if (insn->opcode_len == 1 && insn->opcode[0] == 0xeb) {
			if (ops[0].rel_known && disp >= -128 && disp <= 127) {
				plan->rel_short = 1;
			} else {
				plan->opcode[0] = 0xe9;
			}
		} else if (insn->opcode_len == 1 &&
		    (insn->opcode[0] & 0xf0) == 0x70) {
			if (ops[0].rel_known &&
			    disp >= -128 && disp <= 127) {
				plan->rel_short = 1;
			} else {
				plan->opcode[0] = 0x0f;
				plan->opcode[1] = (uint8_t)(0x80 |
				    (insn->opcode[0] & 0x0f));
				plan->opcode_len = 2;
			}
		}
	}
	if (insn->form == ENC_FORM_MOVABS) {
		plan->movabs = 1;
		plan->opcode[0] = (uint8_t)(0xb8 | (ops[1].reg & 7));
		plan->opcode_len = 1;
		if (ops[1].reg > 7) {
			plan->rex_b = 1;
		}
		plan->imm_size = 8;
		plan->imm = ops[0].value + ops[0].addend;
		plan->imm_sym = ops[0].has_sym ? ops[0].symbol : -1;
		plan->imm_addend = ops[0].addend;
	} else if (insn->form == ENC_FORM_IMM8) {
		plan->imm_size = 1;
		plan->imm = ops[0].value;
		if (ops[0].has_sym || plan->imm < 0 || plan->imm > 255) {
			snprintf(err, err_size, "the immediate does not fit in "
			    "a byte");
			return (-1);
		}
	} else if ((insn->flags & ENC_F_BYTE_ALT) != 0 && plan->size != 1) {
		plan->opcode[0] = (uint8_t)(plan->opcode[0] + 1);
	}

	if ((insn->flags & ENC_F_SHORT_REG) != 0 && plan->has_rm &&
	    ops[plan->rm_index].kind == ENC_OP_REG) {
		/* push and pop of a register have their own short form. */
		int	reg = ops[plan->rm_index].reg;

		plan->opcode[0] = (uint8_t)((insn->opcode[0] == 0xff ? 0x50 :
		    0x58) | (reg & 7));
		plan->opcode_len = 1;
		if (reg > 7) {
			plan->rex_b = 1;
		}
		plan->has_rm = 0;
		plan->rm_index = -1;
		plan->rm_len = 0;
		plan->size = 0;
		if (strcmp(insn->name, "pushq") == 0 ||
		    strcmp(insn->name, "popq") == 0) {
			plan->rex_w = 0;
		}
	}

	/* Immediate. */
	if (insn->form == ENC_FORM_RM_IMM || insn->form == ENC_FORM_RM_IMM8 ||
	    insn->form == ENC_FORM_R_RM_IMM) {
		int	imm_index = 0;

		plan->imm = ops[imm_index].value + ops[imm_index].addend;
		plan->imm_sym = ops[imm_index].has_sym ? ops[imm_index].symbol :
		    -1;
		plan->imm_addend = ops[imm_index].addend;
		if (insn->form == ENC_FORM_RM_IMM8) {
			plan->imm_size = 1;
			if (plan->imm_sym < 0 &&
			    (plan->imm < -128 || plan->imm > 255)) {
				snprintf(err, err_size, "the shift count does "
				    "not fit in a byte");
				return (-1);
			}
			if (plan->imm_sym < 0 && plan->imm == 1) {
				/*
				 * Shifting by one has a form without the
				 * immediate, which is a byte shorter.
				 */
				plan->opcode[0] = (uint8_t)(0xd0 +
				    (plan->size == 1 ? 0 : 1));
				plan->opcode_len = 1;
				plan->imm_size = 0;
			}
		} else if (plan->size == 1) {
			plan->imm_size = 1;
		} else if (plan->size == 2) {
			plan->imm_size = 2;
		} else if (plan->size == 8 && plan->imm_sym >= 0) {
			plan->imm_size = 4;
		} else if (plan->size == 8 && plan->imm_sym < 0 &&
		    (plan->imm < INT32_MIN || plan->imm > INT32_MAX)) {
			if (!plan->has_rm ||
			    ops[plan->rm_index].kind != ENC_OP_REG) {
				snprintf(err, err_size, "the immediate does not "
				    "fit in a sign extended 32 bit field");
				return (-1);
			}
			/* movq of a wide value becomes the movabs form. */
			plan->movabs = 1;
			plan->opcode[0] = (uint8_t)(0xb8 |
			    (ops[plan->rm_index].reg & 7));
			plan->opcode_len = 1;
			if (ops[plan->rm_index].reg > 7) {
				plan->rex_b = 1;
			}
			plan->has_rm = 0;
			plan->rm_index = -1;
			plan->rm_len = 0;
			plan->imm_size = 8;
			plan->prefix = 0;
		} else {
			plan->imm_size = 4;
			if ((insn->flags & ENC_F_NO_IMM8) == 0 &&
			    plan->imm_sym < 0 && plan->imm >= -128 &&
			    plan->imm <= 127) {
				/* The short immediate form is 0x83 /digit. */
				plan->opcode[0] = 0x83;
				plan->imm_size = 1;
				plan->imm_short = 1;
				if (insn->form == ENC_FORM_R_RM_IMM) {
					plan->opcode[0] = 0x6b;
				}
			}
		}
		/*
		 * Two forms are shorter still because they leave the ModRM byte
		 * out: "mov $imm, %reg" and the accumulator forms.  The byte
		 * sized immediate of 0x83 is shorter than either of them, so
		 * they only apply when that one was not used.
		 */
		if (!plan->imm_short && plan->imm_sym < 0 && plan->has_rm &&
		    ops[plan->rm_index].kind == ENC_OP_REG) {
			int	reg = ops[plan->rm_index].reg;

			if ((insn->flags & ENC_F_MOV_REG_IMM) != 0 &&
			    plan->size != 8) {
				plan->opcode[0] = (uint8_t)((plan->size == 1 ?
				    0xb0 : 0xb8) | (reg & 7));
				plan->opcode_len = 1;
				if (reg > 7) {
					plan->rex_b = 1;
				}
				plan->has_rm = 0;
				plan->rm_index = -1;
				plan->rm_len = 0;
			} else if ((insn->flags & (ENC_F_ACC_IMM |
			    ENC_F_TEST_IMM)) != 0 && reg == 0) {
				if ((insn->flags & ENC_F_TEST_IMM) != 0) {
					plan->opcode[0] = (uint8_t)
					    (plan->size == 1 ? 0xa8 : 0xa9);
				} else {
					plan->opcode[0] = (uint8_t)(0x04 + 8 *
					    plan->reg_field +
					    (plan->size == 1 ? 0 : 1));
				}
				plan->opcode_len = 1;
				plan->has_rm = 0;
				plan->rm_index = -1;
				plan->rm_len = 0;
			}
		}
	}

	/* REX. */
	if (plan->size == 8 && insn->form != ENC_FORM_REL &&
	    (insn->flags & ENC_F_SHORT_REG) == 0 &&
	    !(insn->form == ENC_FORM_NONE &&
	    strcmp(insn->name, "syscall") == 0)) {
		plan->rex_w = 1;
	}
	if ((insn->flags & ENC_F_FORCE_REXW) != 0) {
		plan->rex_w = 1;
	}
	if (plan->rex_w || plan->rex_r || plan->rex_x || plan->rex_b) {
		plan->have_rex = 1;
	}
	if ((insn->flags & ENC_F_NO_REX) != 0) {
		plan->have_rex = 0;
		plan->rex_w = 0;
		plan->rex_r = 0;
		plan->rex_x = 0;
		plan->rex_b = 0;
	}
	plan->prefix_66 = (plan->size == 2 && plan->prefix != 0x66 &&
	    !plan->movabs && insn->form != ENC_FORM_REL &&
	    (insn->flags & ENC_F_SHORT_REG) == 0);

	/* Total length, so that a relative field can be filled in. */
	plan->total = 0;
	if (plan->prefix != 0) {
		plan->total++;
	}
	if (plan->prefix_66) {
		plan->total++;
	}
	if (plan->have_rex) {
		plan->total++;
	}
	plan->total += plan->opcode_len;
	if (plan->rel) {
		plan->total += plan->rel_short ? 1 : 4;
	} else {
		plan->total += plan->rm_len + plan->imm_size;
	}
	if (plan->total <= 0 || plan->total > 15) {
		snprintf(err, err_size, "the instruction would be %d bytes "
		    "long", plan->total);
		return (-1);
	}
	return (0);
}

static int
enc_write(emit_buf *buf, const enc_plan_t *plan, const enc_operand *ops,
    enc_fixup *fixups, int *fixup_count)
{
	size_t	start, field;
	int	i, added;

	start = buf->size;
	added = 0;
	if (plan->prefix != 0) {
		if (emit_buf_u8(buf, plan->prefix) != 0) {
			return (-1);
		}
	}
	if (plan->prefix_66) {
		if (emit_buf_u8(buf, 0x66) != 0) {
			return (-1);
		}
	}
	if (plan->have_rex) {
		uint8_t	rex = 0x40;

		if (plan->rex_w) rex |= 0x08;
		if (plan->rex_r) rex |= 0x04;
		if (plan->rex_x) rex |= 0x02;
		if (plan->rex_b) rex |= 0x01;
		if (emit_buf_u8(buf, rex) != 0) {
			return (-1);
		}
	}
	for (i = 0; i < plan->opcode_len; i++) {
		if (emit_buf_u8(buf, plan->opcode[i]) != 0) {
			return (-1);
		}
	}
	if (plan->rel) {
		int64_t	disp;

		if (ops[0].has_sym && !ops[0].rel_known) {
			field = start + (size_t)plan->total - 4;
			if (fixups && fixup_count && *fixup_count <
			    ENC_MAX_FIXUPS) {
				fixups[*fixup_count].offset = field;
				fixups[*fixup_count].type =
				    ELF64_R_X86_64_PLT32;
				fixups[*fixup_count].symbol = ops[0].symbol;
				fixups[*fixup_count].addend = ops[0].addend +
				    (int64_t)(field - start) -
				    (int64_t)plan->total;
				(*fixup_count)++;
			}
		}
		if (plan->rel_short) {
			disp = ops[0].rel_known ?
			    ops[0].value - (int64_t)(start + plan->total) :
			    ops[0].value;
			if (emit_buf_u8(buf, (uint8_t)(disp & 0xff)) != 0) {
				return (-1);
			}
			if ((int)(buf->size - start) != plan->total) {
				return (-1);
			}
			return (0);
		}
		disp = ops[0].rel_known ?
		    ops[0].value - (int64_t)(start + plan->total) :
		    ops[0].value;
		if (emit_buf_u32(buf, (uint32_t)(int32_t)disp) != 0) {
			return (-1);
		}
		if ((int)(buf->size - start) != plan->total) {
			return (-1);
		}
		return (0);
	}

	/* ModRM, SIB and displacement. */
	if (plan->rm_len > 0) {
		size_t	rm_field = start + (buf->size - start) +
		    plan->rm_disp;

		for (i = 0; i < plan->rm_len; i++) {
			if (emit_buf_u8(buf, plan->rm_bytes[i]) != 0) {
				return (-1);
			}
		}
		if (plan->rm_index >= 0 &&
		    ops[plan->rm_index].kind == ENC_OP_MEM &&
		    ops[plan->rm_index].rip && ops[plan->rm_index].has_sym) {
			if (fixups && fixup_count && *fixup_count <
			    ENC_MAX_FIXUPS) {
				fixups[*fixup_count].offset = rm_field;
				fixups[*fixup_count].type = ELF64_R_X86_64_PC32;
				fixups[*fixup_count].symbol =
				    ops[plan->rm_index].symbol;
				fixups[*fixup_count].addend =
				    ops[plan->rm_index].addend +
				    (int64_t)(rm_field - start) -
				    (int64_t)plan->total;
				(*fixup_count)++;
			}
		}
	}

	/* Immediate. */
	if (plan->imm_size != 0) {
		if (plan->imm_sym >= 0) {
			int	type;

			if (plan->imm_size == 8) {
				type = ELF64_R_X86_64_64;
			} else if (plan->size == 8) {
				type = ELF64_R_X86_64_32S;
			} else if (plan->size == 2) {
				type = ELF64_R_X86_64_16;
			} else if (plan->size == 1) {
				type = ELF64_R_X86_64_8;
			} else {
				type = ELF64_R_X86_64_32;
			}
			if (fixups && fixup_count && *fixup_count <
			    ENC_MAX_FIXUPS) {
				fixups[*fixup_count].offset = buf->size;
				fixups[*fixup_count].type = (uint32_t)type;
				fixups[*fixup_count].symbol = plan->imm_sym;
				fixups[*fixup_count].addend = plan->imm_addend;
				(*fixup_count)++;
			}
		}
		switch (plan->imm_size) {
		case 1:
			if (emit_buf_u8(buf, (uint8_t)plan->imm) != 0) {
				return (-1);
			}
			break;
		case 2:
			if (emit_buf_u16(buf, (uint16_t)plan->imm) != 0) {
				return (-1);
			}
			break;
		case 4:
			if (emit_buf_u32(buf, (uint32_t)plan->imm) != 0) {
				return (-1);
			}
			break;
		case 8:
			if (emit_buf_u64(buf, (uint64_t)plan->imm) != 0) {
				return (-1);
			}
			break;
		default:
			break;
		}
	}
	if ((int)(buf->size - start) != plan->total) {
		return (-1);
	}
	(void)added;
	return (0);
}

int
enc_emit(emit_buf *buf, const char *mnemonic, const enc_operand *ops_in,
    int op_count, enc_fixup *fixups, int *fixup_count, char *err,
    size_t err_size)
{
	const enc_insn_t	*insn;
	enc_operand		ops[ENC_MAX_OPERANDS];
	enc_plan_t		plan;
	int			size, rc, i;

	if (err && err_size > 0) {
		err[0] = '\0';
	}
	if (fixup_count) {
		*fixup_count = 0;
	}
	if (!buf || !mnemonic || op_count < 0 || op_count > ENC_MAX_OPERANDS) {
		return (-1);
	}
	enc_build_table();
	memset(ops, 0, sizeof(ops));
	if (op_count > 0) {
		memcpy(ops, ops_in, sizeof(enc_operand) * (size_t)op_count);
	}
	/*
	 * Indirection through an address ("call *foo") is a memory operand: a
	 * symbol becomes a %rip relative access, a plain number an absolute
	 * one.
	 */
	for (i = 0; i < op_count; i++) {
		if (ops[i].kind != ENC_OP_SYM || !ops[i].indirect) {
			continue;
		}
		ops[i].kind = ENC_OP_MEM;
		ops[i].base = -1;
		ops[i].index = -1;
		ops[i].scale = 1;
		ops[i].rip = ops[i].has_sym;
	}
	insn = enc_select(mnemonic, ops, op_count, &size);
	if (insn == NULL) {
		snprintf(err, err_size, "no encoding for '%s' with these "
		    "operands", mnemonic);
		return (-1);
	}
	rc = enc_plan(insn, ops, op_count, buf->size, size, &plan, err,
	    err_size);
	if (rc != 0) {
		return (-1);
	}
	rc = enc_write(buf, &plan, ops, fixups, fixup_count);
	if (rc != 0) {
		snprintf(err, err_size, "internal error while encoding '%s'",
		    mnemonic);
		return (-1);
	}
	return (0);
}
