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

/* !DEFINES!

$define %type as_symbol as assembler symbol table entry
$define %type as_reloc as assembler relocation table entry
$define %type as_context as assembler translation state
$define %func main as start with args int, char **, char **
$define %func as_read_file as function with args const char *, char **, size_t *
$define %func as_parse_line as function with args as_context *, char *, int
$define %func as_write_object as function with args as_context *, const char *
$define %func as_parse_expression as function with args context, text, out expr
$define %func as_write_binary as function with args as_context *, const char *
$define %func as_assemble_binary as function with args name, source, out data, out size

*/

/* !SPACE!

$space %internal as_init, as_free, as_error, as_strdup
$space %internal as_read_file, as_write_file, as_trim, as_strip_comment
$space %internal as_section_size, as_current_buf, as_switch_section
$space %internal as_find_symbol, as_get_symbol, as_define_symbol
$space %internal as_mark_symbol_global, as_add_reloc, as_parse_number
$space %internal as_parse_symbol_rip, as_split_operands, as_emit_data_value
$space %internal as_emit_string, as_parse_directive, as_parse_instruction
$space %internal as_parse_line, as_assemble, as_write_object
$space %internal as_flatten_binary, as_write_binary, as_usage
$space %export as_assemble_binary, main

*/

#include "encode.h"

#include <ctype.h>
#include <libas.h>
#include <libelf.h>
#include <libemit.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AS_MAX_SYMBOLS	512
#define AS_MAX_RELOCS	1024
#define AS_MAX_OPERANDS	4

#define AS_SEC_TEXT	1
#define AS_SEC_DATA	2
#define AS_SEC_RODATA	3
#define AS_SEC_BSS	4
#define AS_SEC_COUNT	4

typedef struct as_symbol {
	char		*name;
	uint16_t	section;
	uint64_t	value;
	uint64_t	size;
	int		type;
	int		defined;
	int		global;
	int		weak;
	int		external;
	int		last_pass;	/* the pass that defined it */
} as_symbol;

typedef struct as_reloc {
	uint16_t	section;
	uint64_t	offset;
	uint32_t	type;
	uint32_t	symbol;
	int64_t		addend;
} as_reloc;

typedef struct as_context {
	emit_buf	sections[AS_SEC_COUNT + 1];
	uint64_t	section_align[AS_SEC_COUNT + 1];
	uint64_t	bss_size;
	as_symbol	symbols[AS_MAX_SYMBOLS];
	as_reloc	relocs[AS_MAX_RELOCS];
	const char	*input_name;
	uint16_t	current_section;
	int		symbol_count;
	int		reloc_count;
	int		errors;
	int		pass;		/* the pass being assembled */
	int		moved;		/* a symbol landed somewhere else */
	int		no_relax;	/* forward branches stay long */
} as_context;

static void	as_init(as_context *ctx, const char *input_name);
static void	as_free(as_context *ctx);
static int	as_error(as_context *ctx, int line_no, const char *fmt, ...);
static char	*as_strdup(const char *str);
static int	as_read_file(const char *path, char **out, size_t *out_size);
static int	as_write_file(const char *path, const void *data, size_t size);
static char	*as_trim(char *str);
static void	as_strip_comment(char *line);
static uint64_t	as_section_size(as_context *ctx, uint16_t section);
static emit_buf	*as_current_buf(as_context *ctx);
static int	as_switch_section(as_context *ctx, const char *name);
static int	as_find_symbol(as_context *ctx, const char *name);
static int	as_get_symbol(as_context *ctx, const char *name);
static int	as_define_symbol(as_context *ctx, const char *name, int line_no);
static int	as_mark_symbol_global(as_context *ctx, const char *name);
static int	as_add_reloc(as_context *ctx, uint16_t section, uint64_t offset,
		    uint32_t type, uint32_t symbol, int64_t addend);
static int	as_parse_number(const char *text, int64_t *out);
static int	as_emit_data_value(as_context *ctx, int line_no, int width,
		    const char *op);
static int	as_emit_string(as_context *ctx, int line_no, const char *op,
		    int nul_term);
static int	as_parse_directive(as_context *ctx, char *line, int line_no);
static int	as_parse_instruction(as_context *ctx, char *line, int line_no);
static int	as_parse_line(as_context *ctx, char *line, int line_no);
static int	as_assemble(as_context *ctx, const char *source);
static int	as_write_object(as_context *ctx, const char *path);
static int	as_flatten_binary(as_context *ctx, emit_buf *flat);
static int	as_write_binary(as_context *ctx, const char *path);
static void	as_usage(void);

static void
as_init(as_context *ctx, const char *input_name)
{
	int	i;

	memset(ctx, 0, sizeof(*ctx));
	ctx->input_name = input_name;
	ctx->current_section = AS_SEC_TEXT;
	ctx->section_align[AS_SEC_TEXT] = 16;
	ctx->section_align[AS_SEC_DATA] = 8;
	ctx->section_align[AS_SEC_RODATA] = 8;
	ctx->section_align[AS_SEC_BSS] = 8;
	for (i = 0; i <= AS_SEC_COUNT; i++) {
		emit_buf_init(&ctx->sections[i]);
	}
}

static void
as_free(as_context *ctx)
{
	int	i;

	for (i = 0; i <= AS_SEC_COUNT; i++) {
		emit_buf_free(&ctx->sections[i]);
	}
	for (i = 0; i < ctx->symbol_count; i++) {
		free(ctx->symbols[i].name);
	}
}

static int
as_error(as_context *ctx, int line_no, const char *fmt, ...)
{
	va_list	ap;

	fprintf(stderr, "%s:%d: error: ", ctx->input_name, line_no);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fprintf(stderr, "\n");
	ctx->errors++;
	return (-1);
}

static char *
as_strdup(const char *str)
{
	char	*out;
	size_t	len;

	len = strlen(str) + 1;
	out = malloc(len);
	if (!out) {
		return (NULL);
	}
	memcpy(out, str, len);
	return (out);
}

static int
as_read_file(const char *path, char **out, size_t *out_size)
{
	FILE	*fp;
	char	*buf;
	long	size;

	fp = fopen(path, "rb");
	if (!fp) {
		return (-1);
	}
	if (fseek(fp, 0, SEEK_END) != 0) {
		fclose(fp);
		return (-1);
	}
	size = ftell(fp);
	if (size < 0 || fseek(fp, 0, SEEK_SET) != 0) {
		fclose(fp);
		return (-1);
	}
	buf = malloc((size_t)size + 1);
	if (!buf) {
		fclose(fp);
		return (-1);
	}
	if (fread(buf, 1, (size_t)size, fp) != (size_t)size) {
		free(buf);
		fclose(fp);
		return (-1);
	}
	buf[size] = '\0';
	fclose(fp);
	*out = buf;
	if (out_size) {
		*out_size = (size_t)size;
	}
	return (0);
}

static int
as_write_file(const char *path, const void *data, size_t size)
{
	FILE	*fp;
	int	rc;

	fp = fopen(path, "wb");
	if (!fp) {
		return (-1);
	}
	rc = 0;
	if (size != 0 && fwrite(data, 1, size, fp) != size) {
		rc = -1;
	}
	if (fclose(fp) != 0) {
		rc = -1;
	}
	return (rc);
}

