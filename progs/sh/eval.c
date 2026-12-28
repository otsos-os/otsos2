/* !DEFINES!

$define %func source_file as function with args const char *path
$define %func node as function with args int kind, const char *s, size_t
	len
$define %func mark as procedure with args Node **work, Node *n
$define %func collect as procedure with args Node *until
$define %func fail as function with args const char *message
$define %func string as function with args const char *s
$define %func number as function with args long value
$define %func boolean as function with args int value
$define %func list as function with args void
$define %func append as procedure with args Node *items, Node *value
$define %func text as function with args Node *value
$define %func truth as function with args Node *n
$define %func find as function with args const char *name, int local
$define %func bind_value as procedure with args const char *name, Node
	*value, int local
$define %func lookup as function with args const char *name
$define %func function_defined as function with args const char *name
$define %func visit_functions as procedure with args
	void (*visit)(const char *, void *), void *context
$define %func enter as procedure with args Node *outer
$define %func leave as procedure with args void
$define %func invoke as function with args const char *name, Node *args
$define %func call_function as function with args Node *fn, Node *args
$define %func binary as function with args Node *n, Node *a, Node *b
$define %func evaluate as function with args Node *n
$define %func eval as function with args Node *n
$define %func loop as function with args Node *n
$define %func run as function with args Node *body
$define %func interpret as procedure with args Node *program

*/

/* !SPACE!

$space %export source_file
$space %export node
$space %internal mark
$space %export collect
$space %export fail
$space %export string
$space %export number
$space %export boolean
$space %export list
$space %export append
$space %export text
$space %export truth
$space %internal find
$space %export bind_value
$space %export lookup
$space %export function_defined, visit_functions
$space %internal enter
$space %internal leave
$space %export invoke
$space %export call_function
$space %internal binary
$space %internal evaluate
$space %export eval
$space %internal loop
$space %internal run
$space %export interpret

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

static Node *run(Node *body);

Node *
source_file(const char *path)
{
	const char *saved;
	Node *source, *program;
	int fd, line;

	fd = dataOpen(path, API_OPEN_READ);
	if (fd < 0) {
		return (fail("cannot open script"));
	}
	source = read_text(fd);
	dataClose(fd);
	if (!source) {
		return (NULL);
	}
	saved = sh.source;
	line = sh.line;
	sh.source = path;
	program = parse(source->text);
	if (!sh.error) {
		run(program);
	}
	if (sh.error) {
		return (NULL);
	}
	sh.source = saved;
	sh.line = line;
	return (number(sh.status));
}

Node *
node(int kind, const char *s, size_t len)
{
	Node *n;

	n = calloc(1, sizeof(*n) + len + 1);
	if (!n) {
		fprintf(stderr, "sh: out of memory\n");
		exit(1);
	}
	n->kind = kind;
	n->line = sh.line;
	n->heap = sh.heap;
	sh.heap = n;
	if (s && len) {
		memcpy(n->text, s, len);
	}
	return (n);
}

/* Iterative marking keeps long lists and recursive closures off the stack. */
static void
mark(Node **work, Node *n)
{
	if (n && !n->marked) {
		n->marked = 1;
		n->work = *work;
		*work = n;
	}
}

void
collect(Node *until)
{
	Node **link, *work, *n;

	work = NULL;
	mark(&work, sh.global);
	mark(&work, sh.scope);
	mark(&work, sh.environment);
	while (work) {
		n = work;
		work = n->work;
		mark(&work, n->next);
		mark(&work, n->a);
		mark(&work, n->b);
		mark(&work, n->c);
		mark(&work, n->d);
	}
	/* Older nodes include active expression operands and the program. */
	link = &sh.heap;
	while (*link != until) {
		n = *link;
		if (n->marked) {
			link = &n->heap;
		} else {
			*link = n->heap;
			free(n);
		}
	}
	for (n = sh.heap; n; n = n->heap) {
		n->marked = 0;
	}
}

Node *
fail(const char *message)
{
	if (!sh.error) {
		sh.error = message;
	}
	return (NULL);
}

Node *
string(const char *s)
{
	return (node(STRING, s, strlen(s)));
}

Node *
number(long value)
{
	Node *n;

	n = node(NUMBER, NULL, 24);
	n->num = value;
	snprintf(n->text, 25, "%ld", value);
	return (n);
}

Node *
boolean(int value)
{
	Node *n;

	n = node(BOOLEAN, NULL, 0);
	n->num = !!value;
	return (n);
}

Node *
list(void)
{
	return (node(LIST, NULL, 0));
}

void
append(Node *items, Node *value)
{
	Node *item;

	item = node(ITEM, NULL, 0);
	item->a = value;
	if (items->b) {
		items->b->next = item;
	} else {
		items->a = item;
	}
	items->b = item;
	items->num++;
}

const char *
text(Node *value)
{
	if (!value || value->kind == NIL) {
		return ("nil");
	}
	if (value->kind == BOOLEAN) {
		return (value->num ? "true" : "false");
	}
	if (value->kind == LIST) {
		return ("list");
	}
	return (value->text);
}

