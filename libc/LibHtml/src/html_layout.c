/* !DEFINES!

$define %type html_layout_ctx as layout builder context
$define %type html_layout_range as geometry emitted by one subtree
$define %type html_table_geometry as bounded intrinsic column geometry
$define %type html_intrinsic as minimum and preferred content widths
$define %func html_layout_table_measure as function with args context,
	table node, inherited style, column geometry, available width, depth
$define %func html_layout_compute_css as procedure with args context,
	DOM node, computed style
$define %func html_layout_create_profiled as function with args document,
	viewport width, viewport height, image callback, text callback, profiler
$define %func html_layout_alloc as function with args layout context, size
$define %func html_layout_copy as function with args layout context, text
$define %func html_layout_create as function with args html_doc *, int32_t, int32_t
$define %func html_layout_create_ex as function with args html_doc *, int32_t, int32_t, html_image_size_fn, void *, html_text_measure_fn, void *
$define %func html_layout_text_width as function with args const html_layout_t *, const char *, uint32_t
$define %func html_layout_free as procedure with args html_layout *
$define %func html_layout_ctrl_at as function with args const html_layout *, int32_t, int32_t
$define %func html_node_form as function with args const html_node *
$define %func html_form_submit_url as function with args const html_node *, const html_node *, char *, size_t

*/

/* !SPACE!

$space %internal html_layout_add_line, html_layout_add_link, html_layout_node
$space %internal html_layout_add_box, html_layout_new_line, html_layout_line_h
$space %internal html_layout_alloc, html_layout_copy
$space %internal html_layout_text_w, html_layout_text_h
$space %internal html_layout_cells, html_layout_font_smaller
$space %internal html_layout_font_larger
$space %internal html_layout_format_text, html_layout_format_pre
$space %internal html_layout_block_space, html_layout_flush_space
$space %internal html_layout_table_cells, html_layout_list_marker
$space %internal html_layout_table, html_layout_table_row
$space %internal html_layout_table_next_row, html_layout_table_measure
$space %internal html_layout_table_attr, html_layout_table_length
$space %internal html_layout_table_geometry, html_layout_table_widths
$space %internal html_layout_table_cell_style, html_layout_table_cell_edges
$space %internal html_layout_table_grow, html_layout_compute_css
$space %internal html_layout_intrinsic_node, html_layout_intrinsic_text
$space %internal html_layout_intrinsic_break, html_layout_align_row
$space %internal html_layout_range_mark, html_layout_range_finish
$space %internal html_layout_range_shift, html_layout_range_nested_table
$space %internal html_layout_children, html_layout_center_range
$space %internal html_layout_control, html_layout_span_attr
$space %internal html_layout_svg_box, html_layout_img_box
$space %internal html_layout_len_attr
$space %internal css_iface_tag, css_iface_attr, css_iface_parent, html_css_iface
$space %internal css_iface_prev
$space %internal html_layout_apply_css, html_layout_apply_css_block
$space %internal html_layout_add_ctrl, html_ctrl_classify
$space %internal html_form_encode, html_form_field_included
$space %internal html_form_field_value
$space %export html_layout_create, html_layout_create_ex
$space %export html_layout_create_profiled
$space %export html_layout_free, html_layout_ctrl_at
$space %export html_node_form, html_form_submit_url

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

#include <ctype.h>
#include <css.h>
#include <html.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Font sizes are pixels, and the page's own CSS is the only thing that
 * changes them afterwards.  The numbers below are what a browser gives the
 * same elements with no stylesheet at all: body at a sixteen pixel em, <h1>
 * at 2em, <h2> at 1.5em and <h3> at 1.17em.  <small>, <big>, <sub> and
 * <sup> are relative, and are handled as ratios below.
 *
 * They were whole multiples of the em - 2/4/3/2 - from when LibG drew a 5x7
 * bitmap cell and one "scale" was seven pixels tall.  A whole multiple cannot
 * express <h2>'s 1.5em, or any of the sizes a real page asks for, which is
 * why the layout, the renderer and the font now all speak pixels.
 */
#define HTML_FONT_PX_BASE	16
#define HTML_FONT_PX_H1		32
#define HTML_FONT_PX_H2		24
#define HTML_FONT_PX_H3		19

/*
 * Floor on the line advance, used when the embedder has no text measurement
 * to ask: an embedder that has one gets the font's own line height instead,
 * which is the case for every real renderer.
 */
#define HTML_LINE_H_BASE	18

#define HTML_INDENT_STEP	20
#define HTML_MARGIN_LEFT	16

/*
 * The bitmap face LibG falls back to when no TrueType font is loaded: one
 * fixed 5x7 cell, drawn as a square block of whole cells, so a size in pixels
 * becomes round(px / 7) cells.  LibHtml repeats that rule - and only that
 * rule - so a layout built with no embedder measurer still agrees with what
 * the renderer paints.
 */
#define HTML_GLYPH_ADVANCE	6
#define HTML_GLYPH_HEIGHT	7
#define HTML_GLYPH_LEADING	2

/*
 * <small>, <sub> and <sup> take the inherited size down to 0.8em and <big>
 * takes it up to 1.2em, as a browser does, so the relative tags keep their
 * meaning whatever the parent size is.  The floor keeps a deeply nested
 * <small> from disappearing.
 */
#define HTML_FONT_PX_MIN	6

/* Matches the parser's ceiling; the walk below is recursive. */
#define HTML_LAYOUT_MAX_DEPTH	128

/* Bounded intrinsic table sizing, including nested tables and colspans. */
#define HTML_TABLE_MAX_COLS	32
#define HTML_TABLE_CELL_PAD	1
#define HTML_TABLE_SPACING	2
#define HTML_TABLE_MAX_DIM	32768

/*
 * <center> is laid out left-aligned then shifted, so it needs a bound on how
 * many lines it will revisit.  Past this the block stays left-aligned.
 */
#define HTML_CENTER_MAX_LINES	512
#define HTML_CENTER_MAX_ROWS	64

/* <sub>/<sup> move the glyphs a quarter of the parent em off the baseline. */
#define HTML_SUBSUP_SHIFT_DIV	4

#define HTML_LIST_MAX_DEPTH	16

#define HTML_COLOR_TEXT		0xFF111111
#define HTML_COLOR_LINK		0xFF0033CC
#define HTML_COLOR_MUTED	0xFF666666
#define HTML_COLOR_RULE		0xFFB0ACA6
#define HTML_COLOR_MARK		0xFFB08000
#define HTML_COLOR_CELL_BORDER	0xFFC8C4BE
#define HTML_COLOR_QUOTE_BAR	0xFF9E9A94

/*
 * Default form control chrome, used only when the stylesheet says nothing.
 * GHOST is the fallback frame drawn when a sheet removes both border and
 * background - without it such a control is invisible and unclickable-looking.
 */
#define HTML_COLOR_CTRL_BORDER	0xFF8C8880
#define HTML_COLOR_CTRL_GHOST	0xFFD0CCC6
#define HTML_COLOR_BUTTON_FACE	0xFFE4E0DA
#define HTML_COLOR_FIELD_FACE	0xFFFFFFFF
#define HTML_COLOR_CTRL_HINT	0xFF8C8880
#define HTML_COLOR_CARET	0xFF202020

/*
 * Form control geometry.  Defaults only: CSS width/height/padding override
 * every one of them when present.
 */
#define HTML_CTRL_PAD_X		4
#define HTML_CTRL_PAD_Y		2
#define HTML_CTRL_MIN_W		16
#define HTML_CTRL_MAX_H		400
#define HTML_CTRL_MAX_BORDER	8
#define HTML_CTRL_TICK_W	13
#define HTML_CTRL_DEFAULT_COLS	20

/*
 * Form submission bounds.  FIELDS is a node-visit ceiling for the subtree walk,
 * not a field count limit per se - it stops a malformed tree with a sibling
 * cycle from building a query string until the output buffer fills.
 */
#define HTML_FORM_MAX_FIELDS	4096
#define HTML_FORM_FIELD_MAX	1024

typedef struct html_style_state {
	const char	*href;
	int32_t		indent_x;
	int32_t		voffset;
	int32_t		font_px;
	int32_t line_px, line_scale;
	uint32_t	color;
	uint32_t	mark_color;
	int		bold;
	int		underline;
	int		strike;
	int		marked;
	int		is_pre;
	int		text_align;
	int		nowrap;
} html_style_state_t;

typedef struct html_layout_ctx {
	html_layout_t		*layout;
	html_profile_fn		profile;
	void			*profile_user;
	const html_node_t *source_node;
	const void		*css_sheet;
	html_image_size_fn	 image_size;
	void			*image_size_user;
	html_text_measure_fn	 text_measure;
	void			*text_measure_user;
	/* Ordered-list state, one entry per nesting level. */
	int32_t		list_index[HTML_LIST_MAX_DEPTH];
	int		list_ordered[HTML_LIST_MAX_DEPTH];
	int32_t		max_width;
	int32_t		cursor_x;
	int32_t		cursor_y;
	int32_t		line_h;
	int32_t		margin_left;
	/*
	 * Vertical gap owed before the next line is emitted.  Held instead of
	 * applied so that </p><p> collapses to one gap rather than two, and so
	 * a trailing gap never extends the document past its last line.
	 */
	int32_t		pending_space;
	/*
	 * Horizontal space owed before the next inline item.  Whitespace cannot
	 * be applied where it is found, because a text node often ends with it
	 * and the next word belongs to a following element: "Click <a>here</a>"
	 * is two text nodes, and applying the space only when more text follows
	 * *in the same node* glued "Click" to "here".  Owed instead of applied
	 * so that a line break, which absorbs the space, can drop it.
	 */
	int		owed_space;
	int		at_line_start;
	int		depth;
	int		list_depth;
} html_layout_ctx_t;

typedef struct html_layout_range {
	html_layout_line_t *line, *line_end;
	html_link_box_t *link, *link_end;
	html_ctrl_box_t *ctrl, *ctrl_end;
	html_layout_box_t *box, *box_end;
} html_layout_range_t;

typedef struct html_table_geometry {
	int32_t min[HTML_TABLE_MAX_COLS], pref[HTML_TABLE_MAX_COLS];
	int32_t width[HTML_TABLE_MAX_COLS];
	int32_t pad, spacing_x, spacing_y, border;
	int cols;
} html_table_geometry_t;

typedef struct html_intrinsic {
	int32_t min, pref, line, word;
	int space;
} html_intrinsic_t;

static void	html_layout_node(html_layout_ctx_t *ctx, const html_node_t *node,
		    html_style_state_t cur_style);
static void
html_layout_apply_css(html_style_state_t *,
    const css_computed_t *);
static void
html_layout_compute_css(html_layout_ctx_t *,
    const html_node_t *, css_computed_t *);

static void *
html_layout_alloc(html_layout_ctx_t *ctx, size_t size)
{
	void *memory;

	if (ctx->profile != NULL)
		ctx->profile(ctx->profile_user, HTML_PROFILE_ALLOC, 1, size);
	memory = malloc(size);
	if (ctx->profile != NULL)
		ctx->profile(ctx->profile_user, HTML_PROFILE_ALLOC, 0, size);
	return (memory);
}

static char *
html_layout_copy(html_layout_ctx_t *ctx, const char *text)
{
	char *copy;
	size_t length;

	length = strlen(text) + 1;
	if (ctx->profile != NULL)
		ctx->profile(ctx->profile_user, HTML_PROFILE_ALLOC, 1, length);
	copy = strdup(text);
	if (ctx->profile != NULL)
		ctx->profile(ctx->profile_user, HTML_PROFILE_ALLOC, 0, length);
	return (copy);
}

/*
 * Every append below goes through the layout's tail pointer.  Walking from
 * the head instead is O(n) per word, which on a page of a few thousand words
 * made layout cost more than the network fetch.
 */
static html_layout_box_t *
html_layout_add_box(html_layout_ctx_t *ctx, int32_t x, int32_t y, int32_t w,
    int32_t h, uint32_t color, html_box_kind_t kind)
{
	html_layout_box_t	*box;

	if (ctx == NULL || w <= 0 || h < 0) {
		return (NULL);
	}

	box = html_layout_alloc(ctx, sizeof(*box));
	if (box == NULL) {
		return (NULL);
	}
	memset(box, 0, sizeof(*box));
	box->rect.x = x;
	box->rect.y = y;
	box->rect.width = w;
	box->rect.height = h;
	box->color = color;
	box->kind = kind;
	box->node = ctx->source_node;

	if (ctx->layout->boxes_tail != NULL) {
		ctx->layout->boxes_tail->next = box;
	} else {
		ctx->layout->boxes = box;
	}
	ctx->layout->boxes_tail = box;

	if (x + w > ctx->layout->content_width) {
		ctx->layout->content_width = x + w;
	}
	if (y + h > ctx->layout->content_height) {
		ctx->layout->content_height = y + h;
	}
	return (box);
}

static html_ctrl_box_t *
html_layout_add_ctrl(html_layout_ctx_t *ctx, const html_node_t *node,
    int32_t x, int32_t y, int32_t w, int32_t h)
{
	html_ctrl_box_t	*c;

	if (ctx == NULL || node == NULL || w <= 0 || h <= 0) {
		return (NULL);
	}
	c = html_layout_alloc(ctx, sizeof(*c));
	if (c == NULL) {
		return (NULL);
	}
	memset(c, 0, sizeof(*c));
	c->rect.x = x;
	c->rect.y = y;
	c->rect.width = w;
	c->rect.height = h;
	/*
	 * The const is dropped deliberately.  Layout only reads the node, but a
	 * focused text field writes its value attribute through this pointer,
	 * and html_layout_create() takes a non-const doc precisely so that the
	 * cast here is honest rather than a lie about ownership.
	 */
	c->node = (html_node_t *)node;

	if (ctx->layout->ctrls_tail != NULL) {
		ctx->layout->ctrls_tail->next = c;
	} else {
		ctx->layout->ctrls = c;
	}
	ctx->layout->ctrls_tail = c;

	if (x + w > ctx->layout->content_width) {
		ctx->layout->content_width = x + w;
	}
	if (y + h > ctx->layout->content_height) {
		ctx->layout->content_height = y + h;
	}
	return (c);
}

static void
html_layout_add_link(html_layout_ctx_t *ctx, const char *href, int32_t x,
    int32_t y, int32_t w, int32_t h)
{
	html_link_box_t	*link;

	link = html_layout_alloc(ctx, sizeof(*link));
	if (link == NULL) {
		return;
	}
	memset(link, 0, sizeof(*link));
	link->node = ctx->source_node;
	link->rect.x = x;
	link->rect.y = y;
	link->rect.width = w;
	link->rect.height = h;
	link->href = html_layout_copy(ctx, href);
	if (link->href == NULL) {
		free(link);
		return;
	}

	if (ctx->layout->links_tail != NULL) {
		ctx->layout->links_tail->next = link;
	} else {
		ctx->layout->links = link;
	}
	ctx->layout->links_tail = link;
}