static char *
as_trim(char *str)
{
	char	*end;

	while (*str && isspace((unsigned char)*str)) {
		str++;
	}
	end = str + strlen(str);
	while (end > str && isspace((unsigned char)end[-1])) {
		*--end = '\0';
	}
	return (str);
}

static void
as_strip_comment(char *line)
{
	char	*start;
	int	quote;

	start = line;
	quote = 0;
	while (*line) {
		if (*line == '"' && (line == start || line[-1] != '\\')) {
			quote = !quote;
		}
		if (!quote && *line == '#') {
			*line = '\0';
			return;
		}
		line++;
	}
}

static uint64_t
as_section_size(as_context *ctx, uint16_t section)
{
	if (section == AS_SEC_BSS) {
		return (ctx->bss_size);
	}
	if (section == 0 || section > AS_SEC_COUNT) {
		return (0);
	}
	return (ctx->sections[section].size);
}

static emit_buf *
as_current_buf(as_context *ctx)
{
	if (ctx->current_section == AS_SEC_BSS) {
		return (NULL);
	}
	return (&ctx->sections[ctx->current_section]);
}

static int
as_switch_section(as_context *ctx, const char *name)
{
	if (strcmp(name, ".text") == 0 || strcmp(name, "text") == 0) {
		ctx->current_section = AS_SEC_TEXT;
		return (0);
	}
	if (strcmp(name, ".data") == 0 || strcmp(name, "data") == 0) {
		ctx->current_section = AS_SEC_DATA;
		return (0);
	}
	if (strcmp(name, ".rodata") == 0 || strcmp(name, "rodata") == 0) {
		ctx->current_section = AS_SEC_RODATA;
		return (0);
	}
	if (strcmp(name, ".bss") == 0 || strcmp(name, "bss") == 0) {
		ctx->current_section = AS_SEC_BSS;
		return (0);
	}
	return (-1);
}

static int
as_find_symbol(as_context *ctx, const char *name)
{
	int	i;

	for (i = 0; i < ctx->symbol_count; i++) {
		if (strcmp(ctx->symbols[i].name, name) == 0) {
			return (i);
		}
	}
	return (-1);
}

static int
as_get_symbol(as_context *ctx, const char *name)
{
	as_symbol	*sym;
	int		idx;

	idx = as_find_symbol(ctx, name);
	if (idx >= 0) {
		return (idx);
	}
	if (ctx->symbol_count >= AS_MAX_SYMBOLS) {
		return (-1);
	}
	idx = ctx->symbol_count++;
	sym = &ctx->symbols[idx];
	memset(sym, 0, sizeof(*sym));
	sym->name = as_strdup(name);
	if (!sym->name) {
		ctx->symbol_count--;
		return (-1);
	}
	sym->external = 1;
	return (idx);
}

static int
as_define_symbol(as_context *ctx, const char *name, int line_no)
{
	as_symbol	*sym;
	int		idx;

	idx = as_find_symbol(ctx, name);
	if (idx < 0) {
		idx = as_get_symbol(ctx, name);
		if (idx < 0) {
			return (as_error(ctx, line_no, "too many symbols"));
		}
		ctx->symbols[idx].global = 0;
	}
	sym = &ctx->symbols[idx];
	if (sym->last_pass == ctx->pass) {
		return (as_error(ctx, line_no, "redefined symbol '%s'", name));
	}
	/*
	 * Between passes a symbol may move, because a branch in front of it may
	 * have become shorter; that is what the relaxation loop watches for.
	 */
	if (sym->defined &&
	    (sym->section != ctx->current_section ||
	    sym->value != as_section_size(ctx, ctx->current_section))) {
		ctx->moved = 1;
	}
	sym->defined = 1;
	sym->external = 0;
	sym->last_pass = ctx->pass;
	sym->section = ctx->current_section;
	sym->value = as_section_size(ctx, ctx->current_section);
	return (0);
}

static int
as_mark_symbol_global(as_context *ctx, const char *name)
{
	int	idx;

	idx = as_get_symbol(ctx, name);
	if (idx < 0) {
		return (-1);
	}
	ctx->symbols[idx].global = 1;
	return (0);
}

static int
as_add_reloc(as_context *ctx, uint16_t section, uint64_t offset,
    uint32_t type, uint32_t symbol, int64_t addend)
{
	as_reloc	*rel;

	if (ctx->reloc_count >= AS_MAX_RELOCS) {
		return (-1);
	}
	rel = &ctx->relocs[ctx->reloc_count++];
	rel->section = section;
	rel->offset = offset;
	rel->type = type;
	rel->symbol = symbol;
	rel->addend = addend;
	return (0);
}

static int
as_parse_number(const char *text, int64_t *out)
{
	char	*end;
	long	value;

	if (!text || !out) {
		return (-1);
	}
	if (*text == '$') {
		text++;
	}
	value = strtol(text, &end, 0);
	if (end == text || *as_trim(end) != '\0') {
		return (-1);
	}
	*out = value;
	return (0);
}

/*
 * Expressions.
 *
 * An expression is a sum of terms, and a term is a number, the current
 * position, or a symbol, optionally multiplied or divided by numbers.  At most
 * one symbol of a sum may be relocatable; a difference of two symbols in the
 * same section is a plain number, which is what "label - label" means.
 */

typedef struct as_expr {
	int64_t	value;		/* the part that is known now */
	int	sym;		/* relocatable symbol, or -1 */
	int64_t	addend;		/* addend that travels with the symbol */
} as_expr;

typedef struct as_lex {
	as_context	*ctx;
	const char	*p;
	int		line_no;
	int		second_sym;	/* one fold of two symbols was done */
} as_lex;

static void	as_expr_init(as_expr *out);
static int	as_expr_sum(as_lex *lex, as_expr *out);
static int	as_expr_product(as_lex *lex, as_expr *out);
static int	as_expr_factor(as_lex *lex, as_expr *out);
static int	as_symbol_is_name(const char *text, size_t len);
static int	as_expr_fold(as_lex *lex, as_expr *out, int sym, int64_t addend,
		    int sign);
static int	as_parse_expression(as_context *ctx, const char *text,
		    as_expr *out, int line_no);
static int	as_parse_operand(as_context *ctx, char *text, enc_operand *out,
		    int line_no);
static int	as_operand_to_rel(as_context *ctx, enc_operand *op);
static int	as_mnemonic_is_branch(const char *name);
static int	as_split_operands(char *rest, char **ops, int max_ops);
static int	as_emit_data_value(as_context *ctx, int line_no, int width,
		    const char *op);
static int	as_emit_string(as_context *ctx, int line_no, const char *op,
		    int nul_term);
static int	as_parse_directive(as_context *ctx, char *line, int line_no);
static int	as_parse_instruction(as_context *ctx, char *line, int line_no);

static void
as_expr_init(as_expr *out)
{
	out->value = 0;
	out->sym = -1;
	out->addend = 0;
}

