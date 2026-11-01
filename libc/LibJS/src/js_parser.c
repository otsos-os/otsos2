/* !DEFINES!
$define %type js_parser as bounded lexer and recursive descent parser
*/
/* !SPACE!
$space %internal js_lex, js_expression, js_statement
$space %export js_parse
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct js_parser {
	js_vm *vm;
	const char *p, *end, *filename, *text;
	double number;
	size_t text_length;
	unsigned line, token_line, previous_line, depth, functions, loops,
	    no_in, switches;
	int token;
} js_parser;

static js_node *
js_expression(js_parser *, int);
static js_node *
js_statement(js_parser *);
static js_node *
js_node_new(js_parser *, int);

static char *
js_decode_string(js_parser *p, const char *start, const char *end)
{
	char *buf;
	size_t used;
	unsigned code, low;
	int c, i, digits, hex;

	buf = js_alloc(p->vm, (size_t)(end - start) + 1);
	if (buf == NULL)
		return (NULL);
	used = 0;
	while (start < end) {
		c = (unsigned char)*start++;
		if (c != '\\' || start == end) {
			buf[used++] = (char)c;
			continue;
		}
		c = (unsigned char)*start++;
		if (c == '\n')
			continue;
		if (c == '\r') {
			if (start < end && *start == '\n')
				start++;
			continue;
		}
		if (c == 'n')
			c = '\n';
		else if (c == 'r')
			c = '\r';
		else if (c == 't')
			c = '\t';
		else if (c == 'b')
			c = '\b';
		else if (c == 'f')
			c = '\f';
		else if (c == 'v')
			c = '\v';
		else if (c == 'u' || c == 'x') {
			digits = c == 'u' ? 4 : 2;
			code = 0;
			for (i = 0; i < digits; i++) {
				if (start == end ||
				    (hex = js_hex_digit(*start++)) < 0) {
					js_throw(p->vm, "SyntaxError: invalid "
							"character escape");
					return (NULL);
				}
				code = code * 16 + (unsigned)hex;
			}
			if (code >= 0xd800 && code <= 0xdbff &&
			    end - start >= 6 && start[0] == '\\' &&
			    start[1] == 'u') {
				low = 0;
				for (i = 2; i < 6; i++) {
					hex = js_hex_digit(start[i]);
					if (hex < 0)
						break;
					low = low * 16 + (unsigned)hex;
				}
				if (i == 6 && low >= 0xdc00 && low <= 0xdfff) {
					code = 0x10000 +
					       (code - 0xd800) * 1024 + low -
					       0xdc00;
					start += 6;
				}
			}
			if (code >= 0xd800 && code <= 0xdfff)
				code = 0xfffd;
			used += (size_t)js_utf8_write(buf + used, code);
			continue;
		} else if (c == '0') {
			c = 0;
		}
		buf[used++] = (char)c;
	}
	buf[used] = '\0';
	p->text_length = used;
	return (buf);
}

static void
js_template_part(js_parser *p)
{
	const char *start;

	start = p->p;
	while (p->p < p->end) {
		if (*p->p == '`' ||
		    (*p->p == '$' && p->p + 1 < p->end && p->p[1] == '{')) {
			p->text = js_decode_string(p, start, p->p);
			p->token =
			    *p->p == '`' ? T_TEMPLATE_END : T_TEMPLATE_PART;
			p->p += p->token == T_TEMPLATE_END ? 1 : 2;
			return;
		}
		if (*p->p == '\n')
			p->line++;
		if (*p->p == '\\' && p->p + 1 < p->end)
			p->p++;
		p->p++;
	}
	js_throw(p->vm, "SyntaxError: unterminated template literal");
	p->token = T_END;
}

static void
js_syntax(js_parser *p, const char *message)
{
	char buf[256];

	snprintf(buf, sizeof(buf), "%s:%u: SyntaxError: %s", p->filename,
		 p->token_line, message);
	js_throw(p->vm, buf);
	p->token = T_END;
	p->token = T_END;
}

static int
js_id_start(int c)
{
	return (isalpha((unsigned char)c) || c == '_' || c == '$');
}

static int
js_id_part(int c)
{
	return (js_id_start(c) || isdigit((unsigned char)c));
}

static void
js_lex(js_parser *p)
{
	const char *start, *number_end;
	int c, quote;

	p->previous_line = p->token_line;
	if (p->vm->error[0] != '\0') {
		p->token = T_END;
		return;
	}
	while (p->p < p->end) {
		c = (unsigned char)*p->p;
		if (isspace(c)) {
			if (c == '\n')
				p->line++;
			p->p++;
			continue;
		}
		if (c == '/' && p->p + 1 < p->end && p->p[1] == '/') {
			while (p->p < p->end && *p->p != '\n')
				p->p++;
			continue;
		}
		if (c == '/' && p->p + 1 < p->end && p->p[1] == '*') {
			p->p += 2;
			while (p->p + 1 < p->end &&
			       !(p->p[0] == '*' && p->p[1] == '/')) {
				if (*p->p == '\n')
					p->line++;
				p->p++;
			}
			if (p->p + 1 >= p->end) {
				js_syntax(p, "unterminated comment");
				return;
			}
			p->p += 2;
			continue;
		}
		break;
	}
	p->token_line = p->line;
	p->text = NULL;
	if (p->p >= p->end) {
		p->token = T_END;
		return;
	}
	start = p->p;
	c = (unsigned char)*p->p++;
	if (js_id_start(c)) {
		while (p->p < p->end && js_id_part(*p->p))
			p->p++;
		p->text = js_copy(p->vm, start, (size_t)(p->p - start));
		p->token = T_ID;
		return;
	}
	if (isdigit(c) || (c == '.' && p->p < p->end && isdigit(*p->p))) {
		/* Source is copied with a NUL sentinel before lexing. */
		p->number = js_number_read(start, &number_end, 1);
		p->p = number_end;
		p->token = T_NUM;
		if (p->p == start || (p->p < p->end && js_id_start(*p->p))) {
			js_syntax(p, "invalid number");
		}
		return;
	}
	if (c == '`') {
		js_template_part(p);
		return;
	}
	if (c == '\'' || c == '"') {
		quote = c;
		start = p->p;
		while (p->p < p->end && *p->p != quote) {
			if (*p->p == '\n' || *p->p == '\r') {
				js_syntax(p, "newline in string");
				return;
			}
			if (*p->p == '\\' && p->p + 1 < p->end)
				p->p++;
			p->p++;
		}
		if (p->p == p->end) {
			js_syntax(p, "unterminated string");
			return;
		}
		p->text = js_decode_string(p, start, p->p);
		p->p++;
		p->token = T_STR;
		return;
	}

	p->token = c;
	if ((c == '<' || c == '>') && p->p < p->end && *p->p == c) {
		p->p++;
		p->token = c == '<' ? T_SHL : T_SHR;
		if (c == '>' && p->p < p->end && *p->p == '>') {
			p->p++;
			p->token = T_USHR;
		}
		if (p->p < p->end && *p->p == '=') {
			p->p++;
			p->token = p->token == T_SHL ? T_SHL_SET :
			    p->token == T_SHR ? T_SHR_SET : T_USHR_SET;
		}
		return;
	}
	if (c == '.' && p->end - p->p >= 2 && p->p[0] == '.' &&
	    p->p[1] == '.') {
		p->p += 2;
		p->token = T_SPREAD;
		return;
	}
	if (c == '?' && p->p < p->end && *p->p == '?') {
		p->p++;
		p->token = T_NULLISH;
		return;
	}
	if (p->p < p->end) {
		if (*p->p == '=') {
			switch (c) {
			case '=':
				p->token = T_EQ;
				break;
			case '!':
				p->token = T_NE;
				break;
			case '<':
				p->token = T_LE;
				break;
			case '>':
				p->token = T_GE;
				break;
			case '+':
				p->token = T_ADD_SET;
				break;
			case '-':
				p->token = T_SUB_SET;
				break;
			case '*':
				p->token = T_MUL_SET;
				break;
			case '/':
				p->token = T_DIV_SET;
				break;
			case '%':
				p->token = T_MOD_SET;
				break;
			case '&':
				p->token = T_AND_SET;
				break;
			case '|':
				p->token = T_OR_SET;
				break;
			case '^':
				p->token = T_XOR_SET;
				break;
			}
			if (p->token != c) {
				p->p++;
				if ((p->token == T_EQ || p->token == T_NE) &&
				    p->p < p->end && *p->p == '=') {
					p->token = p->token == T_EQ
						       ? T_STRICT_EQ
						       : T_STRICT_NE;
					p->p++;
				}
			}
		} else if (*p->p == c) {
			switch (c) {
			case '&':
				p->token = T_AND;
				break;
			case '|':
				p->token = T_OR;
				break;
			case '+':
				p->token = T_INC;
				break;
			case '-':
				p->token = T_DEC;
				break;
			}
			if (p->token != c)
				p->p++;
		} else if (c == '=' && *p->p == '>') {
			p->p++;
			p->token = T_ARROW;
		}
	}
}

