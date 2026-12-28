/* !DEFINES!

$define %type stage as expanded command and file redirections
$define %func next_path as function with args const char **path, char
	*dir
$define %func resolve as function with args struct stage *s
$define %func command_path as function with args const char *, char *
$define %func expand as function with args Node *word
$define %func argument as function with args struct stage *s, Node
	*value
$define %func prepare as function with args struct stage *s, Node *cmd
$define %func internal as function with args struct stage *s, int single
$define %func launch as function with args struct stage *s, int *io, int
	*prev, int pipe_out
$define %func dispatch as function with args struct stage *s, int count,
	int capture
$define %func execute as function with args Node *pipeline, int capture

*/

/* !SPACE!

$space %export next_path
$space %internal resolve
$space %export command_path
$space %internal expand
$space %internal argument
$space %internal prepare
$space %internal internal
$space %internal launch
$space %internal dispatch
$space %export execute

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

struct stage {
	char *argv[ARGS + 1], *in, *out;
	char path[PATHLEN];
	int count, append, pid;
};

int
next_path(const char **path, char *dir)
{
	const char *end;
	size_t n;

	while (*path) {
		end = strchr(*path, ':');
		n = end ? (size_t)(end - *path) : strlen(*path);
		if (n && n < PATHLEN) {
			memcpy(dir, *path, n);
			dir[n] = 0;
		}
		*path = end ? end + 1 : NULL;
		if (n && n < PATHLEN) {
			return (1);
		}
	}
	return (0);
}

int
command_path(const char *name, char *out)
{
	struct api_fs_stat st;
	char dir[PATHLEN];
	const char *path;
	int n;

	if (!*name || strlen(name) >= PATHLEN) {
		return (0);
	}
	if (strchr(name, '/')) {
		strcpy(out, name);
		return (!fsStat(out, &st, 0) && st.type != API_FS_TYPE_DIR);
	}
	path = getenv("PATH");
	if (!path) {
		path = "/usr/bin";
	}
	while (next_path(&path, dir)) {
		n = snprintf(out, PATHLEN, "%s/%s", dir, name);
		if (n > 0 && n < PATHLEN && !fsStat(out, &st, 0) &&
		    st.type != API_FS_TYPE_DIR) {
			return (1);
		}
	}
	return (0);
}

static int
resolve(struct stage *s)
{
	const char *name;

	name = s->argv[0];
	if (strchr(name, '/')) {
		strcpy(s->path, name);
		return (0);
	}
	if (command_path(name, s->path)) {
		return (0);
	}
	fprintf(stderr, "sh: %s: command not found\n", name);
	return (127);
}

static Node *
expand(Node *word)
{
	Node *part, *v, *items, *out;
	const char *s;
	size_t size, n;

	items = list();
	size = 0;
	for (part = word->a; part; part = part->next) {
		v = eval(part);
		if (!v || sh.exiting || sh.error) {
			return (NULL);
		}
		if (v->kind == LIST) {
			if (v->num == 1) {
				v = v->a->a;
			} else if (part != word->a || part->next) {
				return (fail("use join() for embedded lists"));
			} else {
				return (v);
			}
		}
		if (v->kind == NIL) {
			return (fail("undefined command argument"));
		}
		size += strlen(text(v));
		append(items, v);
	}
	out = node(STRING, NULL, size);
	size = 0;
	for (part = items->a; part; part = part->next) {
		s = text(part->a);
		n = strlen(s);
		memcpy(out->text + size, s, n);
		size += n;
	}
	if (word->num) {
		items = glob(out->text);
		if (items && !items->num) {
			return (fail("wildcard matched no files"));
		}
		return (items);
	}
	return (out);
}

static int
argument(struct stage *s, Node *value)
{
	const char *arg;

	arg = text(value);
	if (s->count >= ARGS || strlen(arg) >= PATHLEN) {
		fail("argument exceeds spawn limits");
		return (-1);
	}
	s->argv[s->count++] = (char *)arg;
	return (0);
}

static int
prepare(struct stage *s, Node *cmd)
{
	Node *w, *v, *it;

	for (w = cmd->a; w; w = w->next) {
		v = expand(w);
		if (!v) {
			return (-1);
		}
		if (v->kind == LIST) {
			for (it = v->a; it; it = it->next) {
				if (argument(s, it->a)) {
					return (-1);
				}
			}
		} else if (argument(s, v)) {
			return (-1);
		}
		if (!s->count || !*s->argv[0]) {
			fail("empty command");
			return (-1);
		}
	}
	if (cmd->b) {
		v = expand(cmd->b);
		if (!v || v->kind != STRING) {
			fail("expected input path");
			return (-1);
		}
		s->in = v->text;
	}
	if (cmd->c) {
		v = expand(cmd->c);
		if (!v || v->kind != STRING) {
			fail("expected output path");
			return (-1);
		}
		s->out = v->text;
		s->append = cmd->num;
	}
	return (0);
}

static int
internal(struct stage *s, int single)
{
	const char *end, *path;
	Node *args, *value;
	long code;
	int i;

	if (!s->argv[0]) {
		fail("empty command");
		return (2);
	}
	if (!SAME(s->argv[0], "cd") && !SAME(s->argv[0], "exit")) {
		value = lookup(s->argv[0]);
		if (!value || value->kind != FUNCTION) {
			return (-1);
		}
		if (!single || s->in || s->out) {
			fail("functions require a standalone command");
			return (2);
		}
		if (sh.depth >= DEPTH) {
			fail("function call depth exceeded");
			return (2);
		}
		args = list();
		for (i = 1; i < s->count; i++) {
			append(args, string(s->argv[i]));
		}
		sh.depth++;
		value = invoke(s->argv[0], args);
		sh.depth--;
		if (sh.exiting || !value || value->kind == NIL) {
			return (sh.status);
		}
		if (value->kind == NUMBER && value->num >= 0 &&
		    value->num <= 255) {
			return (value->num);
		}
		return (value->kind == BOOLEAN && !value->num);
	}
	if (!single || s->in || s->out || s->count > 2) {
		fail("cd and exit require a standalone command");
		return (2);
	}
	if (SAME(s->argv[0], "exit")) {
		code = sh.status;
		if (s->count == 2) {
			if (!decimal(s->argv[1], &end, &code) || *end ||
			    code < 0 || code > 255) {
				fail("exit expects 0..255");
				return (2);
			}
		}
		sh.exiting = 1;
		return (code);
	}
	path = s->count == 2 ? s->argv[1] : getenv("HOME");
	if (fsChdir(path ? path : "/") < 0) {
		fprintf(stderr, "cd: %s\n", strerror(errno));
		return (1);
	}
	return (0);
}

static int
launch(struct stage *s, int *io, int *prev, int pipe_out)
{
	int handles[IO_STANDARD_COUNT], pair[2];
	int in, out, error;

	memcpy(handles, io, sizeof(handles));
	in = *prev;
	out = *prev = -1;
	if (s->in) {
		in = dataOpen(s->in, API_OPEN_READ);
		if (in < 0) {
			goto bad;
		}
	}
	if (s->out) {
		out = dataOpen(s->out, API_OPEN_CREATE | API_OPEN_WRITE |
		    (s->append ? API_OPEN_APPEND : API_OPEN_TRUNC));
		if (out < 0) {
			goto bad;
		}
	} else if (pipe_out) {
		if (dataPipe(pair) < 0) {
			goto bad;
		}
		*prev = pair[0];
		out = pair[1];
	}
	if (in >= 0) {
		handles[IO_STANDARD_INPUT] = in;
	}
	if (out >= 0) {
		handles[IO_STANDARD_OUTPUT] = out;
	}
	s->pid = procSpawnIo(s->path, s->argv, sh.env, handles,
	    API_PROC_SPAWN_ABI_POSIX);
bad:
	error = errno;
	if (in >= 0) {
		dataClose(in);
	}
	if (out >= 0) {
		dataClose(out);
	}
	if (s->pid <= 0) {
		fprintf(stderr, "sh: %s: %s\n", s->path, strerror(error));
		return (error == ENOENT ? 127 : 126);
	}
	return (0);
}

static Node *
dispatch(struct stage *s, int count, int capture)
{
	struct api_con_mode saved;
	Node *out;
	int io[IO_STANDARD_COUNT];
	size_t len;
	int i, input, tty, prev, started, pid, status, rc;

	for (i = 0; i < count; i++) {
		rc = internal(&s[i], count == 1 && !capture);
		if (rc >= 0) {
			sh.status = rc;
			return (number(rc));
		}
		if (resolve(&s[i])) {
			sh.status = 127;
			return (capture ? string("") : number(127));
		}
	}
	if (ioGetStandards(io) < 0) {
		return (fail("cannot get standard handles"));
	}
	fflush(stdout);
	fflush(stderr);
	input = io[IO_STANDARD_INPUT];
	tty = input >= 0 && !conGetMode(input, &saved);
	prev = -1;
	out = NULL;
	for (started = 0; started < count; started++) {
		rc = launch(&s[started], io, &prev,
		    started + 1 < count || capture);
		if (rc) {
			break;
		}
		if (!started && tty) {
			conSetForeground(input, s[0].pid);
		}
	}
	/* Drain before waiting. A child may write more than pipe capacity. */
	if (prev >= 0) {
		if (!rc && capture) {
			out = read_text(prev);
			if (out) {
				len = strlen(out->text);
				while (len && out->text[len - 1] == '\n') {
					out->text[--len] = 0;
				}
			}
		}
		dataClose(prev);
	}
	if (rc || sh.error) {
		for (i = 0; i < started; i++) {
			procKill(s[i].pid, 9);
		}
	}
	while (started) {
		pid = procWait(&status);
		if (pid < 0 && errno == EINTR) {
			continue;
		}
		if (pid <= 0) {
			fail("wait failed");
			break;
		}
		for (i = 0; i < count; i++) {
			if (s[i].pid == pid) {
				s[i].pid = 0;
				started--;
				if (i == count - 1) {
					rc = status;
				}
				break;
			}
		}
	}
	if (tty) {
		conSetForeground(input, procGetpid());
		conRestoreMode(input, &saved);
	}
	sh.status = rc;
	return (capture ? (out ? out : string("")) : number(rc));
}

Node *
execute(Node *pipeline, int capture)
{
	struct stage *s;
	Node *cmd, *result;
	int count, i;

	count = 0;
	for (cmd = pipeline->a; cmd; cmd = cmd->next) {
		if ((cmd->b && count) || (cmd->c && (cmd->next || capture))) {
			return (fail("conflicting redirections"));
		}
		count++;
	}
	if (!count || count > ARGS) {
		return (fail("invalid pipeline size"));
	}
	s = calloc(count, sizeof(*s));
	if (!s) {
		return (fail("out of memory"));
	}
	i = 0;
	for (cmd = pipeline->a; cmd; cmd = cmd->next) {
		if (prepare(&s[i++], cmd)) {
			break;
		}
	}
	result = cmd || sh.error || sh.exiting ? NULL :
	    dispatch(s, count, capture);
	free(s);
	return (result);
}