static int
as_symbol_is_name(const char *text, size_t len)
{
	size_t	i;

	if (len == 0) {
		return (0);
	}
	if (!isalpha((unsigned char)text[0]) && text[0] != '_' &&
	    text[0] != '.' && text[0] != '$') {
		return (0);
	}
	for (i = 1; i < len; i++) {
		if (!isalnum((unsigned char)text[i]) && text[i] != '_' &&
		    text[i] != '.' && text[i] != '$') {
			return (0);
		}
	}
	return (1);
}

/*
 * Folds one symbol into the sum.  A second symbol is only allowed in a
 * subtraction of two symbols of the same section: then the difference of their
 * offsets is a number and nothing has to be relocated.
 */
static int
as_expr_fold(as_lex *lex, as_expr *out, int sym, int64_t addend, int sign)
{
	as_symbol	*first;

	if (out->sym < 0) {
		out->sym = sym;
		out->addend = (sign > 0) ? addend : -addend;
		return (0);
	}
	if (lex->second_sym || sign > 0) {
		return (as_error(lex->ctx, lex->line_no, "only one relocatable "
		    "symbol is allowed in an expression"));
	}
	first = &lex->ctx->symbols[out->sym];
	if (!first->defined || first->section == ELF64_SHN_ABS ||
	    !lex->ctx->symbols[sym].defined ||
	    lex->ctx->symbols[sym].section == ELF64_SHN_ABS ||
	    first->section != lex->ctx->symbols[sym].section) {
		return (as_error(lex->ctx, lex->line_no, "the difference of "
		    "two symbols needs them to be in one section"));
	}
	out->value += (int64_t)lex->ctx->symbols[sym].value -
	    (int64_t)first->value;
	out->value += out->addend - addend;
	out->sym = -1;
	out->addend = 0;
	lex->second_sym = 1;
	return (0);
}

static int
as_expr_factor(as_lex *lex, as_expr *out)
{
	const char	*start;
	char		name[128];
	size_t		len, scan;
	int64_t		number;
	int		negative, sym;

	as_expr_init(out);
	while (*lex->p == ' ' || *lex->p == '\t') {
		lex->p++;
	}
	negative = 0;
	if (*lex->p == '-') {
		negative = 1;
		lex->p++;
	} else if (*lex->p == '+') {
		lex->p++;
	}
	while (*lex->p == ' ' || *lex->p == '\t') {
		lex->p++;
	}
	if (*lex->p == '(') {
		lex->p++;
		if (as_expr_sum(lex, out) != 0) {
			return (-1);
		}
		while (*lex->p == ' ' || *lex->p == '\t') {
			lex->p++;
		}
		if (*lex->p != ')') {
			return (as_error(lex->ctx, lex->line_no,
			    "missing ')'"));
		}
		lex->p++;
		if (negative) {
			out->value = -out->value;
			out->addend = -out->addend;
		}
		return (0);
	}
	if (*lex->p == '.' && !as_symbol_is_name(lex->p, 2)) {
		/* The current position, as opposed to a ".L" style label. */
		lex->p++;
		out->value = (int64_t)as_section_size(lex->ctx,
		    lex->ctx->current_section);
		if (negative) {
			out->value = -out->value;
		}
		return (0);
	}
	start = lex->p;
	if (isdigit((unsigned char)*lex->p)) {
		if (lex->p[0] == '0' && (lex->p[1] == 'x' || lex->p[1] == 'X')) {
			lex->p += 2;
			while (isxdigit((unsigned char)*lex->p)) {
				lex->p++;
			}
		} else {
			while (isalnum((unsigned char)*lex->p)) {
				lex->p++;
			}
		}
	} else if (as_symbol_is_name(lex->p, 1)) {
		scan = 1;
		while (as_symbol_is_name(lex->p, scan)) {
			scan++;
		}
		scan--;
		lex->p += scan;
	} else {
		return (as_error(lex->ctx, lex->line_no, "bad expression at "
		    "'%s'", lex->p));
	}
	len = (size_t)(lex->p - start);
	if (len == 0 || len >= sizeof(name)) {
		return (as_error(lex->ctx, lex->line_no, "bad expression"));
	}
	memcpy(name, start, len);
	name[len] = '\0';
	if (as_symbol_is_name(name, len) && as_parse_number(name, &number) != 0) {
		if (negative) {
			return (as_error(lex->ctx, lex->line_no, "a negated "
			    "symbol is not a value"));
		}
		sym = as_get_symbol(lex->ctx, name);
		if (sym < 0) {
			return (as_error(lex->ctx, lex->line_no, "too many "
			    "symbols"));
		}
		out->sym = sym;
		return (0);
	}
	if (as_parse_number(name, &number) != 0) {
		return (as_error(lex->ctx, lex->line_no, "bad number '%s'",
		    name));
	}
	out->value = negative ? -number : number;
	return (0);
}

static int
as_expr_product(as_lex *lex, as_expr *out)
{
	as_expr	right;

	if (as_expr_factor(lex, out) != 0) {
		return (-1);
	}
	for (;;) {
		char	op;

		while (*lex->p == ' ' || *lex->p == '\t') {
			lex->p++;
		}
		if (*lex->p != '*' && *lex->p != '/') {
			return (0);
		}
		op = *lex->p++;
		if (as_expr_factor(lex, &right) != 0) {
			return (-1);
		}
		if (right.sym >= 0) {
			return (as_error(lex->ctx, lex->line_no, "a symbol "
			    "cannot be scaled"));
		}
		if (op == '*') {
			out->value *= right.value;
			out->addend *= right.value;
		} else {
			if (right.value == 0) {
				return (as_error(lex->ctx, lex->line_no,
				    "division by zero"));
			}
			out->value /= right.value;
			out->addend /= right.value;
		}
	}
}

static int
as_expr_sum(as_lex *lex, as_expr *out)
{
	as_expr	term;
	int	sign;

	if (as_expr_product(lex, out) != 0) {
		return (-1);
	}
	for (;;) {
		while (*lex->p == ' ' || *lex->p == '\t') {
			lex->p++;
		}
		if (*lex->p != '+' && *lex->p != '-') {
			return (0);
		}
		sign = (*lex->p == '+') ? 1 : -1;
		lex->p++;
		if (as_expr_product(lex, &term) != 0) {
			return (-1);
		}
		if (sign > 0) {
			out->value += term.value;
		} else {
			out->value -= term.value;
		}
		if (term.sym >= 0 &&
		    as_expr_fold(lex, out, term.sym, term.addend, sign) != 0) {
			return (-1);
		}
	}
}

static int
as_parse_expression(as_context *ctx, const char *text, as_expr *out,
    int line_no)
{
	as_lex	lex;

	memset(&lex, 0, sizeof(lex));
	lex.ctx = ctx;
	lex.p = text;
	lex.line_no = line_no;
	as_expr_init(out);
	if (text == NULL || *as_trim((char *)text) == '\0') {
		return (as_error(ctx, line_no, "empty expression"));
	}
	if (as_expr_sum(&lex, out) != 0) {
		return (-1);
	}
	while (*lex.p == ' ' || *lex.p == '\t') {
		lex.p++;
	}
	if (*lex.p != '\0') {
		return (as_error(ctx, line_no, "trailing text '%s' in an "
		    "expression", lex.p));
	}
	return (0);
}

