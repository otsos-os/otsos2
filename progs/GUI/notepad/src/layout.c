/* !DEFINES!

$define %func np_layout_build as procedure with args np_app *
$define %func np_layout_free as procedure with args np_layout *
$define %func np_layout_row_of as function with args const np_layout *, size_t
$define %func np_layout_line_col as procedure with args const np_app *,
	size_t, int32_t *, int32_t *
$define %func np_layout_row_x as function with args const np_app *, int32_t,
	size_t
$define %func np_layout_x_of as function with args const np_app *, size_t
$define %func np_layout_offset_at as function with args const np_app *,
	int32_t, int32_t
$define %func np_layout_goal_x as function with args const np_app *, int32_t,
	size_t
$define %func np_row_push as procedure with args np_layout *, size_t, int32_t,
	int32_t, int32_t
$define %func np_layout_line as procedure with args np_app *, size_t, size_t,
	int32_t

*/

/* !SPACE!

$space %internal np_measure, np_fit, np_last_space, np_char_at
$space %internal np_layout_line, np_gutter_width, np_row_push
$space %export np_layout_build, np_layout_free, np_layout_row_of
$space %export np_layout_line_col
$space %export np_layout_row_x, np_layout_x_of, np_layout_offset_at
$space %export np_layout_goal_x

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
 * Turning the document into visual rows.
 *
 * The renderer measures text, so the layout has to measure it too: a row that
 * wrapped at a guessed column would be cut off mid-word the moment the font
 * disagreed.  Every width here comes from libgMeasureText() at the same size
 * the painter uses.  Fit searches first bound the prefix they need, then
 * search character boundaries inside it rather than the whole remaining line.
 *
 * The row index is rebuilt whenever the text, the size, the wrap mode or the
 * window width changes.  Caret movement and selection reuse this index; they
 * do not change the text or the wrap geometry.
 */

#include "notepad.h"

#include <stdlib.h>
#include <string.h>

/* Width of a run of text at the editor's size, measured in scratch pieces. */
static int32_t
np_measure(libg_context_t *ctx, const char *text, size_t len, int32_t font_px)
{
	char	scratch[NP_SCRATCH];
	int32_t	total, w, h;
	size_t	i, take;

	total = 0;
	i = 0;
	while (i < len) {
		take = len - i;
		if (take > sizeof(scratch) - 1) {
			take = sizeof(scratch) - 1;
		}
		/*
		 * A scratch cut through a multi-byte character would measure a
		 * replacement glyph instead of the character, so back up to the
		 * last leading byte.
		 */
		while (take > 1 && (text[i + take] & 0xC0u) == 0x80u) {
			take--;
		}
		memcpy(scratch, text + i, take);
		scratch[take] = '\0';
		w = 0;
		h = 0;
		libgMeasureText(ctx, scratch, font_px, &w, &h);
		total += w;
		i += take;
	}
	return (total);
}

/* Length of the character starting at text[off], never zero. */
static size_t
np_char_at(const char *text, size_t len, size_t off)
{
	size_t	step;

	if (off >= len) {
		return (1);
	}
	step = libgUtf8Decode(text + off, NULL);
	if (step == 0 || off + step > len) {
		return (1);
	}
	return (step);
}

/*
 * Longest prefix, in bytes, that fits in max_w.  Exponential bounds keep the
 * measurements near the row width.  Searching the entire remaining line for
 * every wrapped row repeatedly measures its tail and becomes quadratic.
 */
static size_t
np_fit(libg_context_t *ctx, const char *text, size_t len, int32_t max_w,
    int32_t font_px)
{
	size_t	lo, hi, mid;

	lo = 0;
	hi = len < 64 ? len : 64;
	while (hi != 0) {
		while (hi < len && (text[hi] & 0xC0u) == 0x80u) {
			hi++;
		}
		if (np_measure(ctx, text, hi, font_px) > max_w) {
			break;
		}
		lo = hi;
		if (hi == len) {
			return (lo);
		}
		hi = hi > len / 2 ? len : hi * 2;
	}
	while (lo < hi) {
		mid = lo + (hi - lo + 1) / 2;
		while (mid > lo && (text[mid] & 0xC0u) == 0x80u) {
			mid--;
		}
		if (mid <= lo) {
			mid = lo + np_char_at(text, len, lo);
			if (mid > hi) {
				break;
			}
		}
		if (np_measure(ctx, text, mid, font_px) <= max_w) {
			lo = mid;
		} else {
			hi = mid - 1;
		}
	}
	return (lo);
}

/* Last space or tab in text[0, len), or NULL. */
static const char *
np_last_space(const char *text, size_t len)
{
	const char	*p;

	p = text + len;
	while (p > text) {
		p--;
		if (*p == ' ' || *p == '\t') {
			return (p);
		}
	}
	return (NULL);
}

