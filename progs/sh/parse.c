/* !DEFINES!

$define %func identifier as function with args int ch
$define %func digit as function with args int ch
$define %func decimal as function with args const char *s, const char
	**end, long *result
$define %func spaces as procedure with args void
$define %func lines as procedure with args void
$define %func take as function with args const char *s
$define %func missing as function with args const char *msg
$define %func need as procedure with args const char *s
$define %func name as function with args int kind
$define %func sequence as function with args const char *end, int params
$define %func quoted as function with args void
$define %func hex_value as function with args int ch
$define %func escape_byte as function with args const char **cursor, char *out
$define %func expansion as function with args void
$define %func primary as function with args void
$define %func expr as function with args int min
$define %func boundary as function with args char c
$define %func word as function with args void
$define %func pipeline as function with args void
$define %func conditional as function with args void
$define %func statement as function with args void
$define %func block as function with args void
$define %func parse as function with args const char *source

*/

/* !SPACE!

$space %export identifier
$space %internal digit
$space %export decimal
$space %internal spaces
$space %internal lines
$space %internal take
$space %internal missing
$space %internal need
$space %internal name
$space %internal sequence
$space %internal quoted
$space %internal hex_value
$space %internal escape_byte
$space %internal expansion
$space %internal primary
$space %internal expr
$space %internal boundary
$space %internal word
$space %internal pipeline
$space %internal conditional
$space %internal statement
$space %internal block
$space %export parse

*/

/*
 * BSD 2-Clause License
 *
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

#include "sh.h"

static const char *p;
static int depth, loops, functions;

static Node *expr(int precedence);
static Node *pipeline(void);
static Node *block(void);

int
identifier(int ch)
{
	return (ch == '_' || (ch >= 'a' && ch <= 'z') ||
	    (ch >= 'A' && ch <= 'Z'));
}

static int
digit(int ch)
{
	return (ch >= '0' && ch <= '9');
}

int
decimal(const char *s, const char **end, long *result)
{
	long n;
	int neg;

	neg = *s == '-';
	s += neg;
	if (!digit(*s)) {
		return (0);
	}
	n = 0;
	while (digit(*s)) {
		if (__builtin_mul_overflow(n, 10L, &n) ||
		    __builtin_add_overflow(n, neg ? '0' - *s : *s - '0', &n)) {
			return (0);
		}
		s++;
	}
	*result = n;
	*end = s;
	return (1);
}

static void
spaces(void)
{
	while (*p == ' ' || *p == '\t' || *p == '\r') {
		p++;
	}
}

static void
lines(void)
{
	spaces();
	while (*p == '\n') {
		sh.line++;
		p++;
		spaces();
	}
}

static int
take(const char *s)
{
	size_t len;

	spaces();
	len = strlen(s);
	if (strncmp(p, s, len) || (identifier(*s) &&
	    (identifier(p[len]) || digit(p[len])))) {
		return (0);
	}
	p += len;
	return (1);
}

static Node *
missing(const char *msg)
{
	if (!*p && !sh.error) {
		sh.incomplete = 1;
	}
	return (fail(msg));
}

static void
need(const char *s)
{
	if (!take(s)) {
		missing(SAME(s, "end") ? "expected end" :
		    SAME(s, "then") ? "expected then" :
		    SAME(s, "do") ? "expected do" :
		    "missing delimiter or keyword");
	}
}

static Node *
name(int kind)
{
	const char *start;

	spaces();
	if (!identifier(*p)) {
		return (missing("expected identifier"));
	}
	start = p++;
	while (identifier(*p) || digit(*p)) {
		p++;
	}
	return (node(kind, start, p - start));
}

static Node *
sequence(const char *end, int params)
{
	Node *head, **tail;

	head = NULL;
	tail = &head;
	lines();
	while (!sh.error && !take(end)) {
		*tail = params ? name(VAR) : expr(1);
		if (sh.error) {
			break;
		}
		tail = &(*tail)->next;
		lines();
		if (!take(",")) {
			need(end);
			break;
		}
		lines();
	}
	return (head);
}

static int
hex_value(int ch)
{
	if (ch >= '0' && ch <= '9') {
		return (ch - '0');
	}
	if (ch >= 'a' && ch <= 'f') {
		return (ch - 'a' + 10);
	}
	if (ch >= 'A' && ch <= 'F') {
		return (ch - 'A' + 10);
	}
	return (-1);
}

/* cursor starts at the backslash. Zero bytes cannot enter C strings. */
static int
escape_byte(const char **cursor, char *out)
{
	const char *s;
	int value, hi, lo, i;

	s = *cursor + 1;
	switch (*s) {
	case 'a': value = '\a'; break;
	case 'b': value = '\b'; break;
	case 'f': value = '\f'; break;
	case 'n': value = '\n'; break;
	case 'r': value = '\r'; break;
	case 't': value = '\t'; break;
	case 'v': value = '\v'; break;
	case '\\': case '\"': case '\'': case '$': case '\n':
		value = *s;
		break;
	case 'z':
		s++;
		while (*s && strchr(" \t\r\n\v\f", *s)) {
			s++;
		}
		*cursor = s;
		return (0);
	case 'x':
		hi = hex_value(s[1]);
		lo = hi >= 0 ? hex_value(s[2]) : -1;
		if (lo < 0) {
			fail("\\x requires two hexadecimal digits");
			return (-1);
		}
		value = hi * 16 + lo;
		s += 2;
		break;
	default:
		if (!digit(*s)) {
			fail("unknown string escape");
			return (-1);
		}
		value = 0;
		for (i = 0; i < 3 && digit(*s); i++) {
			value = value * 10 + *s++ - '0';
		}
		s--;
		break;
	}
	if (!value || value > 255) {
		fail("string escape must encode a nonzero byte up to 255");
		return (-1);
	}
	*out = (char)value;
	*cursor = s + 1;
	return (1);
}