/*
 * One operand.
 *
 * "$value" is an immediate, "%reg" a register, "value(base,index,scale)" a
 * memory reference, and anything else is an address - which is a branch target,
 * a %rip relative access or an absolute address depending on the instruction it
 * is used with.  A leading "*" makes it an indirect jump or call.
 */
static int
as_parse_operand(as_context *ctx, char *text, enc_operand *out, int line_no)
{
	as_expr	expr;
	char	*open, *close, *inside, *base, *index;
	char	disp_text[160];
	int	reg, size, high8;
	size_t	len;

	memset(out, 0, sizeof(*out));
	out->kind = ENC_OP_NONE;
	out->base = -1;
	out->index = -1;
	out->scale = 1;
	out->symbol = -1;
	text = as_trim(text);
	if (*text == '\0') {
		return (0);
	}
	if (*text == '*') {
		out->indirect = 1;
		text = as_trim(text + 1);
	}
	if (*text == '$') {
		if (as_parse_expression(ctx, as_trim(text + 1), &expr,
		    line_no) != 0) {
			return (-1);
		}
		out->kind = ENC_OP_IMM;
		out->value = expr.value;
		out->addend = expr.addend;
		out->has_sym = expr.sym >= 0;
		out->symbol = expr.sym;
		return (0);
	}
	if (enc_parse_register(text, &reg, &size, &high8) == 0) {
		out->kind = ENC_OP_REG;
		out->reg = reg;
		out->size = size;
		out->high8 = high8;
		return (0);
	}
	open = strchr(text, '(');
	if (open == NULL) {
		if (as_parse_expression(ctx, text, &expr, line_no) != 0) {
			return (-1);
		}
		out->kind = ENC_OP_SYM;
		out->value = expr.value;
		out->addend = expr.addend;
		out->has_sym = expr.sym >= 0;
		out->symbol = expr.sym;
		return (0);
	}
	close = strrchr(text, ')');
	if (close == NULL || close < open) {
		return (as_error(ctx, line_no, "unbalanced parentheses in "
		    "'%s'", text));
	}
	*close = '\0';
	inside = as_trim(open + 1);
	len = (size_t)(open - text);
	if (len >= sizeof(disp_text)) {
		return (as_error(ctx, line_no, "displacement too long"));
	}
	memcpy(disp_text, text, len);
	disp_text[len] = '\0';
	*open = '\0';
	as_trim(disp_text);
	if (*disp_text != '\0') {
		if (as_parse_expression(ctx, disp_text, &expr, line_no) != 0) {
			return (-1);
		}
		out->value = expr.value;
		out->addend = expr.addend;
		out->has_sym = expr.sym >= 0;
		out->symbol = expr.sym;
	}
	out->kind = ENC_OP_MEM;
	base = inside;
	index = NULL;
	{
		char	*comma = strchr(inside, ',');

		if (comma != NULL) {
			char	*comma2;

			*comma = '\0';
			index = comma + 1;
			comma2 = strchr(index, ',');
			if (comma2 != NULL) {
				*comma2 = '\0';
				out->scale = (int)strtol(comma2 + 1, NULL, 0);
				if (out->scale != 1 && out->scale != 2 &&
				    out->scale != 4 && out->scale != 8) {
					return (as_error(ctx, line_no, "the "
					    "scale has to be 1, 2, 4 or 8"));
				}
			}
			index = as_trim(index);
		}
		base = as_trim(base);
	}
	if (*base == '\0') {
		if (out->has_sym) {
			return (as_error(ctx, line_no, "a symbolic memory "
			    "operand needs a base register or %%rip"));
		}
		out->base = -1;
	} else if (strcmp(base, "%rip") == 0 || strcmp(base, "rip") == 0) {
		out->rip = 1;
		out->base = -1;
	} else {
		if (enc_parse_register(base, &reg, &size, &high8) != 0 ||
		    size != 8) {
			return (as_error(ctx, line_no, "bad base register "
			    "'%s'", base));
		}
		out->base = reg;
		if (out->has_sym) {
			return (as_error(ctx, line_no, "a symbolic memory "
			    "operand needs %%rip"));
		}
	}
	if (index != NULL) {
		if (out->rip) {
			return (as_error(ctx, line_no, "%%rip cannot also have "
			    "an index register"));
		}
		if (*index == '\0' || enc_parse_register(index, &reg, &size,
		    &high8) != 0 || size != 8) {
			return (as_error(ctx, line_no, "bad index register "
			    "'%s'", index));
		}
		out->index = reg;
	}
	return (0);
}

/*
 * Resolves the target of a branch: a label of this section is a number the
 * encoder can use directly, a label of another section or of another object
 * has to wait for the linker.
 */
static int
as_operand_to_rel(as_context *ctx, enc_operand *op)
{
	as_symbol	*sym;

	if (op->kind != ENC_OP_SYM) {
		return (-1);
	}
	op->kind = ENC_OP_REL;
	op->rel_known = 0;
	if (!op->has_sym || op->symbol < 0) {
		return (0);
	}
	sym = &ctx->symbols[op->symbol];
	if (!sym->defined || sym->section != ctx->current_section) {
		return (0);
	}
	/*
	 * A label this pass has already passed is known.  A label that is only
	 * known because an earlier pass saw it is what makes a forward branch
	 * short; that is the relaxation, and it is what has to settle.
	 */
	if (sym->last_pass == ctx->pass || !ctx->no_relax) {
		op->rel_known = 1;
		op->value = (int64_t)sym->value + op->addend;
	}
	return (0);
}

static int
as_mnemonic_is_branch(const char *name)
{
	if (strcmp(name, "jmp") == 0 || strcmp(name, "call") == 0 ||
	    strcmp(name, "callq") == 0) {
		return (1);
	}
	if (name[0] == 'j' && name[1] != '\0') {
		return (enc_mnemonic_known(name));
	}
	return (0);
}

static int
as_split_operands(char *rest, char **ops, int max_ops)
{
	char	*start;
	int	count, paren, quote;

	count = 0;
	paren = 0;
	quote = 0;
	start = rest;
	while (*rest) {
		if (*rest == '"' && (rest == start || rest[-1] != '\\')) {
			quote = !quote;
		} else if (!quote && *rest == '(') {
			paren++;
		} else if (!quote && *rest == ')' && paren > 0) {
			paren--;
		} else if (!quote && paren == 0 && *rest == ',') {
			*rest = '\0';
			if (count < max_ops) {
				ops[count++] = as_trim(start);
			}
			start = rest + 1;
		}
		rest++;
	}
	if (*as_trim(start) != '\0' && count < max_ops) {
		ops[count++] = as_trim(start);
	}
	return (count);
}

/*
 * One instruction.
 *
 * The operands are parsed, the encoder decides the exact shape, and whatever it
 * could not resolve becomes a relocation.
 */
