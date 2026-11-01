/* !DEFINES!

$define %func np_view_draw as procedure with args np_app *
$define %func np_view_clamp as procedure with args np_app *
$define %func np_view_caret_visible as procedure with args np_app *
$define %func np_view_scrollbar_rect as procedure with args const np_app *, libg_rect_t *
$define %func np_view_thumb_rect as procedure with args const np_app *, libg_rect_t *

*/

/* !SPACE!

$space %internal np_text_x, np_text_y, np_line_number
$space %internal np_draw_piece, np_draw_run, np_draw_gutter
$space %internal np_draw_selection, np_draw_caret, np_draw_scrollbar
$space %export np_view_draw, np_view_clamp, np_view_caret_visible
$space %export np_view_scrollbar_rect, np_view_thumb_rect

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
 * Painting the document viewport.
 *
 * Everything here works in the row index the layout built, never in document
 * offsets, so a wrapped row costs the same as an unwrapped one and a click, a
 * caret and a selection all agree on where a byte sits on screen.
 *
 * Only the rows the viewport touches are drawn, and the run of text inside a
 * row is drawn in scratch-sized pieces because the document is one buffer and
 * a row in the middle of it is not a string.
 */

#include "notepad.h"

#include <stdio.h>
#include <string.h>

/* x of the text origin inside the canvas, already scrolled. */
static int32_t
np_text_x(const np_app_t *app, const libg_rect_t *box)
{
	return (box->x + app->lay.gutter + NP_TEXT_PAD - app->scroll_x);
}

/* Top of the glyph box of a row, already scrolled. */
static int32_t
np_text_y(const np_app_t *app, const libg_rect_t *box, int32_t row)
{
	return (box->y + NP_PAPER_PAD - app->scroll_y +
	    row * app->lay.line_h);
}

/* 1-based number of the line a byte offset sits on. */
static int32_t
np_line_number(const np_doc_t *doc, size_t off)
{
	size_t	i;
	int32_t	n;

	if (off > doc->len) {
		off = doc->len;
	}
	n = 1;
	for (i = 0; i < off; i++) {
		if (doc->text[i] == '\n') {
			n++;
		}
	}
	return (n);
}

/*
 * Draws len bytes in scratch-sized pieces, advancing by what each piece
 * measured.  A piece never ends inside a character: the renderer would draw a
 * replacement box for the half it was handed.
 */
static void
np_draw_piece(libg_context_t *ctx, int32_t x, int32_t y, const char *text,
    size_t len, int32_t font_px, uint32_t color)
{
	char	scratch[NP_SCRATCH];
	size_t	i, take;
	int32_t	w, h;

	i = 0;
	while (i < len) {
		take = len - i;
		if (take > sizeof(scratch) - 1) {
			take = sizeof(scratch) - 1;
		}
		while (take > 1 && (text[i + take] & 0xC0u) == 0x80u) {
			take--;
		}
		memcpy(scratch, text + i, take);
		scratch[take] = '\0';
		libgTextPx(ctx, x, y, scratch, color, font_px);
		w = 0;
		h = 0;
		libgMeasureText(ctx, scratch, font_px, &w, &h);
		x += w;
		i += take;
	}
}

static void
np_draw_run(np_app_t *app, const libg_rect_t *box, int32_t row, int32_t y)
{
	const np_row_t	*rt;

	rt = &app->lay.rows[row];
	if (rt->len <= 0) {
		return;
	}
	np_draw_piece(app->ui, np_text_x(app, box), y,
	    app->doc.text + rt->off, (size_t)rt->len, app->lay.font_px,
	    NP_COLOR_TEXT);
}

/*
 * One line number, right-aligned in the gutter.  The caller owns the counter:
 * counting newlines from the document start for every visible row would make
 * painting quadratic in the file size.
 */
static void
np_draw_gutter(np_app_t *app, const libg_rect_t *box, int32_t number,
    int32_t y)
{
	char	label[16];
	int32_t	w, h, x;

	snprintf(label, sizeof(label), "%d", (int)number);
	w = 0;
	h = 0;
	libgMeasureText(app->ui, label, app->font_px, &w, &h);
	x = box->x + app->lay.gutter - NP_GUTTER_PAD - w;
	libgTextPx(app->ui, x, y, label, NP_COLOR_GUTTER_TEXT, app->font_px);
}

static void
np_draw_selection(np_app_t *app, const libg_rect_t *box, int32_t row,
    int32_t y)
{
	const np_row_t	*rt;
	size_t		a, b, from, to;
	int32_t		x1, x2;

	if (!np_doc_selected(&app->doc, &a, &b)) {
		return;
	}
	rt = &app->lay.rows[row];
	from = a > rt->off ? a : rt->off;
	to = b < rt->off + (size_t)rt->len ? b : rt->off + (size_t)rt->len;
	if (from >= to) {
		return;
	}
	x1 = np_layout_row_x(app, row, from);
	x2 = np_layout_row_x(app, row, to);
	libgFillRect(app->ui, (libg_rect_t){ np_text_x(app, box) + x1, y,
	    x2 - x1, app->lay.line_h }, NP_COLOR_SEL);
}

static void
np_draw_caret(np_app_t *app, const libg_rect_t *box)
{
	int32_t	row, x, y;

	if (!app->caret_on || app->focus != NP_FOCUS_EDITOR) {
		return;
	}
	row = np_layout_row_of(&app->lay, app->doc.caret);
	y = np_text_y(app, box, row);
	if (y + app->cap_h < box->y || y > box->y + box->height) {
		return;
	}
	x = np_text_x(app, box) +
	    np_layout_row_x(app, row, app->doc.caret);
	libgFillRect(app->ui, (libg_rect_t){ x, y, 2, app->cap_h },
	    NP_COLOR_CARET);
}

