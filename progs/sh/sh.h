/* !DEFINES!

$define %type Node as syntax tree or runtime value
$define %type kind as node tag
$define %type shell as interpreter state
$define %func node as function with args int kind, const char *s, size_t
	len
$define %func string as function with args const char *s
$define %func number as function with args long n
$define %func boolean as function with args int value
$define %func list as function with args void
$define %func append as procedure with args Node *items, Node *value
$define %func builtin as function with args const char *name, Node *args
$define %func builtin_name as function with args size_t index
$define %func visit_functions as procedure with args
	void (*visit)(const char *, void *), void *context
$define %type completion_context as editor candidate source
$define %func completion_context as function with args const char *s,
	size_t start, size_t end
$define %func glob as function with args const char *pattern
$define %func text as function with args Node *value
$define %func fail as function with args const char *message
$define %func parse as function with args const char *source
$define %func eval as function with args Node *n
$define %func lookup as function with args const char *name
$define %func execute as function with args Node *pipeline, int capture
$define %func truth as function with args Node *value
$define %func call_function as function with args Node *fn, Node *args
$define %func invoke as function with args const char *name, Node *args
$define %func read_text as function with args int handle
$define %func source_file as function with args const char *path
$define %func decimal as function with args const char *s, const char
	**end, long *result
$define %func bind_value as procedure with args const char *name, Node
	*value, int local
$define %func collect as procedure with args Node *until
$define %func interpret as procedure with args Node *program
$define %func edit_line as function with args char *line, size_t size,
	int more
$define %func identifier as function with args int ch
$define %func next_path as function with args const char **path, char
	*dir
$define %func command_path as function with args const char *name, char *out
$define %func function_defined as function with args const char *name
$define %func highlight as procedure with args const char *s, size_t start,
	size_t end
$define %func environment_init as function with args char **envp
$define %func environment_get as function with args const char *key
$define %func environment_set as function with args const char *key,
	Node *value

*/

/* !SPACE!

$space %export node
$space %export string
$space %export number
$space %export boolean
$space %export list
$space %export append
$space %export builtin, builtin_name, visit_functions, completion_context
$space %export glob
$space %export text
$space %export fail
$space %export parse
$space %export eval
$space %export lookup
$space %export execute
$space %export truth
$space %export call_function
$space %export invoke
$space %export read_text
$space %export source_file
$space %export decimal
$space %export bind_value
$space %export collect
$space %export interpret
$space %export edit_line
$space %export identifier
$space %export next_path
$space %export command_path, function_defined, highlight
$space %export environment_init, environment_get, environment_set
$space %export sh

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

#ifndef SH_H
#define SH_H

#include <errno.h>
#include <limits.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARGS 64
#define PATHLEN 256
#define DEPTH 128
#define SAME(a, b) (strcmp((a), (b)) == 0)

enum completion_context {
	COMPLETE_PATH, COMPLETE_COMMAND, COMPLETE_EXPRESSION, COMPLETE_NONE
};

enum kind {
	NIL, STRING, NUMBER, BOOLEAN, LIST, ITEM, VAR, CALL, INDEX,
	UNARY, BINARY, WORD, COMMAND, PIPELINE, CAPTURE, CHAIN,
	ASSIGN, LOCAL, FUNCTION, CONDITION, LOOP, RANGE, EACH,
	RETURN, BREAK, SCOPE, BINDING
};

typedef struct node Node;
struct node {
	Node *heap, *next, *work;
	Node *a, *b, *c, *d;
	long num;
	int kind, line, marked;
	char text[];
};

struct shell {
	Node *heap, *global, *scope, *environment;
	char **env;
	const char *source, *error;
	int line, status, exiting, depth, incomplete;
};

extern struct shell sh;

Node *node(int kind, const char *s, size_t len);
Node *string(const char *s);
Node *number(long n);
Node *boolean(int value);
Node *list(void);
void append(Node *items, Node *value);
Node *builtin(const char *name, Node *args);
const char *builtin_name(size_t index);
void visit_functions(void (*visit)(const char *, void *), void *context);
int completion_context(const char *s, size_t start, size_t end);
Node *glob(const char *pattern);
const char *text(Node *value);
Node *fail(const char *message);
Node *parse(const char *source);
Node *eval(Node *n);
Node *lookup(const char *name);
Node *execute(Node *pipeline, int capture);
int truth(Node *value);
Node *call_function(Node *fn, Node *args);
Node *invoke(const char *name, Node *args);
Node *read_text(int handle);
Node *source_file(const char *path);
int decimal(const char *s, const char **end, long *result);
void bind_value(const char *name, Node *value, int local);
void collect(Node *until);
void interpret(Node *program);
int edit_line(char *line, size_t size, int more);
int identifier(int ch);
int next_path(const char **path, char *dir);
int command_path(const char *name, char *out);
int function_defined(const char *name);
void highlight(const char *s, size_t start, size_t end);
int environment_init(char **envp);
Node *environment_get(const char *key);
Node *environment_set(const char *key, Node *value);

#endif
