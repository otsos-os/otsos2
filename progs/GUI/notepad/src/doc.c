/* !DEFINES!

$define %func np_doc_init as function with args np_doc *, size_t
$define %func np_doc_free as procedure with args np_doc *
$define %func np_doc_set as procedure with args np_doc *, const char *, size_t
$define %func np_doc_insert as procedure with args np_doc *, const char *, size_t
$define %func np_doc_erase as procedure with args np_doc *, size_t, size_t
$define %func np_doc_replace_sel as procedure with args np_doc *, const char *, size_t
$define %func np_doc_undo as function with args np_doc *
$define %func np_doc_redo as function with args np_doc *
$define %func np_doc_can_undo as function with args const np_doc *
$define %func np_doc_can_redo as function with args const np_doc *
$define %func np_doc_select_all as procedure with args np_doc *
$define %func np_doc_selected as function with args const np_doc *, size_t *, size_t *
$define %func np_doc_sel_drop as procedure with args np_doc *
$define %func np_doc_move as procedure with args np_doc *, size_t, int
$define %func np_doc_move_word as procedure with args np_doc *, int
$define %func np_doc_move_line as procedure with args np_doc *, int, int
$define %func np_doc_move_doc as procedure with args np_doc *, int
$define %func np_doc_line_col as procedure with args const np_doc *, size_t, int32_t *, int32_t *
$define %func np_doc_lines as function with args const np_doc *

*/

/* !SPACE!

$space %internal np_raw_insert, np_raw_erase, np_edit_release
$space %internal np_mem_last
$space %internal np_edit_push, np_edit_pop, np_edit_clear
$space %internal np_edit_append, np_edit_can_coalesce, np_byte_class
$space %export np_doc_init, np_doc_free, np_doc_set, np_doc_insert
$space %export np_doc_erase, np_doc_replace_sel, np_doc_undo, np_doc_redo
$space %export np_doc_can_undo, np_doc_can_redo, np_doc_select_all
$space %export np_doc_selected, np_doc_sel_drop, np_doc_move
$space %export np_doc_move_word, np_doc_move_line, np_doc_move_doc
$space %export np_doc_line_col, np_doc_lines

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
 * 3. Neither the name of the otsos team nor the names of its contributors may
 *    be used to endorse or promote products derived from this software without
 *    specific prior written permission.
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

/*
 * The document: one fixed buffer, a caret, a selection and an undo history.
 *
 * Every mutation goes through np_raw_insert()/np_raw_erase(), and every one of
 * them is recorded, so undo and redo are the same two primitives run in the
 * opposite order.  There is no second "apply forward" path that could drift
 * from the "apply inverse" one.
 *
 * The buffer is sized once.  An edit therefore cannot fail halfway through
 * for want of memory, which is why the cap is a cap and not a growth policy.
 */

#include "notepad.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static void
np_edit_release(np_edit_t *e)
{
	free(e->removed);
	free(e->added);
	memset(e, 0, sizeof(*e));
}

static void
np_edit_clear(np_edit_t *stack, int *top)
{
	int	i;

	for (i = 0; i < *top; i++) {
		np_edit_release(&stack[i]);
	}
	*top = 0;
}

/*
 * Records one edit, dropping the oldest when the history is full.  The redo
 * branch dies here: any new edit makes the undone work unreachable, which is
 * what every editor does and what keeps the two stacks consistent.
 */
static void
np_edit_push(np_doc_t *doc, size_t off, const char *removed,
    size_t removed_len, const char *added, size_t added_len)
{
	np_edit_t	*e;

	np_edit_clear(doc->redo, &doc->redo_top);
	if (doc->undo_top >= NP_UNDO_MAX) {
		np_edit_release(&doc->undo[0]);
		memmove(&doc->undo[0], &doc->undo[1],
		    sizeof(doc->undo[0]) * (NP_UNDO_MAX - 1));
		doc->undo_top = NP_UNDO_MAX - 1;
	}
	e = &doc->undo[doc->undo_top];
	memset(e, 0, sizeof(*e));
	e->off = off;
	if (removed_len != 0) {
		e->removed = malloc(removed_len);
		if (e->removed == NULL) {
			return;
		}
		memcpy(e->removed, removed, removed_len);
		e->removed_len = removed_len;
	}
	if (added_len != 0) {
		e->added = malloc(added_len);
		if (e->added == NULL) {
			free(e->removed);
			memset(e, 0, sizeof(*e));
			return;
		}
		memcpy(e->added, added, added_len);
		e->added_len = added_len;
	}
	doc->undo_top++;
}