int
truth(Node *n)
{
	return (n && n->kind != NIL && (n->kind != BOOLEAN || n->num));
}

static Node *
find(const char *name, int local)
{
	Node *scope, *v;

	for (scope = sh.scope; scope; scope = scope->b) {
		for (v = scope->a; v; v = v->next) {
			if (SAME(v->text, name)) {
				return (v);
			}
		}
		if (local) {
			break;
		}
	}
	return (NULL);
}

int
function_defined(const char *name)
{
	Node *v;

	v = find(name, 0);
	return (v && v->a && v->a->kind == FUNCTION);
}

void
visit_functions(void (*visit)(const char *, void *), void *context)
{
	Node *scope, *v;

	for (scope = sh.scope; scope; scope = scope->b) {
		for (v = scope->a; v; v = v->next) {
			if (v->a && v->a->kind == FUNCTION &&
			    find(v->text, 0) == v) {
				visit(v->text, context);
			}
		}
	}
}

void
bind_value(const char *name, Node *value, int local)
{
	Node *v, *scope;

	if (sh.error || sh.exiting) {
		return;
	}
	v = find(name, local);
	if (!v) {
		scope = local ? sh.scope : sh.global;
		v = node(BINDING, name, strlen(name));
		v->next = scope->a;
		scope->a = v;
	}
	v->a = value;
}

Node *
lookup(const char *name)
{
	Node *v;

	if (SAME(name, "status")) {
		return (number(sh.status));
	}
	v = find(name, 0);
	if (v) {
		return (v->a);
	}
	return (environment_get(name));
}

static void
enter(Node *outer)
{
	Node *scope;

	scope = node(SCOPE, NULL, 0);
	scope->b = outer;
	scope->c = sh.scope;
	sh.scope = scope;
}

static void
leave(void)
{
	Node *scope;

	scope = sh.scope;
	sh.scope = scope->c;
	scope->c = NULL;
}

Node *
invoke(const char *name, Node *args)
{
	Node *fn;

	fn = find(name, 0);
	if (!fn || fn->a->kind != FUNCTION) {
		return (builtin(name, args));
	}
	return (call_function(fn->a, args));
}

Node *
call_function(Node *fn, Node *args)
{
	Node *param, *arg, *result;

	enter(fn->c);
	arg = args->a;
	for (param = fn->a; param; param = param->next) {
		bind_value(param->text, arg ? arg->a : node(NIL, NULL, 0), 1);
		if (arg) {
			arg = arg->next;
		}
	}
	result = run(fn->b);
	leave();
	return (result ? result : node(NIL, NULL, 0));
}

static Node *
binary(Node *n, Node *a, Node *b)
{
	const char *op, *x, *y;
	Node *s;
	long l, r, value;
	int cmp, overflow;

	op = n->text;
	x = text(a);
	y = text(b);
	l = a->num;
	r = b->num;
	if (SAME(op, "..")) {
		s = node(STRING, NULL, strlen(x) + strlen(y));
		strcpy(s->text, x);
		strcat(s->text, y);
		return (s);
	}
	if (SAME(op, "==") || SAME(op, "~=")) {
		cmp = a->kind == b->kind && (a->kind == LIST ||
		    a->kind == FUNCTION ? a == b : SAME(x, y));
		return (boolean(*op == '=' ? cmp : !cmp));
	}
	if (*op == '<' || *op == '>') {
		if (a->kind == NUMBER && b->kind == NUMBER) {
			cmp = (l > r) - (l < r);
		} else if (a->kind == STRING && b->kind == STRING) {
			cmp = strcmp(x, y);
		} else {
			return (fail("incompatible comparison"));
		}
		return (boolean((*op == '<' ? cmp < 0 : cmp > 0) ||
		    (cmp == 0 && op[1] == '=')));
	}
	if (a->kind != NUMBER || b->kind != NUMBER) {
		return (fail("arithmetic requires integers"));
	}
	switch (*op) {
	case '+':
		overflow = __builtin_add_overflow(l, r, &value);
		break;
	case '-':
		overflow = __builtin_sub_overflow(l, r, &value);
		break;
	case '*':
		overflow = __builtin_mul_overflow(l, r, &value);
		break;
	default:
		if (!r || (l == LONG_MIN && r == -1)) {
			return (fail("invalid division"));
		}
		return (number(*op == '/' ? l / r : l % r));
	}
	return (overflow ? fail("integer overflow") : number(value));
}