static int
js_word(js_parser *p, const char *word)
{
	return (p->token == T_ID && p->text != NULL &&
		strcmp(p->text, word) == 0);
}

static int
js_accept(js_parser *p, int token)
{
	if (p->token != token)
		return (0);
	js_lex(p);
	return (1);
}

static void
js_expect(js_parser *p, int token)
{
	if (!js_accept(p, token))
		js_syntax(p, "unexpected token");
}

static js_node *
js_node_new(js_parser *p, int kind)
{
	js_node *node;

	if (!js_step(p->vm)) {
		p->token = T_END;
		return (NULL);
	}
	node = js_alloc(p->vm, sizeof(*node));
	if (node != NULL)
		node->kind = kind;
	else
		p->token = T_END;
	return (node);
}

static void
js_link(js_node **head, js_node **tail, js_node *node)
{
	if (node == NULL)
		return;
	if (*tail != NULL)
		(*tail)->next = node;
	else
		*head = node;
	*tail = node;
}

static js_node *
js_argument(js_parser *p)
{
	js_node *node;

	if (!js_accept(p, T_SPREAD))
		return (js_expression(p, 2));
	node = js_node_new(p, N_SPREAD);
	if (node != NULL)
		node->a = js_expression(p, 2);
	return (node);
}

static js_node *
js_template(js_parser *p)
{
	js_node *node, *item, *tail;
	int done;

	node = js_node_new(p, N_TEMPLATE);
	if (node == NULL)
		return (NULL);
	tail = NULL;
	while (p->vm->error[0] == '\0') {
		item = js_node_new(p, N_LITERAL);
		if (item == NULL)
			break;
		item->value.type = JS_STRING;
		item->value.u.string = p->text;
		item->value.length = p->text_length;
		js_link(&node->a, &tail, item);
		done = p->token == T_TEMPLATE_END;
		if (done) {
			js_lex(p);
			break;
		}
		js_lex(p);
		js_link(&node->a, &tail, js_expression(p, 1));
		if (p->token != '}') {
			js_syntax(p, "expected template closing brace");
			break;
		}
		js_template_part(p);
	}
	return (node);
}