static void
html_layout_add_line(html_layout_ctx_t *ctx, const char *text, int32_t x,
    int32_t y, int32_t w, int32_t h, const html_style_state_t *style)
{
	html_layout_line_t	*line;

	if (ctx == NULL || text == NULL || text[0] == '\0') {
		return;
	}

	line = html_layout_alloc(ctx, sizeof(*line));
	if (line == NULL) {
		return;
	}
	memset(line, 0, sizeof(*line));
	line->text = html_layout_copy(ctx, text);
	if (line->text == NULL) {
		free(line);
		return;
	}
	line->node = ctx->source_node;
	line->x = x;
	line->y = y + style->voffset;
	line->width = w;
	line->height = h;
	line->font_px = style->font_px;
	line->color = style->color;
	line->bold = style->bold;
	line->underline = style->underline;
	line->strike = style->strike;
	if (style->href != NULL) {
		line->href = html_layout_copy(ctx, style->href);
	}

	if (ctx->layout->lines_tail != NULL) {
		ctx->layout->lines_tail->next = line;
	} else {
		ctx->layout->lines = line;
	}
	ctx->layout->lines_tail = line;

	/*
	 * <mark> is a fill behind the glyphs.  Emitted before the caller's
	 * own boxes matter because the renderer paints the whole box list
	 * underneath every line, so ordering within the list is irrelevant.
	 */
	if (style->marked) {
		html_layout_add_box(ctx, x - 1, line->y - 1, w + 2, h - 2,
		    style->mark_color, HTML_BOX_FILL);
	}

	if (style->href != NULL) {
		html_layout_add_link(ctx, style->href, x, line->y, w, h);
	}

	if (x + w > ctx->layout->content_width) {
		ctx->layout->content_width = x + w;
	}
	if (line->y + h > ctx->layout->content_height) {
		ctx->layout->content_height = line->y + h;
	}
}

/*
 * How many bitmap cells tall a size in pixels is drawn, which is what LibG
 * itself does with the same face.  Kept in step with libg_bitmap_cells().
 */
static int32_t
html_layout_cells(int32_t font_px)
{
	int32_t	cells;

	cells = (font_px + HTML_GLYPH_HEIGHT / 2) / HTML_GLYPH_HEIGHT;
	if (cells < 1) {
		cells = 1;
	}
	return (cells);
}

/* The inherited size at 0.8em, floored so nested <small> stays legible. */
static int32_t
html_layout_font_smaller(int32_t font_px)
{
	int32_t	next;

	next = font_px - font_px / 5;
	if (next < HTML_FONT_PX_MIN) {
		next = HTML_FONT_PX_MIN;
	}
	return (next);
}

/* The inherited size at 1.2em. */
static int32_t
html_layout_font_larger(int32_t font_px)
{
	return (font_px + font_px / 5);
}

/*
 * Line advance for a font size, taken from the font's own metrics rather than
 * a table of buckets.  A bitmap glyph is HTML_GLYPH_HEIGHT cells tall and LibG
 * steps its own multi-line text by (HTML_GLYPH_HEIGHT + 2) cells, so that is
 * the smallest advance that cannot overlap.
 *
 * Body text keeps HTML_LINE_H_BASE: at the base size the 5x7 cell is far
 * shorter than the line, and that extra leading is what makes a paragraph
 * readable instead of cramped.  At heading sizes the font metric is larger
 * anyway and wins.
 */
static int32_t
html_layout_line_h(int32_t font_px)
{
	int32_t	advance;

	if (font_px < 1) {
		font_px = HTML_FONT_PX_BASE;
	}
	advance = (HTML_GLYPH_HEIGHT + HTML_GLYPH_LEADING) *
	    html_layout_cells(font_px);
	if (advance < HTML_LINE_H_BASE) {
		advance = HTML_LINE_H_BASE;
	}
	return (advance);
}

/*
 * The width of a run of text.  It goes through the embedder's measurer when
 * there is one, because the renderer draws with a real font and a layout
 * built on a guessed advance puts the next word on top of the last one.  The
 * fixed advance stays as the fallback: a document can be laid out with no
 * renderer at all, and a host that cannot measure a string must not stop the
 * page from being laid out.
 */
static int32_t
html_layout_text_w(const html_layout_ctx_t *ctx, const char *text,
    int32_t font_px)
{
	html_text_metrics_t	m;

	if (ctx != NULL && ctx->text_measure != NULL && text != NULL &&
	    ctx->text_measure(ctx->text_measure_user, text, font_px, &m) == 0 &&
	    m.width > 0) {
		return (m.width);
	}
	if (font_px < 1) {
		font_px = HTML_FONT_PX_BASE;
	}
	return ((int32_t)strlen(text) * html_layout_cells(font_px) *
	    HTML_GLYPH_ADVANCE);
}

/*
 * The line height for a font size, measured through the same host hook: a
 * whose glyphs are taller than the constant would otherwise have its lines
 * drawn over each other.
 */
static int32_t
html_layout_text_h(const html_layout_ctx_t *ctx, int32_t font_px)
{
	html_text_metrics_t	m;

	if (ctx != NULL && ctx->text_measure != NULL &&
	    ctx->text_measure(ctx->text_measure_user, "Xg", font_px, &m) == 0 &&
	    m.height > 0) {
		return (m.height);
	}
	return (html_layout_line_h(font_px));
}

static int32_t
html_layout_style_h(const html_layout_ctx_t *ctx,
		    const html_style_state_t *style)
{
	int32_t height;

	height = style->line_scale > 0
		     ? style->font_px * style->line_scale / 1000
		     : style->line_px;
	return (height > 0 ? height : html_layout_text_h(ctx, style->font_px));
}

/*
 * Pending vertical space is applied by the first thing that actually draws,
 * never at request time.  Two consequences that are the whole point: adjacent
 * block margins collapse instead of stacking, and a gap requested by the last
 * closing tag never lengthens the document.
 */
static void
html_layout_flush_space(html_layout_ctx_t *ctx)
{
	if (ctx->pending_space <= 0) {
		return;
	}
	ctx->cursor_y += ctx->pending_space;
	ctx->pending_space = 0;
}

static void
html_layout_block_space(html_layout_ctx_t *ctx, int32_t amount)
{
	if (amount <= 0) {
		return;
	}
	if (amount > ctx->pending_space) {
		ctx->pending_space = amount;
	}
}

static void
html_layout_new_line(html_layout_ctx_t *ctx, int32_t custom_h)
{
	int32_t	h;

	h = (custom_h > 0) ? custom_h : ctx->line_h;
	if (h <= 0) {
		h = HTML_LINE_H_BASE;
	}
	ctx->cursor_y += h;
	ctx->cursor_x = ctx->margin_left;
	ctx->at_line_start = 1;
	ctx->line_h = 0;
	ctx->owed_space = 0;	/* the break itself separates the words */
	if (ctx->cursor_y > ctx->layout->content_height) {
		ctx->layout->content_height = ctx->cursor_y;
	}
}

/*
 * <pre> keeps runs verbatim: newlines break, tabs expand to the next multiple
 * of eight columns, and nothing wraps.  A long pre line widens
 * content_width instead, which is what the horizontal scrollbar is for.
 */
static void
html_layout_format_pre(html_layout_ctx_t *ctx, const char *text,
    const html_style_state_t *style)
{
	char		chunk[256];
	const char	*p;
	int32_t		advance, th, col, tw;
	size_t		n;

	advance = html_layout_text_w(ctx, "M", style->font_px);
	th = html_layout_style_h(ctx, style);
	p = text;
	col = 0;
	n = 0;
	/* Preformatted runs carry their own spacing; an owed one would shift
	 * the first column and break the alignment that <pre> exists for. */
	ctx->owed_space = 0;

	while (1) {
		if (*p == '\0' || *p == '\n' || *p == '\t' ||
		    n + 1 >= sizeof(chunk)) {
			if (n != 0) {
				chunk[n] = '\0';
				tw = (int32_t)n * advance;
				html_layout_add_line(ctx, chunk, ctx->cursor_x,
				    ctx->cursor_y, tw, th, style);
				ctx->cursor_x += tw;
				ctx->at_line_start = 0;
				if (th > ctx->line_h) {
					ctx->line_h = th;
				}
				n = 0;
			}
			if (*p == '\0') {
				break;
			}
			if (*p == '\n') {
				html_layout_new_line(ctx, th);
				col = 0;
				p++;
				continue;
			}
			if (*p == '\t') {
				/* Tab stops every 8 columns, like a terminal. */
				int32_t pad = 8 - (col % 8);
				ctx->cursor_x += pad * advance;
				col += pad;
				p++;
				continue;
			}
			continue;
		}
		if (*p == '\r') {
			p++;
			continue;
		}
		chunk[n++] = *p++;
		col++;
	}
}

static void
html_layout_format_text(html_layout_ctx_t *ctx, const char *text,
    const html_style_state_t *style)
{
	char		word[256];
	const char	*p, *start;
	int32_t		advance, th, space_w, tw, sp;
	size_t		wlen, take;

	if (ctx == NULL || text == NULL || text[0] == '\0') {
		return;
	}

	if (style->is_pre) {
		html_layout_flush_space(ctx);
		html_layout_format_pre(ctx, text, style);
		return;
	}

	/*
	 * The space is measured like any other text: the host draws with a
	 * real font, so a width guessed here would leave the line short of
	 * what is on screen and the next word written over it.
	 */
	advance = html_layout_text_w(ctx, "M", style->font_px);
	space_w = html_layout_text_w(ctx, " ", style->font_px);
	if (space_w <= 0) {
		space_w = advance;
	}
	th = html_layout_style_h(ctx, style);

	p = text;
	while (*p != '\0') {
		if (isspace((unsigned char)*p)) {
			while (*p != '\0' && isspace((unsigned char)*p)) {
				p++;
			}
			/*
			 * Inter-word space only, never leading: a run that
			 * starts with whitespace after a block break would
			 * otherwise indent the line by one glyph.  Recorded
			 * rather than applied, so that a space ending this text
			 * node still separates it from the next element's text.
			 */
			if (!ctx->at_line_start) {
				ctx->owed_space = 1;
			}
			continue;
		}

		start = p;
		while (*p != '\0' && !isspace((unsigned char)*p)) {
			p++;
		}
		wlen = (size_t)(p - start);

		/*
		 * A word longer than the buffer is emitted in slices rather
		 * than truncated, so a 4000-char URL still renders in full.
		 */
		while (wlen != 0) {
			take = wlen;
			if (take >= sizeof(word)) {
				take = sizeof(word) - 1;
			}
			memcpy(word, start, take);
			word[take] = '\0';
			tw = html_layout_text_w(ctx, word, style->font_px);

			/*
			 * The owed space counts against the line width, and the
			 * wrap discards it - hence measure, test, then apply,
			 * in that order.  new_line() clears the flag.
			 */
			sp = (ctx->owed_space != 0 && ctx->at_line_start == 0) ?
			    space_w : 0;
			if (!style->nowrap && !ctx->at_line_start &&
			    ctx->cursor_x + sp + tw > ctx->max_width) {
				html_layout_new_line(ctx, th);
				sp = 0;
			}
			ctx->cursor_x += sp;
			ctx->owed_space = 0;
			html_layout_flush_space(ctx);
			html_layout_add_line(ctx, word, ctx->cursor_x,
			    ctx->cursor_y, tw, th, style);
			ctx->cursor_x += tw;
			ctx->at_line_start = 0;
			if (th > ctx->line_h) {
				ctx->line_h = th;
			}
			start += take;
			wlen -= take;
		}
	}
}

/* Reads a small non-negative integer attribute, clamped.  0 means absent. */
static int32_t
html_layout_span_attr(const html_node_t *node, const char *key, int32_t max)
{
	const char	*val;
	int32_t		n;

	val = html_node_get_attr(node, key);
	if (val == NULL) {
		return (0);
	}
	n = (int32_t)atoi(val);
	if (n < 1) {
		return (0);
	}
	if (n > max) {
		n = max;
	}
	return (n);
}

static void
html_layout_list_marker(html_layout_ctx_t *ctx,
    const html_style_state_t *style)
{
	html_style_state_t	marker;
	char			buf[24];
	int32_t			tw, th;
	int			level, ordered;

	level = ctx->list_depth - 1;
	ordered = (level >= 0) ? ctx->list_ordered[level] : 0;

	marker = *style;
	marker.href = NULL;
	marker.underline = 0;
	marker.strike = 0;
	marker.marked = 0;
	marker.bold = ordered ? 0 : 1;

	if (ordered) {
		snprintf(buf, sizeof(buf), "%d.",
		    (int)ctx->list_index[level]);
	} else {
		/*
		 * The 5x7 font has no bullet glyph, so nesting is shown by
		 * cycling ASCII markers the way a plain-text browser does.
		 */
		static const char *const bullets[] = { "*", "-", "+" };
		size_t which = (level < 0) ? 0 :
		    (size_t)level % (sizeof(bullets) / sizeof(bullets[0]));
		snprintf(buf, sizeof(buf), "%s", bullets[which]);
	}

	th = html_layout_style_h(ctx, &marker);
	tw = html_layout_text_w(ctx, buf, marker.font_px);

	html_layout_flush_space(ctx);
	/*
	 * Hangs in the indent to the left of the item text.  Clamped at 0 so a
	 * top-level <li> with no enclosing <ul> cannot draw off-canvas.
	 */
	int32_t mx = ctx->cursor_x - tw - 4;
	if (mx < 0) {
		mx = 0;
	}
	html_layout_add_line(ctx, buf, mx, ctx->cursor_y, tw, th, &marker);
	if (th > ctx->line_h) {
		ctx->line_h = th;
	}
	ctx->at_line_start = 0;
}

/* Ranges let table cells move their content without moving adjacent cells. */
static void
html_layout_range_mark(html_layout_ctx_t *ctx, html_layout_range_t *range)
{
	range->line = ctx->layout->lines_tail;
	range->link = ctx->layout->links_tail;
	range->ctrl = ctx->layout->ctrls_tail;
	range->box = ctx->layout->boxes_tail;
}

static void
html_layout_range_finish(html_layout_ctx_t *ctx, html_layout_range_t *range)
{
	range->line_end = ctx->layout->lines_tail;
	range->link_end = ctx->layout->links_tail;
	range->ctrl_end = ctx->layout->ctrls_tail;
	range->box_end = ctx->layout->boxes_tail;
	range->line = range->line ? range->line->next : ctx->layout->lines;
	range->link = range->link ? range->link->next : ctx->layout->links;
	range->ctrl = range->ctrl ? range->ctrl->next : ctx->layout->ctrls;
	range->box = range->box ? range->box->next : ctx->layout->boxes;
}

static void
html_layout_range_shift(const html_layout_range_t *range, int32_t dy)
{
	html_layout_line_t *line;
	html_link_box_t *link;
	html_ctrl_box_t *ctrl;
	html_layout_box_t *box;

	for (line = range->line; line != NULL; line = line->next) {
		line->y += dy;
		if (line == range->line_end)
			break;
	}
	for (link = range->link; link != NULL; link = link->next) {
		link->rect.y += dy;
		if (link == range->link_end)
			break;
	}
	for (ctrl = range->ctrl; ctrl != NULL; ctrl = ctrl->next) {
		ctrl->rect.y += dy;
		if (ctrl == range->ctrl_end)
			break;
	}
	for (box = range->box; box != NULL; box = box->next) {
		box->rect.y += dy;
		if (box == range->box_end)
			break;
	}
}