static Node *
quoted(void)
{
	Node *n;
	const char *start;
	char q, ch;
	size_t len;

	q = *p++;
	start = p;
	while (*p && *p != q) {
		if (*p == '\\' && q == '"' && p[1]) {
			p++;
		}
		if (*p++ == '\n') {
			sh.line++;
		}
	}
	if (!*p) {
		return (missing("unterminated string"));
	}
	n = node(STRING, start, p - start);
	p++;
	if (q == '"') {
		len = 0;
		while (start < p - 1) {
			if (*start == '\\') {
				if (escape_byte(&start, &ch) <= 0) {
					if (sh.error) {
						return (NULL);
					}
					continue;
				}
			} else {
				ch = *start++;
			}
			n->text[len++] = ch;
		}
		n->text[len] = 0;
	}
	return (n);
}

static Node *
expansion(void)
{
	Node *n;

	p++;
	if (*p == '(') {
		p++;
		n = node(CAPTURE, NULL, 0);
		n->a = pipeline();
		need(")");
		return (n);
	}
	if (*p == '{') {
		p++;
		n = expr(1);
		need("}");
		return (n);
	}
	if (*p == '?') {
		p++;
		return (node(VAR, "status", 6));
	}
	return (name(VAR));
}

static Node *
primary(void)
{
	Node *n;
	const char *end, *op;
	long value;

	spaces();
	op = p;
	if (take("-") || take("#") || take("not")) {
		n = node(UNARY, op, p - op);
		n->a = expr(7);
	} else if (take("(")) {
		n = expr(1);
		need(")");
	} else if (take("{")) {
		n = node(LIST, NULL, 0);
		n->a = sequence("}", 0);
	} else if (*p == '$') {
		n = expansion();
	} else if (*p == '"' || *p == '\'') {
		n = quoted();
	} else if (digit(*p)) {
		if (!decimal(p, &end, &value)) {
			return (fail("invalid integer"));
		}
		p = end;
		n = number(value);
	} else if (take("nil")) {
		n = node(NIL, NULL, 0);
	} else if (take("true") || take("false")) {
		n = node(BOOLEAN, NULL, 0);
		n->num = *op == 't';
	} else {
		n = name(VAR);
		if (n && take("(")) {
			n->kind = CALL;
			n->a = sequence(")", 0);
		}
	}
	return (n);
}