static int32_t
np_gutter_width(const np_app_t *app, int32_t cell_w)
{
	int32_t	lines, digits, w;

	lines = app->lay.nlines;
	digits = 1;
	while (lines >= 10) {
		lines /= 10;
		digits++;
	}
	w = digits * cell_w + 2 * NP_GUTTER_PAD;
	return (w < NP_GUTTER_MIN ? NP_GUTTER_MIN : w);
}

static void
np_row_push(np_layout_t *lay, size_t off, int32_t len, int32_t width,
    int32_t line)
{
	np_row_t	*rows;
	int32_t		cap;

	if (lay->nrows >= NP_ROW_MAX) {
		return;
	}
	if (lay->nrows >= lay->cap) {
		cap = lay->cap != 0 ? lay->cap * 2 : 256;
		if (cap > NP_ROW_MAX) {
			cap = NP_ROW_MAX;
		}
		rows = realloc(lay->rows, (size_t)cap * sizeof(lay->rows[0]));
		if (rows == NULL) {
			return;
		}
		lay->rows = rows;
		lay->cap = cap;
	}
	lay->rows[lay->nrows].off = off;
	lay->rows[lay->nrows].len = len;
	lay->rows[lay->nrows].width = width;
	lay->rows[lay->nrows].line = line;
	lay->nrows++;
}

void
np_layout_free(np_layout_t *lay)
{
	if (lay == NULL) {
		return;
	}
	free(lay->rows);
	memset(lay, 0, sizeof(*lay));
}

/*
 * One logical line, wrapped if asked.  Rows stay contiguous slices of the
 * line: nothing is dropped or duplicated, which is what lets a click and a
 * caret be mapped back to a byte offset without special cases for the break.
 */
static void
np_layout_line(np_app_t *app, size_t off, size_t len, int32_t line)
{
	libg_context_t	*ctx;
	const char	*text;
	size_t		pos, fit, row;
	int32_t		max_w, width;
	int		space;

	ctx = app->ui;
	text = app->doc.text;
	max_w = app->lay.content_w;
	if (max_w < 16) {
		max_w = 16;
	}
	if (!app->lay.wrap) {
		width = np_measure(ctx, text + off, len, app->lay.font_px);
		np_row_push(&app->lay, off, (int32_t)len, width, line);
		return;
	}
	pos = 0;
	while (pos < len) {
		fit = np_fit(ctx, text + off + pos, len - pos, max_w,
		    app->lay.font_px);
		if (fit == 0) {
			fit = np_char_at(text + off, len, pos);
		}
		if (pos + fit < len) {
			/*
			 * Break at the last space of the piece that fits,
			 * keeping the space on this row: the next row then
			 * starts at a word, and no byte is lost.
			 */
			space = 0;
			{
				const char	*sp;

				sp = np_last_space(text + off + pos, fit);
				if (sp != NULL && sp > text + off + pos) {
					space = (int)(sp - (text + off + pos)) + 1;
				}
			}
			if (space > 0) {
				row = (size_t)space;
			} else {
				row = fit;
			}
		} else {
			row = fit;
		}
		if (row == 0) {
			row = 1;
		}
		width = np_measure(ctx, text + off + pos, row, app->lay.font_px);
		np_row_push(&app->lay, off + pos, (int32_t)row, width, line);
		pos += row;
	}
	if (len == 0) {
		np_row_push(&app->lay, off, 0, 0, line);
	}
}

void
np_layout_build(np_app_t *app)
{
	libg_text_metrics_t	tm;
	libg_rect_t		box;
	size_t			off, nl;
	int32_t			line;

	if (app->ui == NULL) {
		return;
	}
	libgHostLayout(app->ui);
	box = libgElemBounds(app->canvas);
	memset(&tm, 0, sizeof(tm));
	libgTextMetrics(app->ui, app->font_px, &tm);
	app->lay.font_px = app->font_px;
	app->lay.wrap = app->wrap_on;
	app->lay.line_h = tm.line_height > 0 ? tm.line_height : 16;
	app->lay.line_top = tm.ascent;
	app->lay.cell_w = tm.cell_w > 0 ? tm.cell_w : 6;
	app->lay.canvas_w = box.width;
	app->lay.nlines = np_doc_lines(&app->doc);
	app->lay.gutter = np_gutter_width(app, app->lay.cell_w);
	app->lay.width = 0;
	app->lay.nrows = 0;
	app->cap_h = tm.cap_height > 0 ? tm.cap_height : app->font_px;

	app->lay.content_w = box.width - app->lay.gutter - NP_TEXT_PAD -
	    NP_SCROLLBAR_W - NP_TEXT_PAD;
	if (app->lay.content_w < 16) {
		app->lay.content_w = 16;
	}

	off = 0;
	line = 1;
	while (off <= app->doc.len) {
		nl = off;
		while (nl < app->doc.len && app->doc.text[nl] != '\n') {
			nl++;
		}
		np_layout_line(app, off, nl - off, line);
		if (nl >= app->doc.len) {
			break;
		}
		off = nl + 1;
		line++;
		if (off == app->doc.len) {
			np_layout_line(app, off, 0, line);
			break;
		}
	}
	{
		int32_t	i;

		for (i = 0; i < app->lay.nrows; i++) {
			if (app->lay.rows[i].width > app->lay.width) {
				app->lay.width = app->lay.rows[i].width;
			}
		}
	}
	np_view_clamp(app);
}