/* A table is positioned as a box, never by centering each of its words. */
static int
html_layout_range_nested_table(const html_node_t *node,
    const html_node_t *scope)
{
	for (; node != NULL && node != scope; node = node->parent) {
		if (node->tag == HTML_TAG_TABLE)
			return (1);
	}
	return (0);
}

static int
html_layout_align_row(int32_t *ys, int32_t *mins, int32_t *maxs, int *rows,
    int32_t y, int32_t x, int32_t width)
{
	int i;

	for (i = 0; i < *rows; i++) {
		if (ys[i] == y)
			break;
	}
	if (i == *rows) {
		if (*rows == HTML_CENTER_MAX_ROWS)
			return (-1);
		ys[i] = y;
		mins[i] = x;
		maxs[i] = x + width;
		(*rows)++;
	} else {
		if (x < mins[i])
			mins[i] = x;
		if (x + width > maxs[i])
			maxs[i] = x + width;
	}
	return (0);
}

static void
html_layout_center_range(const html_layout_range_t *range,
    const html_node_t *scope, int32_t left, int32_t right, int align)
{
	int32_t ys[HTML_CENTER_MAX_ROWS], mins[HTML_CENTER_MAX_ROWS];
	int32_t maxs[HTML_CENTER_MAX_ROWS], shifts[HTML_CENTER_MAX_ROWS];
	html_layout_line_t *line;
	html_link_box_t *link;
	html_ctrl_box_t *ctrl;
	html_layout_box_t *box;
	int rows, seen, i;

	if (align == CSS_ALIGN_LEFT || right <= left)
		return;
	rows = 0;
	seen = 0;
	for (line = range->line; line != NULL; line = line->next) {
		if (!html_layout_range_nested_table(line->node, scope)) {
			if (++seen > HTML_CENTER_MAX_LINES ||
			    html_layout_align_row(ys, mins, maxs, &rows,
			    line->y, line->x, line->width) != 0)
				return;
		}
		if (line == range->line_end)
			break;
	}
	for (ctrl = range->ctrl; ctrl != NULL; ctrl = ctrl->next) {
		if (!html_layout_range_nested_table(ctrl->node, scope)) {
			if (++seen > HTML_CENTER_MAX_LINES ||
			    html_layout_align_row(ys, mins, maxs, &rows,
			    ctrl->rect.y, ctrl->rect.x, ctrl->rect.width) != 0)
				return;
		}
		if (ctrl == range->ctrl_end)
			break;
	}
	for (box = range->box; box != NULL; box = box->next) {
		if ((box->kind == HTML_BOX_IMAGE ||
		    (box->node != NULL && box->node->tag == HTML_TAG_IMG)) &&
		    !html_layout_range_nested_table(box->node, scope)) {
			if (++seen > HTML_CENTER_MAX_LINES ||
			    html_layout_align_row(ys, mins, maxs, &rows,
			    box->rect.y, box->rect.x, box->rect.width) != 0)
				return;
		}
		if (box == range->box_end)
			break;
	}
	for (i = 0; i < rows; i++) {
		shifts[i] = align == CSS_ALIGN_RIGHT ? right - maxs[i] :
		    (left + right - mins[i] - maxs[i]) / 2;
		if (maxs[i] - mins[i] > right - left)
			shifts[i] = 0;
	}
	for (line = range->line; line != NULL; line = line->next) {
		if (!html_layout_range_nested_table(line->node, scope)) {
			for (i = 0; i < rows; i++) {
				if (ys[i] == line->y) {
					line->x += shifts[i];
					break;
				}
			}
		}
		if (line == range->line_end)
			break;
	}
	for (link = range->link; link != NULL; link = link->next) {
		if (!html_layout_range_nested_table(link->node, scope)) {
			for (i = 0; i < rows; i++) {
				if (ys[i] == link->rect.y) {
					link->rect.x += shifts[i];
					break;
				}
			}
		}
		if (link == range->link_end)
			break;
	}
	for (ctrl = range->ctrl; ctrl != NULL; ctrl = ctrl->next) {
		if (!html_layout_range_nested_table(ctrl->node, scope)) {
			for (i = 0; i < rows; i++) {
				if (ys[i] == ctrl->rect.y) {
					ctrl->rect.x += shifts[i];
					break;
				}
			}
		}
		if (ctrl == range->ctrl_end)
			break;
	}
	for (box = range->box; box != NULL; box = box->next) {
		if (box->node != NULL &&
		    (box->node->tag == HTML_TAG_IMG ||
		    box->node->tag == HTML_TAG_SVG) &&
		    !html_layout_range_nested_table(box->node, scope)) {
			for (i = 0; i < rows; i++) {
				if (ys[i] == box->rect.y) {
					box->rect.x += shifts[i];
					break;
				}
			}
		}
		if (box == range->box_end)
			break;
	}
}

/* Maps tag + type= onto what the control does when clicked. */
static html_ctrl_kind_t
html_ctrl_classify(const html_node_t *node, const char *type)
{
	if (node->tag == HTML_TAG_TEXTAREA) {
		return (HTML_CTRL_TEXTAREA);
	}
	if (node->tag == HTML_TAG_SELECT) {
		return (HTML_CTRL_SELECT);
	}
	if (node->tag == HTML_TAG_BUTTON) {
		/*
		 * A <button> with no type= submits.  Getting this backwards is
		 * why a search box with a magnifier button does nothing.
		 */
		if (type == NULL || strcasecmp(type, "submit") == 0) {
			return (HTML_CTRL_SUBMIT);
		}
		return (HTML_CTRL_BUTTON);
	}
	if (type == NULL) {
		return (HTML_CTRL_TEXT);	/* <input> defaults to text */
	}
	if (strcasecmp(type, "submit") == 0 || strcasecmp(type, "image") == 0) {
		return (HTML_CTRL_SUBMIT);
	}
	if (strcasecmp(type, "button") == 0 || strcasecmp(type, "reset") == 0) {
		return (HTML_CTRL_BUTTON);
	}
	if (strcasecmp(type, "checkbox") == 0) {
		return (HTML_CTRL_CHECKBOX);
	}
	if (strcasecmp(type, "radio") == 0) {
		return (HTML_CTRL_RADIO);
	}
	return (HTML_CTRL_TEXT);
}

/*
 * Emits one interactive control.
 *
 * Unlike every other box here, a control's geometry comes from CSS when CSS
 * supplied it: a search field styled `width: 100%; padding: 12px` has to end up
 * that size or the page reads as a row of tiny empty strokes.  When CSS says
 * nothing, the fallback is the label's own width, which is what a plain
 * unstyled form wants.
 *
 * `cc` may be NULL (no stylesheet matched).
 */
static void
html_layout_control(html_layout_ctx_t *ctx, const html_node_t *node,
    const html_style_state_t *style, const css_computed_t *cc)
{
	html_style_state_t	inner;
	html_ctrl_box_t		*ctrl;
	html_ctrl_kind_t	kind;
	const char		*label, *type;
	char			*owned;
	int32_t			bw, avail, box_w, box_h, text_w, line_h;
	int32_t			pl, pr, pt, pb;
	size_t			nchars;

	type = html_node_get_attr(node, "type");
	kind = html_ctrl_classify(node, type);

	/*
	 * type=hidden carries form data but has no box.  It is still collected
	 * by html_form_submit_url(), which walks the DOM, not this list.
	 */
	if (type != NULL && strcasecmp(type, "hidden") == 0) {
		return;
	}

	owned = NULL;
	label = NULL;
	if (kind == HTML_CTRL_BUTTON || kind == HTML_CTRL_SUBMIT) {
		label = html_node_get_attr(node, "value");
		if (label == NULL || label[0] == '\0') {
			label = html_node_get_attr(node, "alt");
		}
		if ((label == NULL || label[0] == '\0') &&
		    node->tag != HTML_TAG_INPUT) {
			owned = html_node_text(node);
			label = owned;
		}
		if (label == NULL || label[0] == '\0') {
			/*
			 * aria-label is the last resort and it matters: an
			 * icon-only submit button has no text anywhere else,
			 * and an empty face is unclickable-looking.
			 */
			label = html_node_get_attr(node, "aria-label");
		}
		if (label == NULL || label[0] == '\0') {
			label = (kind == HTML_CTRL_SUBMIT) ? "Go" : "...";
			if (owned != NULL) {
				free(owned);
				owned = NULL;
			}
		}
	}

	inner = *style;
	inner.underline = 0;
	inner.strike = 0;
	inner.marked = 0;
	inner.href = NULL;	/* a control inside <a> is not link text */
	if (cc != NULL && (cc->set & CSS_PROP_COLOR) != 0) {
		inner.color = cc->color;
	}
	/*
	 * Controls are reached from inside the tag switch, before the cascade
	 * is folded into the style state, so the font size has to be taken
	 * from the computed set here or a field's text would keep the size of
	 * the block around it.
	 */
	if (cc != NULL && (cc->set & CSS_PROP_FONT_SIZE) != 0) {
		inner.font_px = cc->font_px;
	}

	line_h = html_layout_style_h(ctx, &inner);
	avail = ctx->max_width - ctx->margin_left;
	if (avail < HTML_CTRL_MIN_W) {
		avail = HTML_CTRL_MIN_W;
	}

	pl = HTML_CTRL_PAD_X;
	pr = HTML_CTRL_PAD_X;
	pt = HTML_CTRL_PAD_Y;
	pb = HTML_CTRL_PAD_Y;
	bw = 1;
	if (cc != NULL) {
		if ((cc->set & CSS_PROP_PADDING) != 0) {
			pl = cc->pad_left;
			pr = cc->pad_right;
			pt = cc->pad_top;
			pb = cc->pad_bottom;
		}
		if ((cc->set & CSS_PROP_BORDER) != 0) {
			bw = cc->border_width;
		}
	}
	if (bw > HTML_CTRL_MAX_BORDER) {
		bw = HTML_CTRL_MAX_BORDER;
	}

	/* Content width: CSS first, then the label, then a default field. */
	if (kind == HTML_CTRL_CHECKBOX || kind == HTML_CTRL_RADIO) {
		text_w = HTML_CTRL_TICK_W;
		pl = 0;
		pr = 0;
		pt = 0;
		pb = 0;
	} else if (label != NULL) {
		text_w = html_layout_text_w(ctx, label, inner.font_px);
	} else {
		const char	*sz = html_node_get_attr(node, "size");

		nchars = HTML_CTRL_DEFAULT_COLS;
		if (sz != NULL) {
			int	v = atoi(sz);

			if (v > 0 && v < 200) {
				nchars = (size_t)v;
			}
		}
		text_w = html_layout_text_w(ctx, "M", inner.font_px) *
		    (int32_t)nchars;
	}

	box_w = text_w + pl + pr + 2 * bw;
	if (cc != NULL && (cc->set & CSS_PROP_WIDTH) != 0) {
		int32_t	w = cc->width;

		if (cc->width_pct != 0) {
			w = avail * cc->width / 100;
		}
		/*
		 * CSS width is the content box here, matching the default
		 * box-sizing.  box-sizing: border-box is not tracked, so a
		 * bordered field comes out 2*bw wider than the author asked -
		 * visible only as a few pixels, and preferable to clipping the
		 * text by subtracting padding we may not have parsed.
		 */
		if (w > 0) {
			box_w = w + pl + pr + 2 * bw;
		}
	}
	if (box_w > avail) {
		box_w = avail;
	}
	if (box_w < HTML_CTRL_MIN_W) {
		box_w = HTML_CTRL_MIN_W;
	}

	box_h = line_h - 2 + pt + pb;
	if (cc != NULL && (cc->set & CSS_PROP_HEIGHT) != 0 &&
	    cc->height_pct == 0 && cc->height > 0) {
		/* Percentage heights need a containing height nothing here
		 * tracks, so only absolute ones are honoured. */
		box_h = cc->height + pt + pb;
	}
	if (box_h < line_h - 2) {
		box_h = line_h - 2;
	}
	if (box_h > HTML_CTRL_MAX_H) {
		box_h = HTML_CTRL_MAX_H;
	}
	if (kind == HTML_CTRL_CHECKBOX || kind == HTML_CTRL_RADIO) {
		box_h = HTML_CTRL_TICK_W;
		box_w = HTML_CTRL_TICK_W;
	}

	/*
	 * Same order as the word path: the owed space counts against the wrap
	 * test and is discarded by it.  Without this a label and its field are
	 * glued together, since the label's text node ends with the space.
	 */
	{
		int32_t	sp = (ctx->owed_space != 0 && ctx->at_line_start == 0) ?
			    html_layout_text_w(ctx, " ", inner.font_px) : 0;

		if (ctx->at_line_start == 0 &&
		    ctx->cursor_x + sp + box_w > ctx->max_width) {
			html_layout_new_line(ctx, line_h);
			sp = 0;
		}
		ctx->cursor_x += sp;
		ctx->owed_space = 0;
	}
	html_layout_flush_space(ctx);

	ctrl = html_layout_add_ctrl(ctx, node, ctx->cursor_x, ctx->cursor_y,
	    box_w, box_h);
	if (ctrl == NULL) {
		if (owned != NULL) {
			free(owned);
		}
		return;
	}

	ctrl->kind = kind;
	ctrl->font_px = inner.font_px;
	ctrl->fg = inner.color;
	ctrl->pad_left = pl + bw;
	ctrl->pad_top = pt + bw;
	ctrl->border_width = bw;
	ctrl->disabled = (html_node_get_attr(node, "disabled") != NULL);
	ctrl->password = (type != NULL && strcasecmp(type, "password") == 0);
	if (label != NULL) {
		ctrl->label = html_layout_copy(ctx, label);
	}

	/*
	 * Default chrome when the sheet is silent.  A field needs a frame to be
	 * findable; a button needs a face, or it is indistinguishable from the
	 * text beside it.  Both are overridden the moment CSS says anything.
	 */
	ctrl->border = (bw > 0) ? HTML_COLOR_CTRL_BORDER : 0;
	ctrl->bg = (kind == HTML_CTRL_BUTTON || kind == HTML_CTRL_SUBMIT) ?
	    HTML_COLOR_BUTTON_FACE : HTML_COLOR_FIELD_FACE;

	if (cc != NULL) {
		if ((cc->set & CSS_PROP_BGCOLOR) != 0) {
			ctrl->bg = cc->bgcolor;
		}
		if ((cc->set & CSS_PROP_BORDER_COLOR) != 0) {
			ctrl->border = cc->border_color;
		}
		if ((cc->set & CSS_PROP_BORDER) != 0 && bw == 0) {
			ctrl->border = 0;
		}
	}

	/*
	 * Last-resort visibility.  A sheet that removes both the border and the
	 * fill leaves a control that is only findable by guessing - common on
	 * pages that draw their own chrome with a background image this
	 * renderer cannot fetch.  One faint frame is added back.
	 */
	if ((ctrl->bg >> 24) == 0 && (ctrl->border >> 24) == 0) {
		ctrl->border = HTML_COLOR_CTRL_GHOST;
		ctrl->border_width = 1;
	}

	ctx->cursor_x += box_w + HTML_GLYPH_ADVANCE;
	ctx->at_line_start = 0;
	if (box_h + 2 > ctx->line_h) {
		ctx->line_h = box_h + 2;
	}
	if (owned != NULL) {
		free(owned);
	}
}