static js_node *
js_block(js_parser *p)
{
	js_node *node, *tail;

	node = js_node_new(p, N_BLOCK);
	if (node == NULL)
		return (NULL);
	tail = NULL;
	js_expect(p, '{');
	while (p->token != '}' && p->token != T_END &&
	       p->vm->error[0] == '\0') {
		js_link(&node->a, &tail, js_statement(p));
	}
	js_expect(p, '}');
	return (node);
}

static js_node *
js_function(js_parser *p, int declaration)
{
	js_node *node, *param, *tail;
	unsigned loops, switches;

	node = js_node_new(p, N_FUNCTION);
	if (node == NULL)
		return (NULL);
	node->flags = declaration ? 2 : 0;
	js_lex(p);
	if (p->token == T_ID) {
		node->text = p->text;
		js_lex(p);
	} else if (declaration)
		js_syntax(p, "function needs a name");
	js_expect(p, '(');
	tail = NULL;
	while (p->token != ')' && p->token != T_END) {
		int rest;

		rest = js_accept(p, T_SPREAD);
		if (p->token != T_ID) {
			js_syntax(p, "expected parameter name");
			break;
		}
		param = js_node_new(p, N_NAME);
		if (param == NULL)
			return (node);
		param->text = p->text;
		param->flags = rest ? 4 : 0;
		js_link(&node->a, &tail, param);
		js_lex(p);
		if (!rest && js_accept(p, '='))
			param->a = js_expression(p, 2);
		if (rest && p->token != ')') {
			js_syntax(p, "rest parameter must be last");
			break;
		}
		if (!js_accept(p, ','))
			break;
	}
	js_expect(p, ')');
	loops = p->loops;
	switches = p->switches;
	p->loops = 0;
	p->switches = 0;
	p->functions++;
	node->b = js_block(p);
	p->functions--;
	p->loops = loops;
	p->switches = switches;
	return (node);
}