static int
as_parse_instruction(as_context *ctx, char *line, int line_no)
{
	enc_operand	ops[AS_MAX_OPERANDS];
	enc_fixup	fixups[ENC_MAX_FIXUPS];
	char		*mnemonic, *rest, *ops_text[AS_MAX_OPERANDS];
	char		err[256];
	emit_buf	*buf;
	int		count, i, fixup_count, ret, as_target;

	if (ctx->current_section == AS_SEC_BSS) {
		return (as_error(ctx, line_no, "instruction in .bss"));
	}
	buf = as_current_buf(ctx);
	mnemonic = line;
	while (*line && !isspace((unsigned char)*line)) {
		line++;
	}
	if (*line) {
		*line++ = '\0';
	}
	rest = as_trim(line);
	count = as_split_operands(rest, ops_text, AS_MAX_OPERANDS);
	for (i = 0; i < count; i++) {
		if (as_parse_operand(ctx, ops_text[i], &ops[i], line_no) != 0) {
			return (-1);
		}
	}
	/*
	 * A named address on its own is a branch target for a jump or a call,
	 * and an address for everything else.  A plain number is always an
	 * address, which is what "jmp 0x100" means.
	 */
	as_target = 0;
	if (count == 1 && ops[0].kind == ENC_OP_SYM && ops[0].has_sym &&
	    !ops[0].indirect && as_mnemonic_is_branch(mnemonic)) {
		as_target = 1;
	}
	if (as_target) {
		as_operand_to_rel(ctx, &ops[0]);
	} else {
		for (i = 0; i < count; i++) {
			if (ops[i].kind == ENC_OP_SYM) {
				ops[i].kind = ENC_OP_MEM;
				ops[i].base = -1;
				ops[i].index = -1;
				ops[i].scale = 1;
				ops[i].rip = ops[i].has_sym;
			}
		}
	}
	if (!enc_mnemonic_known(mnemonic)) {
		return (as_error(ctx, line_no, "unknown instruction '%s'",
		    mnemonic));
	}
	ret = enc_emit(buf, mnemonic, ops, count, fixups, &fixup_count, err,
	    sizeof(err));
	if (ret != 0) {
		return (as_error(ctx, line_no, "%s", err));
	}
	for (i = 0; i < fixup_count; i++) {
		if (fixups[i].symbol < 0) {
			return (as_error(ctx, line_no, "relocation without a "
			    "symbol"));
		}
		if (as_add_reloc(ctx, ctx->current_section, fixups[i].offset,
		    fixups[i].type, (uint32_t)fixups[i].symbol,
		    fixups[i].addend) != 0) {
			return (as_error(ctx, line_no, "too many relocations"));
		}
	}
	return (0);
}
/*
 * A data value.  "sym + 4" does not hold the address of the symbol yet, so the
 * field gets a relocation whose addend carries the 4.
 */
static int
as_emit_data_value(as_context *ctx, int line_no, int width, const char *op)
{
	as_expr		expr;
	emit_buf	*buf;

	if (ctx->current_section == AS_SEC_BSS) {
		ctx->bss_size += (uint64_t)width;
		return (0);
	}
	buf = as_current_buf(ctx);
	if (buf == NULL) {
		return (as_error(ctx, line_no, "no output section"));
	}
	if (as_parse_expression(ctx, op, &expr, line_no) != 0) {
		return (-1);
	}
	if (expr.sym >= 0) {
		uint32_t	type;

		if (width == 8) {
			type = ELF64_R_X86_64_64;
		} else if (width == 4) {
			type = ELF64_R_X86_64_32;
		} else if (width == 2) {
			type = ELF64_R_X86_64_16;
		} else {
			type = ELF64_R_X86_64_8;
		}
		if (as_add_reloc(ctx, ctx->current_section, buf->size, type,
		    (uint32_t)expr.sym, expr.addend) != 0) {
			return (as_error(ctx, line_no, "too many relocations"));
		}
	}
	if (width == 1) {
		return (emit_buf_u8(buf, (uint8_t)expr.value));
	}
	if (width == 2) {
		return (emit_buf_u16(buf, (uint16_t)expr.value));
	}
	if (width == 4) {
		return (emit_buf_u32(buf, (uint32_t)expr.value));
	}
	return (emit_buf_u64(buf, (uint64_t)expr.value));
}

static int
as_emit_string(as_context *ctx, int line_no, const char *op, int nul_term)
{
	emit_buf	*buf;
	const char	*p;
	char		c;

	if (ctx->current_section == AS_SEC_BSS) {
		return (as_error(ctx, line_no, "string in .bss"));
	}
	buf = as_current_buf(ctx);
	op = as_trim((char *)op);
	while (*op != '\0' && *op != '"') {
		op++;
	}
	if (*op != '"') {
		return (as_error(ctx, line_no, "expected a string literal"));
	}
	p = op + 1;
	while (*p && *p != '"') {
		c = *p++;
		if (c == '\\' && *p != '\0') {
			c = *p++;
			if (c == 'n') {
				c = '\n';
			} else if (c == 't') {
				c = '\t';
			} else if (c == 'r') {
				c = '\r';
			} else if (c == '0') {
				c = '\0';
			} else if (c == '\\') {
				c = '\\';
			} else if (c == '"') {
				c = '"';
			}
		}
		if (emit_buf_u8(buf, (uint8_t)c) != 0) {
			return (as_error(ctx, line_no, "out of memory"));
		}
	}
	if (*p != '"') {
		return (as_error(ctx, line_no, "unterminated string"));
	}
	if (nul_term && emit_buf_u8(buf, 0) != 0) {
		return (as_error(ctx, line_no, "out of memory"));
	}
	return (0);
}
/*
 * Directives.
 *
 * Besides the sections and the data, the assembler understands which symbols are
 * global, what their type and size are, alignment with a fill byte, reserved
 * space, common symbols and string literals - which is what a compiler emits and
 * what a linker needs.
 */