static void
html_layout_children(html_layout_ctx_t *ctx, const html_node_t *node,
    html_style_state_t style)
{
	const html_node_t	*child;

	for (child = node->first_child; child != NULL;
	    child = child->next_sibling) {
		html_layout_node(ctx, child, style);
	}
}

/* Iterate direct rows and row groups without descending into nested tables. */
static const html_node_t *
html_layout_table_next_row(const html_node_t *table, const html_node_t *row)
{
	const html_node_t *sec, *next;

	sec = row == NULL ? table->first_child : row->next_sibling;
	if (row != NULL && row->parent != table) {
		for (next = sec; next != NULL; next = next->next_sibling) {
			if (next->tag == HTML_TAG_TR)
				return (next);
		}
		sec = row->parent->next_sibling;
	}
	for (; sec != NULL; sec = sec->next_sibling) {
		if (sec->tag == HTML_TAG_TR)
			return (sec);
		if (sec->tag != HTML_TAG_THEAD && sec->tag != HTML_TAG_TBODY &&
		    sec->tag != HTML_TAG_TFOOT)
			continue;
		for (next = sec->first_child; next != NULL;
		    next = next->next_sibling) {
			if (next->tag == HTML_TAG_TR)
				return (next);
		}
	}
	return (NULL);
}

static int32_t
html_layout_table_attr(const html_node_t *node, const char *key,
    int32_t fallback)
{
	const char *value;
	int32_t n;

	value = html_node_get_attr(node, key);
	if (value == NULL)
		return (fallback);
	n = atoi(value);
	if (n < 0)
		n = 0;
	if (n > HTML_TABLE_MAX_DIM)
		n = HTML_TABLE_MAX_DIM;
	return (n);
}

static int32_t
html_layout_table_length(int32_t value, int pct, int32_t avail)
{
	int64_t result;

	result = pct ? (int64_t)value * avail / 100 : value;
	if (result < 0)
		result = 0;
	if (result > HTML_TABLE_MAX_DIM)
		result = HTML_TABLE_MAX_DIM;
	return ((int32_t)result);
}

static void
html_layout_table_geometry(const html_node_t *node, const css_computed_t *cc,
    html_table_geometry_t *geo)
{
	memset(geo, 0, sizeof(*geo));
	geo->pad = html_layout_table_attr(node, "cellpadding",
	    HTML_TABLE_CELL_PAD);
	geo->spacing_x = html_layout_table_attr(node, "cellspacing",
	    HTML_TABLE_SPACING);
	geo->spacing_y = geo->spacing_x;
	geo->border = html_layout_table_attr(node, "border", 0);
	if (cc->set & CSS_PROP_BORDER)
		geo->border = cc->border_width;
	if (cc->set & CSS_PROP_BORDER_SPACING) {
		geo->spacing_x = cc->border_spacing_x;
		geo->spacing_y = cc->border_spacing_y;
	}
	if ((cc->set & CSS_PROP_BORDER_COLLAPSE) && cc->border_collapse) {
		geo->spacing_x = 0;
		geo->spacing_y = 0;
	}
}

static void
html_layout_table_cell_style(const html_node_t *cell, html_style_state_t *style,
    const css_computed_t *cc)
{
	if (cell->tag == HTML_TAG_TH) {
		style->bold = 1;
		style->text_align = CSS_ALIGN_CENTER;
	}
	if (html_node_get_attr(cell, "nowrap") != NULL)
		style->nowrap = 1;
	html_layout_apply_css(style, cc);
}

static void
html_layout_table_cell_edges(const css_computed_t *cc,
    const html_table_geometry_t *geo, int32_t *edges, int32_t *border)
{
	edges[0] = geo->pad;
	edges[1] = geo->pad;
	edges[2] = geo->pad;
	edges[3] = geo->pad;
	if (cc->set & CSS_PROP_PADDING) {
		edges[0] = cc->pad_top;
		edges[1] = cc->pad_right;
		edges[2] = cc->pad_bottom;
		edges[3] = cc->pad_left;
	}
	*border = geo->border > 0 ? 1 : 0;
	if (cc->set & CSS_PROP_BORDER)
		*border = cc->border_width;
}

/* Intrinsic measuring emits no layout objects and reuses the CSS cache. */
static void
html_layout_intrinsic_break(html_intrinsic_t *size)
{
	if (size->line > size->pref)
		size->pref = size->line;
	if (size->word > size->min)
		size->min = size->word;
	size->line = 0;
	size->word = 0;
	size->space = 0;
}

static void
html_layout_intrinsic_text(html_layout_ctx_t *ctx, const char *text,
    const html_style_state_t *style, html_intrinsic_t *size)
{
	char word[256];
	const char *p;
	size_t n;
	int32_t width;

	if (text == NULL)
		return;
	for (p = text; *p != '\0';) {
		if (isspace((unsigned char)*p)) {
			if (style->is_pre && *p == '\n')
				html_layout_intrinsic_break(size);
			else if (size->line > 0)
				size->space = 1;
			if (size->word > size->min)
				size->min = size->word;
			size->word = 0;
			p++;
			continue;
		}
		n = 0;
		while (*p != '\0' && !isspace((unsigned char)*p) &&
		    n < sizeof(word) - 1)
			word[n++] = *p++;
		word[n] = '\0';
		width = html_layout_text_w(ctx, word, style->font_px);
		if (size->space) {
			size->line += html_layout_text_w(ctx, " ",
			    style->font_px);
			size->space = 0;
		}
		size->line += width;
		size->word += width;
		if (size->line > HTML_TABLE_MAX_DIM)
			size->line = HTML_TABLE_MAX_DIM;
		if (size->word > HTML_TABLE_MAX_DIM)
			size->word = HTML_TABLE_MAX_DIM;
		if ((style->nowrap || style->is_pre) && size->line > size->min)
			size->min = size->line;
	}
}

static void
html_layout_intrinsic_node(html_layout_ctx_t *,
    const html_node_t *, html_style_state_t, html_intrinsic_t *, int);
static void
html_layout_table_measure(html_layout_ctx_t *,
    const html_node_t *, html_style_state_t, html_table_geometry_t *,
    int32_t, int);

static void
html_layout_intrinsic_node(html_layout_ctx_t *ctx, const html_node_t *node,
    html_style_state_t style, html_intrinsic_t *size, int depth)
{
	html_table_geometry_t geo;
	html_intrinsic_t child_size;
	css_computed_t cc;
	const html_node_t *child;
	const char *src, *label, *type;
	int32_t width, height, extra, minimum;
	int block, i;

	if (depth >= HTML_LAYOUT_MAX_DEPTH ||
	    html_node_get_attr(node, "hidden") != NULL)
		return;
	if (node->tag == HTML_TAG_TEXT) {
		html_layout_intrinsic_text(ctx, node->text, &style, size);
		return;
	}
	if (node->tag == HTML_TAG_HEAD || node->tag == HTML_TAG_SCRIPT ||
	    node->tag == HTML_TAG_STYLE || node->tag == HTML_TAG_TEMPLATE)
		return;
	html_layout_compute_css(ctx, node, &cc);
	if (cc.display_none)
		return;
	if (node->tag == HTML_TAG_B || node->tag == HTML_TAG_STRONG)
		style.bold = 1;
	if (node->tag == HTML_TAG_SMALL)
		style.font_px = html_layout_font_smaller(style.font_px);
	if (node->tag == HTML_TAG_PRE)
		style.is_pre = 1;
	html_layout_apply_css(&style, &cc);
	if (node->tag == HTML_TAG_BR) {
		html_layout_intrinsic_break(size);
		return;
	}
	if (node->tag == HTML_TAG_TABLE) {
		html_layout_intrinsic_break(size);
		html_layout_table_geometry(node, &cc, &geo);
		style.text_align = CSS_ALIGN_LEFT;
		html_layout_table_measure(ctx, node, style, &geo, 0, depth + 1);
		width = 2 * geo.border + (geo.cols + 1) * geo.spacing_x;
		minimum = width;
		for (i = 0; i < geo.cols; i++) {
			width += geo.pref[i];
			minimum += geo.min[i];
		}
		if ((cc.set & CSS_PROP_WIDTH) && !cc.width_pct &&
		    cc.width > width)
			width = cc.width;
		if ((cc.set & CSS_PROP_MIN_WIDTH) && !cc.min_width_pct &&
		    cc.min_width > minimum)
			minimum = cc.min_width;
		if (minimum > size->min)
			size->min = minimum;
		if (width > size->pref)
			size->pref = width;
		return;
	}
	if (node->tag == HTML_TAG_IMG || node->tag == HTML_TAG_SVG) {
		width = html_layout_table_attr(node, "width", 0);
		height = html_layout_table_attr(node, "height", 0);
		src = html_node_get_attr(node, "src");
		if (width == 0 && src != NULL && ctx->image_size != NULL)
			(void)ctx->image_size(ctx->image_size_user, src,
			    &width, &height);
		if (width <= 0)
			width = 64;
		if ((cc.set & CSS_PROP_WIDTH) && !cc.width_pct)
			width = cc.width;
		extra = (cc.set & CSS_PROP_BORDER) ? 2 * cc.border_width : 0;
		size->line += width + extra;
		if (size->line > HTML_TABLE_MAX_DIM)
			size->line = HTML_TABLE_MAX_DIM;
		if (width + extra > size->min)
			size->min = width + extra;
		return;
	}
	if (node->tag == HTML_TAG_INPUT || node->tag == HTML_TAG_BUTTON ||
	    node->tag == HTML_TAG_TEXTAREA) {
		type = html_node_get_attr(node, "type");
		if (type != NULL && strcasecmp(type, "hidden") == 0)
			return;
		label = html_node_get_attr(node, "value");
		if (type != NULL && (strcasecmp(type, "checkbox") == 0 ||
		    strcasecmp(type, "radio") == 0)) {
			width = HTML_CTRL_TICK_W;
		} else if (node->tag == HTML_TAG_BUTTON || (type != NULL &&
		    (strcasecmp(type, "submit") == 0 ||
		    strcasecmp(type, "button") == 0 ||
		    strcasecmp(type, "reset") == 0))) {
			width = label == NULL ? HTML_CTRL_MIN_W :
			    html_layout_text_w(ctx, label, style.font_px);
		} else {
			width = html_layout_table_attr(node,
			    node->tag == HTML_TAG_TEXTAREA ? "cols" : "size",
			    HTML_CTRL_DEFAULT_COLS);
			width *= html_layout_text_w(ctx, "M", style.font_px);
		}
		if ((cc.set & CSS_PROP_WIDTH) && !cc.width_pct)
			width = cc.width;
		extra = (cc.set & CSS_PROP_PADDING) ?
		    cc.pad_left + cc.pad_right : 2 * HTML_CTRL_PAD_X;
		extra += (cc.set & CSS_PROP_BORDER) ? 2 * cc.border_width : 2;
		size->line += width + extra;
		if (size->line > HTML_TABLE_MAX_DIM)
			size->line = HTML_TABLE_MAX_DIM;
		if (width + extra > size->min)
			size->min = width + extra;
		return;
	}
	block = node->tag == HTML_TAG_DIV || node->tag == HTML_TAG_P ||
	    node->tag == HTML_TAG_CENTER || node->tag == HTML_TAG_PRE ||
	    node->tag == HTML_TAG_UL || node->tag == HTML_TAG_LI ||
	    node->tag == HTML_TAG_FORM;
	if (cc.set & CSS_PROP_DISPLAY)
		block = cc.display == 1;
	memset(&child_size, 0, sizeof(child_size));
	if (block)
		html_layout_intrinsic_break(size);
	for (child = node->first_child; child != NULL;
	    child = child->next_sibling) {
		html_layout_intrinsic_node(ctx, child, style,
		    block ? &child_size : size, depth + 1);
	}
	if (block) {
		html_layout_intrinsic_break(&child_size);
		extra = (cc.set & CSS_PROP_PADDING) ?
		    cc.pad_left + cc.pad_right : 0;
		if (cc.set & CSS_PROP_BORDER)
			extra += 2 * cc.border_width;
		width = child_size.pref + extra;
		minimum = child_size.min + extra;
		if ((cc.set & CSS_PROP_WIDTH) && !cc.width_pct) {
			if (cc.width + extra > width)
				width = cc.width + extra;
			if (cc.width + extra > minimum)
				minimum = cc.width + extra;
		}
		if (minimum > size->min)
			size->min = minimum;
		if (width > size->pref)
			size->pref = width;
	}
}

/* Span deficits favor flexible columns over narrow utility columns. */
static void
html_layout_table_grow(int32_t *values, const int32_t *weights,
    int col, int span, int32_t target)
{
	int64_t weight, total_weight;
	int32_t total, missing, add;
	int i;

	total = 0;
	total_weight = 0;
	for (i = col; i < col + span; i++) {
		total += values[i];
		total_weight += weights[i] > 0 ? weights[i] : 1;
	}
	missing = target - total;
	if (missing <= 0)
		return;
	for (i = col; i < col + span; i++) {
		weight = weights[i] > 0 ? weights[i] : 1;
		add = (int32_t)((int64_t)missing * weight / total_weight);
		values[i] += add;
		missing -= add;
		total_weight -= weight;
	}
}

static void
html_layout_table_measure(html_layout_ctx_t *ctx, const html_node_t *table,
    html_style_state_t style, html_table_geometry_t *geo, int32_t avail,
    int depth)
{
	css_computed_t cc;
	html_intrinsic_t size;
	html_style_state_t row_style, cell_style;
	const html_node_t *row, *cell, *child;
	int32_t edges[4], border, extra, min, pref, requested;
	int col, span, pass;

	for (pass = 0; pass < 2; pass++) {
		row = NULL;
		while ((row = html_layout_table_next_row(table, row)) != NULL) {
			if (row->parent != table) {
				html_layout_compute_css(ctx, row->parent, &cc);
				if (cc.display_none)
					continue;
			}
			html_layout_compute_css(ctx, row, &cc);
			if (cc.display_none)
				continue;
			row_style = style;
			html_layout_apply_css(&row_style, &cc);
			col = 0;
			for (cell = row->first_child; cell != NULL &&
			    col < HTML_TABLE_MAX_COLS;
			    cell = cell->next_sibling) {
				if (cell->tag != HTML_TAG_TD &&
				    cell->tag != HTML_TAG_TH)
					continue;
				html_layout_compute_css(ctx, cell, &cc);
				if (cc.display_none)
					continue;
				span = html_layout_span_attr(cell, "colspan",
				    HTML_TABLE_MAX_COLS - col);
				if (span < 1)
					span = 1;
				if (col + span > geo->cols)
					geo->cols = col + span;
				if ((pass == 0 && span != 1) ||
				    (pass == 1 && span == 1)) {
					col += span;
					continue;
				}
				cell_style = row_style;
				html_layout_table_cell_style(cell, &cell_style,
				    &cc);
				memset(&size, 0, sizeof(size));
				for (child = cell->first_child; child != NULL;
				    child = child->next_sibling) {
					html_layout_intrinsic_node(ctx, child,
					    cell_style, &size, depth + 1);
				}
				html_layout_intrinsic_break(&size);
				html_layout_table_cell_edges(&cc, geo, edges,
				    &border);
				extra = edges[1] + edges[3] + 2 * border;
				min = size.min + extra;
				pref = size.pref + extra;
				if (cc.set & CSS_PROP_WIDTH) {
					requested = html_layout_table_length(
					    cc.width, cc.width_pct, avail);
					requested += extra;
					if (requested > pref)
						pref = requested;
				}
				if (cc.set & CSS_PROP_MIN_WIDTH) {
					requested = html_layout_table_length(
					    cc.min_width, cc.min_width_pct,
					    avail) + extra;
					if (requested > min)
						min = requested;
				}
				if (min < 1)
					min = 1;
				if (min > HTML_TABLE_MAX_DIM)
					min = HTML_TABLE_MAX_DIM;
				if (pref < min)
					pref = min;
				if (pref > HTML_TABLE_MAX_DIM)
					pref = HTML_TABLE_MAX_DIM;
				min -= (span - 1) * geo->spacing_x;
				pref -= (span - 1) * geo->spacing_x;
				html_layout_table_grow(geo->min, geo->pref,
				    col, span, min);
				html_layout_table_grow(geo->pref, geo->pref,
				    col, span, pref);
				col += span;
			}
		}
	}
}