void
np_view_scrollbar_rect(const np_app_t *app, libg_rect_t *out)
{
	libg_rect_t	box;

	memset(out, 0, sizeof(*out));
	if (app->canvas == NULL) {
		return;
	}
	box = libgElemBounds(app->canvas);
	out->x = box.x + box.width - NP_SCROLLBAR_W;
	out->y = box.y;
	out->width = NP_SCROLLBAR_W;
	out->height = box.height;
}

void
np_view_thumb_rect(const np_app_t *app, libg_rect_t *out)
{
	libg_rect_t	bar, box;
	int32_t		content_h, travel, thumb_h, span;

	np_view_scrollbar_rect(app, &bar);
	*out = bar;
	box = libgElemBounds(app->canvas);
	content_h = app->lay.nrows * app->lay.line_h + 2 * NP_PAPER_PAD;
	if (content_h <= box.height || content_h <= 0) {
		return;
	}
	span = box.height;
	thumb_h = (int32_t)(((int64_t)span * span) / content_h);
	if (thumb_h < 24) {
		thumb_h = 24;
	}
	if (thumb_h > span) {
		thumb_h = span;
	}
	travel = span - thumb_h;
	out->y = bar.y + (int32_t)(((int64_t)app->scroll_y * travel) /
	    (content_h - span));
	out->height = thumb_h;
}

static void
np_draw_scrollbar(np_app_t *app, const libg_rect_t *box)
{
	libg_rect_t	bar, thumb;
	int32_t		content_h;

	if (app->lay.nrows <= 0) {
		return;
	}
	content_h = app->lay.nrows * app->lay.line_h + 2 * NP_PAPER_PAD;
	if (content_h <= box->height) {
		return;
	}
	np_view_scrollbar_rect(app, &bar);
	np_view_thumb_rect(app, &thumb);
	libgFillRect(app->ui, bar, NP_COLOR_SCROLL);
	libgFillRect(app->ui, thumb, NP_COLOR_SCROLL_THUMB);
}

void
np_view_clamp(np_app_t *app)
{
	libg_rect_t	box;
	int32_t		content_h, content_w, max_x, max_y;

	if (app->canvas == NULL) {
		return;
	}
	box = libgElemBounds(app->canvas);
	content_h = app->lay.nrows * app->lay.line_h + 2 * NP_PAPER_PAD;
	content_w = app->lay.width + app->lay.gutter + 2 * NP_TEXT_PAD;
	max_y = content_h - box.height;
	max_x = content_w - box.width;
	if (max_y < 0) {
		max_y = 0;
	}
	if (max_x < 0) {
		max_x = 0;
	}
	if (app->scroll_y > max_y) {
		app->scroll_y = max_y;
	}
	if (app->scroll_y < 0) {
		app->scroll_y = 0;
	}
	if (app->scroll_x > max_x) {
		app->scroll_x = max_x;
	}
	if (app->scroll_x < 0) {
		app->scroll_x = 0;
	}
}

void
np_view_caret_visible(np_app_t *app)
{
	libg_rect_t	box;
	int32_t		row, y, x, bottom;

	if (app->canvas == NULL || app->lay.nrows <= 0) {
		return;
	}
	box = libgElemBounds(app->canvas);
	row = np_layout_row_of(&app->lay, app->doc.caret);
	y = NP_PAPER_PAD + row * app->lay.line_h;
	if (y < app->scroll_y) {
		app->scroll_y = y;
	}
	bottom = y + app->lay.line_h;
	if (bottom > app->scroll_y + box.height) {
		app->scroll_y = bottom - box.height;
	}
	x = np_layout_row_x(app, row, app->doc.caret);
	if (x < app->scroll_x) {
		app->scroll_x = x;
	}
	if (x + 4 > app->scroll_x + box.width - app->lay.gutter) {
		app->scroll_x = x + 4 - (box.width - app->lay.gutter);
	}
	np_view_clamp(app);
}

void
np_view_draw(np_app_t *app)
{
	libg_rect_t	box, gutter;
	int32_t		first, last, row, y, number;

	if (app->ui == NULL || app->canvas == NULL || app->lay.nrows <= 0) {
		return;
	}
	box = libgElemBounds(app->canvas);
	if (box.width <= 0 || box.height <= 0) {
		return;
	}
	libgSetClip(app->ui, box);
	libgFillRect(app->ui, box, NP_COLOR_PAPER);

	gutter = box;
	gutter.width = app->lay.gutter;
	libgFillRect(app->ui, gutter, NP_COLOR_GUTTER);
	libgFillRect(app->ui, (libg_rect_t){ gutter.x + gutter.width - 1,
	    gutter.y, 1, gutter.height }, NP_COLOR_GUTTER_EDGE);

	first = app->scroll_y / app->lay.line_h;
	if (first < 0) {
		first = 0;
	}
	last = first + box.height / app->lay.line_h + 2;
	if (last > app->lay.nrows) {
		last = app->lay.nrows;
	}
	number = np_line_number(&app->doc, app->lay.rows[first].off);
	y = np_text_y(app, &box, first);
	for (row = first; row < last; row++) {
		const np_row_t	*rt = &app->lay.rows[row];

		if (rt->off == 0 || app->doc.text[rt->off - 1] == '\n') {
			np_draw_gutter(app, &box, number, y);
			number++;
		}
		np_draw_selection(app, &box, row, y);
		np_draw_run(app, &box, row, y);
		y += app->lay.line_h;
	}
	np_draw_caret(app, &box);
	np_draw_scrollbar(app, &box);
	libgClearClip(app->ui);
}