/*
 * The last record is a plain insert that ends where this character starts, so
 * the character joins it.  That is what turns a typed word into a single undo
 * step without a timer: the run ends the moment anything but typing happens.
 */
static int
np_edit_can_coalesce(const np_doc_t *doc, size_t off, size_t len)
{
	const np_edit_t	*e;

	if (!doc->typing || doc->undo_top == 0 || len != 1) {
		return (0);
	}
	e = &doc->undo[doc->undo_top - 1];
	return (e->removed_len == 0 && e->added != NULL &&
	    e->off + e->added_len == off);
}

static int
np_edit_append(np_doc_t *doc, const char *bytes, size_t len)
{
	np_edit_t	*e;
	char		*grown;

	e = &doc->undo[doc->undo_top - 1];
	grown = realloc(e->added, e->added_len + len);
	if (grown == NULL) {
		return (-1);
	}
	memcpy(grown + e->added_len, bytes, len);
	e->added = grown;
	e->added_len += len;
	return (0);
}

static void
np_edit_pop(np_edit_t *stack, int *top, np_edit_t *out)
{
	(*top)--;
	*out = stack[*top];
	memset(&stack[*top], 0, sizeof(*out));
}

static void
np_raw_insert(np_doc_t *doc, size_t off, const char *bytes, size_t len)
{
	memmove(doc->text + off + len, doc->text + off, doc->len - off + 1);
	memcpy(doc->text + off, bytes, len);
	doc->len += len;
}

static void
np_raw_erase(np_doc_t *doc, size_t off, size_t len)
{
	memmove(doc->text + off, doc->text + off + len,
	    doc->len - off - len + 1);
	doc->len -= len;
}

int
np_doc_init(np_doc_t *doc, size_t cap)
{
	memset(doc, 0, sizeof(*doc));
	doc->text = malloc(cap + 1);
	doc->undo = calloc(NP_UNDO_MAX, sizeof(doc->undo[0]));
	doc->redo = calloc(NP_UNDO_MAX, sizeof(doc->redo[0]));
	if (doc->text == NULL || doc->undo == NULL || doc->redo == NULL) {
		np_doc_free(doc);
		return (-1);
	}
	doc->cap = cap;
	doc->text[0] = '\0';
	return (0);
}

void
np_doc_free(np_doc_t *doc)
{
	if (doc == NULL) {
		return;
	}
	np_edit_clear(doc->undo, &doc->undo_top);
	np_edit_clear(doc->redo, &doc->redo_top);
	free(doc->undo);
	free(doc->redo);
	free(doc->text);
	memset(doc, 0, sizeof(*doc));
}

void
np_doc_set(np_doc_t *doc, const char *text, size_t len)
{
	if (len > doc->cap) {
		len = doc->cap;
	}
	/*
	 * Loading reads straight into the document buffer, so the source and the
	 * destination are the same pointer in that path; copying it onto itself
	 * is pointless and memcpy() does not allow the overlap anyway.
	 */
	if (text != NULL && len != 0 && text != doc->text) {
		memcpy(doc->text, text, len);
	}
	doc->text[len] = '\0';
	doc->len = len;
	doc->caret = 0;
	doc->anchor = 0;
	doc->selected = 0;
	doc->modified = 0;
	doc->typing = 0;
	np_edit_clear(doc->undo, &doc->undo_top);
	np_edit_clear(doc->redo, &doc->redo_top);
}

void
np_doc_sel_drop(np_doc_t *doc)
{
	doc->anchor = doc->caret;
	doc->selected = 0;
}

int
np_doc_selected(const np_doc_t *doc, size_t *start, size_t *end)
{
	size_t	a, b;

	if (!doc->selected || doc->anchor == doc->caret) {
		return (0);
	}
	a = doc->anchor < doc->caret ? doc->anchor : doc->caret;
	b = doc->anchor < doc->caret ? doc->caret : doc->anchor;
	if (start != NULL) {
		*start = a;
	}
	if (end != NULL) {
		*end = b;
	}
	return (1);
}

void
np_doc_select_all(np_doc_t *doc)
{
	doc->anchor = 0;
	doc->caret = doc->len;
	doc->selected = doc->len != 0;
	doc->typing = 0;
}