static int32_t
html_layout_table_widths(html_table_geometry_t *geo, const css_computed_t *cc,
    int32_t avail)
{
	int64_t flex;
	int32_t min, pref, overhead, target, spare, room, add, weight;
	int i, widest;

	overhead = 2 * geo->border + (geo->cols + 1) * geo->spacing_x;
	if (cc->set & CSS_PROP_PADDING)
		overhead += cc->pad_left + cc->pad_right;
	min = 0;
	pref = 0;
	widest = 0;
	for (i = 0; i < geo->cols; i++) {
		if (geo->pref[i] < geo->min[i])
			geo->pref[i] = geo->min[i];
		min += geo->min[i];
		pref += geo->pref[i];
		if (geo->pref[i] > geo->pref[widest])
			widest = i;
	}
	target = pref + overhead;
	if (target > avail)
		target = avail;
	if (cc->set & CSS_PROP_WIDTH)
		target = html_layout_table_length(cc->width, cc->width_pct,
		    avail);
	if (cc->set & CSS_PROP_MAX_WIDTH) {
		room = html_layout_table_length(cc->max_width,
		    cc->max_width_pct, avail);
		if (target > room)
			target = room;
	}
	if (cc->set & CSS_PROP_MIN_WIDTH) {
		room = html_layout_table_length(cc->min_width,
		    cc->min_width_pct, avail);
		if (target < room)
			target = room;
	}
	if (target < min + overhead)
		target = min + overhead;
	spare = target - overhead - min;
	room = pref - min;
	for (i = 0; i < geo->cols; i++) {
		geo->width[i] = geo->min[i];
		weight = geo->pref[i] - geo->min[i];
		add = room > 0 ? (int32_t)((int64_t)spare * weight / room) : 0;
		if (add > weight)
			add = weight;
		geo->width[i] += add;
		spare -= add;
		room -= weight;
	}
	/* Wrappable text columns receive the remaining space. */
	flex = 0;
	for (i = 0; i < geo->cols; i++)
		flex += geo->pref[i] - geo->min[i];
	if (flex == 0) {
		geo->width[widest] += spare;
	} else {
		for (i = 0; i < geo->cols; i++) {
			weight = geo->pref[i] - geo->min[i];
			add = flex > 0 ?
			    (int32_t)((int64_t)spare * weight / flex) : 0;
			geo->width[i] += add;
			spare -= add;
			flex -= weight;
		}
	}
	return (target);
}

static int32_t
html_layout_table_cells(html_layout_ctx_t *ctx, const html_node_t *cell,
    html_style_state_t style, const css_computed_t *cc,
    const html_table_geometry_t *geo, int32_t x, int32_t y, int32_t w,
    html_layout_range_t *range)
{
	html_layout_ctx_t saved;
	int32_t edges[4], border, bottom, height;

	saved = *ctx;
	html_layout_table_cell_edges(cc, geo, edges, &border);
	ctx->margin_left = x + edges[3] + border;
	ctx->max_width = x + w - edges[1] - border;
	if (ctx->max_width <= ctx->margin_left)
		ctx->max_width = ctx->margin_left + 1;
	ctx->cursor_x = ctx->margin_left;
	ctx->cursor_y = y + edges[0] + border;
	ctx->line_h = 0;
	ctx->pending_space = 0;
	ctx->at_line_start = 1;
	ctx->owed_space = 0;
	style.indent_x = ctx->margin_left;
	html_layout_table_cell_style(cell, &style, cc);
	html_layout_range_mark(ctx, range);
	ctx->depth++;
	html_layout_children(ctx, cell, style);
	ctx->depth--;
	html_layout_range_finish(ctx, range);
	html_layout_center_range(range, cell, style.indent_x, ctx->max_width,
	    style.text_align);
	bottom = ctx->cursor_y;
	if (!ctx->at_line_start)
		bottom += ctx->line_h > 0 ? ctx->line_h :
		    html_layout_style_h(ctx, &style);
	bottom += edges[2] + border;
	height = (cc->set & CSS_PROP_HEIGHT) && !cc->height_pct ?
	    cc->height : 0;
	if (height + y > bottom)
		bottom = height + y;
	*ctx = saved;
	return (bottom);
}

static int32_t
html_layout_table_row(html_layout_ctx_t *ctx, const html_node_t *row,
    html_style_state_t style, const html_table_geometry_t *geo,
    int32_t left, int32_t top, int32_t width)
{
	html_layout_range_t ranges[HTML_TABLE_MAX_COLS];
	html_layout_box_t *fills[HTML_TABLE_MAX_COLS];
	html_layout_box_t *frames[HTML_TABLE_MAX_COLS], *row_fill;
	const html_node_t *cell, *saved_source;
	css_computed_t cc;
	int32_t bottoms[HTML_TABLE_MAX_COLS], edges[4];
	int32_t x, w, bottom, border, height, dy;
	int aligns[HTML_TABLE_MAX_COLS];
	int col, span, i, count;

	if (row->parent != NULL && row->parent->tag != HTML_TAG_TABLE) {
		html_layout_compute_css(ctx, row->parent, &cc);
		if (cc.display_none)
			return (top);
	}
	html_layout_compute_css(ctx, row, &cc);
	if (cc.display_none)
		return (top);
	html_layout_apply_css(&style, &cc);
	saved_source = ctx->source_node;
	ctx->source_node = row;
	row_fill = NULL;
	if ((cc.set & CSS_PROP_BGCOLOR) && (cc.bgcolor >> 24))
		row_fill = html_layout_add_box(ctx, left, top, width, 0,
		    cc.bgcolor, HTML_BOX_FILL);
	height = (cc.set & CSS_PROP_HEIGHT) && !cc.height_pct ? cc.height : 0;
	bottom = top + height;
	x = left;
	col = 0;
	count = 0;
	for (cell = row->first_child; cell != NULL && col < geo->cols;
	    cell = cell->next_sibling) {
		if (cell->tag != HTML_TAG_TD && cell->tag != HTML_TAG_TH)
			continue;
		html_layout_compute_css(ctx, cell, &cc);
		if (cc.display_none)
			continue;
		span = html_layout_span_attr(cell, "colspan", geo->cols - col);
		if (span < 1)
			span = 1;
		w = (span - 1) * geo->spacing_x;
		for (i = col; i < col + span; i++)
			w += geo->width[i];
		ctx->source_node = cell;
		fills[count] = NULL;
		frames[count] = NULL;
		if ((cc.set & CSS_PROP_BGCOLOR) && (cc.bgcolor >> 24))
			fills[count] = html_layout_add_box(ctx, x, top, w, 0,
			    cc.bgcolor, HTML_BOX_FILL);
		html_layout_table_cell_edges(&cc, geo, edges, &border);
		if (border > 0)
			frames[count] = html_layout_add_box(ctx, x, top, w, 0,
			    (cc.set & CSS_PROP_BORDER_COLOR) ? cc.border_color :
			    HTML_COLOR_CELL_BORDER, HTML_BOX_STROKE);
		bottoms[count] = html_layout_table_cells(ctx, cell, style,
		    &cc, geo, x, top, w, &ranges[count]);
		aligns[count] = cc.vertical_align;
		if (bottoms[count] > bottom)
			bottom = bottoms[count];
		count++;
		x += w + geo->spacing_x;
		col += span;
	}
	for (i = 0; i < count; i++) {
		dy = bottom - bottoms[i];
		if (aligns[i] == CSS_VALIGN_TOP)
			dy = 0;
		else if (aligns[i] != CSS_VALIGN_BOTTOM)
			dy /= 2;
		if (dy != 0)
			html_layout_range_shift(&ranges[i], dy);
		if (fills[i] != NULL)
			fills[i]->rect.height = bottom - top;
		if (frames[i] != NULL)
			frames[i]->rect.height = bottom - top;
	}
	if (row_fill != NULL)
		row_fill->rect.height = bottom - top;
	ctx->source_node = saved_source;
	return (bottom);
}

static void
html_layout_table(html_layout_ctx_t *ctx, const html_node_t *table,
    html_style_state_t style, const css_computed_t *cc, int align)
{
	html_table_geometry_t geo;
	html_style_state_t cap_style;
	html_layout_box_t *fill, *frame;
	const html_node_t *row, *caption;
	int32_t left, avail, width, top, y, pad_top, pad_bottom;
	int32_t pad_left, pad_right, saved_margin, saved_max, bottom;

	html_layout_table_geometry(table, cc, &geo);
	avail = ctx->max_width - style.indent_x;
	if ((cc->set & CSS_PROP_MARGIN_LEFT) && cc->margin_left >= 0)
		avail -= cc->margin_left;
	if ((cc->set & CSS_PROP_MARGIN_RIGHT) && cc->margin_right >= 0)
		avail -= cc->margin_right;
	html_layout_table_measure(ctx, table, style, &geo, avail, ctx->depth);
	if (geo.cols == 0) {
		html_layout_children(ctx, table, style);
		return;
	}
	if (!ctx->at_line_start)
		html_layout_new_line(ctx, 0);
	html_layout_flush_space(ctx);
	width = html_layout_table_widths(&geo, cc, avail);
	left = style.indent_x;
	if ((cc->set & CSS_PROP_MARGIN_LEFT) && cc->margin_left >= 0)
		left += cc->margin_left;
	if ((cc->set & CSS_PROP_MARGIN_LEFT) && cc->margin_left == -1)
		align = (cc->set & CSS_PROP_MARGIN_RIGHT) &&
		    cc->margin_right == -1 ? CSS_ALIGN_CENTER : CSS_ALIGN_RIGHT;
	if (width < avail && align != CSS_ALIGN_LEFT)
		left += align == CSS_ALIGN_CENTER ? (avail - width) / 2 :
		    avail - width;
	saved_margin = ctx->margin_left;
	saved_max = ctx->max_width;
	for (caption = table->first_child; caption != NULL;
	    caption = caption->next_sibling) {
		if (caption->tag != HTML_TAG_CAPTION)
			continue;
		ctx->margin_left = left;
		ctx->cursor_x = left;
		ctx->max_width = left + width;
		cap_style = style;
		cap_style.indent_x = left;
		cap_style.text_align = CSS_ALIGN_CENTER;
		html_layout_node(ctx, caption, cap_style);
		if (!ctx->at_line_start)
			html_layout_new_line(ctx, 0);
	}
	ctx->max_width = saved_max;
	ctx->margin_left = saved_margin;
	pad_top = 0;
	pad_bottom = 0;
	pad_left = 0;
	pad_right = 0;
	if (cc->set & CSS_PROP_PADDING) {
		pad_top = cc->pad_top;
		pad_bottom = cc->pad_bottom;
		pad_left = cc->pad_left;
		pad_right = cc->pad_right;
	}
	top = ctx->cursor_y;
	fill = NULL;
	frame = NULL;
	if ((cc->set & CSS_PROP_BGCOLOR) && (cc->bgcolor >> 24))
		fill = html_layout_add_box(ctx, left, top, width, 0,
		    cc->bgcolor, HTML_BOX_FILL);
	if (geo.border > 0)
		frame = html_layout_add_box(ctx, left, top, width, 0,
		    (cc->set & CSS_PROP_BORDER_COLOR) ? cc->border_color :
		    HTML_COLOR_CELL_BORDER, HTML_BOX_STROKE);
	y = top + geo.border + pad_top + geo.spacing_y;
	style.indent_x = left + geo.border + pad_left + geo.spacing_x;
	row = NULL;
	while ((row = html_layout_table_next_row(table, row)) != NULL) {
		bottom = html_layout_table_row(ctx, row, style, &geo,
		    style.indent_x, y, width - 2 * geo.border - pad_left -
		    pad_right - 2 * geo.spacing_x);
		if (bottom > y)
			y = bottom + geo.spacing_y;
	}
	y += geo.border + pad_bottom;
	if ((cc->set & CSS_PROP_HEIGHT) && !cc->height_pct &&
	    y - top < cc->height)
		y = top + cc->height;
	if (fill != NULL)
		fill->rect.height = y - top;
	if (frame != NULL)
		frame->rect.height = y - top;
	ctx->margin_left = saved_margin;
	ctx->cursor_y = y;
	ctx->cursor_x = saved_margin;
	ctx->line_h = 0;
	ctx->at_line_start = 1;
	ctx->owed_space = 0;
	ctx->pending_space = 0;
	if (y > ctx->layout->content_height)
		ctx->layout->content_height = y;
	if (left + width > ctx->layout->content_width)
		ctx->layout->content_width = left + width;
}

#define HTML_SVG_DEF_W		300
#define HTML_SVG_DEF_H		150
#define HTML_SVG_MAX_DIM	4096

static int32_t
html_layout_len_attr(const char *s)
{
	int32_t	v;

	if (s == NULL) {
		return (0);
	}
	v = (int32_t)atoi(s);
	if (v <= 0) {
		return (0);
	}
	if (v > HTML_SVG_MAX_DIM) {
		v = HTML_SVG_MAX_DIM;
	}
	return (v);
}

static void
html_layout_svg_box(html_layout_ctx_t *ctx, const html_node_t *node,
    const html_style_state_t *style)
{
	html_layout_box_t	*box;
	const char		*src;
	int32_t			w, h;

	w = html_layout_len_attr(html_node_get_attr(node, "width"));
	h = html_layout_len_attr(html_node_get_attr(node, "height"));
	if (w == 0 || h == 0) {
		w = HTML_SVG_DEF_W;
		h = HTML_SVG_DEF_H;
	}

	if (!ctx->at_line_start) {
		html_layout_new_line(ctx, 0);
	}
	html_layout_block_space(ctx, 4);
	html_layout_flush_space(ctx);

	box = html_layout_add_box(ctx, style->indent_x, ctx->cursor_y, w, h,
	    HTML_COLOR_MUTED, HTML_BOX_IMAGE);
	if (box != NULL) {
		src = (node->text != NULL) ? node->text : "";
		box->ref = html_layout_copy(ctx, src);
	}

	ctx->cursor_y += h + 6;
	ctx->cursor_x = ctx->margin_left;
	ctx->at_line_start = 1;
	ctx->owed_space = 0;
	html_layout_block_space(ctx, 6);
}
#define HTML_IMG_DEF_W		64
#define HTML_IMG_DEF_H		64
#define HTML_IMG_GAP		2