static Node *
evaluate(Node *n)
{
	Node *a, *b, *it, *args;
	long i;

	sh.line = n->line;
	switch (n->kind) {
	case ITEM:
		return (n->a);
	case VAR:
		return (lookup(n->text));
	case STRING:
		return (string(n->text));
	case NUMBER:
		return (number(n->num));
	case BOOLEAN:
		return (boolean(n->num));
	case NIL:
		return (node(NIL, NULL, 0));
	case CAPTURE:
		return (execute(n->a, 1));
	case CALL:
	case LIST:
		args = list();
		for (it = n->a; it; it = it->next) {
			a = eval(it);
			if (!a || sh.exiting) {
				return (NULL);
			}
			append(args, a);
		}
		sh.line = n->line;
		return (n->kind == CALL ? invoke(n->text, args) : args);
	}
	a = eval(n->a);
	if (!a || sh.exiting) {
		return (NULL);
	}
	if (n->kind == UNARY) {
		if (SAME(n->text, "not")) {
			return (boolean(!truth(a)));
		}
		if (*n->text == '#') {
			if (a->kind == LIST) {
				return (number(a->num));
			}
			return (a->kind == STRING ? number(strlen(a->text)) :
			    fail("length requires list or string"));
		}
		return (a->kind == NUMBER && a->num != LONG_MIN ?
		    number(-a->num) : fail("invalid negation"));
	}
	if (SAME(n->text, "and")) {
		return (truth(a) ? eval(n->b) : a);
	}
	if (SAME(n->text, "or")) {
		return (truth(a) ? a : eval(n->b));
	}
	b = eval(n->b);
	if (!b || sh.exiting) {
		return (NULL);
	}
	if (n->kind == INDEX) {
		if (a->kind != LIST || b->kind != NUMBER) {
			return (fail("expected list[integer]"));
		}
		it = a->a;
		for (i = 1; it && i < b->num; i++) {
			it = it->next;
		}
		return (it && b->num > 0 ? it->a : node(NIL, NULL, 0));
	}
	return (binary(n, a, b));
}

Node *
eval(Node *n)
{
	Node *result;

	if (sh.error || sh.exiting || !n) {
		return (NULL);
	}
	if (sh.depth >= DEPTH) {
		return (fail("expression or call depth exceeded"));
	}
	sh.depth++;
	result = evaluate(n);
	sh.depth--;
	return (result);
}

static Node *
loop(Node *n)
{
	Node *v, *it, *mark, *result;
	long i, limit, step;
	unsigned count;

	it = NULL;
	i = limit = count = 0;
	step = 1;
	if (n->kind == EACH) {
		v = eval(n->a);
		if (!v || v->kind != LIST) {
			return (fail("expected list after in"));
		}
		it = v->a;
	} else if (n->kind == RANGE) {
		v = eval(n->a);
		if (!v || v->kind != NUMBER) {
			return (fail("expected integer start"));
		}
		i = v->num;
		v = eval(n->b);
		if (!v || v->kind != NUMBER) {
			return (fail("expected integer limit"));
		}
		limit = v->num;
		v = n->c ? eval(n->c) : number(1);
		if (!v || v->kind != NUMBER || !v->num) {
			return (fail("expected nonzero integer step"));
		}
		step = v->num;
	}
	mark = sh.heap;
	while (!sh.error && !sh.exiting) {
		if (n->kind == LOOP && !truth(eval(n->a))) {
			break;
		}
		if ((n->kind == EACH && !it) || (n->kind == RANGE &&
		    (step > 0 ? i > limit : i < limit))) {
			break;
		}
		enter(sh.scope);
		if (n->kind != LOOP) {
			bind_value(n->text, it ? it->a : number(i), 1);
		}
		result = run(n->d);
		leave();
		if (result) {
			return (result->kind == BREAK ? NULL : result);
		}
		if (it) {
			it = it->next;
		} else if (n->kind == RANGE &&
		    __builtin_add_overflow(i, step, &i)) {
			break;
		}
		if (++count % 64 == 0) {
			collect(mark);
		}
	}
	return (NULL);
}

static Node *
run(Node *body)
{
	Node *n, *it, *value, *branch;

	for (n = body; n && !sh.error && !sh.exiting; n = n->next) {
		sh.line = n->line;
		switch (n->kind) {
		case ASSIGN:
		case LOCAL:
			value = n->a ? eval(n->a) : node(NIL, NULL, 0);
			bind_value(n->text, value, n->kind == LOCAL);
			break;
		case FUNCTION:
			value = node(FUNCTION, n->text, strlen(n->text));
			value->a = n->a;
			value->b = n->b;
			value->c = sh.scope;
			bind_value(n->text, value, 1);
			break;
		case CONDITION:
			branch = NULL;
			for (it = n; it && !sh.error; it = it->c) {
				if (truth(eval(it->a))) {
					branch = it->b;
					break;
				}
				branch = it->d;
			}
			enter(sh.scope);
			value = run(branch);
			leave();
			if (value) {
				return (value);
			}
			break;
		case LOOP:
		case EACH:
		case RANGE:
			value = loop(n);
			if (value) {
				return (value);
			}
			break;
		case BREAK:
			return (n);
		case RETURN:
			return (n->a ? eval(n->a) : node(NIL, NULL, 0));
		case CHAIN:
			for (it = n->a; it && !sh.error && !sh.exiting;
			    it = it->next) {
				if (!it->num || (it->num > 0) == !sh.status) {
					execute(it, 0);
				}
			}
			break;
		default:
			eval(n);
			break;
		}
	}
	return (NULL);
}

void
interpret(Node *program)
{
	if (!sh.error) {
		run(program);
	}
	if (sh.error) {
		fprintf(stderr, "%s:%d: %s\n", sh.source, sh.line, sh.error);
		sh.status = 2;
	}
	sh.source = "sh";
	collect(NULL);
}
