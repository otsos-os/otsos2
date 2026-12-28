/* !DEFINES!

$define %type syntax as editor scan and visible output range
$define %type shade as syntax color class
$define %func emit as procedure with args struct syntax *, size_t, int
$define %func scan as procedure with args struct syntax *, char, int
$define %func substitution as procedure with args struct syntax *
$define %func quoted_color as procedure with args struct syntax *, int
$define %func command_color as function with args const char *, size_t, int
$define %func highlight as procedure with args const char *, size_t, size_t
$define %func completion_context as function with args const char *,
	size_t, size_t

*/

/* !SPACE!

$space %internal emit, scan, substitution, quoted_color, command_color
$space %export highlight, completion_context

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

enum shade {
	PLAIN, PROGRAM, INVALID, KEYWORD, QUOTED, VARIABLE, ROUTINE,
	NUMERIC, OPERATOR, OPTION, COMMENT
};

struct syntax {
	const char *s;
	size_t pos, begin, end, target;
	int color, depth, paint, context;
};

/* These colors belong only to editor output. They never enter argv. */
static void
emit(struct syntax *h, size_t end, int color)
{
	static const char *palette[] = {
		"\033[39m", "\033[38;2;166;227;161m", "\033[38;2;243;139;168m",
		"\033[38;2;203;166;247m", "\033[38;2;249;226;175m",
		"\033[38;2;245;194;231m", "\033[38;2;137;220;235m",
		"\033[38;2;250;179;135m", "\033[38;2;148;226;213m",
		"\033[38;2;137;180;250m", "\033[38;2;127;132;156m"
	};
	size_t first, last;

	first = h->pos > h->begin ? h->pos : h->begin;
	last = end < h->end ? end : h->end;
	if (h->paint && first < last) {
		if (h->color != color) {
			fputs(palette[color], stdout);
			h->color = color;
		}
		fwrite(h->s + first, 1, last - first, stdout);
	}
	h->pos = end;
}

static void scan(struct syntax *h, char close, int expression);

static void
substitution(struct syntax *h)
{
	size_t end;
	char close;

	end = h->pos + 1;
	if (h->s[end] == '(' || h->s[end] == '{') {
		close = h->s[end] == '(' ? ')' : '}';
		emit(h, end + 1, VARIABLE);
		scan(h, close, close == '}');
		return;
	}
	if (h->s[end] == '?') {
		end++;
	} else {
		while (identifier((unsigned char)h->s[end]) ||
		    (h->s[end] >= '0' && h->s[end] <= '9')) {
			end++;
		}
	}
	emit(h, end, VARIABLE);
}

static void
quoted_color(struct syntax *h, int expand)
{
	size_t start, end;
	char quote;

	start = h->pos;
	quote = h->s[h->pos];
	emit(h, h->pos + 1, QUOTED);
	while (h->s[h->pos] && h->pos < h->end) {
		end = h->pos;
		if (h->s[end] == quote) {
			emit(h, end + 1, QUOTED);
			if (h->target >= start && h->target < h->pos) {
				h->context = COMPLETE_NONE;
			}
			return;
		}
		if (expand && quote == '"' && h->s[end] == '$') {
			substitution(h);
			continue;
		}
		if (quote == '"' && h->s[end] == '\\') {
			end++;
			if (h->s[end] == 'x') {
				end++;
				if (h->s[end] && h->s[end] != quote) {
					end++;
				}
				if (h->s[end] && h->s[end] != quote) {
					end++;
				}
			} else if (h->s[end]) {
				end++;
			}
			emit(h, end, OPERATOR);
			continue;
		}
		do {
			end++;
		} while (h->s[end] && h->s[end] != quote &&
		    (quote != '"' || (h->s[end] != '\\' &&
		    (!expand || h->s[end] != '$'))));
		emit(h, end, QUOTED);
	}
	if (h->target >= start && h->target <= h->pos) {
		h->context = COMPLETE_NONE;
	}
}

static int
command_color(const char *s, size_t len, int dynamic)
{
	char name[PATHLEN], path[PATHLEN];

	if (dynamic || memchr(s, '*', len) || memchr(s, '?', len)) {
		return (PROGRAM);
	}
	if (len >= sizeof(name)) {
		return (INVALID);
	}
	memcpy(name, s, len);
	name[len] = 0;
	if (SAME(name, "cd") || SAME(name, "exit") ||
	    function_defined(name) || command_path(name, path)) {
		return (PROGRAM);
	}
	return (INVALID);
}