static void
html_layout_img_box(html_layout_ctx_t *ctx, const html_node_t *node,
    const html_style_state_t *style, const css_computed_t *cc)
{
	html_layout_box_t	*box;
	const char		*src;
	const char		*alt;
	int32_t			 nat_w, nat_h;
	int32_t			 avail;
	int32_t			 w, h;
	int32_t			 sp;
	int32_t border, outer_w, outer_h, pad_left, pad_right;
	int32_t pad_top, pad_bottom;
	int			 have_nat;
	int block;

	src = html_node_get_attr(node, "src");
	if (src == NULL || src[0] == '\0') {
		alt = html_node_get_attr(node, "alt");
		if (alt != NULL && alt[0] != '\0') {
			html_style_state_t	alt_style;

			alt_style = *style;
			alt_style.color = HTML_COLOR_MUTED;
			html_layout_format_text(ctx, alt, &alt_style);
		}
		return;
	}

	w = html_layout_len_attr(html_node_get_attr(node, "width"));
	h = html_layout_len_attr(html_node_get_attr(node, "height"));
	avail = ctx->max_width - style->indent_x;
	if (cc->set & CSS_PROP_WIDTH)
		w = html_layout_table_length(cc->width, cc->width_pct, avail);
	if ((cc->set & CSS_PROP_HEIGHT) && !cc->height_pct)
		h = cc->height;
	border = (cc->set & CSS_PROP_BORDER) ? cc->border_width : 0;
	pad_left = 0;
	pad_right = 0;
	pad_top = 0;
	pad_bottom = 0;
	if (cc->set & CSS_PROP_PADDING) {
		pad_left = cc->pad_left;
		pad_right = cc->pad_right;
		pad_top = cc->pad_top;
		pad_bottom = cc->pad_bottom;
	}
	block = (cc->set & CSS_PROP_DISPLAY) && cc->display == 1;

	nat_w = 0;
	nat_h = 0;
	have_nat = 0;
	if (ctx->image_size != NULL && (w == 0 || h == 0)) {
		have_nat = (ctx->image_size(ctx->image_size_user, src,
		    &nat_w, &nat_h) == 0 && nat_w > 0 && nat_h > 0);
	}

	if (!have_nat && (w == 0 || h == 0)) {
		ctx->layout->images_estimated++;
	}

	if (w == 0 && h == 0) {
		if (have_nat) {
			w = nat_w;
			h = nat_h;
		} else {
			w = HTML_IMG_DEF_W;
			h = HTML_IMG_DEF_H;
		}
	} else if (w == 0) {
		w = have_nat ? (int32_t)(((int64_t)h * nat_w) / nat_h) : h;
	} else if (h == 0) {
		h = have_nat ? (int32_t)(((int64_t)w * nat_h) / nat_w) : w;
	}
	if (w <= 0) {
		w = HTML_IMG_DEF_W;
	}
	if (h <= 0) {
		h = HTML_IMG_DEF_H;
	}

	avail -= 2 * border + pad_left + pad_right;
	if (avail < HTML_IMG_GAP + 1) {
		avail = HTML_IMG_GAP + 1;
	}
	if (w > avail) {
		h = (int32_t)(((int64_t)h * avail) / w);
		w = avail;
		if (h <= 0) {
			h = 1;
		}
	}
	if (w > HTML_SVG_MAX_DIM) {
		w = HTML_SVG_MAX_DIM;
	}
	if (h > HTML_SVG_MAX_DIM) {
		h = HTML_SVG_MAX_DIM;
	}

	outer_w = w + 2 * border + pad_left + pad_right;
	outer_h = h + 2 * border + pad_top + pad_bottom;
	if (block && !ctx->at_line_start)
		html_layout_new_line(ctx, 0);
	sp = (ctx->owed_space != 0 && ctx->at_line_start == 0) ?
	    html_layout_text_w(ctx, " ", style->font_px) : 0;
	if (!style->nowrap && ctx->at_line_start == 0 &&
	    ctx->cursor_x + sp + outer_w >
	    ctx->max_width) {
		html_layout_new_line(ctx, ctx->line_h);
		sp = 0;
	}
	ctx->cursor_x += sp;
	ctx->owed_space = 0;
	html_layout_flush_space(ctx);
	if (border > 0)
		html_layout_add_box(ctx, ctx->cursor_x, ctx->cursor_y,
		    outer_w, outer_h,
		    (cc->set & CSS_PROP_BORDER_COLOR) ? cc->border_color :
		    style->color, HTML_BOX_STROKE);

	box = html_layout_add_box(ctx, ctx->cursor_x + border + pad_left,
	    ctx->cursor_y + border + pad_top, w, h,
	    HTML_COLOR_MUTED, HTML_BOX_IMAGE);
	if (box != NULL) {
		box->ref = html_layout_copy(ctx, src);
	}

	if (style->href != NULL) {
		html_layout_add_link(ctx, style->href, ctx->cursor_x,
		    ctx->cursor_y, outer_w, outer_h);
	}

	ctx->cursor_x += outer_w;
	ctx->at_line_start = 0;
	if (outer_h + (block ? 0 : HTML_IMG_GAP) > ctx->line_h) {
		ctx->line_h = outer_h + (block ? 0 : HTML_IMG_GAP);
	}
	if (block)
		html_layout_new_line(ctx, 0);
}

static const char *
css_iface_tag(const void *n)
{
	const html_node_t	*node = n;

	return ((node != NULL && node->tag_name != NULL) ?
	    node->tag_name : "");
}

static const char *
css_iface_attr(const void *n, const char *key)
{
	return (html_node_get_attr((const html_node_t *)n, key));
}

static const void *
css_iface_parent(const void *n)
{
	return (((const html_node_t *)n)->parent);
}

/*
 * Previous *element* sibling.  Text nodes are skipped here rather than in the
 * matcher: CSS has no concept of them, so "h1 + p" must match across the
 * whitespace between the two tags, which the parser keeps as a text node.
 */
static const void *
css_iface_prev(const void *n)
{
	const html_node_t	*p = ((const html_node_t *)n)->prev_sibling;

	while (p != NULL && p->tag == HTML_TAG_TEXT) {
		p = p->prev_sibling;
	}
	return (p);
}

static const css_node_iface_t html_css_iface = {
	css_iface_tag,
	css_iface_attr,
	css_iface_parent,
	css_iface_prev
};

/* Author CSS overrides HTML presentation hints. */
static void
html_layout_compute_css(html_layout_ctx_t *ctx, const html_node_t *node,
    css_computed_t *cc)
{
	const char *value;
	char declaration[96];
	int32_t length;
	int result;

	memset(cc, 0, sizeof(*cc));
	result = -1;
	if (ctx->css_sheet != NULL) {
		if (ctx->profile != NULL)
			ctx->profile(ctx->profile_user, HTML_PROFILE_CSS_MATCH,
			    1, 1);
		result = css_compute_cached((css_sheet_t *)ctx->css_sheet,
		    &html_css_iface, node, cc);
		if (ctx->profile != NULL)
			ctx->profile(ctx->profile_user, HTML_PROFILE_CSS_MATCH,
			    0, 1);
	}
	if (result != 0) {
		value = html_node_get_attr(node, "style");
		if (value != NULL)
			(void)css_apply_declarations(cc, value,
			    HTML_FONT_PX_BASE, HTML_FONT_PX_BASE);
	}
	value = html_node_get_attr(node, "bgcolor");
	if (!(cc->set & CSS_PROP_BGCOLOR) && value != NULL &&
	    strlen(value) < 64 && strchr(value, ';') == NULL) {
		snprintf(declaration, sizeof(declaration),
		    "background-color:%s", value);
		(void)css_apply_declarations(cc, declaration,
		    HTML_FONT_PX_BASE, HTML_FONT_PX_BASE);
	}
	value = html_node_get_attr(node, "width");
	if (!(cc->set & CSS_PROP_WIDTH) && value != NULL) {
		length = html_layout_table_attr(node, "width", 0);
		cc->width = length;
		cc->width_pct = strchr(value, '%') != NULL;
		cc->set |= CSS_PROP_WIDTH;
	}
	value = html_node_get_attr(node, "height");
	if (!(cc->set & CSS_PROP_HEIGHT) && value != NULL) {
		cc->height = html_layout_table_attr(node, "height", 0);
		cc->height_pct = strchr(value, '%') != NULL;
		cc->set |= CSS_PROP_HEIGHT;
	}
	value = html_node_get_attr(node, "align");
	if (!(cc->set & CSS_PROP_TEXT_ALIGN) && value != NULL) {
		if (strcasecmp(value, "center") == 0)
			cc->text_align = CSS_ALIGN_CENTER;
		else if (strcasecmp(value, "right") == 0)
			cc->text_align = CSS_ALIGN_RIGHT;
		else
			cc->text_align = CSS_ALIGN_LEFT;
		cc->set |= CSS_PROP_TEXT_ALIGN;
	}
	value = html_node_get_attr(node, "valign");
	if (value == NULL && (node->tag == HTML_TAG_TD ||
	    node->tag == HTML_TAG_TH) && node->parent != NULL)
		value = html_node_get_attr(node->parent, "valign");
	if (!(cc->set & CSS_PROP_VERTICAL_ALIGN) && value != NULL) {
		if (strcasecmp(value, "top") == 0)
			cc->vertical_align = CSS_VALIGN_TOP;
		else if (strcasecmp(value, "bottom") == 0)
			cc->vertical_align = CSS_VALIGN_BOTTOM;
		else
			cc->vertical_align = CSS_VALIGN_MIDDLE;
		cc->set |= CSS_PROP_VERTICAL_ALIGN;
	}
	if (html_node_get_attr(node, "hidden") != NULL)
		cc->display_none = 1;
}

static void
html_layout_apply_css(html_style_state_t *style, const css_computed_t *cc)
{
	if ((cc->set & CSS_PROP_COLOR) != 0) {
		style->color = cc->color;
	}
	/*
	 * The size is already a bounded length in pixels by the time it gets
	 * here, so it is taken as declared - that is the whole point of the
	 * layout speaking pixels.
	 */
	if ((cc->set & CSS_PROP_FONT_SIZE) != 0) {
		style->font_px = cc->font_px;
	}
	if ((cc->set & CSS_PROP_LINE_HEIGHT) != 0) {
		style->line_px = cc->line_px;
		style->line_scale = cc->line_scale;
	}
	if ((cc->set & CSS_PROP_BOLD) != 0) {
		style->bold = cc->bold;
	}
	if ((cc->set & CSS_PROP_UNDERLINE) != 0) {
		style->underline = cc->underline;
	}
	if ((cc->set & CSS_PROP_STRIKE) != 0) {
		style->strike = cc->strike;
	}
	if (cc->set & CSS_PROP_TEXT_ALIGN)
		style->text_align = cc->text_align;
	if (cc->set & CSS_PROP_WHITE_SPACE)
		style->nowrap = cc->nowrap;
}

static void
html_layout_apply_css_block(html_layout_ctx_t *ctx, const html_node_t *node,
    const css_computed_t *cc, int32_t *space_before,
    int32_t *space_after, int *centered)
{
	if ((cc->set & CSS_PROP_BGCOLOR) != 0 &&
	    ctx->layout->has_page_bg == 0 &&
	    (node->tag == HTML_TAG_BODY || node->tag == HTML_TAG_HTML)) {
		ctx->layout->page_bg = cc->bgcolor;
		ctx->layout->has_page_bg = 1;
	}
	if (cc->set & CSS_PROP_TEXT_ALIGN)
		*centered = cc->text_align;
	if ((cc->set & CSS_PROP_MARGIN_TOP) != 0 && cc->margin_top >= 0) {
		*space_before = cc->margin_top;
	}
	if ((cc->set & CSS_PROP_MARGIN_BOTTOM) != 0 && cc->margin_bottom >= 0) {
		*space_after = cc->margin_bottom;
	}
}

static void
html_layout_node_content(html_layout_ctx_t *ctx, const html_node_t *node,
			 html_style_state_t cur_style);

static void
html_layout_node(html_layout_ctx_t *ctx, const html_node_t *node,
    html_style_state_t cur_style)
{
	const html_node_t *saved;

	saved = ctx->source_node;
	ctx->source_node = node;
	html_layout_node_content(ctx, node, cur_style);
	ctx->source_node = saved;
}