int32_t
np_layout_row_of(const np_layout_t *lay, size_t off)
{
	int32_t	lo, hi, mid;

	if (lay->nrows <= 0) {
		return (0);
	}
	lo = 0;
	hi = lay->nrows - 1;
	while (lo < hi) {
		mid = lo + (hi - lo + 1) / 2;
		if (lay->rows[mid].off <= off) {
			lo = mid;
		} else {
			hi = mid - 1;
		}
	}
	return (lo);
}

/* Locate the logical line in the row index, then count its UTF-8 columns. */
void
np_layout_line_col(const np_app_t *app, size_t off, int32_t *line,
    int32_t *col)
{
	const np_row_t *rt;
	size_t pos, step;
	int32_t row, lo, hi, mid, count;

	if (off > app->doc.len) {
		off = app->doc.len;
	}
	row = np_layout_row_of(&app->lay, off);
	if (app->lay.nrows <= 0 ||
	    off > app->lay.rows[row].off + (size_t)app->lay.rows[row].len) {
		np_doc_line_col(&app->doc, off, line, col);
		return;
	}
	rt = &app->lay.rows[row];
	lo = 0;
	hi = row;
	while (lo < hi) {
		mid = lo + (hi - lo) / 2;
		if (app->lay.rows[mid].line < rt->line) {
			lo = mid + 1;
		} else {
			hi = mid;
		}
	}
	pos = app->lay.rows[lo].off;
	count = 0;
	while (pos < off) {
		step = np_char_at(app->doc.text, app->doc.len, pos);
		pos += step;
		count++;
	}
	if (line != NULL) {
		*line = rt->line - 1;
	}
	if (col != NULL) {
		*col = count;
	}
}

int32_t
np_layout_row_x(const np_app_t *app, int32_t row, size_t off)
{
	const np_row_t	*rt;

	if (app->lay.nrows <= 0) {
		return (0);
	}
	if (row < 0) {
		row = 0;
	}
	if (row >= app->lay.nrows) {
		row = app->lay.nrows - 1;
	}
	rt = &app->lay.rows[row];
	if (off <= rt->off) {
		return (0);
	}
	if (off - rt->off >= (size_t)rt->len) {
		return (rt->width);
	}
	return (np_measure(app->ui, app->doc.text + rt->off, off - rt->off,
	    app->lay.font_px));
}

int32_t
np_layout_x_of(const np_app_t *app, size_t off)
{
	return (np_layout_row_x(app, np_layout_row_of(&app->lay, off), off));
}

size_t
np_layout_offset_at(const np_app_t *app, int32_t row, int32_t x)
{
	const np_row_t	*rt;
	const char	*text;
	size_t		fit, next;
	int32_t		w, wn;

	if (app->lay.nrows <= 0) {
		return (0);
	}
	if (row < 0) {
		row = 0;
	}
	if (row >= app->lay.nrows) {
		row = app->lay.nrows - 1;
	}
	rt = &app->lay.rows[row];
	text = app->doc.text + rt->off;
	if (x <= 0) {
		return (rt->off);
	}
	fit = np_fit(app->ui, text, (size_t)rt->len, x, app->lay.font_px);
	if (fit >= (size_t)rt->len) {
		return (rt->off + (size_t)rt->len);
	}
	/* The next boundary may be nearer to the click than the last one. */
	next = fit + np_char_at(text, (size_t)rt->len, fit);
	w = np_measure(app->ui, text, fit, app->lay.font_px);
	wn = np_measure(app->ui, text, next, app->lay.font_px);
	if (wn - x < x - w) {
		return (rt->off + next);
	}
	return (rt->off + fit);
}

size_t
np_layout_goal_x(const np_app_t *app, int32_t row, int32_t goal_x)
{
	const np_row_t	*rt;
	size_t		fit, next;
	int32_t		w, wn;

	if (app->lay.nrows <= 0) {
		return (0);
	}
	if (row < 0) {
		row = 0;
	}
	if (row >= app->lay.nrows) {
		row = app->lay.nrows - 1;
	}
	rt = &app->lay.rows[row];
	if (goal_x <= 0) {
		return (rt->off);
	}
	fit = np_fit(app->ui, app->doc.text + rt->off, (size_t)rt->len, goal_x,
	    app->lay.font_px);
	if (fit >= (size_t)rt->len) {
		return (rt->off + (size_t)rt->len);
	}
	next = fit + np_char_at(app->doc.text + rt->off, (size_t)rt->len, fit);
	w = np_measure(app->ui, app->doc.text + rt->off, fit, app->lay.font_px);
	wn = np_measure(app->ui, app->doc.text + rt->off, next,
	    app->lay.font_px);
	if (wn - goal_x < goal_x - w) {
		return (rt->off + next);
	}
	return (rt->off + fit);
}