/* Tolerate unfinished input without running or modifying the interpreter. */
static void
scan(struct syntax *h, char close, int expression)
{
	char token[PATHLEN];
	size_t start, end, next, len;
	int command, redirect, color, declaration;
	char ch;

	if (h->depth >= DEPTH) {
		while (h->s[h->pos] && h->pos < h->end) {
			emit(h, h->pos + 1, PLAIN);
		}
		return;
	}
	h->depth++;
	command = !expression;
	redirect = declaration = 0;
	while (h->s[h->pos] && h->pos < h->end) {
		start = h->pos;
		ch = h->s[start];
		if (close && ch == close) {
			emit(h, start + 1, OPERATOR);
			break;
		}
		if (ch == ' ' || ch == '\t' || ch == '\r') {
			emit(h, start + 1, PLAIN);
			continue;
		}
		if (ch == '\n' || ch == ';' || ch == '|' || ch == '&') {
			end = start + 1;
			if ((ch == '|' || ch == '&') && h->s[end] == ch) {
				end++;
			}
			emit(h, end, OPERATOR);
			command = 1;
			expression = redirect = declaration = 0;
			continue;
		}
		if (command && (ch == '#' || (ch == '-' &&
		    h->s[start + 1] == '-'))) {
			end = start;
			while (h->s[end] && h->s[end] != '\n') {
				end++;
			}
			if (h->target >= start && h->target <= end) {
				h->context = COMPLETE_NONE;
			}
			emit(h, end, COMMENT);
			continue;
		}
		if (ch == '$') {
			substitution(h);
		} else if (ch == '\'' || ch == '"') {
			quoted_color(h, !expression);
		} else if (ch == '\\') {
			end = start + 1;
			emit(h, end + !!h->s[end], OPERATOR);
		} else if (ch == '<' || ch == '>') {
			end = start + 1;
			if (h->s[end] == '=' || h->s[end] == ch) {
				end++;
			}
			emit(h, end, OPERATOR);
			redirect = !expression;
			continue;
		} else if (expression &&
		    (ch == '(' || ch == '[' || ch == '{')) {
			emit(h, start + 1, OPERATOR);
			scan(h, ch == '(' ? ')' : ch == '[' ? ']' : '}', 1);
		} else if (strchr("(){}[]=,+*/%~#", ch) ||
		    (expression && (ch == '-' || ch == '.'))) {
			emit(h, start + 1, OPERATOR);
			if (ch == '=') {
				expression = 1;
			}
		} else {
			end = start;
			while (h->s[end] &&
			    !strchr(" \t\r\n;|&<>$'\"\\(){}[]=,", h->s[end]) &&
			    (!expression ||
			    !strchr("+-*/%~#.", h->s[end]))) {
				end++;
			}
			/* Advance even for unrecognized punctuation. */
			if (end == start) {
				end++;
			}
			if (h->target >= start && h->target < end) {
				h->context = redirect ? COMPLETE_PATH :
				    expression ? (declaration ? COMPLETE_NONE :
				    COMPLETE_EXPRESSION) : command ?
				    COMPLETE_COMMAND : COMPLETE_PATH;
			}
			len = end - start;
			if (len >= sizeof(token)) {
				len = sizeof(token) - 1;
			}
			memcpy(token, h->s + start, len);
			token[len] = 0;
			next = end;
			while (h->s[next] == ' ' || h->s[next] == '\t') {
				next++;
			}
			color = PLAIN;
			if ((command || expression) && (SAME(token, "then") ||
			    SAME(token, "do") || SAME(token, "else") ||
			    SAME(token, "end"))) {
				emit(h, end, KEYWORD);
				command = 1;
				expression = declaration = 0;
				continue;
			}
			if (command && (SAME(token, "if") ||
			    SAME(token, "elseif") ||
			    SAME(token, "for") || SAME(token, "while") ||
			    SAME(token, "return") || SAME(token, "local") ||
			    SAME(token, "function") || SAME(token, "break"))) {
				declaration = SAME(token, "function");
				expression = 1;
				color = KEYWORD;
			} else if (expression) {
				color = declaration || h->s[next] == '(' ?
				    ROUTINE : VARIABLE;
				if (SAME(token, "nil") || SAME(token, "true") ||
				    SAME(token, "false") ||
				    SAME(token, "and") ||
				    SAME(token, "or") || SAME(token, "not") ||
				    SAME(token, "in")) {
					color = KEYWORD;
				} else if (ch >= '0' && ch <= '9') {
					color = NUMERIC;
				}
				declaration = 0;
			} else if (command && !redirect) {
				if (h->s[next] == '=') {
					color = VARIABLE;
					expression = 1;
				} else if (h->s[next] == '(') {
					color = ROUTINE;
					expression = 1;
				} else {
					color = command_color(h->s + start,
					    end - start, h->s[end] &&
					    strchr("$'\"\\*?", h->s[end]));
				}
			} else if (ch == '-') {
				color = OPTION;
			}
			emit(h, end, color);
		}
		if (!redirect) {
			command = 0;
		}
		redirect = 0;
	}
	if (h->context < 0 && h->pos == h->target) {
		h->context = redirect ? COMPLETE_PATH :
		    expression ? (declaration ? COMPLETE_NONE :
		    COMPLETE_EXPRESSION) : command ?
		    COMPLETE_COMMAND : COMPLETE_PATH;
	}
	h->depth--;
}

void
highlight(const char *s, size_t start, size_t end)
{
	struct syntax h;
	int saved_errno;

	saved_errno = errno;
	h = (struct syntax){ .s = s, .begin = start, .end = end,
	    .color = -1, .paint = 1 };
	scan(&h, 0, 0);
	fputs("\033[39m", stdout);
	errno = saved_errno;
}

/* Share lexical context with colors, without parsing or running input. */
int
completion_context(const char *s, size_t start, size_t end)
{
	struct syntax h;

	h = (struct syntax){ .s = s, .end = end, .target = start,
	    .context = -1 };
	scan(&h, 0, 0);
	return (h.context < 0 ? COMPLETE_NONE : h.context);
}