void
np_doc_insert(np_doc_t *doc, const char *bytes, size_t len)
{
	if (len == 0) {
		return;
	}
	if (doc->len + len > doc->cap) {
		return;
	}
	if (np_edit_can_coalesce(doc, doc->caret, len) &&
	    np_edit_append(doc, bytes, len) == 0) {
		np_raw_insert(doc, doc->caret, bytes, len);
		doc->caret += len;
		doc->anchor = doc->caret;
		doc->selected = 0;
		doc->modified = 1;
		return;
	}
	np_edit_push(doc, doc->caret, NULL, 0, bytes, len);
	np_raw_insert(doc, doc->caret, bytes, len);
	doc->caret += len;
	doc->anchor = doc->caret;
	doc->selected = 0;
	doc->modified = 1;
}

void
np_doc_erase(np_doc_t *doc, size_t off, size_t len)
{
	char	*removed;

	if (len == 0 || off + len > doc->len) {
		return;
	}
	removed = malloc(len);
	if (removed == NULL) {
		return;
	}
	memcpy(removed, doc->text + off, len);
	np_edit_push(doc, off, removed, len, NULL, 0);
	free(removed);
	np_raw_erase(doc, off, len);
	if (doc->caret > off) {
		doc->caret = doc->caret > off + len ? doc->caret - len : off;
	}
	doc->anchor = doc->caret;
	doc->selected = 0;
	doc->modified = 1;
	doc->typing = 0;
}

/*
 * Typing over a selection: the removal and the insertion are one record, so a
 * single undo brings the replaced text back.
 */
void
np_doc_replace_sel(np_doc_t *doc, const char *bytes, size_t len)
{
	size_t	a, b;

	if (!np_doc_selected(doc, &a, &b)) {
		np_doc_insert(doc, bytes, len);
		return;
	}
	if (doc->len - (b - a) + len > doc->cap) {
		return;
	}
	{
		char	*removed;

		removed = malloc(b - a);
		if (removed == NULL) {
			return;
		}
		memcpy(removed, doc->text + a, b - a);
		np_edit_push(doc, a, removed, b - a, bytes, len);
		free(removed);
	}
	np_raw_erase(doc, a, b - a);
	if (len != 0) {
		np_raw_insert(doc, a, bytes, len);
	}
	doc->caret = a + len;
	doc->anchor = doc->caret;
	doc->selected = 0;
	doc->modified = 1;
	doc->typing = 0;
}

int
np_doc_undo(np_doc_t *doc)
{
	np_edit_t	e;

	if (doc->undo_top == 0) {
		return (-1);
	}
	np_edit_pop(doc->undo, &doc->undo_top, &e);
	if (e.added_len != 0) {
		np_raw_erase(doc, e.off, e.added_len);
	}
	if (e.removed_len != 0) {
		np_raw_insert(doc, e.off, e.removed, e.removed_len);
	}
	doc->caret = e.off + e.removed_len;
	if (doc->caret > doc->len) {
		doc->caret = doc->len;
	}
	doc->anchor = doc->caret;
	doc->selected = 0;
	doc->modified = 1;
	doc->typing = 0;
	if (doc->redo_top < NP_UNDO_MAX) {
		doc->redo[doc->redo_top++] = e;
	} else {
		np_edit_release(&e);
	}
	return (0);
}

int
np_doc_redo(np_doc_t *doc)
{
	np_edit_t	e;

	if (doc->redo_top == 0) {
		return (-1);
	}
	np_edit_pop(doc->redo, &doc->redo_top, &e);
	if (e.removed_len != 0) {
		np_raw_erase(doc, e.off, e.removed_len);
	}
	if (e.added_len != 0) {
		np_raw_insert(doc, e.off, e.added, e.added_len);
	}
	doc->caret = e.off + e.added_len;
	if (doc->caret > doc->len) {
		doc->caret = doc->len;
	}
	doc->anchor = doc->caret;
	doc->selected = 0;
	doc->modified = 1;
	doc->typing = 0;
	if (doc->undo_top < NP_UNDO_MAX) {
		doc->undo[doc->undo_top++] = e;
	} else {
		np_edit_release(&e);
	}
	return (0);
}

int
np_doc_can_undo(const np_doc_t *doc)
{
	return (doc->undo_top > 0);
}

int
np_doc_can_redo(const np_doc_t *doc)
{
	return (doc->redo_top > 0);
}