static void
html_layout_node_content(html_layout_ctx_t *ctx, const html_node_t *node,
			 html_style_state_t cur_style)
{
	html_style_state_t	style;
	html_layout_range_t range;
	html_layout_box_t *bg_box, *border_box;
	const char		*attr;
	css_computed_t		cc;
	int32_t			space_before, space_after, quote_top;
	int32_t			box_w, box_h, saved_max_width;
	int32_t pad_left, pad_right, pad_top, pad_bottom;
	int32_t border, outer_x, outer_w, limit, margin_right;
	uint32_t		css_bg_color;
	int			have_css;
	int			css_bg;
	int			is_block, is_table, centered, pushed_list;

	if (node == NULL || ctx->depth >= HTML_LAYOUT_MAX_DEPTH ||
	    html_node_get_attr(node, "hidden") != NULL) {
		return;
	}

	if (node->tag == HTML_TAG_TEXT) {
		html_layout_format_text(ctx, node->text, &cur_style);
		return;
	}

	css_bg = 0;
	css_bg_color = 0;
	html_layout_compute_css(ctx, node, &cc);
	/* The display value matters: the bit also marks block and flex. */
	if (cc.display_none)
		return;
	have_css = 1;

	style = cur_style;
	is_block = 0;
	is_table = 0;
	centered = cur_style.text_align;
	pushed_list = 0;
	space_before = 0;
	space_after = 0;

	switch (node->tag) {
	/*
	 * Metadata and non-HTML payloads.  The parser already discards raw
	 * text for style/script/template; dropping the elements here keeps
	 * stray attributes and <title> out of the page body.
	 *
	 * NOSCRIPT is not in this list: nothing here runs scripts, so its
	 * children are live content and must be walked like any other element.
	 */
	case HTML_TAG_HEAD:
	case HTML_TAG_TITLE:
	case HTML_TAG_STYLE:
	case HTML_TAG_SCRIPT:
	case HTML_TAG_TEMPLATE:
	case HTML_TAG_META:
	case HTML_TAG_LINK:
	case HTML_TAG_BASE:
	case HTML_TAG_COLGROUP:
	case HTML_TAG_COL:
	case HTML_TAG_PARAM:
	case HTML_TAG_SOURCE:
	case HTML_TAG_TRACK:
	case HTML_TAG_AREA:
	case HTML_TAG_WBR:
		return;

	case HTML_TAG_BR:
		html_layout_flush_space(ctx);
		html_layout_new_line(ctx, html_layout_text_h(ctx,
		    style.font_px));
		return;

	case HTML_TAG_HR:
		if (!ctx->at_line_start) {
			html_layout_new_line(ctx, 0);
		}
		html_layout_block_space(ctx, 6);
		html_layout_flush_space(ctx);
		html_layout_add_box(ctx, style.indent_x, ctx->cursor_y + 4,
		    ctx->max_width - style.indent_x, 1, HTML_COLOR_RULE,
		    HTML_BOX_HLINE);
		ctx->cursor_y += 10;
		ctx->cursor_x = ctx->margin_left;
		ctx->at_line_start = 1;
		ctx->owed_space = 0;
		html_layout_block_space(ctx, 6);
		return;

	case HTML_TAG_IMG:
		html_layout_apply_css(&style, &cc);
		html_layout_img_box(ctx, node, &style, &cc);
		return;

	case HTML_TAG_SVG:
		html_layout_svg_box(ctx, node, &style);
		return;

	case HTML_TAG_INPUT:
	case HTML_TAG_BUTTON:
	case HTML_TAG_TEXTAREA:
		html_layout_control(ctx, node, &style,
		    (have_css != 0) ? &cc : NULL);
		return;

	case HTML_TAG_H1:
		is_block = 1;
		style.font_px = HTML_FONT_PX_H1;
		style.bold = 1;
		space_before = 14;
		space_after = 12;
		break;
	case HTML_TAG_H2:
		is_block = 1;
		style.font_px = HTML_FONT_PX_H2;
		style.bold = 1;
		space_before = 12;
		space_after = 10;
		break;
	case HTML_TAG_H3:
	case HTML_TAG_H4:
	case HTML_TAG_H5:
	case HTML_TAG_H6:
		is_block = 1;
		style.font_px = HTML_FONT_PX_H3;
		style.bold = 1;
		space_before = 10;
		space_after = 8;
		break;

	case HTML_TAG_P:
		is_block = 1;
		space_before = 8;
		space_after = 8;
		break;

	case HTML_TAG_HTML:
	case HTML_TAG_BODY:
	case HTML_TAG_DIV:
	case HTML_TAG_ARTICLE:
	case HTML_TAG_SECTION:
	case HTML_TAG_NAV:
	case HTML_TAG_ASIDE:
	case HTML_TAG_HEADER:
	case HTML_TAG_FOOTER:
	case HTML_TAG_MAIN:
	case HTML_TAG_FIGURE:
	case HTML_TAG_FORM:
	case HTML_TAG_FIELDSET:
	case HTML_TAG_SELECT:
		is_block = 1;
		break;

	case HTML_TAG_FIGCAPTION:
	case HTML_TAG_ADDRESS:
		is_block = 1;
		style.color = HTML_COLOR_MUTED;
		space_after = 6;
		break;

	case HTML_TAG_LEGEND:
	case HTML_TAG_DT:
		is_block = 1;
		style.bold = 1;
		break;

	case HTML_TAG_DL:
		is_block = 1;
		space_before = 6;
		space_after = 6;
		break;
	case HTML_TAG_DD:
		is_block = 1;
		style.indent_x += HTML_INDENT_STEP;
		break;

	case HTML_TAG_OPTION:
		/* One choice per line so a <select> reads as a list. */
		is_block = 1;
		style.color = HTML_COLOR_MUTED;
		style.indent_x += HTML_INDENT_STEP;
		break;

	case HTML_TAG_UL:
	case HTML_TAG_OL:
		is_block = 1;
		style.indent_x += HTML_INDENT_STEP;
		space_before = 6;
		space_after = 6;
		if (ctx->list_depth < HTML_LIST_MAX_DEPTH) {
			int lvl = ctx->list_depth;
			ctx->list_ordered[lvl] = (node->tag == HTML_TAG_OL);
			ctx->list_index[lvl] = 1;
			if (node->tag == HTML_TAG_OL) {
				int32_t start = html_layout_span_attr(node,
				    "start", 100000);
				if (start > 0) {
					ctx->list_index[lvl] = start;
				}
			}
			ctx->list_depth++;
			pushed_list = 1;
		}
		break;
	case HTML_TAG_LI:
		is_block = 1;
		break;

	case HTML_TAG_BLOCKQUOTE:
		is_block = 1;
		style.indent_x += HTML_INDENT_STEP * 2;
		space_before = 6;
		space_after = 6;
		break;

	case HTML_TAG_PRE:
		is_block = 1;
		style.is_pre = 1;
		space_before = 6;
		space_after = 6;
		break;

	case HTML_TAG_TABLE:
		is_table = 1;
		break;
	case HTML_TAG_TR:
	case HTML_TAG_THEAD:
	case HTML_TAG_TBODY:
	case HTML_TAG_TFOOT:
	case HTML_TAG_CAPTION:
		/*
		 * Reached only for table parts outside a <table> - the table
		 * walker consumes them otherwise.  Laid out as plain blocks so
		 * the text still appears.
		 */
		is_block = 1;
		break;
	case HTML_TAG_TD:
		is_block = 1;
		break;
	case HTML_TAG_TH:
		is_block = 1;
		style.bold = 1;
		break;

	case HTML_TAG_CENTER:
		is_block = 1;
		centered = CSS_ALIGN_CENTER;
		style.text_align = CSS_ALIGN_CENTER;
		break;

	case HTML_TAG_A:
		attr = html_node_get_attr(node, "href");
		if (attr != NULL && attr[0] != '\0') {
			style.href = attr;
			style.color = HTML_COLOR_LINK;
			style.underline = 1;
		}
		break;

	case HTML_TAG_B:
	case HTML_TAG_STRONG:
		style.bold = 1;
		break;
	case HTML_TAG_I:
	case HTML_TAG_EM:
	case HTML_TAG_CITE:
	case HTML_TAG_VAR:
		/* No italic face in a 5x7 bitmap font; underline stands in. */
		style.underline = 1;
		break;
	case HTML_TAG_U:
	case HTML_TAG_INS:
		style.underline = 1;
		break;
	case HTML_TAG_DEL:
		style.strike = 1;
		break;
	case HTML_TAG_MARK:
		style.marked = 1;
		style.mark_color = HTML_COLOR_MARK;
		break;
	case HTML_TAG_SMALL:
		style.font_px = html_layout_font_smaller(style.font_px);
		break;
	case HTML_TAG_BIG:
		style.font_px = html_layout_font_larger(style.font_px);
		break;
	case HTML_TAG_SUB:
		style.voffset += style.font_px / HTML_SUBSUP_SHIFT_DIV;
		style.font_px = html_layout_font_smaller(style.font_px);
		break;
	case HTML_TAG_SUP:
		style.voffset -= style.font_px / HTML_SUBSUP_SHIFT_DIV;
		style.font_px = html_layout_font_smaller(style.font_px);
		break;
	case HTML_TAG_CODE:
	case HTML_TAG_KBD:
	case HTML_TAG_SAMP:
	case HTML_TAG_TT:
		/*
		 * The font is already fixed-pitch, so inline code only needs a
		 * colour cue.  is_pre is deliberately not set: that would keep
		 * source newlines and break wrapping mid-sentence.
		 */
		style.color = HTML_COLOR_MUTED;
		break;

	default:
		/* SPAN, FONT, LABEL, ABBR, Q, TIME, EMBED, UNKNOWN: inline. */
		break;
	}

	if (have_css != 0) {
		if ((cc.set & CSS_PROP_DISPLAY) != 0) {
			is_block = cc.display == 1;
		}
		html_layout_apply_css(&style, &cc);
		html_layout_apply_css_block(ctx, node, &cc, &space_before,
		    &space_after, &centered);
	}

	if (have_css != 0 && (cc.set & CSS_PROP_BGCOLOR) != 0 &&
	    node->tag != HTML_TAG_BODY && node->tag != HTML_TAG_HTML &&
	    (cc.bgcolor >> 24) != 0) {
		css_bg = 1;
		css_bg_color = cc.bgcolor;
	}

	box_w = 0;
	box_h = 0;
	if (have_css != 0) {
		if ((cc.set & CSS_PROP_WIDTH) != 0 && cc.width > 0) {
			box_w = cc.width_pct ?
			    (ctx->max_width - style.indent_x) * cc.width / 100 :
			    cc.width;
		}
		if ((cc.set & CSS_PROP_HEIGHT) != 0 && cc.height > 0 &&
		    cc.height_pct == 0) {
			box_h = cc.height;
		}
		if (box_w > HTML_SVG_MAX_DIM) {
			box_w = HTML_SVG_MAX_DIM;
		}
		if (box_h > HTML_SVG_MAX_DIM) {
			box_h = HTML_SVG_MAX_DIM;
		}
	}

	pad_left = 0;
	pad_right = 0;
	pad_top = 0;
	pad_bottom = 0;
	border = 0;
	margin_right = 0;
	if (is_block && !is_table && have_css) {
		if (cc.set & CSS_PROP_PADDING) {
			pad_left = cc.pad_left;
			pad_right = cc.pad_right;
			pad_top = cc.pad_top;
			pad_bottom = cc.pad_bottom;
		}
		if (cc.set & CSS_PROP_BORDER)
			border = cc.border_width;
		if ((cc.set & CSS_PROP_MARGIN_LEFT) && cc.margin_left >= 0) {
			style.indent_x += cc.margin_left;
		}
		if ((cc.set & CSS_PROP_MARGIN_RIGHT) && cc.margin_right >= 0) {
			margin_right = cc.margin_right;
		}
		if (cc.set & CSS_PROP_MAX_WIDTH) {
			limit = cc.max_width_pct
				    ? (ctx->max_width - style.indent_x) *
					  cc.max_width / 100
				    : cc.max_width;
			if (box_w == 0 || box_w > limit)
				box_w = limit;
		}
		if (cc.set & CSS_PROP_MIN_WIDTH) {
			limit = html_layout_table_length(cc.min_width,
			    cc.min_width_pct, ctx->max_width - style.indent_x);
			if (box_w < limit)
				box_w = limit;
		}
		if (box_w > 0 && cc.border_box &&
		    (cc.set & CSS_PROP_BOX_SIZING)) {
			box_w -= pad_left + pad_right + 2 * border;
			if (box_w < 1)
				box_w = 1;
		}
		if (box_w > 0 && (cc.set & CSS_PROP_MARGIN_LEFT) &&
		    cc.margin_left == -1) {
			limit = ctx->max_width - style.indent_x - box_w -
				pad_left - pad_right - 2 * border -
				margin_right;
			if (limit > 0)
				style.indent_x +=
				    (cc.set & CSS_PROP_MARGIN_RIGHT) &&
					    cc.margin_right == -1
					? limit / 2
					: limit;
		}
	}
	outer_x = style.indent_x;
	outer_w = box_w > 0 ? box_w + pad_left + pad_right + 2 * border
			    : ctx->max_width - outer_x - margin_right;
	if (outer_w < 1)
		outer_w = 1;

	if (is_table) {
		html_layout_block_space(ctx, space_before);
		ctx->depth++;
		style.text_align = CSS_ALIGN_LEFT;
		html_layout_table(ctx, node, style, &cc,
		    (cc.set & CSS_PROP_TEXT_ALIGN) ? cc.text_align :
		    cur_style.text_align);
		ctx->depth--;
		html_layout_block_space(ctx, space_after);
		return;
	}

	if (is_block) {
		if (!ctx->at_line_start) {
			html_layout_new_line(ctx, 0);
		}
		html_layout_block_space(ctx, space_before);
		ctx->margin_left = style.indent_x;
		ctx->cursor_x = ctx->margin_left;
		if (node->tag == HTML_TAG_LI) {
			html_layout_list_marker(ctx, &style);
			if (ctx->list_depth > 0) {
				ctx->list_index[ctx->list_depth - 1]++;
			}
		}
	}


	if (centered || node->tag == HTML_TAG_BLOCKQUOTE || css_bg != 0 ||
	    box_h > 0) {
		html_layout_flush_space(ctx);
	}
	quote_top = ctx->cursor_y;

	bg_box = NULL;
	if (css_bg != 0) {
		int32_t bw = outer_w;

		if (bw > 0) {
			bg_box =
			    html_layout_add_box(ctx, outer_x, quote_top, bw, 0,
						css_bg_color, HTML_BOX_FILL);
		}
	}

	border_box = NULL;
	if (border > 0) {
		border_box = html_layout_add_box(
		    ctx, outer_x, quote_top, outer_w, 0,
		    (cc.set & CSS_PROP_BORDER_COLOR) ? cc.border_color
						     : style.color,
		    HTML_BOX_STROKE);
	}
	style.indent_x += pad_left + border;
	if (is_block) {
		ctx->margin_left = style.indent_x;
		ctx->cursor_x = style.indent_x;
		ctx->cursor_y += pad_top + border;
	}
	saved_max_width = ctx->max_width;
	ctx->max_width -= pad_right + border + margin_right;
	if (box_w > 0 && style.indent_x + box_w < ctx->max_width) {
		ctx->max_width = style.indent_x + box_w;
	}

	ctx->depth++;
	html_layout_range_mark(ctx, &range);
	html_layout_children(ctx, node, style);
	html_layout_range_finish(ctx, &range);
	ctx->depth--;

	ctx->max_width = saved_max_width;

	if (is_block && !ctx->at_line_start) {
		html_layout_new_line(ctx, 0);
	}


	if (box_h > 0) {
		ctx->cursor_y = quote_top + box_h;
		ctx->at_line_start = 1;
		ctx->line_h = 0;
		if (ctx->cursor_y > ctx->layout->content_height) {
			ctx->layout->content_height = ctx->cursor_y;
		}
	}

	if (is_block) {
		ctx->cursor_y += pad_bottom + border;
		if (ctx->cursor_y > ctx->layout->content_height) {
			ctx->layout->content_height = ctx->cursor_y;
		}
	}
	if (border_box != NULL)
		border_box->rect.height = ctx->cursor_y - quote_top;
	if (bg_box != NULL) {
		bg_box->rect.height = (box_h > 0) ? box_h :
		    ctx->cursor_y - quote_top;

		if (bg_box->rect.y + bg_box->rect.height >
		    ctx->layout->content_height) {
			ctx->layout->content_height = bg_box->rect.y +
			    bg_box->rect.height;
		}
	}

	if (centered && is_block)
		html_layout_center_range(&range, node, style.indent_x,
		    ctx->max_width, centered);

	if (node->tag == HTML_TAG_BLOCKQUOTE && ctx->cursor_y > quote_top) {
		int32_t bar_x = style.indent_x - HTML_INDENT_STEP / 2;
		if (bar_x < 0) {
			bar_x = 0;
		}
		html_layout_add_box(ctx, bar_x, quote_top, 2,
		    ctx->cursor_y - quote_top, HTML_COLOR_QUOTE_BAR,
		    HTML_BOX_FILL);
	}

	if (pushed_list) {
		ctx->list_depth--;
	}
	if (is_block) {
		ctx->margin_left = cur_style.indent_x;
		ctx->cursor_x = ctx->margin_left;
		html_layout_block_space(ctx, space_after);
	}
}

/*
 * The width a run of text was laid out at.  A caret or a selection drawn by
 * the embedder has to be placed with the same measurement the layout used,
 * or it lands beside the character the user clicked.
 */
int
html_layout_text_metrics(const html_layout_t *layout, const char *text,
    int32_t font_px, html_text_metrics_t *out)
{
	if (layout == NULL || text == NULL || out == NULL) {
		return (-1);
	}
	memset(out, 0, sizeof(*out));
	if (layout->text_measure != NULL &&
	    layout->text_measure(layout->text_measure_user, text, font_px,
	    out) == 0 && out->width > 0) {
		return (0);
	}
	/*
	 * No host measurer, or one that could not answer: the fixed advance
	 * is still a usable answer, and a layout that refused to measure
	 * would fail to build at all.
	 */
	out->width = html_layout_text_w(NULL, text, font_px);
	out->height = html_layout_line_h(font_px);
	return (0);
}

