/* !DEFINES!
$define %type js_node as syntax tree node
$define %type js_env as lexical binding environment
*/
/* !SPACE!
$space %internal js_node, js_env, js_token, js_alloc, js_parse, js_execute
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

#ifndef _JS_INTERNAL_H
#define _JS_INTERNAL_H

#include <js.h>

#define JS_MAX_ARGS 64
#define JS_MAX_SOURCE (1024u * 1024u)
#define JS_MAX_STRING (1024u * 1024u)

enum {
	T_END = 256,
	T_ID,
	T_NUM,
	T_STR,
	T_EQ,
	T_NE,
	T_STRICT_EQ,
	T_STRICT_NE,
	T_LE,
	T_GE,
	T_AND,
	T_OR,
	T_INC,
	T_DEC,
	T_ADD_SET,
	T_SUB_SET,
	T_MUL_SET,
	T_DIV_SET,
	T_ARROW,
	T_SPREAD,
	T_NULLISH,
	T_IN,
	T_DELETE,
	T_MOD_SET,
	T_TEMPLATE_PART,
	T_TEMPLATE_END,
	T_SHL,
	T_SHR,
	T_USHR,
	T_AND_SET,
	T_OR_SET,
	T_XOR_SET,
	T_SHL_SET,
	T_SHR_SET,
	T_USHR_SET,
	T_INSTANCEOF,
	N_BLOCK,
	N_LITERAL,
	N_NAME,
	N_MEMBER,
	N_CALL,
	N_BINARY,
	N_UNARY,
	N_ASSIGN,
	N_UPDATE,
	N_COND,
	N_VAR,
	N_FUNCTION,
	N_RETURN,
	N_IF,
	N_WHILE,
	N_FOR,
	N_BREAK,
	N_CONTINUE,
	N_OBJECT,
	N_ARRAY,
	N_EXPR,
	N_THROW,
	N_EMPTY,
	N_SPREAD,
	N_FOR_OF,
	N_FOR_IN,
	N_DO,
	N_TEMPLATE,
	N_NEW,
	N_TRY,
	N_REGEX,
	N_SWITCH,
	N_CASE
};

typedef struct js_node {
	struct js_node *a, *b, *c, *d, *next;
	const char *text;
	js_value value;
	int kind, op, flags;
} js_node;

typedef struct js_prop {
	struct js_prop *next;
	const char *key;
	js_value value;
	int readonly;
} js_prop;

typedef struct js_env {
	struct js_env *parent;
	js_prop *bindings;
	int function_scope;
} js_env;

typedef struct js_regex js_regex;

struct js_object {
	js_regex *regex;
	struct js_object *prototype;
	js_prop *props;
	js_prop *props_tail;
	const js_host_ops *host;
	void *userdata;
	js_native_fn native;
	js_node *function;
	js_env *closure;
	js_value lexical_this;
	double date_ms;
	size_t length;
	int array, date;
};

typedef struct js_alloc_block {
	struct js_alloc_block *next;
	/* malloc alignment is preserved by the 16 byte header. */
	size_t size;
} js_alloc_block;

struct js_vm {
	js_options options;
	js_alloc_block *allocations;
	js_env *global_env;
	js_env *global_object_env;
	js_value global;
	js_value array_proto, string_proto, object_proto, number_proto;
	size_t memory_used;
	uint64_t steps;
	uint32_t random_state;
	unsigned depth, active;
	js_value exception;
	int has_exception, fatal;
	char error[256];
};

void *
js_alloc(js_vm *vm, size_t size);
char *
js_copy(js_vm *vm, const char *text, size_t length);
int
js_step(js_vm *vm);
js_node *
js_parse(js_vm *vm, const char *text, size_t length, const char *filename);
js_value
js_execute(js_vm *vm, js_node *node, js_env *env, js_value this_value,
	   int *flow);
js_value
js_invoke(js_vm *vm, js_value fn, js_value this_value, int argc,
	  const js_value *argv);
js_prop *
js_binding(js_vm *vm, js_env *env, const char *key, int create, int readonly);
void
js_install_builtins(js_vm *vm);
js_value
js_builtin_property(js_vm *vm, js_value value, const char *key);
int
js_copy_properties(js_vm *vm, js_value target, js_value source);
void
js_install_json(js_vm *vm);
void
js_install_extra(js_vm *vm);
int
js_utf8_write(char *buffer, unsigned code);
int
js_hex_digit(int c);
size_t
js_text_length(js_value value, const char *text);
const char *
js_text_find(const char *text, size_t length, const char *needle, size_t n);
void
js_install_time(js_vm *vm);
double
js_remainder(double a, double b);
double
js_number_read(const char *text, const char **end, int radix);

js_value
js_regex_create(js_vm *vm, const char *source, const char *flags);
void
js_install_regex(js_vm *vm);
int
js_regex_string(js_vm *vm, js_value self, const char *method, int argc,
    const js_value *argv, js_value *result);

#endif