void
np_doc_move(np_doc_t *doc, size_t off, int extend)
{
	if (off > doc->len) {
		off = doc->len;
	}
	doc->caret = off;
	if (!extend) {
		doc->anchor = off;
		doc->selected = 0;
	} else if (doc->anchor != off) {
		doc->selected = 1;
	} else {
		doc->selected = 0;
	}
	doc->typing = 0;
}

/* Last occurrence of c in the first len bytes, or NULL. */
static char *
np_mem_last(const char *text, char c, size_t len)
{
	const char	*p;

	p = text + len;
	while (p > text) {
		p--;
		if (*p == c) {
			return ((char *)p);
		}
	}
	return (NULL);
}

static int
np_byte_class(const char *text, size_t off)
{
	unsigned char	c;

	if (off == 0) {
		return (0);
	}
	c = (unsigned char)text[off - 1];
	if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
		return (1);
	}
	return ((isalnum(c) != 0) ? 2 : 3);
}

void
np_doc_move_word(np_doc_t *doc, int dir)
{
	size_t	off, len;
	int	from;

	len = doc->len;
	off = doc->caret;
	from = np_byte_class(doc->text, off);
	if (dir < 0) {
		while (off > 0 && np_byte_class(doc->text, off) == from) {
			off = libgUtf8Prev(doc->text, off);
		}
		while (off > 0 && np_byte_class(doc->text, off) == 1) {
			off = libgUtf8Prev(doc->text, off);
		}
	} else {
		while (off < len && np_byte_class(doc->text, off) == from) {
			size_t	step = libgUtf8Decode(doc->text + off, NULL);
			off += step != 0 ? step : 1;
		}
		while (off < len && np_byte_class(doc->text, off) == 1) {
			size_t	step = libgUtf8Decode(doc->text + off, NULL);
			off += step != 0 ? step : 1;
		}
	}
	np_doc_move(doc, off, 0);
}

/*
 * Home goes to the first column, End past the last one, and a second press at
 * either end goes to the neighbouring line, which is what makes Home/End
 * usable for jumping between lines without reaching for the arrows.
 */
void
np_doc_move_line(np_doc_t *doc, int dir, int extend)
{
	size_t	off, line_start, line_end;
	char	*nl;

	off = doc->caret;
	if (dir < 0) {
		nl = np_mem_last(doc->text, '\n', off);
		line_start = nl != NULL ? (size_t)(nl - doc->text) + 1 : 0;
		if (!extend && off == line_start && line_start > 0) {
			nl = np_mem_last(doc->text, '\n', line_start - 1);
			line_start = nl != NULL ?
			    (size_t)(nl - doc->text) + 1 : 0;
		}
		np_doc_move(doc, line_start, extend);
		return;
	}
	nl = memchr(doc->text + off, '\n', doc->len - off);
	line_end = nl != NULL ? (size_t)(nl - doc->text) : doc->len;
	if (!extend && off == line_end && line_end < doc->len) {
		nl = memchr(doc->text + line_end + 1, '\n',
		    doc->len - line_end - 1);
		line_end = nl != NULL ? (size_t)(nl - doc->text) : doc->len;
	}
	np_doc_move(doc, line_end, extend);
}

void
np_doc_move_doc(np_doc_t *doc, int dir)
{
	np_doc_move(doc, dir < 0 ? 0 : doc->len, 0);
}

void
np_doc_line_col(const np_doc_t *doc, size_t off, int32_t *line, int32_t *col)
{
	size_t	i, start, pos;
	int32_t	n, c;

	if (off > doc->len) {
		off = doc->len;
	}
	n = 0;
	start = 0;
	for (i = 0; i < off; i++) {
		if (doc->text[i] == '\n') {
			n++;
			start = i + 1;
		}
	}
	c = 0;
	pos = start;
	while (pos < off) {
		size_t	step;

		step = libgUtf8Decode(doc->text + pos, NULL);
		pos += step != 0 ? step : 1;
		c++;
	}
	if (line != NULL) {
		*line = n;
	}
	if (col != NULL) {
		*col = c;
	}
}

int32_t
np_doc_lines(const np_doc_t *doc)
{
	size_t	i;
	int32_t	n;

	n = 1;
	for (i = 0; i < doc->len; i++) {
		if (doc->text[i] == '\n') {
			n++;
		}
	}
	return (n);
}
