/* !DEFINES!

$define %type enc_insn as one instruction encoding rule
$define %type enc_operand as one parsed instruction operand
$define %type enc_fixup as one relocation the encoder has to have applied
$define %func enc_emit as function with args buffer, mnemonic, operands, fixups
$define %func enc_parse_register as function with args name, reg, size
$define %func enc_mnemonic_known as function with args mnemonic

*/

/* !SPACE!

$space %internal enc_lookup, enc_find_sized, enc_size_suffix
$space %internal enc_emit_rm, enc_emit_rex, enc_emit_imm, enc_emit_rel
$space %export enc_emit, enc_parse_register, enc_mnemonic_known

*/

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

#ifndef AS_ENCODE_H
#define AS_ENCODE_H

#include <libelf.h>
#include <libemit.h>
#include <stddef.h>
#include <stdint.h>

#define ENC_MAX_OPERANDS	4
#define ENC_MAX_FIXUPS		4

/*
 * A relocation the encoder could not resolve on its own because it refers to a
 * symbol whose address is not known yet.  The assembler turns each of these
 * into a relocation entry in the object file, or resolves it directly when it
 * is writing a flat binary.
 */
typedef struct enc_fixup {
	size_t		offset;		/* where in the section buffer */
	uint32_t	type;		/* ELF64_R_X86_64_* */
	int32_t		symbol;		/* the assembler's symbol index */
	int64_t		addend;
} enc_fixup;

enum enc_operand_kind {
	ENC_OP_NONE = 0,
	ENC_OP_REG = 1,
	ENC_OP_IMM = 2,
	ENC_OP_MEM = 3,
	ENC_OP_REL = 4,
	/*
	 * An address that the instruction decides how to read: a branch target,
	 * a %rip relative access, or an absolute address.
	 */
	ENC_OP_SYM = 5
};

typedef struct enc_operand {
	int		kind;
	int		reg;		/* REG: 0..15; MEM: not used */
	int		size;		/* bytes: 1, 2, 4, 8; 0 = unknown */
	int		high8;		/* REG: ah/ch/dh/bh */
	int		base;		/* MEM: base register or -1 */
	int		index;		/* MEM: index register or -1 */
	int		scale;		/* MEM: 1, 2, 4, 8 */
	int		rip;		/* MEM: %rip relative */
	int		has_sym;	/* the value/address comes from a symbol */
	int		symbol;		/* symbol index when has_sym */
	int		indirect;	/* the operand was written as "*..." */
	int64_t		value;		/* IMM/MEM displacement, REL address */
	int64_t		addend;		/* extra displacement with the symbol */
	int		rel_known;	/* REL: the target address is known */
} enc_operand;

/*
 * Encodes one instruction into `buf`, starting at buf->size.  Symbol
 * references that cannot be resolved here are reported through `fixups`, whose
 * offsets are relative to the start of `buf` (the assembler adds the section
 * base, and for a section buffer the two are the same thing).
 *
 * Returns 0 on success, -1 with a message in `err` otherwise.
 */
int	enc_emit(emit_buf *buf, const char *mnemonic, const enc_operand *ops,
	    int op_count, enc_fixup *fixups, int *fixup_count,
	    char *err, size_t err_size);

/* %rax -> (0, 8), %r10d -> (10, 4), %ah -> (4, 1) with *high8 set. */
int	enc_parse_register(const char *name, int *reg, int *size, int *high8);

/* Whether the mnemonic (with or without a size suffix) is in the table. */
int	enc_mnemonic_known(const char *mnemonic);

#endif