static int
as_parse_directive(as_context *ctx, char *line, int line_no)
{
	char	*dir, *rest, *ops[AS_MAX_OPERANDS];
	as_expr	expr;
	int64_t	value, fill;
	int	count, i, width, sym;

	dir = line;
	while (*line && !isspace((unsigned char)*line)) {
		line++;
	}
	if (*line) {
		*line++ = '\0';
	}
	rest = as_trim(line);
	if (strcmp(dir, ".text") == 0 || strcmp(dir, ".data") == 0 ||
	    strcmp(dir, ".rodata") == 0 || strcmp(dir, ".bss") == 0) {
		return (as_switch_section(ctx, dir));
	}
	if (strcmp(dir, ".section") == 0) {
		char	*comma = strchr(rest, ',');

		if (comma != NULL) {
			*comma = '\0';
		}
		if (as_switch_section(ctx, as_trim(rest)) != 0) {
			return (as_error(ctx, line_no, "unsupported section "
			    "'%s'", rest));
		}
		return (0);
	}
	if (strcmp(dir, ".globl") == 0 || strcmp(dir, ".global") == 0 ||
	    strcmp(dir, ".extern") == 0) {
		count = as_split_operands(rest, ops, AS_MAX_OPERANDS);
		for (i = 0; i < count; i++) {
			if (as_mark_symbol_global(ctx, ops[i]) != 0) {
				return (as_error(ctx, line_no, "too many "
				    "symbols"));
			}
		}
		return (0);
	}
	if (strcmp(dir, ".weak") == 0) {
		count = as_split_operands(rest, ops, AS_MAX_OPERANDS);
		for (i = 0; i < count; i++) {
			sym = as_get_symbol(ctx, ops[i]);
			if (sym < 0) {
				return (as_error(ctx, line_no, "too many "
				    "symbols"));
			}
			ctx->symbols[sym].global = 1;
			ctx->symbols[sym].weak = 1;
		}
		return (0);
	}
	if (strcmp(dir, ".local") == 0) {
		count = as_split_operands(rest, ops, AS_MAX_OPERANDS);
		for (i = 0; i < count; i++) {
			sym = as_get_symbol(ctx, ops[i]);
			if (sym < 0) {
				return (as_error(ctx, line_no, "too many "
				    "symbols"));
			}
			ctx->symbols[sym].global = 0;
		}
		return (0);
	}
	if (strcmp(dir, ".set") == 0 || strcmp(dir, ".equ") == 0) {
		count = as_split_operands(rest, ops, AS_MAX_OPERANDS);
		if (count != 2) {
			return (as_error(ctx, line_no, "%s needs a name and a "
			    "value", dir));
		}
		if (as_parse_expression(ctx, ops[1], &expr, line_no) != 0) {
			return (-1);
		}
		if (expr.sym >= 0) {
			return (as_error(ctx, line_no, "an absolute symbol "
			    "cannot be defined in terms of another one"));
		}
		sym = as_get_symbol(ctx, ops[0]);
		if (sym < 0) {
			return (as_error(ctx, line_no, "too many symbols"));
		}
		ctx->symbols[sym].defined = 1;
		ctx->symbols[sym].external = 0;
		ctx->symbols[sym].section = ELF64_SHN_ABS;
		ctx->symbols[sym].value = (uint64_t)expr.value;
		return (0);
	}
	if (strcmp(dir, ".comm") == 0 || strcmp(dir, ".lcomm") == 0) {
		count = as_split_operands(rest, ops, AS_MAX_OPERANDS);
		if (count < 2) {
			return (as_error(ctx, line_no, "%s needs a name and a "
			    "size", dir));
		}
		if (as_parse_expression(ctx, ops[1], &expr, line_no) != 0 ||
		    expr.sym >= 0 || expr.value < 0) {
			return (as_error(ctx, line_no, "bad size for %s", dir));
		}
		sym = as_get_symbol(ctx, ops[0]);
		if (sym < 0) {
			return (as_error(ctx, line_no, "too many symbols"));
		}
		ctx->symbols[sym].defined = 1;
		ctx->symbols[sym].external = 0;
		ctx->symbols[sym].size = (uint64_t)expr.value;
		if (strcmp(dir, ".comm") == 0) {
			/*
			 * A common symbol has no home yet: every object that
			 * mentions it reserves space that only the linker can
			 * place, which is what makes "int counter;" in two
			 * objects one variable.  The value carries its
			 * alignment and the size carries its size.
			 */
			ctx->symbols[sym].global = 1;
			ctx->symbols[sym].section = ELF64_SHN_COMMON;
			ctx->symbols[sym].value = 8;
			return (0);
		}
		/* .lcomm is private to this object, so it is placed here. */
		ctx->bss_size = (ctx->bss_size + 7) & ~(uint64_t)7;
		ctx->symbols[sym].global = 0;
		ctx->symbols[sym].section = AS_SEC_BSS;
		ctx->symbols[sym].value = ctx->bss_size;
		ctx->bss_size += (uint64_t)expr.value;
		return (0);
	}
	if (strcmp(dir, ".type") == 0 || strcmp(dir, ".size") == 0) {
		count = as_split_operands(rest, ops, AS_MAX_OPERANDS);
		if (count < 2) {
			return (0);
		}
		sym = as_find_symbol(ctx, ops[0]);
		if (sym < 0) {
			sym = as_get_symbol(ctx, ops[0]);
		}
		if (sym < 0) {
			return (as_error(ctx, line_no, "too many symbols"));
		}
		if (strcmp(dir, ".size") == 0) {
			if (as_parse_expression(ctx, ops[1], &expr,
			    line_no) == 0 && expr.sym < 0) {
				ctx->symbols[sym].size = (uint64_t)expr.value;
			}
			return (0);
		}
		if (strstr(ops[1], "func") != NULL) {
			ctx->symbols[sym].type = ELF64_STT_FUNC;
		} else if (strstr(ops[1], "object") != NULL) {
			ctx->symbols[sym].type = ELF64_STT_OBJECT;
		}
		return (0);
	}
	if (strcmp(dir, ".byte") == 0 || strcmp(dir, ".word") == 0 ||
	    strcmp(dir, ".short") == 0 || strcmp(dir, ".value") == 0 ||
	    strcmp(dir, ".long") == 0 || strcmp(dir, ".int") == 0 ||
	    strcmp(dir, ".quad") == 0) {
		width = 1;
		if (strcmp(dir, ".word") == 0 || strcmp(dir, ".short") == 0 ||
		    strcmp(dir, ".value") == 0) {
			width = 2;
		} else if (strcmp(dir, ".long") == 0 ||
		    strcmp(dir, ".int") == 0) {
			width = 4;
		} else if (strcmp(dir, ".quad") == 0) {
			width = 8;
		}
		count = as_split_operands(rest, ops, AS_MAX_OPERANDS);
		for (i = 0; i < count; i++) {
			if (as_emit_data_value(ctx, line_no, width, ops[i]) !=
			    0) {
				return (-1);
			}
		}
		return (0);
	}
	if (strcmp(dir, ".ascii") == 0 || strcmp(dir, ".asciz") == 0 ||
	    strcmp(dir, ".string") == 0) {
		return (as_emit_string(ctx, line_no, rest,
		    strcmp(dir, ".ascii") != 0));
	}
	if (strcmp(dir, ".align") == 0 || strcmp(dir, ".balign") == 0 ||
	    strcmp(dir, ".p2align") == 0) {
		count = as_split_operands(rest, ops, AS_MAX_OPERANDS);
		if (count < 1 || as_parse_expression(ctx, ops[0], &expr,
		    line_no) != 0 || expr.sym >= 0 || expr.value <= 0) {
			return (as_error(ctx, line_no, "bad alignment"));
		}
		value = expr.value;
		if (strcmp(dir, ".p2align") == 0) {
			if (value > 30) {
				return (as_error(ctx, line_no, "bad p2 "
				    "alignment"));
			}
			value = 1L << value;
		}
		if ((value & (value - 1)) != 0) {
			return (as_error(ctx, line_no, "the alignment has to be "
			    "a power of two"));
		}
		fill = 0;
		if (count > 1 && *ops[1] != '\0' &&
		    as_parse_expression(ctx, ops[1], &expr, line_no) == 0 &&
		    expr.sym < 0) {
			fill = expr.value;
		}
		if ((uint64_t)value > ctx->section_align[ctx->current_section]) {
			ctx->section_align[ctx->current_section] =
			    (uint64_t)value;
		}
		if (ctx->current_section == AS_SEC_BSS) {
			ctx->bss_size = (ctx->bss_size + (uint64_t)value - 1) &
			    ~((uint64_t)value - 1);
			return (0);
		}
		return (emit_buf_align(as_current_buf(ctx), (size_t)value,
		    (uint8_t)fill));
	}
	if (strcmp(dir, ".space") == 0 || strcmp(dir, ".skip") == 0 ||
	    strcmp(dir, ".zero") == 0) {
		count = as_split_operands(rest, ops, AS_MAX_OPERANDS);
		if (count < 1 || as_parse_expression(ctx, ops[0], &expr,
		    line_no) != 0 || expr.sym >= 0 || expr.value < 0) {
			return (as_error(ctx, line_no, "bad reserved size"));
		}
		value = expr.value;
		fill = 0;
		if (count > 1 && *ops[1] != '\0' &&
		    as_parse_expression(ctx, ops[1], &expr, line_no) == 0 &&
		    expr.sym < 0) {
			fill = expr.value;
		}
		if (ctx->current_section == AS_SEC_BSS) {
			ctx->bss_size += (uint64_t)value;
			return (0);
		}
		while (value-- > 0) {
			if (emit_buf_u8(as_current_buf(ctx),
			    (uint8_t)fill) != 0) {
				return (as_error(ctx, line_no, "out of memory"));
			}
		}
		return (0);
	}
	if (strcmp(dir, ".file") == 0 || strcmp(dir, ".ident") == 0 ||
	    strcmp(dir, ".note.GNU-stack") == 0) {
		return (0);
	}
	return (as_error(ctx, line_no, "unsupported directive '%s'", dir));
}