static void
js_arrow_params(js_parser *p, js_node *expr, js_node *fn, js_node **tail)
{
	if (expr == NULL || p->vm->error[0] != '\0')
		return;
	if (*tail != NULL && ((*tail)->flags & 4)) {
		js_syntax(p, "rest parameter must be last");
		return;
	}
	if (expr->kind == N_BINARY && expr->op == ',') {
		js_arrow_params(p, expr->a, fn, tail);
		js_arrow_params(p, expr->b, fn, tail);
	} else if (expr->kind == N_NAME) {
		js_link(&fn->a, tail, expr);
	} else if (expr->kind == N_SPREAD && expr->a != NULL &&
		   expr->a->kind == N_NAME) {
		expr->a->flags |= 4;
		js_link(&fn->a, tail, expr->a);
	} else if (expr->kind == N_ASSIGN && expr->op == '=' &&
		   expr->a != NULL && expr->a->kind == N_NAME) {
		expr->a->a = expr->b;
		js_link(&fn->a, tail, expr->a);
	} else
		js_syntax(p, "invalid arrow parameter");
}

static js_node *
js_primary(js_parser *p)
{
	js_node *node, *item, *tail, *params;
	const char *start, *flags;
	unsigned loops, switches;
	int token, escaped, in_class;

	token = p->token;
	if (token == '/' || token == T_DIV_SET) {
		start = p->p - (token == T_DIV_SET ? 1 : 0);
		p->p = start;
		escaped = in_class = 0;
		while (p->p < p->end) {
			if (*p->p == '\n' || *p->p == '\r')
				break;
			if (!escaped) {
				if (*p->p == '/' && !in_class)
					break;
				if (*p->p == '[')
					in_class = 1;
				if (*p->p == ']')
					in_class = 0;
			}
			escaped = !escaped && *p->p == '\\';
			p->p++;
		}
		if (p->p == p->end || *p->p != '/' ||
		    p->p - start > 4096) {
			js_syntax(p, "unterminated or oversized RegExp literal");
			return (NULL);
		}
		node = js_node_new(p, N_REGEX);
		if (node == NULL)
			return (NULL);
		node->text = js_copy(p->vm, start, (size_t)(p->p - start));
		flags = ++p->p;
		while (p->p < p->end && isalpha((unsigned char)*p->p))
			p->p++;
		node->value.type = JS_STRING;
		node->value.u.string =
		    js_copy(p->vm, flags, (size_t)(p->p - flags));
		node->value.length = (size_t)(p->p - flags);
		js_lex(p);
	} else if (token == '(') {
		js_lex(p);
		params = p->token == ')' ? NULL : js_expression(p, 1);
		js_expect(p, ')');
		node = params;
	} else if (token == T_TEMPLATE_PART || token == T_TEMPLATE_END) {
		return (js_template(p));
	} else if (token == T_SPREAD) {
		return (js_argument(p));
	} else if (js_word(p, "function")) {
		return (js_function(p, 0));
	} else if (js_word(p, "new")) {
		js_lex(p);
		node = js_node_new(p, N_NEW);
		if (node == NULL)
			return (NULL);
		node->a = js_expression(p, 15);
		if (js_accept(p, '(')) {
			tail = NULL;
			while (p->token != ')' && p->token != T_END) {
				js_link(&node->b, &tail, js_argument(p));
				if (!js_accept(p, ','))
					break;
			}
			js_expect(p, ')');
		}
		return (node);
	} else if (token == T_NUM || token == T_STR || js_word(p, "true") ||
		   js_word(p, "false") || js_word(p, "null")) {
		node = js_node_new(p, N_LITERAL);
		if (node == NULL)
			return (NULL);
		if (token == T_NUM)
			node->value = js_number(p->number);
		else if (token == T_STR) {
			node->value.type = JS_STRING;
			node->value.u.string = p->text;
			node->value.length = p->text_length;
		} else if (js_word(p, "null"))
			node->value = js_null();
		else
			node->value = js_bool(js_word(p, "true"));
		js_lex(p);
	} else if (token == T_ID) {
		if (js_word(p, "class") || js_word(p, "await")) {
			js_syntax(p, "unsupported language construct");
			return (NULL);
		}
		node = js_node_new(p, N_NAME);
		if (node == NULL)
			return (NULL);
		node->text = p->text;
		js_lex(p);
	} else if (token == '[' || token == '{') {
		node = js_node_new(p, token == '[' ? N_ARRAY : N_OBJECT);
		if (node == NULL)
			return (NULL);
		tail = NULL;
		js_lex(p);
		while (p->token != (token == '[' ? ']' : '}') &&
		       p->token != T_END) {
			if (p->token == T_SPREAD)
				item = js_argument(p);
			else if (token == '[') {
				item = p->token == ','
					   ? js_node_new(p, N_LITERAL)
					   : js_argument(p);
			} else {
				item = js_node_new(p, N_EXPR);
				if (item == NULL)
					return (node);
				if (p->token != T_ID && p->token != T_STR) {
					js_syntax(p, "expected object key");
					break;
				}
				item->text = p->text;
				js_lex(p);
				if (js_accept(p, ':'))
					item->a = js_expression(p, 2);
				else {
					item->a = js_node_new(p, N_NAME);
					if (item->a != NULL)
						item->a->text = item->text;
				}
			}
			js_link(&node->a, &tail, item);
			if (!js_accept(p, ','))
				break;
		}
		js_expect(p, token == '[' ? ']' : '}');
	} else {
		js_syntax(p, "expected expression");
		return (NULL);
	}
	if (js_accept(p, T_ARROW)) {
		params = node;
		node = js_node_new(p, N_FUNCTION);
		if (node == NULL)
			return (NULL);
		node->flags = 1;
		tail = NULL;
		js_arrow_params(p, params, node, &tail);
		loops = p->loops;
		switches = p->switches;
		p->loops = 0;
		p->switches = 0;
		p->functions++;
		if (p->token == '{')
			node->b = js_block(p);
		else {
			node->b = js_node_new(p, N_RETURN);
			if (node->b != NULL)
				node->b->a = js_expression(p, 2);
		}
		p->functions--;
		p->loops = loops;
		p->switches = switches;
	} else if (node == NULL && p->vm->error[0] == '\0') {
		js_syntax(p, "empty expression");
	}
	return (node);
}

