/* !DEFINES!

$define %func left as function with args const char *s, size_t pos
$define %func right as function with args const char *s, size_t pos
$define %func encode as function with args uint32_t ch, char *out
$define %func remember as procedure with args const char *s
$define %func suggest as function with args const char *s
$define %func draw as procedure with args int input, const char *prompt,
	const char *s, size_t pos, const char *hint
$define %func printable as function with args const char *s
$define %type candidate_kind as completion suffix category
$define %type candidate as owned name and suffix category
$define %type completion as collected unique editor candidates
$define %func candidate_add as procedure with args struct completion *,
	const char *, int
$define %func function_candidate as procedure with args const char *, void *
$define %func complete as procedure with args char *s, size_t cap,
	size_t *cursor
$define %func edit_line as function with args char *s, size_t cap, int
	more

*/

/* !SPACE!

$space %internal left
$space %internal right
$space %internal encode
$space %internal remember
$space %internal suggest
$space %internal draw
$space %internal printable
$space %internal candidate_add, function_candidate, complete
$space %export edit_line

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

#define HISTORY 128
static char *history[HISTORY];
static int count;

static size_t
left(const char *s, size_t pos)
{
	if (pos) {
		do {
			pos--;
		} while (pos && (s[pos] & 0xc0) == 0x80);
	}
	return (pos);
}

static size_t
right(const char *s, size_t pos)
{
	if (s[pos]) {
		do {
			pos++;
		} while ((s[pos] & 0xc0) == 0x80);
	}
	return (pos);
}

static size_t
encode(uint32_t ch, char *out)
{
	size_t n, i;

	if (ch < 128) {
		out[0] = ch;
		return (1);
	}
	n = ch < 2048 ? 2 : ch < 65536 ? 3 : 4;
	for (i = n - 1; i; i--) {
		out[i] = 0x80 | (ch & 63);
		ch >>= 6;
	}
	out[0] = (n == 2 ? 0xc0 : n == 3 ? 0xe0 : 0xf0) | ch;
	return (n);
}

static void
remember(const char *s)
{
	char *copy;

	if (!*s || *s == ' ' || (count && SAME(s, history[0]))) {
		return;
	}
	copy = strdup(s);
	if (!copy) {
		return;
	}
	if (count == HISTORY) {
		free(history[--count]);
	}
	memmove(history + 1, history, count * sizeof(*history));
	history[0] = copy;
	count++;
}

static const char *
suggest(const char *s)
{
	size_t n;
	int i;

	n = strlen(s);
	for (i = 0; n && i < count; i++) {
		if (!strncmp(s, history[i], n) && history[i][n]) {
			return (history[i]);
		}
	}
	return (NULL);
}

static void
draw(int input, const char *prompt, const char *s, size_t pos,
    const char *hint)
{
	struct api_con_size size;
	size_t start, end, i, len, room, cursor, back;

	room = conGetSize(input, &size) == 0 ? size.cols : 80;
	if (strlen(prompt) + 4 >= room) {
		prompt = "> ";
	}
	room = room > strlen(prompt) + 1 ? room - strlen(prompt) - 1 : 1;
	start = pos;
	cursor = 0;
	while (start && cursor < room) {
		start = left(s, start);
		cursor++;
	}
	end = pos;
	back = 0;
	while (s[end] && back + cursor < room) {
		end = right(s, end);
		back++;
	}
	fputs("\r\033[2K\033[1m", stdout);
	fputs(sh.status ? "\033[38;2;243;139;168m" :
	    "\033[38;2;137;180;250m", stdout);
	fputs(prompt, stdout);
	fputs("\033[22m\033[39m", stdout);
	highlight(s, start, end);
	if (hint) {
		len = strlen(s);
		i = len;
		while (hint[i] && back + cursor < room) {
			i = right(hint, i);
			back++;
		}
		fputs("\033[2m\033[38;2;127;132;156m", stdout);
		fwrite(hint + len, 1, i - len, stdout);
		fputs("\033[22m\033[39m", stdout);
	}
	if (back) {
		printf("\033[%uD", (unsigned)back);
	}
	fflush(stdout);
}

static int
printable(const char *s)
{
	while (*s) {
		if ((unsigned char)*s < 32 || *s == 127) {
			return (0);
		}
		s++;
	}
	return (1);
}

enum candidate_kind {
	CANDIDATE_FILE, CANDIDATE_DIRECTORY, CANDIDATE_FUNCTION,
	CANDIDATE_BUILTIN
};

struct candidate {
	char *name;
	int kind;
};

struct completion {
	struct candidate *items;
	const char *base;
	size_t count, capacity, len;
	int failed;
};

static void
candidate_add(struct completion *c, const char *name, int kind)
{
	struct candidate *items;
	char *copy;
	size_t i, capacity;

	if (c->failed || strncmp(name, c->base, c->len) ||
	    !printable(name) || strlen(name) >= PATHLEN) {
		return;
	}
	for (i = 0; i < c->count; i++) {
		if (SAME(c->items[i].name, name)) {
			return;
		}
	}
	if (c->count == c->capacity) {
		capacity = c->capacity ? c->capacity * 2 : 32;
		if (capacity > SIZE_MAX / sizeof(*items)) {
			c->failed = 1;
			return;
		}
		items = realloc(c->items, capacity * sizeof(*items));
		if (!items) {
			c->failed = 1;
			return;
		}
		c->items = items;
		c->capacity = capacity;
	}
	copy = strdup(name);
	if (!copy) {
		c->failed = 1;
		return;
	}
	c->items[c->count].name = copy;
	c->items[c->count++].kind = kind;
}

static void
function_candidate(const char *name, void *context)
{
	candidate_add(context, name, CANDIDATE_FUNCTION);
}

static void
complete(char *s, size_t cap, size_t *cursor)
{
	struct api_dirent batch[32];
	struct completion c;
	char dir[PATHLEN], prefix[PATHLEN], extra[2 * PATHLEN + 2];
	const char *word, *path, *base, *name;
	size_t n, len, i, j, used, total, end;
	int offset, got, k, context, functions, saved_errno;

	saved_errno = errno;
	c = (struct completion){0};
	total = strlen(s);
	end = *cursor;
	if (end > total) {
		goto done;
	}
	word = s + end;
	while (word > s &&
	    !strchr(" \t;|&<>(){}[]=,+*%~#'\"", word[-1])) {
		word--;
	}
	context = completion_context(s, word - s, end);
	if (context == COMPLETE_NONE) {
		goto done;
	}
	/* Complete only a token ending at the cursor, preserving later text. */
	if (s[end] && !strchr(" \t;|&<>(){}[]=,+*%~#", s[end])) {
		goto done;
	}
	len = end - (size_t)(word - s);
	if (len >= sizeof(prefix)) {
		goto done;
	}
	memcpy(prefix, word, len);
	prefix[len] = 0;
	base = strrchr(prefix, '/');
	functions = !base && (context == COMPLETE_COMMAND ||
	    context == COMPLETE_EXPRESSION);
	base = base ? base + 1 : prefix;
	n = base - prefix;
	memcpy(dir, prefix, n);
	dir[n] = 0;
	c.base = base;
	c.len = strlen(base);
	if (functions) {
		visit_functions(function_candidate, &c);
		if (context == COMPLETE_COMMAND) {
			candidate_add(&c, "cd", CANDIDATE_FILE);
			candidate_add(&c, "exit", CANDIDATE_FILE);
		}
		for (i = 0; (name = builtin_name(i)); i++) {
			candidate_add(&c, name, CANDIDATE_BUILTIN);
		}
	}
	path = context == COMPLETE_COMMAND && !n ? getenv("PATH") : NULL;
	if (context == COMPLETE_COMMAND && !n && !path) {
		path = "/usr/bin";
	}
	if (context != COMPLETE_EXPRESSION) {
		while (!functions || next_path(&path, dir)) {
			offset = 0;
			while ((got = fsListdirAt(dir, offset,
			    batch, 32)) > 0) {
				for (k = 0; k < got; k++) {
					name = batch[k].name;
					if (*name == '.' && *base != '.') {
						continue;
					}
					candidate_add(&c, name, batch[k].type ==
					    API_FS_TYPE_DIR ?
				    CANDIDATE_DIRECTORY :
					    CANDIDATE_FILE);
				}
				offset += got;
			}
			if (!functions) {
				break;
			}
		}
	}
	if (!c.count || c.failed) {
		goto done;
	}
	strcpy(prefix, c.items[0].name);
	for (i = 1; i < c.count; i++) {
		j = c.len;
		while (prefix[j] && prefix[j] == c.items[i].name[j]) {
			j++;
		}
		while (j && (prefix[j] & 0xc0) == 0x80) {
			j--;
		}
		prefix[j] = 0;
	}
	used = 0;
	for (i = c.len; prefix[i]; i++) {
		if (strchr(" $;|&<>()*?\\'\"", prefix[i])) {
			extra[used++] = '\\';
		}
		extra[used++] = prefix[i];
	}
	if (c.count == 1) {
		if (c.items[0].kind == CANDIDATE_DIRECTORY) {
			extra[used++] = '/';
		} else if (context == COMPLETE_COMMAND) {
			if (c.items[0].kind == CANDIDATE_BUILTIN) {
				if (s[end] != '(') {
					extra[used++] = '(';
				}
			} else if (!s[end]) {
				extra[used++] = ' ';
			}
		}
	} else {
		for (i = 0; i < c.count; i++) {
			printf(i ? "  %s" : "\r\n%s", c.items[i].name);
		}
		fputs("\r\n", stdout);
	}
	if (total + used < cap) {
		memmove(s + end + used, s + end, total - end + 1);
		memcpy(s + end, extra, used);
		*cursor += used;
	}
 done:
	for (i = 0; i < c.count; i++) {
		free(c.items[i].name);
	}
	free(c.items);
	errno = saved_errno;
}