static int
as_parse_line(as_context *ctx, char *line, int line_no)
{
	char	*colon;
	char	*label;

	as_strip_comment(line);
	line = as_trim(line);
	while (*line) {
		char	*scan;
		int	quoted;

		colon = NULL;
		quoted = 0;
		for (scan = line; *scan != '\0'; scan++) {
			if (*scan == '"') {
				quoted = !quoted;
			} else if (*scan == ':' && !quoted) {
				colon = scan;
				break;
			} else if (*scan == ' ' || *scan == '\t') {
				break;
			}
		}
		if (!colon) {
			break;
		}
		*colon = '\0';
		label = as_trim(line);
		if (*label == '\0') {
			return (as_error(ctx, line_no, "empty label"));
		}
		if (as_define_symbol(ctx, label, line_no) != 0) {
			return (-1);
		}
		line = as_trim(colon + 1);
	}
	if (*line == '\0') {
		return (0);
	}
	if (*line == '.') {
		return (as_parse_directive(ctx, line, line_no));
	}
	return (as_parse_instruction(ctx, line, line_no));
}

/*
 * One pass over the source.
 *
 * The section buffers are emptied, the symbols of the previous pass stay where
 * they were, so a branch to a label that is not defined yet can already be
 * encoded as a short one - and if that label turns out to be too far away the
 * next pass will lengthen the branch again.
 */
static int
as_run_pass(as_context *ctx, const char *source)
{
	char	*line, *next, *copy;
	int	line_no;

	/*
	 * Every pass gets its own copy: parsing splits the text into lines by
	 * writing over it, so the source has to be intact for the next pass.
	 */
	copy = as_strdup(source);
	if (copy == NULL) {
		return (as_error(ctx, 0, "out of memory"));
	}
	ctx->sections[AS_SEC_TEXT].size = 0;
	ctx->sections[AS_SEC_DATA].size = 0;
	ctx->sections[AS_SEC_RODATA].size = 0;
	ctx->bss_size = 0;
	ctx->reloc_count = 0;
	ctx->moved = 0;
	ctx->errors = 0;
	line_no = 1;
	line = copy;
	while (*line) {
		next = strchr(line, '\n');
		if (next) {
			*next++ = '\0';
		} else {
			next = line + strlen(line);
		}
		as_parse_line(ctx, line, line_no);
		line = next;
		line_no++;
	}
	free(copy);
	return (ctx->errors == 0 ? 0 : -1);
}

/*
 * Assembling is repeated until the layout stops moving.
 *
 * A pass that shortens a forward branch moves every symbol behind it, which can
 * shorten or lengthen other branches; the passes repeat until nothing moves,
 * which means the encoded lengths and the symbol values agree.  If that does not
 * settle within a few passes - a branch whose distance sits right on the edge of
 * what one byte can hold - the result of the first pass is kept, where every
 * forward branch is long and therefore always correct.
 */
static int
as_assemble(as_context *ctx, const char *source)
{
	int	rc, pass;

	ctx->pass = 1;
	rc = as_run_pass(ctx, source);
	for (pass = 0; pass < 4 && rc == 0; pass++) {
		ctx->pass++;
		rc = as_run_pass(ctx, source);
		if (!ctx->moved) {
			break;
		}
	}
	if (rc == 0 && ctx->moved) {
		/*
		 * The layout never settled, which can only happen for a branch
		 * whose distance sits right on the edge of a byte.  From here on
		 * forward branches keep their long form, which is always correct.
		 */
		fprintf(stderr, "as: %s: branches did not settle, keeping the "
		    "long form\n", ctx->input_name);
		ctx->no_relax = 1;
		ctx->pass++;
		rc = as_run_pass(ctx, source);
	}
	return (rc);
}

static int
as_write_object(as_context *ctx, const char *path)
{
	elf64_section_desc	sections[AS_SEC_COUNT];
	elf64_symbol_desc	symbols[AS_MAX_SYMBOLS];
	elf64_rela_desc		relocs[AS_MAX_RELOCS];
	elf64_object_desc	desc;
	as_symbol		*sym;
	int			i;

	memset(sections, 0, sizeof(sections));
	sections[0].name = ".text";
	sections[0].type = ELF64_SHT_PROGBITS;
	sections[0].flags = ELF64_SHF_ALLOC | ELF64_SHF_EXECINSTR;
	sections[0].align = ctx->section_align[AS_SEC_TEXT];
	sections[0].data = ctx->sections[AS_SEC_TEXT].data;
	sections[0].size = ctx->sections[AS_SEC_TEXT].size;
	sections[1].name = ".data";
	sections[1].type = ELF64_SHT_PROGBITS;
	sections[1].flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	sections[1].align = ctx->section_align[AS_SEC_DATA];
	sections[1].data = ctx->sections[AS_SEC_DATA].data;
	sections[1].size = ctx->sections[AS_SEC_DATA].size;
	sections[2].name = ".rodata";
	sections[2].type = ELF64_SHT_PROGBITS;
	sections[2].flags = ELF64_SHF_ALLOC;
	sections[2].align = ctx->section_align[AS_SEC_RODATA];
	sections[2].data = ctx->sections[AS_SEC_RODATA].data;
	sections[2].size = ctx->sections[AS_SEC_RODATA].size;
	sections[3].name = ".bss";
	sections[3].type = ELF64_SHT_NOBITS;
	sections[3].flags = ELF64_SHF_ALLOC | ELF64_SHF_WRITE;
	sections[3].align = ctx->section_align[AS_SEC_BSS];
	sections[3].size = ctx->bss_size;

	for (i = 0; i < ctx->symbol_count; i++) {
		sym = &ctx->symbols[i];
		symbols[i].name = sym->name;
		symbols[i].bind = sym->weak ? ELF64_STB_WEAK :
		    (sym->global || !sym->defined) ? ELF64_STB_GLOBAL :
		    ELF64_STB_LOCAL;
		symbols[i].type = (uint8_t)sym->type;
		symbols[i].section = sym->defined ? sym->section :
		    ELF64_SHN_UNDEF;
		symbols[i].value = sym->defined ? sym->value : 0;
		symbols[i].size = sym->defined ? sym->size : 0;
	}
	for (i = 0; i < ctx->reloc_count; i++) {
		relocs[i].section = ctx->relocs[i].section;
		relocs[i].offset = ctx->relocs[i].offset;
		relocs[i].type = ctx->relocs[i].type;
		relocs[i].symbol = ctx->relocs[i].symbol;
		relocs[i].addend = ctx->relocs[i].addend;
	}
	desc.sections = sections;
	desc.section_count = AS_SEC_COUNT;
	desc.symbols = symbols;
	desc.symbol_count = (size_t)ctx->symbol_count;
	desc.relocs = relocs;
	desc.reloc_count = (size_t)ctx->reloc_count;
	return (elf64_write_relocatable(path, &desc));
}