static int
js_precedence(int token)
{
	switch (token) {
	case ',':
		return (1);
	case '=':
	case T_ADD_SET:
	case T_SUB_SET:
	case T_MUL_SET:
	case T_DIV_SET:
	case T_MOD_SET:
	case T_AND_SET:
	case T_OR_SET:
	case T_XOR_SET:
	case T_SHL_SET:
	case T_SHR_SET:
	case T_USHR_SET:
		return (2);
	case '?':
		return (3);
	case T_OR:
	case T_NULLISH:
		return (4);
	case T_AND:
		return (5);
	case '|':
		return (6);
	case '^':
		return (7);
	case '&':
		return (8);
	case T_EQ:
	case T_NE:
	case T_STRICT_EQ:
	case T_STRICT_NE:
		return (9);
	case '<':
	case '>':
	case T_LE:
	case T_GE:
	case T_IN:
	case T_INSTANCEOF:
		return (10);
	case T_SHL:
	case T_SHR:
	case T_USHR:
		return (11);
	case '+':
	case '-':
		return (12);
	case '*':
	case '/':
	case '%':
		return (13);
	default:
		return (0);
	}
}

static js_node *
js_expression(js_parser *p, int minimum)
{
	js_node *node, *next, *tail;
	int op, precedence;

	if (++p->depth > p->vm->options.depth_limit) {
		js_syntax(p, "expression nesting limit exceeded");
		p->depth--;
		return (NULL);
	}
	op = p->token;
	if (op == '!' || op == '~' || op == '+' || op == '-' ||
	    op == T_INC || op == T_DEC ||
	    js_word(p, "typeof") || js_word(p, "void") ||
	    js_word(p, "delete")) {
		node = js_node_new(p, op == T_INC || op == T_DEC ? N_UPDATE
								 : N_UNARY);
		if (node == NULL) {
			p->depth--;
			return (NULL);
		}
		node->op = js_word(p, "typeof") ? T_ID : op;
		if (js_word(p, "void"))
			node->op = T_END;
		if (js_word(p, "delete"))
			node->op = T_DELETE;
		js_lex(p);
		node->a = js_expression(p, 14);
	} else
		node = js_primary(p);
	while (node != NULL && p->vm->error[0] == '\0') {
		op = p->token;
		if (js_word(p, "in")) {
			if (p->no_in)
				break;
			op = T_IN;
		}
		if (js_word(p, "instanceof"))
			op = T_INSTANCEOF;
		if (op == '.' || op == '[' || op == '(') {
			if (op == '(' && minimum > 14)
				break;
			next = js_node_new(p, op == '(' ? N_CALL : N_MEMBER);
			if (next == NULL)
				break;
			next->a = node;
			js_lex(p);
			if (op == '.') {
				if (p->token != T_ID)
					js_syntax(p, "expected property");
				next->text = p->text;
				js_lex(p);
			} else if (op == '[') {
				next->b = js_expression(p, 1);
				js_expect(p, ']');
			} else {
				tail = NULL;
				while (p->token != ')' && p->token != T_END) {
					js_link(&next->b, &tail,
						js_argument(p));
					if (!js_accept(p, ','))
						break;
				}
				js_expect(p, ')');
			}
			node = next;
			continue;
		}
		if (minimum <= 14 && (op == T_INC || op == T_DEC) &&
		    p->token_line == p->previous_line) {
			next = js_node_new(p, N_UPDATE);
			if (next == NULL)
				break;
			next->a = node;
			next->op = op;
			next->flags = 1;
			node = next;
			js_lex(p);
			continue;
		}
		precedence = js_precedence(op);
		if (precedence == 0 || precedence < minimum)
			break;
		js_lex(p);
		next = js_node_new(p, precedence == 2 ? N_ASSIGN
				      : op == '?'     ? N_COND
						      : N_BINARY);
		if (next == NULL)
			break;
		next->a = node;
		next->op = op;
		if (op == '?') {
			next->b = js_expression(p, 2);
			js_expect(p, ':');
			next->c = js_expression(p, 2);
		} else {
			next->b = js_expression(
			    p, precedence + (precedence == 2 ? 0 : 1));
		}
		node = next;
	}
	p->depth--;
	return (node);
}