int32_t
html_layout_text_width(const html_layout_t *layout, const char *text,
    int32_t font_px)
{
	html_text_metrics_t	m;

	if (html_layout_text_metrics(layout, text, font_px, &m) != 0) {
		return (0);
	}
	return (m.width);
}

html_layout_t *
html_layout_create(html_doc_t *doc, int32_t viewport_w, int32_t viewport_h)
{
	return (html_layout_create_ex(doc, viewport_w, viewport_h, NULL,
	    NULL, NULL, NULL));
}

html_layout_t *
html_layout_create_ex(html_doc_t *doc, int32_t viewport_w, int32_t viewport_h,
    html_image_size_fn size, void *size_user, html_text_measure_fn measure,
    void *measure_user)
{
	return (html_layout_create_profiled(doc, viewport_w, viewport_h,
	    size, size_user, measure, measure_user, NULL, NULL));
}

html_layout_t *
html_layout_create_profiled(html_doc_t *doc, int32_t viewport_w,
    int32_t viewport_h, html_image_size_fn size, void *size_user,
    html_text_measure_fn measure, void *measure_user,
    html_profile_fn profile, void *profile_user)
{
	html_layout_t		*layout;
	html_layout_ctx_t	ctx;
	html_style_state_t	initial_style;
	const html_node_t	*body_node;
	int32_t			max_width;

	if (doc == NULL || doc->root == NULL) {
		return (NULL);
	}
	max_width = viewport_w;
	if (max_width < 1) {
		max_width = 1;
	}
	if (viewport_h < 1) {
		viewport_h = 1;
	}

	layout = (html_layout_t *)malloc(sizeof(html_layout_t));
	if (layout == NULL) {
		return (NULL);
	}
	memset(layout, 0, sizeof(html_layout_t));
	layout->text_measure = measure;
	layout->text_measure_user = measure_user;

	memset(&ctx, 0, sizeof(ctx));
	ctx.layout = layout;
	ctx.profile = profile;
	ctx.profile_user = profile_user;
	ctx.image_size = size;
	ctx.image_size_user = size_user;
	ctx.text_measure = measure;
	ctx.text_measure_user = measure_user;
	ctx.max_width = max_width - HTML_MARGIN_LEFT / 2;
	ctx.cursor_x = HTML_MARGIN_LEFT;
	ctx.cursor_y = HTML_MARGIN_LEFT;
	ctx.margin_left = HTML_MARGIN_LEFT;
	ctx.at_line_start = 1;

	{
		css_sheet_t	*sheet;
		size_t		css_bytes;

		sheet = NULL;
		css_bytes = doc->stylesheet != NULL ?
		    strlen(doc->stylesheet) : 0;
		if (profile != NULL)
			profile(profile_user, HTML_PROFILE_CSS_PARSE, 1,
			    css_bytes);

		/*
		 * The real viewport goes in so @media queries resolve against
		 * the window the page is actually being laid out for.  Passing
		 * the wrong width here is worse than having no media support:
		 * the narrow-screen rules would win on a wide window.
		 */
		if (css_parse_ex(doc->stylesheet != NULL ? doc->stylesheet : "",
				 max_width, viewport_h, &sheet) == 0 &&
		    sheet != NULL) {
			layout->css_sheet = sheet;
			ctx.css_sheet = sheet;
		}
		if (profile != NULL)
			profile(profile_user, HTML_PROFILE_CSS_PARSE, 0,
			    css_bytes);
	}

	memset(&initial_style, 0, sizeof(initial_style));
	initial_style.font_px = HTML_FONT_PX_BASE;
	initial_style.color = HTML_COLOR_TEXT;
	initial_style.mark_color = HTML_COLOR_MARK;
	initial_style.indent_x = HTML_MARGIN_LEFT;

	/*
	 * Lay out <body> when the tree has one; otherwise the root, which is
	 * what a fragment without <html>/<body> parses to.  Searching only the
	 * root's children is enough - the parser never nests body deeper.
	 */
	if (profile != NULL)
		profile(profile_user, HTML_PROFILE_TREE, 1, 0);
	body_node = html_node_find(doc->root, HTML_TAG_BODY);
	if (body_node == NULL) {
		body_node = doc->root;
	}

	html_layout_node(&ctx, body_node, initial_style);

	if (!ctx.at_line_start) {
		ctx.cursor_y += (ctx.line_h > 0) ? ctx.line_h :
		    HTML_LINE_H_BASE;
	}
	if (ctx.cursor_y + HTML_MARGIN_LEFT > layout->content_height) {
		layout->content_height = ctx.cursor_y + HTML_MARGIN_LEFT;
	}
	if (layout->content_width < max_width) {
		layout->content_width = max_width;
	}
	if (profile != NULL)
		profile(profile_user, HTML_PROFILE_TREE, 0, 0);
	return (layout);
}

void
html_layout_free(html_layout_t *layout)
{
	html_layout_line_t	*line, *next_line;
	html_link_box_t		*link, *next_link;
	html_layout_box_t	*box, *next_box;
	html_ctrl_box_t		*ctrl, *next_ctrl;

	if (layout == NULL) {
		return;
	}

	line = layout->lines;
	while (line != NULL) {
		next_line = line->next;
		free(line->text);
		free(line->href);
		free(line);
		line = next_line;
	}

	link = layout->links;
	while (link != NULL) {
		next_link = link->next;
		free(link->href);
		free(link);
		link = next_link;
	}

	box = layout->boxes;
	while (box != NULL) {
		next_box = box->next;
		free(box->ref);
		free(box);
		box = next_box;
	}

	/*
	 * ctrl->node is not freed here: it points into the html_doc_t, which
	 * outlives the layout and is freed separately.  Freeing it would double
	 * free the whole DOM on the next navigation.
	 */
	ctrl = layout->ctrls;
	while (ctrl != NULL) {
		next_ctrl = ctrl->next;
		free(ctrl->label);
		free(ctrl);
		ctrl = next_ctrl;
	}
	layout->focus = NULL;

	if (layout->css_sheet != NULL) {
		css_free((css_sheet_t *)layout->css_sheet);
	}

	free(layout);
}

html_ctrl_box_t *
html_layout_ctrl_at(const html_layout_t *layout, int32_t doc_x, int32_t doc_y)
{
	html_ctrl_box_t	*c, *hit;

	if (layout == NULL) {
		return (NULL);
	}

	/*
	 * Last match wins, not first.  Controls are appended in document order
	 * and a later one is painted over an earlier one, so on the rare
	 * overlap the visible control is the one that must take the click.
	 */
	hit = NULL;
	for (c = layout->ctrls; c != NULL; c = c->next) {
		if (doc_x >= c->rect.x &&
		    doc_x < c->rect.x + c->rect.width &&
		    doc_y >= c->rect.y &&
		    doc_y < c->rect.y + c->rect.height) {
			hit = c;
		}
	}
	return (hit);
}

const html_node_t *
html_node_form(const html_node_t *node)
{
	const html_node_t	*a;
	int			guard;

	guard = HTML_LAYOUT_MAX_DEPTH * 2;
	for (a = node; a != NULL && guard-- > 0; a = a->parent) {
		if (a->tag == HTML_TAG_FORM) {
			return (a);
		}
	}
	return (NULL);
}

/*
 * Percent-encodes one field name or value into `out`.
 *
 * Everything outside the RFC 3986 unreserved set is escaped, and space becomes
 * '+' as application/x-www-form-urlencoded requires.  Encoding conservatively
 * matters more than encoding minimally: a raw '&' or '=' in a value silently
 * turns into an extra parameter, and the server sees a different query than
 * the user typed.
 *
 * Returns bytes written, or (size_t)-1 if the result would not fit.
 */
static size_t
html_form_encode(char *out, size_t max_out, const char *src)
{
	static const char	hex[] = "0123456789ABCDEF";
	size_t			n;

	n = 0;
	for (; *src != '\0'; src++) {
		unsigned char	c = (unsigned char)*src;

		if (isalnum(c) != 0 || c == '-' || c == '_' || c == '.' ||
		    c == '~') {
			if (n + 1 >= max_out) {
				return ((size_t)-1);
			}
			out[n++] = (char)c;
		} else if (c == ' ') {
			if (n + 1 >= max_out) {
				return ((size_t)-1);
			}
			out[n++] = '+';
		} else {
			if (n + 3 >= max_out) {
				return ((size_t)-1);
			}
			out[n++] = '%';
			out[n++] = hex[(c >> 4) & 0xf];
			out[n++] = hex[c & 0xf];
		}
	}
	out[n] = '\0';
	return (n);
}

/*
 * True when a control contributes a name=value pair to the submission.
 *
 * The rules that matter here: unnamed and disabled controls are skipped, an
 * unchecked checkbox or radio contributes nothing, and a submit button
 * contributes only if it is the one that was clicked - otherwise every button
 * on the form would be sent at once.
 */
static int
html_form_field_included(const html_node_t *node, const html_node_t *submitter)
{
	const char	*type;
	html_ctrl_kind_t kind;

	if (html_node_get_attr(node, "name") == NULL) {
		return (0);
	}
	if (html_node_get_attr(node, "disabled") != NULL) {
		return (0);
	}

	type = html_node_get_attr(node, "type");
	kind = html_ctrl_classify(node, type);

	switch (kind) {
	case HTML_CTRL_CHECKBOX:
	case HTML_CTRL_RADIO:
		return (html_node_get_attr(node, "checked") != NULL);
	case HTML_CTRL_SUBMIT:
	case HTML_CTRL_BUTTON:
		return (node == submitter);
	default:
		return (1);
	}
}

/*
 * The value a control submits.  A checkbox with no value= sends "on", which is
 * the HTML default and what server-side code checks for.
 */
static const char *
html_form_field_value(const html_node_t *node)
{
	const char		*v;
	html_ctrl_kind_t	kind;

	v = html_node_get_attr(node, "value");
	kind = html_ctrl_classify(node, html_node_get_attr(node, "type"));

	if (kind == HTML_CTRL_CHECKBOX || kind == HTML_CTRL_RADIO) {
		return ((v != NULL && v[0] != '\0') ? v : "on");
	}
	if (kind == HTML_CTRL_SELECT) {
		/*
		 * No dropdown UI exists, so the selected option cannot have
		 * been changed: the one marked selected in the markup is what
		 * is sent, falling back to the first option as a browser does.
		 */
		const html_node_t	*opt, *first = NULL;

		for (opt = node->first_child; opt != NULL;
		    opt = opt->next_sibling) {
			if (opt->tag != HTML_TAG_OPTION) {
				continue;
			}
			if (first == NULL) {
				first = opt;
			}
			if (html_node_get_attr(opt, "selected") != NULL) {
				first = opt;
				break;
			}
		}
		if (first != NULL) {
			const char	*ov = html_node_get_attr(first, "value");

			if (ov != NULL) {
				return (ov);
			}
			/*
			 * An <option> without value= submits its text.  Leaked
			 * on purpose is not an option here, so fall through to
			 * the empty string rather than strdup something the
			 * caller cannot free.
			 */
			if (first->first_child != NULL &&
			    first->first_child->text != NULL) {
				return (first->first_child->text);
			}
		}
		return ("");
	}
	return ((v != NULL) ? v : "");
}

int
html_form_submit_url(const html_node_t *form, const html_node_t *submitter,
    char *out, size_t max_out)
{
	const html_node_t	*node;
	const char		*action, *method;
	size_t			used, n;
	int			guard, nfields;
	char			sep;

	if (form == NULL || out == NULL || max_out < 2) {
		return (-1);
	}

	method = html_node_get_attr(form, "method");
	if (method != NULL && strcasecmp(method, "get") != 0) {
		/*
		 * POST needs a request body, and browser_http_request() only
		 * emits GET.  Refusing here is what lets the caller say so
		 * instead of silently sending the wrong request.
		 */
		return (-1);
	}

	action = html_node_get_attr(form, "action");
	if (action == NULL) {
		action = "";
	}

	/*
	 * A query already on the action is dropped, as HTML requires: the new
	 * query string replaces it.  Keeping it would double parameters on
	 * every resubmit.
	 */
	used = 0;
	for (; action[used] != '\0' && action[used] != '?' &&
	    action[used] != '#'; used++) {
		if (used + 1 >= max_out) {
			return (-1);
		}
		out[used] = action[used];
	}
	out[used] = '\0';

	sep = '?';
	nfields = 0;
	guard = HTML_FORM_MAX_FIELDS;

	/*
	 * Walks the form's subtree by pointer rather than recursing, and stops
	 * at the form's own boundary so a malformed document that never closes
	 * the form does not sweep in the rest of the page.
	 */
	node = form->first_child;
	while (node != NULL && guard-- > 0) {
		int	is_ctrl = (node->tag == HTML_TAG_INPUT ||
			    node->tag == HTML_TAG_BUTTON ||
			    node->tag == HTML_TAG_TEXTAREA ||
			    node->tag == HTML_TAG_SELECT);

		if (is_ctrl != 0 &&
		    html_form_field_included(node, submitter) != 0) {
			char	enc[HTML_FORM_FIELD_MAX];

			if (used + 1 >= max_out) {
				return (-1);
			}
			out[used++] = sep;
			sep = '&';

			n = html_form_encode(enc, sizeof(enc),
			    html_node_get_attr(node, "name"));
			if (n == (size_t)-1 || used + n + 2 >= max_out) {
				return (-1);
			}
			memcpy(out + used, enc, n);
			used += n;
			out[used++] = '=';

			n = html_form_encode(enc, sizeof(enc),
			    html_form_field_value(node));
			if (n == (size_t)-1 || used + n + 1 >= max_out) {
				return (-1);
			}
			memcpy(out + used, enc, n);
			used += n;
			out[used] = '\0';
			nfields++;
		}

		if (node->first_child != NULL && node->tag != HTML_TAG_SELECT) {
			node = node->first_child;
			continue;
		}
		while (node != NULL && node != form &&
		    node->next_sibling == NULL) {
			node = node->parent;
		}
		if (node == NULL || node == form) {
			break;
		}
		node = node->next_sibling;
	}

	/*
	 * A form with no fields still submits: "?" is what a browser sends, and
	 * dropping it would re-request the current page instead.
	 */
	if (nfields == 0 && used + 1 < max_out) {
		out[used++] = '?';
		out[used] = '\0';
	}
	return (0);
}

const html_node_t *
html_layout_node_at(const html_layout_t *layout, int32_t x, int32_t y)
{
	const html_node_t *node;
	html_ctrl_box_t *ctrl;
	const html_layout_line_t *line;
	const html_layout_box_t *box;

	if (layout == NULL)
		return (NULL);
	ctrl = html_layout_ctrl_at(layout, x, y);
	if (ctrl != NULL)
		return (ctrl->node);
	node = NULL;
	for (line = layout->lines; line; line = line->next) {
		if (x >= line->x && x < line->x + line->width && y >= line->y &&
		    y < line->y + line->height) {
			node = line->node;
		}
	}
	if (node == NULL) {
		for (box = layout->boxes; box; box = box->next) {
			if (x >= box->rect.x &&
			    x < box->rect.x + box->rect.width &&
			    y >= box->rect.y &&
			    y < box->rect.y + box->rect.height) {
				node = box->node;
			}
		}
	}
	if (node != NULL && node->tag == HTML_TAG_TEXT)
		node = node->parent;
	return (node);
}