static Node *
expr(int min)
{
	static const char *ops[] = {
		"or", "and", "==", "~=", "<=", ">=", "<", ">",
		"..", "+", "-", "*", "/", "%", NULL
	};
	static const int prec[] = {1, 2, 3, 3, 3, 3, 3, 3, 4, 5, 5, 6, 6, 6};
	Node *left, *n;
	int i;

	if (++depth > DEPTH) {
		return (fail("expression too deep"));
	}
	left = primary();
	while (!sh.error) {
		if (take("[")) {
			n = node(INDEX, NULL, 0);
			n->a = left;
			n->b = expr(1);
			need("]");
			left = n;
			continue;
		}
		for (i = 0; ops[i]; i++) {
			if (prec[i] >= min && take(ops[i])) {
				break;
			}
		}
		if (!ops[i]) {
			break;
		}
		n = node(BINARY, ops[i], strlen(ops[i]));
		n->a = left;
		n->b = expr(prec[i] + (prec[i] != 4));
		left = n;
	}
	depth--;
	return (left);
}

/* Keep expansions separate from literal bytes until argv construction. */
static int
boundary(char c)
{
	return (!c || strchr(" \r\t\n;|&<>)", c) != NULL);
}

static Node *
word(void)
{
	Node *w, **tail;
	const char *start;
	int quote, emitted;
	char byte;

	w = node(WORD, NULL, 0);
	tail = &w->a;
	quote = 0;
	while (!sh.error && *p && (quote || !boundary(*p))) {
		if (*p == '"') {
			p++;
			quote = !quote;
			continue;
		}
		if (*p == '$') {
			*tail = expansion();
		} else if (*p == '\'' && !quote) {
			*tail = quoted();
		} else if (*p == '\\') {
			if (quote) {
				start = p;
				emitted = escape_byte(&p, &byte);
				if (emitted < 0) {
					return (NULL);
				}
				while (start < p) {
					sh.line += *start++ == '\n';
				}
				if (emitted) {
					*tail = node(STRING, &byte, 1);
					tail = &(*tail)->next;
				}
				continue;
			}
			p++;
			if (!*p) {
				return (missing("unfinished escape"));
			}
			*tail = node(STRING, p++, 1);
		} else {
			start = p;
			while (*p && !strchr("$\"\\", *p) &&
			    (quote || (!boundary(*p) && *p != '\''))) {
				if (!quote && (*p == '*' || *p == '?')) {
					w->num = 1;
				}
				if (*p++ == '\n') {
					sh.line++;
				}
			}
			*tail = node(STRING, start, p - start);
		}
		if (*tail) {
			tail = &(*tail)->next;
		}
	}
	if (quote) {
		return (missing("unterminated quote"));
	}
	return (w);
}

static Node *
pipeline(void)
{
	Node *pipe, **stage, *cmd, **tail, **dest;

	if (++depth > DEPTH) {
		return (fail("pipeline too deep"));
	}
	pipe = node(PIPELINE, NULL, 0);
	stage = &pipe->a;
	do {
		cmd = node(COMMAND, NULL, 0);
		*stage = cmd;
		stage = &cmd->next;
		tail = &cmd->a;
		spaces();
		while (!sh.error) {
			if (*p == '<' || *p == '>') {
				dest = *p++ == '<' ? &cmd->b : &cmd->c;
				if (dest == &cmd->c && *p == '>') {
					cmd->num = 1;
					p++;
				}
				spaces();
				if (*dest || boundary(*p)) {
					missing("invalid redirection");
					break;
				}
				*dest = word();
			} else if (boundary(*p)) {
				break;
			} else {
				*tail = word();
				if (*tail) {
					tail = &(*tail)->next;
				}
			}
			spaces();
		}
		if (!cmd->a) {
			missing("expected command");
		}
		if (*p != '|' || p[1] == '|') {
			break;
		}
		p++;
		lines();
	} while (!sh.error);
	depth--;
	return (pipe);
}

