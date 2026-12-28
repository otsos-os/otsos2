/* !DEFINES!

$define %func read_text as function with args int handle
$define %func matches as function with args const char *pattern, const
	char *s
$define %func glob as function with args const char *pattern
$define %func split as function with args const char *s, const char *sep
$define %func join as function with args Node *items, const char *sep
$define %func external as function with args Node *args, int capture
$define %type builtin_id as registered builtin function index
$define %func builtin_name as function with args size_t index
$define %func builtin as function with args const char *name, Node *args

*/

/* !SPACE!

$space %export read_text
$space %internal matches
$space %export glob
$space %internal split
$space %internal join
$space %internal external
$space %export builtin, builtin_name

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

enum builtin_id {
	BUILTIN_PRINT,
	BUILTIN_CWD,
	BUILTIN_INPUT,
	BUILTIN_RUN,
	BUILTIN_CAPTURE,
	BUILTIN_MAP,
	BUILTIN_FILTER,
	BUILTIN_GLOB,
	BUILTIN_EXISTS,
	BUILTIN_SOURCE,
	BUILTIN_READ,
	BUILTIN_WRITE,
	BUILTIN_APPEND,
	BUILTIN_TOSTRING,
	BUILTIN_TONUMBER,
	BUILTIN_GETENV,
	BUILTIN_EXPORT,
	BUILTIN_SPLIT,
	BUILTIN_JOIN,
	BUILTIN_COUNT
};

static const char *const builtin_names[BUILTIN_COUNT] = {
	[BUILTIN_PRINT] = "print",
	[BUILTIN_CWD] = "cwd",
	[BUILTIN_INPUT] = "input",
	[BUILTIN_RUN] = "run",
	[BUILTIN_CAPTURE] = "capture",
	[BUILTIN_MAP] = "map",
	[BUILTIN_FILTER] = "filter",
	[BUILTIN_GLOB] = "glob",
	[BUILTIN_EXISTS] = "exists",
	[BUILTIN_SOURCE] = "source",
	[BUILTIN_READ] = "read",
	[BUILTIN_WRITE] = "write",
	[BUILTIN_APPEND] = "append",
	[BUILTIN_TOSTRING] = "tostring",
	[BUILTIN_TONUMBER] = "tonumber",
	[BUILTIN_GETENV] = "getenv",
	[BUILTIN_EXPORT] = "export",
	[BUILTIN_SPLIT] = "split",
	[BUILTIN_JOIN] = "join",
};

const char *
builtin_name(size_t index)
{
	return (index < BUILTIN_COUNT ? builtin_names[index] : NULL);
}

Node *
read_text(int handle)
{
	Node *result;
	char *buf, *tmp;
	size_t len, cap;
	ssize_t got;

	len = 0;
	cap = 4096;
	buf = malloc(cap);
	while (buf) {
		if (cap == len) {
			cap *= 2;
			tmp = realloc(buf, cap);
			if (!tmp) {
				free(buf);
				break;
			}
			buf = tmp;
		}
		got = dataRead(handle, buf + len, cap - len);
		if (got < 0 && errno == EINTR) {
			continue;
		}
		if (got < 0 || memchr(buf + len, 0, got)) {
			free(buf);
			return (fail(got < 0 ? "read error" : "NUL in text"));
		}
		if (!got) {
			result = node(STRING, buf, len);
			free(buf);
			return (result);
		}
		len += got;
	}
	return (fail("out of memory"));
}

static int
matches(const char *pattern, const char *s)
{
	const char *star, *retry;

	star = retry = NULL;
	while (*s) {
		if (*pattern == '*') {
			star = ++pattern;
			retry = s;
		} else if (*pattern == '?' || *pattern == *s) {
			s++;
			pattern++;
		} else if (star) {
			pattern = star;
			s = ++retry;
		} else {
			return (0);
		}
	}
	while (*pattern == '*') {
		pattern++;
	}
	return (!*pattern);
}

Node *
glob(const char *pattern)
{
	struct api_dirent entries[32];
	char dir[PATHLEN];
	const char *base, *name;
	Node *result, *path;
	size_t len;
	int count, offset, i;

	base = strrchr(pattern, '/');
	base = base ? base + 1 : pattern;
	len = base - pattern;
	if (len >= sizeof(dir)) {
		return (fail("directory path too long"));
	}
	memcpy(dir, pattern, len);
	dir[len] = 0;
	result = list();
	offset = 0;
	while ((count = fsListdirAt(dir, offset, entries, 32)) > 0) {
		for (i = 0; i < count; i++) {
			name = entries[i].name;
			if ((*name == '.' && *base != '.') ||
			    !matches(base, name)) {
				continue;
			}
			path = node(STRING, NULL, len + strlen(name));
			strcpy(path->text, dir);
			strcat(path->text, name);
			append(result, path);
		}
		offset += count;
	}
	return (count < 0 ? fail("cannot list directory") : result);
}

static Node *
split(const char *s, const char *sep)
{
	const char *end;
	Node *out;

	if (!*sep) {
		return (fail("empty separator"));
	}
	out = list();
	while ((end = strstr(s, sep))) {
		append(out, node(STRING, s, end - s));
		s = end + strlen(sep);
	}
	append(out, string(s));
	return (out);
}

static Node *
join(Node *items, const char *sep)
{
	Node *out, *it;
	const char *s;
	size_t len, width;

	len = 0;
	width = strlen(sep);
	for (it = items->a; it; it = it->next) {
		len += strlen(text(it->a)) + (it->next ? width : 0);
	}
	out = node(STRING, NULL, len);
	len = 0;
	for (it = items->a; it; it = it->next) {
		s = text(it->a);
		strcpy(out->text + len, s);
		len += strlen(s);
		if (it->next) {
			strcpy(out->text + len, sep);
			len += width;
		}
	}
	return (out);
}

static Node *
external(Node *args, int capture)
{
	Node *pipe, *cmd, **tail, *it;

	pipe = node(PIPELINE, NULL, 0);
	cmd = pipe->a = node(COMMAND, NULL, 0);
	tail = &cmd->a;
	for (it = args->a; it; it = it->next) {
		*tail = node(WORD, NULL, 0);
		(*tail)->a = node(ITEM, NULL, 0);
		(*tail)->a->a = it->a;
		tail = &(*tail)->next;
	}
	return (execute(pipe, capture));
}

Node *
builtin(const char *name, Node *args)
{
	struct api_fs_stat st;
	char cwd[PATHLEN];
	const char *end;
	const char *s, *t;
	Node *a, *b, *result;
	long n, value;
	int fd, id;

	for (id = 0; id < BUILTIN_COUNT; id++) {
		if (SAME(name, builtin_names[id])) {
			break;
		}
	}
	n = args->num;
	a = n ? args->a->a : NULL;
	b = n > 1 ? args->a->next->a : NULL;
	s = text(a);
	t = text(b);
	if (id == BUILTIN_PRINT) {
		result = join(args, "\t");
		sh.status = puts(result->text) < 0 || fflush(stdout) < 0;
		return (boolean(!sh.status));
	}
	if ((id == BUILTIN_CWD) && !n) {
		return (fsGetcwd(cwd, sizeof(cwd)) < 0 ?
		    fail("cwd unavailable") : string(cwd));
	}
	if ((id == BUILTIN_INPUT) && !n) {
		return (read_text(ioGetStandard(IO_STANDARD_INPUT)));
	}
	if (n && ((id == BUILTIN_RUN) || (id == BUILTIN_CAPTURE))) {
		return (external(args, (id == BUILTIN_CAPTURE)));
	}
	if (n == 2 && a->kind == LIST && b->kind == FUNCTION &&
	    ((id == BUILTIN_MAP) || (id == BUILTIN_FILTER))) {
		Node *it, *params, *v;

		result = list();
		for (it = a->a; it; it = it->next) {
			params = list();
			append(params, it->a);
			v = call_function(b, params);
			if (!v || sh.error || sh.exiting) {
				return (NULL);
			}
			if (id == BUILTIN_MAP) {
				append(result, v);
			} else if (truth(v)) {
				append(result, it->a);
			}
		}
		return (result);
	}
	if (n == 1 && (id == BUILTIN_GLOB)) {
		return (glob(s));
	}
	if (n == 1 && (id == BUILTIN_EXISTS)) {
		return (boolean(!fsStat(s, &st, 0)));
	}
	if (n == 1 && (id == BUILTIN_SOURCE)) {
		return (source_file(s));
	}
	if (n == 1 && (id == BUILTIN_READ)) {
		fd = dataOpen(s, API_OPEN_READ);
		if (fd < 0) {
			return (fail("cannot open file"));
		}
		result = read_text(fd);
		dataClose(fd);
		return (result);
	}
	if (n == 2 && ((id == BUILTIN_WRITE) || (id == BUILTIN_APPEND))) {
		fd = dataOpen(s, API_OPEN_CREATE | API_OPEN_WRITE |
		    ((id == BUILTIN_WRITE) ? API_OPEN_TRUNC : API_OPEN_APPEND));
		if (fd < 0) {
			return (fail("cannot open output"));
		}
		value = dataWriteFull(fd, t, strlen(t));
		if (dataClose(fd) < 0 || value < 0) {
			return (fail("write failed"));
		}
		return (boolean(1));
	}
	if (n == 1 && (id == BUILTIN_TOSTRING)) {
		return (string(s));
	}
	if (n == 1 && (id == BUILTIN_TONUMBER)) {
		return (decimal(s, &end, &value) && !*end ? number(value) :
		    node(NIL, NULL, 0));
	}
	if (n == 1 && (id == BUILTIN_GETENV)) {
		return (environment_get(s));
	}
	if (n == 2 && (id == BUILTIN_EXPORT)) {
		return (environment_set(s, b));
	}
	if (n == 2 && (id == BUILTIN_SPLIT)) {
		return (split(s, t));
	}
	if (n == 2 && (id == BUILTIN_JOIN) && a->kind == LIST) {
		return (join(a, t));
	}
	return (fail("unknown function or invalid arguments"));
}