static void
js_semicolon(js_parser *p, unsigned line)
{
	if (js_accept(p, ';') || p->token == '}' || p->token == T_END ||
	    p->token_line > line)
		return;
	js_syntax(p, "expected semicolon");
}

static js_node *
js_variables(js_parser *p)
{
	js_node *node, *item, *tail;
	int constant, lexical;

	constant = js_word(p, "const");
	lexical = !js_word(p, "var");
	node = js_node_new(p, N_VAR);
	if (node == NULL)
		return (NULL);
	tail = NULL;
	js_lex(p);
	do {
		if (p->token != T_ID) {
			js_syntax(p, "expected variable name");
			break;
		}
		item = js_node_new(p, N_NAME);
		if (item == NULL)
			break;
		item->text = p->text;
		item->flags = constant | (lexical ? 2 : 0);
		js_lex(p);
		if (js_accept(p, '='))
			item->a = js_expression(p, 2);
		else if (constant && !js_word(p, "of") && !js_word(p, "in")) {
			js_syntax(p, "const needs an initializer");
		}
		js_link(&node->a, &tail, item);
	} while (js_accept(p, ','));
	return (node);
}

static js_node *
js_statement(js_parser *p)
{
	js_node *node, *clause, *tail, *statements;
	unsigned line;
	int kind, has_default;

	if (++p->depth > p->vm->options.depth_limit) {
		js_syntax(p, "statement nesting limit exceeded");
		p->depth--;
		return (NULL);
	}
	line = p->token_line;
	node = NULL;
	if (p->token == '{')
		node = js_block(p);
	else if (js_accept(p, ';'))
		node = js_node_new(p, N_EMPTY);
	else if (js_word(p, "function"))
		node = js_function(p, 1);
	else if (js_word(p, "var") || js_word(p, "let") ||
		 js_word(p, "const")) {
		node = js_variables(p);
		js_semicolon(p, p->previous_line);
	} else if (js_word(p, "if") || js_word(p, "while")) {
		kind = js_word(p, "if") ? N_IF : N_WHILE;
		node = js_node_new(p, kind);
		if (node != NULL) {
			js_lex(p);
			js_expect(p, '(');
			node->a = js_expression(p, 1);
			js_expect(p, ')');
			if (kind == N_WHILE)
				p->loops++;
			node->b = js_statement(p);
			if (kind == N_WHILE)
				p->loops--;
			if (kind == N_IF && js_word(p, "else")) {
				js_lex(p);
				node->c = js_statement(p);
			}
		}
	} else if (js_word(p, "switch")) {
		node = js_node_new(p, N_SWITCH);
		if (node != NULL) {
			js_lex(p);
			js_expect(p, '(');
			node->a = js_expression(p, 1);
			js_expect(p, ')');
			js_expect(p, '{');
			tail = NULL;
			has_default = 0;
			p->switches++;
			while (p->token != '}' && p->token != T_END &&
			    p->vm->error[0] == '\0') {
				clause = js_node_new(p, N_CASE);
				if (clause == NULL)
					break;
				if (js_word(p, "case")) {
					js_lex(p);
					clause->a = js_expression(p, 1);
				} else if (js_word(p, "default") &&
				    !has_default) {
					js_lex(p);
					has_default = clause->flags = 1;
				} else {
					js_syntax(p, "expected case or default");
					break;
				}
				js_expect(p, ':');
				statements = NULL;
				while (p->token != '}' && p->token != T_END &&
				    !js_word(p, "case") &&
				    !js_word(p, "default") &&
				    p->vm->error[0] == '\0') {
					js_link(&clause->b, &statements,
					    js_statement(p));
				}
				js_link(&node->b, &tail, clause);
			}
			p->switches--;
			js_expect(p, '}');
		}
	} else if (js_word(p, "try")) {
		node = js_node_new(p, N_TRY);
		if (node != NULL) {
			js_lex(p);
			node->a = js_block(p);
			if (js_word(p, "catch")) {
				js_lex(p);
				node->flags = 1;
				if (js_accept(p, '(')) {
					if (p->token != T_ID)
						js_syntax(
						    p,
						    "expected catch binding");
					node->text = p->text;
					js_lex(p);
					js_expect(p, ')');
				}
				node->b = js_block(p);
			}
			if (js_word(p, "finally")) {
				js_lex(p);
				node->c = js_block(p);
			}
			if (!(node->flags & 1) && node->c == NULL) {
				js_syntax(p, "try needs catch or finally");
			}
		}
	} else if (js_word(p, "for")) {
		node = js_node_new(p, N_FOR);
		if (node != NULL) {
			js_lex(p);
			js_expect(p, '(');
			p->no_in++;
			if (js_word(p, "let") || js_word(p, "var") ||
			    js_word(p, "const"))
				node->a = js_variables(p);
			else if (p->token != ';')
				node->a = js_expression(p, 1);
			p->no_in--;
			if (js_word(p, "of") || js_word(p, "in")) {
				node->kind =
				    js_word(p, "of") ? N_FOR_OF : N_FOR_IN;
				if (node->a == NULL ||
				    (node->a->kind == N_VAR &&
				     (node->a->a == NULL ||
				      node->a->a->next != NULL ||
				      node->a->a->a != NULL))) {
					js_syntax(p, "invalid for binding");
				}
				js_lex(p);
				node->b = js_expression(p, 1);
			} else {
				js_expect(p, ';');
				if (p->token != ';')
					node->b = js_expression(p, 1);
				js_expect(p, ';');
				if (p->token != ')')
					node->c = js_expression(p, 1);
			}
			js_expect(p, ')');
			p->loops++;
			node->d = js_statement(p);
			p->loops--;
		}
	} else if (js_word(p, "do")) {
		node = js_node_new(p, N_DO);
		if (node != NULL) {
			js_lex(p);
			p->loops++;
			node->b = js_statement(p);
			p->loops--;
			if (!js_word(p, "while"))
				js_syntax(p, "expected while after do");
			js_lex(p);
			js_expect(p, '(');
			node->a = js_expression(p, 1);
			js_expect(p, ')');
			(void)js_accept(p, ';');
		}
	} else if (js_word(p, "return") || js_word(p, "throw") ||
		   js_word(p, "break") || js_word(p, "continue")) {
		kind = js_word(p, "return")  ? N_RETURN
		       : js_word(p, "throw") ? N_THROW
		       : js_word(p, "break") ? N_BREAK
					     : N_CONTINUE;
		node = js_node_new(p, kind);
		if (kind == N_RETURN && p->functions == 0) {
			js_syntax(p, "return outside a function");
		}
		if ((kind == N_CONTINUE && p->loops == 0) ||
		    (kind == N_BREAK && p->loops == 0 && p->switches == 0)) {
			js_syntax(p, "loop control outside a loop");
		}
		js_lex(p);
		if (node != NULL && (kind == N_RETURN || kind == N_THROW) &&
		    p->token != ';' && p->token != '}' && p->token != T_END &&
		    p->token_line == line)
			node->a = js_expression(p, 1);
		if (kind == N_THROW && (node == NULL || node->a == NULL)) {
			js_syntax(p,
				  "throw needs an expression on the same line");
		}
		js_semicolon(p, line);
	} else {
		node = js_node_new(p, N_EXPR);
		if (node != NULL)
			node->a = js_expression(p, 1);
		js_semicolon(p, p->previous_line);
	}
	p->depth--;
	return (node);
}

js_node *
js_parse(js_vm *vm, const char *text, size_t length, const char *filename)
{
	js_parser parser;
	js_node *program, *tail;
	char *source;

	if (length > JS_MAX_SOURCE) {
		js_throw(vm, "RangeError: source limit exceeded");
		return (NULL);
	}
	source = js_copy(vm, text, length);
	if (source == NULL)
		return (NULL);
	memset(&parser, 0, sizeof(parser));
	parser.vm = vm;
	parser.p = source;
	parser.end = source + length;
	parser.filename = filename != NULL ? filename : "<script>";
	parser.line = 1;
	program = js_node_new(&parser, N_BLOCK);
	if (program == NULL)
		return (NULL);
	program->flags = 1;
	tail = NULL;
	js_lex(&parser);
	while (parser.token != T_END && vm->error[0] == '\0') {
		js_link(&program->a, &tail, js_statement(&parser));
	}
	return (program);
}