static int
as_flatten_binary(as_context *ctx, emit_buf *flat)
{
	uint64_t	bases[AS_SEC_COUNT + 1];
	as_reloc	*rel;
	as_symbol	*sym;
	uint64_t	s, p, v64;
	uint32_t	u32;
	uint16_t	v16;
	uint8_t		v8;
	int32_t		v32;
	int		i;

	bases[AS_SEC_TEXT] = flat->size;
	if (emit_buf_write(flat, ctx->sections[AS_SEC_TEXT].data,
	    ctx->sections[AS_SEC_TEXT].size) != 0) {
		return (-1);
	}
	bases[AS_SEC_RODATA] = flat->size;
	if (emit_buf_write(flat, ctx->sections[AS_SEC_RODATA].data,
	    ctx->sections[AS_SEC_RODATA].size) != 0) {
		return (-1);
	}
	bases[AS_SEC_DATA] = flat->size;
	if (emit_buf_write(flat, ctx->sections[AS_SEC_DATA].data,
	    ctx->sections[AS_SEC_DATA].size) != 0) {
		return (-1);
	}
	bases[AS_SEC_BSS] = flat->size;
	for (i = 0; i < (int)ctx->bss_size; i++) {
		if (emit_buf_u8(flat, 0) != 0) {
			return (-1);
		}
	}

	for (i = 0; i < ctx->reloc_count; i++) {
		rel = &ctx->relocs[i];
		sym = &ctx->symbols[rel->symbol];
		if (sym->defined && sym->section == ELF64_SHN_COMMON) {
			fprintf(stderr, "as: a common symbol needs a linker; "
			    "it cannot go into a flat binary\n");
			return (-1);
		}
		if (!sym->defined) {
			fprintf(stderr, "as: unresolved symbol '%s' in raw output\n",
			    sym->name);
			return (-1);
		}
		s = bases[sym->section] + sym->value;
		p = bases[rel->section] + rel->offset;
		if (rel->type == ELF64_R_X86_64_64) {
			v64 = s + rel->addend;
			emit_buf_write_at(flat, (size_t)p, &v64, sizeof(v64));
		} else if (rel->type == ELF64_R_X86_64_PC32 ||
		    rel->type == ELF64_R_X86_64_PLT32) {
			v32 = (int32_t)(s + rel->addend - p);
			emit_buf_write_at(flat, (size_t)p, &v32, sizeof(v32));
		} else if (rel->type == ELF64_R_X86_64_32) {
			u32 = (uint32_t)(s + rel->addend);
			emit_buf_write_at(flat, (size_t)p, &u32, sizeof(u32));
		} else if (rel->type == ELF64_R_X86_64_32S) {
			v32 = (int32_t)(s + rel->addend);
			emit_buf_write_at(flat, (size_t)p, &v32, sizeof(v32));
		} else if (rel->type == ELF64_R_X86_64_16) {
			v16 = (uint16_t)(s + rel->addend);
			emit_buf_write_at(flat, (size_t)p, &v16, sizeof(v16));
		} else if (rel->type == ELF64_R_X86_64_8) {
			v8 = (uint8_t)(s + rel->addend);
			emit_buf_write_at(flat, (size_t)p, &v8, sizeof(v8));
		} else {
			fprintf(stderr, "as: relocation type %u is not "
			    "supported in raw output\n", rel->type);
			return (-1);
		}
	}
	return (0);
}

static int
as_write_binary(as_context *ctx, const char *path)
{
	emit_buf	flat;
	int		rc;

	emit_buf_init(&flat);
	rc = as_flatten_binary(ctx, &flat);
	if (rc == 0) {
		rc = as_write_file(path, flat.data, flat.size);
	}
	emit_buf_free(&flat);
	return (rc);
}

int
as_assemble_binary(const char *name, const char *source, void **out_data,
    size_t *out_size)
{
	as_context	ctx;
	emit_buf	flat;
	char		*copy;
	const char	*input_name;
	size_t		len;
	int		rc;

	if (!source || !out_data || !out_size) {
		return (-1);
	}
	*out_data = NULL;
	*out_size = 0;
	input_name = name ? name : "<memory>";
	len = strlen(source) + 1;
	copy = malloc(len);
	if (!copy) {
		return (-1);
	}
	memcpy(copy, source, len);
	as_init(&ctx, input_name);
	emit_buf_init(&flat);
	rc = as_assemble(&ctx, copy);
	if (rc == 0) {
		rc = as_flatten_binary(&ctx, &flat);
	}
	if (rc == 0) {
		*out_data = flat.data;
		*out_size = flat.size;
		flat.data = NULL;
		flat.size = 0;
		flat.capacity = 0;
	}
	emit_buf_free(&flat);
	as_free(&ctx);
	free(copy);
	return (rc);
}

static void
as_usage(void)
{
	fprintf(stderr, "usage: as [-f elf64|bin] [-o output] input.s\n");
}

#ifndef LIBAS_NO_MAIN
int
main(int argc, char **argv, char **envp)
{
	as_context	ctx;
	char		*source;
	const char	*input, *output, *format;
	size_t		source_size;
	int		i, rc;

	(void)envp;
	input = NULL;
	output = "a.o";
	format = "elf64";
	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
			output = argv[++i];
		} else if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
			format = argv[++i];
		} else if (argv[i][0] == '-') {
			as_usage();
			return (1);
		} else {
			input = argv[i];
		}
	}
	if (!input) {
		as_usage();
		return (1);
	}
	if (as_read_file(input, &source, &source_size) != 0) {
		fprintf(stderr, "as: cannot read %s\n", input);
		return (1);
	}
	(void)source_size;
	as_init(&ctx, input);
	rc = as_assemble(&ctx, source);
	if (rc == 0) {
		if (strcmp(format, "bin") == 0) {
			rc = as_write_binary(&ctx, output);
		} else if (strcmp(format, "elf64") == 0 ||
		    strcmp(format, "elf") == 0 || strcmp(format, "o") == 0) {
			rc = as_write_object(&ctx, output);
		} else {
			fprintf(stderr, "as: unsupported format '%s'\n", format);
			rc = -1;
		}
	}
	as_free(&ctx);
	free(source);
	if (rc != 0) {
		fprintf(stderr, "as: failed\n");
		return (1);
	}
	return (0);
}
#endif