int
edit_line(char *s, size_t cap, int more)
{
	struct con_key_reader reader;
	struct api_con_mode saved;
	struct api_key_event ev;
	char prompt[PATHLEN + 32], cwd[PATHLEN], bytes[4];
	const char *hint;
	char *draft;
	size_t pos, len, n, end;
	int input, index, result, rc, i;
	uint32_t ch;

	input = ioGetStandard(IO_STANDARD_INPUT);
	draft = calloc(1, cap);
	if (!draft || conEnterRaw(input, &saved) < 0) {
		free(draft);
		return (-1);
	}
	if (more) {
		strcpy(prompt, "... ");
	} else {
		if (fsGetcwd(cwd, sizeof(cwd)) < 0 || !printable(cwd)) {
			strcpy(cwd, "?");
		}
		snprintf(prompt, sizeof(prompt), "%s%s > ",
		    sh.status ? "! " : "", cwd);
	}
	conKeyInit(&reader, input);
	index = result = -1;
	s[0] = 0;
	pos = 0;
	for (;;) {
		len = strlen(s);
		hint = pos == len ? suggest(s) : NULL;
		draw(input, prompt, s, pos, hint);
		rc = conReadKey(&reader, &ev, 0);
		if (rc < 0 && errno == EINTR) {
			continue;
		}
		if (rc <= 0) {
			break;
		}
		ch = ev.ch;
		if (ch == 3 || (ch == 4 && !len)) {
			result = ch == 3 ? -2 : -1;
			break;
		}
		if (ch == '\r' || ch == '\n') {
			result = len;
			break;
		}
		if (ch != 18 && ch != 16 && ch != 14 &&
		    ev.key != 0x52 && ev.key != 0x51) {
			index = -1;
		}
		if (ch == 18) {
			if (index < 0) {
				strcpy(draft, s);
			}
			for (i = index + 1; i < count; i++) {
				if (strstr(history[i], draft)) {
					index = i;
					strcpy(s, history[i]);
					pos = strlen(s);
					break;
				}
			}
		} else if (ev.key == 0x52 || ev.key == 0x51 ||
		    ch == 16 || ch == 14) {
			if (index < 0) {
				strcpy(draft, s);
			}
			if (ev.key == 0x52 || ch == 16) {
				index += index + 1 < count;
			} else if (index >= 0) {
				index--;
			}
			strcpy(s, index < 0 ? draft : history[index]);
			pos = strlen(s);
		} else if (ev.key == 0x50 || ch == 2) {
			pos = left(s, pos);
		} else if (ev.key == 0x4f || ch == 6) {
			if (hint) {
				strcpy(s, hint);
				pos = strlen(s);
			} else {
				pos = right(s, pos);
			}
		} else if (ev.key == 0x4a || ch == 1) {
			pos = 0;
		} else if (ev.key == 0x4d || ch == 5) {
			pos = len;
		} else if (ch == 11) {
			s[pos] = 0;
		} else if (ch == 12) {
			fputs("\033[2J\033[H", stdout);
		} else if (ch == 21 || ch == 8 || ch == 127 || ch == 23) {
			end = pos;
			pos = ch == 21 ? 0 : left(s, pos);
			while (ch == 23 && pos && s[pos - 1] != ' ') {
				pos = left(s, pos);
			}
			memmove(s + pos, s + end, len - end + 1);
		} else if (ev.key == 0x4c || ch == 4) {
			end = right(s, pos);
			memmove(s + pos, s + end, len - end + 1);
		} else if (ch == 9) {
			complete(s, cap, &pos);
		} else if (ch >= 32 && (ch < 127 || ch >= 160)) {
			n = encode(ch, bytes);
			if (len + n < cap) {
				memmove(s + pos + n, s + pos, len - pos + 1);
				memcpy(s + pos, bytes, n);
				pos += n;
			}
		}
	}
	draw(input, prompt, s, strlen(s), NULL);
	fputs(result == -2 ? "^C\r\n" : "\r\n", stdout);
	fflush(stdout);
	free(draft);
	if (conRestoreMode(input, &saved) < 0) {
		return (-1);
	}
	if (result > 0) {
		remember(s);
	}
	return (result);
}
