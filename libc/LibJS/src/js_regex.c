/* !DEFINES!
$define %type js_regex as bounded regular expression bytecode
*/
/* !SPACE!
$space %export js_regex_create, js_regex_string, js_install_regex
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

#include "js_internal.h"
#include <ctype.h>
#include <string.h>

#define RX_GROUPS 16
#define RX_STACK 512
#define RX_SOURCE 4096

enum {
	R_CHAR,
	R_ANY,
	R_CLASS,
	R_START,
	R_END,
	R_WORD,
	R_SEQ,
	R_ALT,
	R_GROUP,
	R_REPEAT,
	R_SPLIT,
	R_JUMP,
	R_SAVE,
	R_MATCH
};

typedef struct rx_node {
	struct rx_node *a, *b, *next;
	unsigned char bits[32];
	int kind, value, minimum, maximum, lazy;
} rx_node;

typedef struct rx_inst {
	unsigned char *bits;
	int kind, x, y;
} rx_inst;

typedef struct rx_state {
	size_t pos, capture[2 * (RX_GROUPS + 1)];
	int pc;
} rx_state;

struct js_regex {
	rx_inst *code;
	rx_state *stack;
	unsigned count, capacity, groups;
	int global, ignore_case, multiline, dot_all;
};

typedef struct rx_parser {
	js_vm *vm;
	const char *p;
	unsigned depth, groups;
} rx_parser;

static rx_node *
rx_alternation(rx_parser *);

static rx_node *
rx_new(rx_parser *p, int kind)
{
	rx_node *node;

	if (!js_step(p->vm))
		return (NULL);
	node = js_alloc(p->vm, sizeof(*node));
	if (node != NULL)
		node->kind = kind;
	return (node);
}

static void
rx_bit(unsigned char *bits, unsigned c)
{
	bits[c / 8] |= (unsigned char)(1u << (c % 8));
}

static int
rx_has(const unsigned char *bits, unsigned c)
{
	return ((bits[c / 8] & (1u << (c % 8))) != 0);
}

static int
rx_word(unsigned c)
{
	return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
		(c >= '0' && c <= '9') || c == '_');
}

static int
rx_escape(rx_parser *p, unsigned char *bits, int in_class)
{
	unsigned i;
	int c, upper, digit, code;

	c = (unsigned char)*p->p++;
	if (c == '\0') {
		p->p--;
		return (-1);
	}
	if (c == 'b' && !in_class)
		return (-2);
	if (c == 'B' && !in_class)
		return (-3);
	if (c == 'd' || c == 'D' || c == 's' || c == 'S' || c == 'w' ||
	    c == 'W') {
		upper = c >= 'A' && c <= 'Z';
		c = tolower(c);
		for (i = 0; i < 256; i++) {
			digit = c == 'd' ? i >= '0' && i <= '9'
				: c == 'w'
				    ? rx_word(i)
				    : i == ' ' || i == '\t' || i == '\n' ||
					  i == '\r' || i == '\f' || i == '\v';
			if (digit != upper)
				rx_bit(bits, i);
		}
		return (256);
	}
	if (c >= '1' && c <= '9')
		return (-1);
	if (c == 'n')
		c = '\n';
	else if (c == 'r')
		c = '\r';
	else if (c == 't')
		c = '\t';
	else if (c == 'f')
		c = '\f';
	else if (c == 'v')
		c = '\v';
	else if (c == 'b')
		c = '\b';
	else if (c == 'x') {
		code = 0;
		for (i = 0; i < 2; i++) {
			digit = js_hex_digit((unsigned char)*p->p);
			if (digit < 0)
				return (-1);
			p->p++;
			code = code * 16 + digit;
		}
		c = code;
	} else if (c == 'u' || c == 'k' || c == 'p' || c == 'P')
		return (-1);
	rx_bit(bits, (unsigned)c);
	return (c);
}

static rx_node *
rx_atom(rx_parser *p)
{
	rx_node *node;
	unsigned char bits[32];
	int c, last;
	unsigned i;

	c = (unsigned char)*p->p++;
	if (c == '(') {
		node = rx_new(p, R_GROUP);
		if (node == NULL)
			return (NULL);
		if (*p->p == '?') {
			if (p->p[1] != ':')
				goto invalid;
			p->p += 2;
		} else {
			if (++p->groups > RX_GROUPS)
				goto invalid;
			node->value = (int)p->groups;
		}
		node->a = rx_alternation(p);
		if (*p->p != ')')
			goto invalid;
		p->p++;
		return (node);
	}
	node = rx_new(p, c == '.'   ? R_ANY
			 : c == '^' ? R_START
			 : c == '$' ? R_END
			 : c == '[' ? R_CLASS
				    : R_CHAR);
	if (node == NULL)
		return (NULL);
	if (c == '[') {
		node->value = *p->p == '^';
		if (node->value)
			p->p++;
		while (*p->p && *p->p != ']') {
			memset(bits, 0, sizeof(bits));
			c = (unsigned char)*p->p++;
			if (c == '\\')
				c = rx_escape(p, bits, 1);
			else
				rx_bit(bits, (unsigned)c);
			if (c < 0)
				goto invalid;
			if (c < 256 && p->p[0] == '-' && p->p[1] &&
			    p->p[1] != ']') {
				p->p++;
				last = (unsigned char)*p->p++;
				if (last == '\\')
					last = rx_escape(p, bits, 1);
				if (last < c || last >= 256)
					goto invalid;
				for (i = (unsigned)c; i <= (unsigned)last; i++)
					rx_bit(node->bits, i);
			} else {
				for (i = 0; i < sizeof(bits); i++)
					node->bits[i] |= bits[i];
			}
		}
		if (*p->p != ']')
			goto invalid;
		p->p++;
	} else if (c == '\\') {
		c = rx_escape(p, node->bits, 0);
		if (c == -2 || c == -3) {
			node->kind = R_WORD;
			node->value = c == -3;
		} else if (c < 0)
			goto invalid;
		else
			node->kind = R_CLASS;
	} else if (c == '*' || c == '+' || c == '?' || c == '{' || c == '}' ||
		   c == '\0')
		goto invalid;
	else
		node->value = c;
	return (node);
invalid:
	js_throw(p->vm,
		 "SyntaxError: unsupported or invalid regular expression");
	return (NULL);
}

static rx_node *
rx_sequence(rx_parser *p)
{
	rx_node *sequence, *atom, *repeat, **tail;
	int c;

	sequence = rx_new(p, R_SEQ);
	if (sequence == NULL)
		return (NULL);
	tail = &sequence->a;
	while (*p->p && *p->p != ')' && *p->p != '|' &&
	       p->vm->error[0] == '\0') {
		atom = rx_atom(p);
		if (atom == NULL)
			return (sequence);
		c = (unsigned char)*p->p;
		if (c == '*' || c == '+' || c == '?') {
			p->p++;
			repeat = rx_new(p, R_REPEAT);
			if (repeat == NULL)
				return (sequence);
			repeat->a = atom;
			repeat->minimum = c == '+';
			repeat->maximum = c == '?' ? 1 : -1;
			repeat->lazy = *p->p == '?';
			if (repeat->lazy)
				p->p++;
			atom = repeat;
		}
		*tail = atom;
		tail = &atom->next;
	}
	return (sequence);
}

static rx_node *
rx_alternation(rx_parser *p)
{
	rx_node *left, *node;

	if (++p->depth > 64) {
		js_throw(p->vm, "RangeError: regular expression nesting limit");
		p->depth--;
		return (NULL);
	}
	left = rx_sequence(p);
	if (*p->p == '|' && p->vm->error[0] == '\0') {
		p->p++;
		node = rx_new(p, R_ALT);
		if (node != NULL) {
			node->a = left;
			node->b = rx_alternation(p);
			left = node;
		}
	}
	p->depth--;
	return (left);
}

static int
rx_emit(js_vm *vm, js_regex *regex, int kind, int value)
{
	int pc;

	if (regex->count >= regex->capacity) {
		js_throw(vm, "RangeError: regular expression bytecode limit");
		return (0);
	}
	pc = (int)regex->count++;
	regex->code[pc].kind = kind;
	regex->code[pc].x = value;
	return (pc);
}

static void
rx_compile(js_vm *vm, js_regex *regex, rx_node *node, unsigned depth)
{
	rx_node *child;
	unsigned char *bits;
	int split, jump, start;
	unsigned i;

	if (node == NULL || !js_step(vm))
		return;
	if (depth > 128) {
		js_throw(vm, "RangeError: regular expression compiler depth");
		return;
	}
	if (node->kind == R_SEQ) {
		for (child = node->a; child; child = child->next)
			rx_compile(vm, regex, child, depth + 1);
	} else if (node->kind == R_ALT) {
		split = rx_emit(vm, regex, R_SPLIT, (int)regex->count + 1);
		rx_compile(vm, regex, node->a, depth + 1);
		jump = rx_emit(vm, regex, R_JUMP, 0);
		regex->code[split].y = (int)regex->count;
		rx_compile(vm, regex, node->b, depth + 1);
		regex->code[jump].x = (int)regex->count;
	} else if (node->kind == R_GROUP) {
		if (node->value)
			rx_emit(vm, regex, R_SAVE, node->value * 2);
		rx_compile(vm, regex, node->a, depth + 1);
		if (node->value)
			rx_emit(vm, regex, R_SAVE, node->value * 2 + 1);
	} else if (node->kind == R_REPEAT) {
		if (node->minimum)
			rx_compile(vm, regex, node->a, depth + 1);
		start = (int)regex->count;
		split = rx_emit(vm, regex, R_SPLIT, (int)regex->count + 1);
		rx_compile(vm, regex, node->a, depth + 1);
		if (node->maximum < 0)
			rx_emit(vm, regex, R_JUMP, start);
		regex->code[split].y = (int)regex->count;
		if (node->lazy) {
			jump = regex->code[split].x;
			regex->code[split].x = regex->code[split].y;
			regex->code[split].y = jump;
		}
	} else {
		bits = NULL;
		if (node->kind == R_CLASS) {
			bits = js_alloc(vm, sizeof(node->bits));
			if (bits == NULL)
				return;
			memcpy(bits, node->bits, sizeof(node->bits));
			if (regex->ignore_case) {
				for (i = 0; i < 256; i++)
					if (rx_has(node->bits, i)) {
						rx_bit(bits,
						       (unsigned)tolower(i));
						rx_bit(bits,
						       (unsigned)toupper(i));
					}
			}
			if (node->value)
				for (i = 0; i < sizeof(node->bits); i++)
					bits[i] = (unsigned char)~bits[i];
		}
		start = rx_emit(vm, regex, node->kind, node->value);
		regex->code[start].bits = bits;
	}
}

static int
rx_find(js_vm *vm, js_regex *regex, const char *text, size_t offset,
	rx_state *match)
{
	rx_state state;
	rx_inst *inst;
	size_t length, start, top, i;
	unsigned c;
	int ok;

	length = strlen(text);
	if (regex->stack == NULL) {
		regex->stack = js_alloc(vm, RX_STACK * sizeof(*regex->stack));
		if (regex->stack == NULL)
			return (0);
	}
	for (start = offset; start <= length && js_step(vm); start++) {
		memset(&state, 0, sizeof(state));
		for (i = 0; i < 2 * (RX_GROUPS + 1); i++)
			state.capture[i] = SIZE_MAX;
		state.capture[0] = state.pos = start;
		top = 0;
		while (js_step(vm)) {
			inst = &regex->code[state.pc];
			c = (unsigned char)text[state.pos];
			ok = 1;
			if (inst->kind == R_MATCH) {
				state.capture[1] = state.pos;
				*match = state;
				return (1);
			}
			if (inst->kind == R_SPLIT) {
				if (top == RX_STACK) {
					js_throw(
					    vm,
					    "RangeError: regular expression "
					    "backtracking limit");
					return (0);
				}
				regex->stack[top] = state;
				regex->stack[top++].pc = inst->y;
				state.pc = inst->x;
				continue;
			}
			if (inst->kind == R_JUMP) {
				state.pc = inst->x;
				continue;
			}
			if (inst->kind == R_SAVE)
				state.capture[inst->x] = state.pos;
			else if (inst->kind == R_START)
				ok = state.pos == 0 ||
				     (regex->multiline &&
				      text[state.pos - 1] == '\n');
			else if (inst->kind == R_END)
				ok = state.pos == length ||
				     (regex->multiline &&
				      (c == '\n' || c == '\r'));
			else if (inst->kind == R_WORD)
				ok = (rx_word(c) !=
				      (state.pos > 0 &&
				       rx_word((unsigned char)
						   text[state.pos - 1]))) !=
				     inst->x;
			else {
				ok = state.pos < length;
				if (inst->kind == R_CHAR)
					ok = ok &&
					     (regex->ignore_case
						  ? tolower(c) ==
							tolower(inst->x)
						  : c == (unsigned)inst->x);
				else if (inst->kind == R_CLASS)
					ok = ok && rx_has(inst->bits, c);
				else if (inst->kind == R_ANY)
					ok = ok && (regex->dot_all ||
						    (c != '\n' && c != '\r'));
				if (ok)
					state.pos++;
			}
			if (ok)
				state.pc++;
			else if (top)
				state = regex->stack[--top];
			else
				break;
		}
	}
	return (0);
}

static js_value
rx_capture(js_vm *vm, const char *text, const rx_state *match, unsigned group)
{
	size_t start, end;

	start = match->capture[group * 2];
	end = match->capture[group * 2 + 1];
	return (start != SIZE_MAX && end != SIZE_MAX && end >= start
		    ? js_string_n(vm, text + start, end - start)
		    : js_undefined());
}

static js_value
rx_exec(js_vm *vm, js_value self, int argc, const js_value *argv, void *data)
{
	js_regex *regex;
	rx_state match;
	js_value result;
	const char *text;
	double index;
	size_t offset;
	unsigned i;
	int found;

	if (self.type != JS_OBJECT || self.u.object->regex == NULL) {
		js_throw(vm, "TypeError: RegExp receiver required");
		return (js_undefined());
	}
	regex = self.u.object->regex;
	text = argc ? js_to_string(vm, argv[0]) : "undefined";
	if (text == NULL)
		return (js_undefined());
	offset = 0;
	if (regex->global) {
		index = js_to_number(vm, js_get(vm, self, "lastIndex"));
		if (index > (double)strlen(text)) {
			js_set(vm, self, "lastIndex", js_number(0));
			return (data ? js_bool(0) : js_null());
		}
		if (index > 0)
			offset = (size_t)index;
	}
	found = rx_find(vm, regex, text, offset, &match);
	if (regex->global)
		js_set(vm, self, "lastIndex",
		       js_number(found ? (double)match.pos : 0));
	if (data)
		return (js_bool(found));
	if (!found)
		return (js_null());
	result = js_new_array(vm);
	for (i = 0; i <= regex->groups; i++)
		js_array_push(vm, result, rx_capture(vm, text, &match, i));
	js_set(vm, result, "index", js_number((double)match.capture[0]));
	js_set(vm, result, "input", js_string(vm, text));
	return (result);
}

js_value
js_regex_create(js_vm *vm, const char *source, const char *flags)
{
	rx_parser parser;
	rx_node *root;
	js_regex *regex;
	js_value result;
	const char *p;
	unsigned seen, bit;

	if (strlen(source) > RX_SOURCE) {
		js_throw(vm, "RangeError: regular expression source limit");
		return (js_undefined());
	}
	regex = js_alloc(vm, sizeof(*regex));
	if (regex == NULL)
		return (js_undefined());
	seen = 0;
	for (p = flags; *p; p++) {
		bit = *p == 'g'	  ? 1
		      : *p == 'i' ? 2
		      : *p == 'm' ? 4
		      : *p == 's' ? 8
				  : 0;
		if (!bit || (seen & bit)) {
			js_throw(vm, "SyntaxError: unsupported or duplicate "
				     "RegExp flag");
			return (js_undefined());
		}
		seen |= bit;
	}
	regex->global = (seen & 1) != 0;
	regex->ignore_case = (seen & 2) != 0;
	regex->multiline = (seen & 4) != 0;
	regex->dot_all = (seen & 8) != 0;
	memset(&parser, 0, sizeof(parser));
	parser.vm = vm;
	parser.p = source;
	root = rx_alternation(&parser);
	if (*parser.p || vm->error[0]) {
		js_throw(vm, "SyntaxError: invalid regular expression");
		return (js_undefined());
	}
	regex->groups = parser.groups;
	regex->capacity = (unsigned)(strlen(source) * 4 + 16);
	regex->code = js_alloc(vm, regex->capacity * sizeof(*regex->code));
	if (regex->code == NULL)
		return (js_undefined());
	rx_compile(vm, regex, root, 0);
	rx_emit(vm, regex, R_MATCH, 0);
	if (vm->error[0])
		return (js_undefined());
	result = js_new_object(vm);
	if (result.type != JS_OBJECT)
		return (result);
	result.u.object->regex = regex;
	js_set(vm, result, "source", js_string(vm, source));
	js_set(vm, result, "flags", js_string(vm, flags));
	js_set(vm, result, "global", js_bool(regex->global));
	js_set(vm, result, "ignoreCase", js_bool(regex->ignore_case));
	js_set(vm, result, "multiline", js_bool(regex->multiline));
	js_set(vm, result, "lastIndex", js_number(0));
	js_set(vm, result, "exec", js_new_native(vm, rx_exec, NULL));
	js_set(vm, result, "test",
	       js_new_native(vm, rx_exec, (void *)(intptr_t)1));
	return (result);
}

static js_value
rx_constructor(js_vm *vm, js_value self, int argc, const js_value *argv,
	       void *data)
{
	const char *source, *flags;

	(void)self;
	(void)data;
	if (argc && argv[0].type == JS_OBJECT && argv[0].u.object->regex) {
		if (argc < 2 || argv[1].type == JS_UNDEFINED)
			return (argv[0]);
		source = js_to_string(vm, js_get(vm, argv[0], "source"));
	} else
		source = argc && argv[0].type != JS_UNDEFINED
			     ? js_to_string(vm, argv[0])
			     : "";
	flags = argc > 1 && argv[1].type != JS_UNDEFINED
		    ? js_to_string(vm, argv[1])
		    : "";
	return (source && flags ? js_regex_create(vm, source, flags)
				: js_undefined());
}

static js_value
rx_replace_text(js_vm *vm, const char *text, const rx_state *match,
		js_regex *regex, js_value replacement)
{
	js_value args[RX_GROUPS + 3], result;
	const char *p, *part, *literal;
	char *buffer;
	size_t total, used, length;
	unsigned group, i, pass;

	if (js_is_callable(replacement)) {
		for (i = 0; i <= regex->groups; i++)
			args[i] = rx_capture(vm, text, match, i);
		args[i++] = js_number((double)match->capture[0]);
		args[i++] = js_string(vm, text);
		result =
		    js_invoke(vm, replacement, js_undefined(), (int)i, args);
		part = js_to_string(vm, result);
		return (part ? js_string(vm, part) : js_undefined());
	}
	literal = js_to_string(vm, replacement);
	if (literal == NULL)
		return (js_undefined());
	total = 0;
	buffer = NULL;
	for (pass = 0; pass < 2; pass++) {
		used = 0;
		for (p = literal; *p; p++) {
			part = p;
			length = 1;
			if (*p == '$' && p[1]) {
				if (p[1] == '$') {
					part = p++;
				} else if (p[1] == '&') {
					part = text + match->capture[0];
					length = match->pos - match->capture[0];
					p++;
				} else if (p[1] == 96) {
					part = text;
					length = match->capture[0];
					p++;
				} else if (p[1] == '\'') {
					part = text + match->pos;
					length = strlen(part);
					p++;
				} else if (p[1] >= '1' && p[1] <= '9') {
					group = (unsigned)(p[1] - '0');
					if (p[2] >= '0' && p[2] <= '9' &&
					    group * 10 +
						    (unsigned)(p[2] - '0') <=
						regex->groups) {
						group = group * 10 +
							(unsigned)(p[2] - '0');
						p++;
					}
					if (group <= regex->groups) {
						p++;
						if (match->capture[group * 2] ==
							SIZE_MAX ||
						    match->capture[group * 2 +
								   1] ==
							SIZE_MAX)
							length = 0;
						else {
							part = text +
							       match->capture
								   [group * 2];
							length =
							    match->capture
								[group * 2 +
								 1] -
							    match->capture
								[group * 2];
						}
					}
				}
			}
			if (length > JS_MAX_STRING - used) {
				js_throw(vm,
					 "RangeError: regex replacement size");
				return (js_undefined());
			}
			if (pass && length)
				memcpy(buffer + used, part, length);
			used += length;
		}
		if (!pass) {
			total = used;
			buffer = js_alloc(vm, total + 1);
			if (!buffer)
				return (js_undefined());
		}
	}
	buffer[total] = '\0';
	result.type = JS_STRING;
	result.u.string = buffer;
	result.length = total;
	return (result);
}

int
js_regex_string(js_vm *vm, js_value self, const char *method, int argc,
		const js_value *argv, js_value *result)
{
	js_value pattern, pieces, part, replacement, separator;
	js_regex *regex;
	rx_state match;
	const char *text, *source;
	size_t offset, previous, length;
	int found, split, replacing, matching;
	unsigned i;

	if (strcmp(method, "match") != 0 && strcmp(method, "search") != 0 &&
	    strcmp(method, "replace") != 0 && strcmp(method, "split") != 0)
		return (0);
	pattern = argc ? argv[0] : js_undefined();
	if (pattern.type != JS_OBJECT || pattern.u.object->regex == NULL) {
		if (strcmp(method, "replace") == 0 ||
		    strcmp(method, "split") == 0)
			return (0);
		source = pattern.type == JS_UNDEFINED
			     ? ""
			     : js_to_string(vm, pattern);
		if (source == NULL) {
			*result = js_undefined();
			return (1);
		}
		pattern = js_regex_create(vm, source, "");
		if (pattern.type != JS_OBJECT) {
			*result = pattern;
			return (1);
		}
	}
	regex = pattern.u.object->regex;
	text = js_to_string(vm, self);
	if (!text) {
		*result = js_undefined();
		return (1);
	}
	if (strcmp(method, "search") == 0) {
		found = rx_find(vm, regex, text, 0, &match);
		*result = js_number(found ? (double)match.capture[0] : -1);
		return (1);
	}
	matching = strcmp(method, "match") == 0;
	if (matching && !regex->global) {
		part = js_string(vm, text);
		*result = rx_exec(vm, pattern, 1, &part, NULL);
		return (1);
	}
	split = strcmp(method, "split") == 0;
	replacing = strcmp(method, "replace") == 0;
	replacement = argc > 1 ? argv[1] : js_undefined();
	pieces = js_new_array(vm);
	offset = previous = 0;
	length = strlen(text);
	found = 0;
	while (offset <= length && js_step(vm) &&
	       rx_find(vm, regex, text, offset, &match)) {
		found = 1;
		if (matching)
			js_array_push(vm, pieces,
				      rx_capture(vm, text, &match, 0));
		else {
			js_array_push(vm, pieces,
				      js_string_n(vm, text + previous,
						  match.capture[0] - previous));
			if (replacing)
				js_array_push(vm, pieces,
					      rx_replace_text(vm, text, &match,
							      regex,
							      replacement));
			else
				for (i = 1; i <= regex->groups; i++)
					js_array_push(
					    vm, pieces,
					    rx_capture(vm, text, &match, i));
		}
		previous = match.pos;
		offset =
		    match.pos > match.capture[0] ? match.pos : match.pos + 1;
		if (replacing && !regex->global)
			break;
	}
	if (regex->global)
		js_set(vm, pattern, "lastIndex", js_number(0));
	if (matching) {
		*result = found ? pieces : js_null();
		return (1);
	}
	js_array_push(vm, pieces, js_string(vm, text + previous));
	if (split) {
		*result = pieces;
		return (1);
	}
	separator = js_string(vm, "");
	*result =
	    js_invoke(vm, js_get(vm, pieces, "join"), pieces, 1, &separator);
	return (1);
}

static js_value
rx_string_method(js_vm *vm, js_value self, int argc, const js_value *argv,
		 void *data)
{
	js_value result;

	result = js_undefined();
	(void)js_regex_string(vm, self, data, argc, argv, &result);
	return (result);
}

void
js_install_regex(js_vm *vm)
{
	js_set(vm, vm->global, "RegExp",
	       js_new_native(vm, rx_constructor, NULL));
	js_set(vm, vm->string_proto, "match",
	       js_new_native(vm, rx_string_method, "match"));
	js_set(vm, vm->string_proto, "search",
	       js_new_native(vm, rx_string_method, "search"));
}