static Node *
conditional(void)
{
	Node *n, *branch;

	n = branch = node(CONDITION, NULL, 0);
	for (;;) {
		branch->a = expr(1);
		need("then");
		branch->b = block();
		if (sh.error || !take("elseif")) {
			break;
		}
		branch->c = node(CONDITION, NULL, 0);
		branch = branch->c;
	}
	if (take("else")) {
		branch->d = block();
	}
	need("end");
	return (n);
}

static Node *
statement(void)
{
	const char *start;
	Node *n, *tail;
	int local, saved, is_for;

	if (take("if")) {
		return (conditional());
	}
	if (take("function")) {
		n = name(FUNCTION);
		if (!n) {
			return (NULL);
		}
		need("(");
		n->a = sequence(")", 1);
		saved = loops;
		loops = 0;
		functions++;
		n->b = block();
		functions--;
		loops = saved;
		need("end");
		return (n);
	}
	is_for = take("for");
	if (is_for || take("while")) {
		if (is_for) {
			n = name(EACH);
			if (!n) {
				return (NULL);
			}
			if (take("=")) {
				n->kind = RANGE;
				n->a = expr(1);
				need(",");
				n->b = expr(1);
				if (take(",")) {
					n->c = expr(1);
				}
			} else {
				need("in");
				n->a = expr(1);
			}
		} else {
			n = node(LOOP, NULL, 0);
			n->a = expr(1);
		}
		need("do");
		loops++;
		n->d = block();
		loops--;
		need("end");
		return (n);
	}
	if (take("break")) {
		return (loops ? node(BREAK, NULL, 0) :
		    fail("break outside loop"));
	}
	if (take("return")) {
		if (!functions) {
			return (fail("return outside function"));
		}
		n = node(RETURN, NULL, 0);
		spaces();
		if (*p && !strchr(";\n", *p)) {
			n->a = expr(1);
		}
		return (n);
	}
	local = take("local");
	start = p;
	if (local || identifier(*p)) {
		n = name(local ? LOCAL : ASSIGN);
		spaces();
		if (n && *p == '=' && p[1] != '=') {
			p++;
			n->a = expr(1);
			return (n);
		}
		if (local) {
			return (n);
		}
		saved = *p == '(';
		p = start;
		if (n && saved) {
			return (expr(1));
		}
	}
	n = node(CHAIN, NULL, 0);
	tail = n->a = pipeline();
	while (tail && !sh.error && (take("&&") || take("||"))) {
		saved = p[-1] == '&' ? 1 : -1;
		lines();
		tail->next = pipeline();
		tail = tail->next;
		if (tail) {
			tail->num = saved;
		}
	}
	return (n);
}

static Node *
block(void)
{
	Node *head, **tail;
	const char *start;

	if (++depth > DEPTH) {
		return (fail("block nesting too deep"));
	}
	head = NULL;
	tail = &head;
	while (!sh.error) {
		lines();
		if (!*p) {
			break;
		}
		if (take(";")) {
			continue;
		}
		if (*p == '#' || !strncmp(p, "--", 2)) {
			while (*p && *p != '\n') {
				p++;
			}
			continue;
		}
		start = p;
		if (take("end") || take("else") || take("elseif")) {
			p = start;
			break;
		}
		*tail = statement();
		if (sh.error || !*tail) {
			break;
		}
		tail = &(*tail)->next;
		spaces();
		if (*p && *p != ';' && *p != '\n') {
			start = p;
			if (!take("end") && !take("else") && !take("elseif")) {
				fail("expected newline or semicolon");
			}
			p = start;
		}
	}
	depth--;
	return (head);
}

Node *
parse(const char *source)
{
	Node *program;

	p = source;
	depth = loops = functions = 0;
	sh.line = 1;
	sh.error = NULL;
	sh.incomplete = 0;
	program = block();
	if (*p && !sh.error) {
		fail("unexpected block terminator");
	}
	return (program);
}
