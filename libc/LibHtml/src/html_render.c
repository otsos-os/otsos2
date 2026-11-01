/* !DEFINES!

$define %type html_image_draw_fn as host callback that paints replaced elements
$define %func html_layout_render as procedure with args libg_context *, const html_layout *, int32_t, int32_t, int32_t, int32_t, int32_t, html_image_draw_fn, void *
$define %func html_layout_hit_test as function with args const html_layout *, int32_t, int32_t

*/

/* !SPACE!

$space %internal html_layout_render_boxes, html_layout_draw_placeholder
$space %internal html_render_ctrl
$space %export html_layout_render, html_layout_hit_test

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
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

#include <html.h>
#include <libg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Last-ditch advance, used only if a measurement comes back empty.  Every
 * real answer comes from the embedder's own font.
 */
#define HTML_GLYPH_ADVANCE	6

/*
 * Widest control text painted in one call.  Text past this is truncated, not
 * wrapped: a single-line field has nowhere to wrap to, and the visible window
 * is bounded by the field width anyway.
 */
#define HTML_CTRL_TEXT_MAX	512

/* Must match the layout's defaults; only used for placeholder text here. */
#define HTML_COLOR_CTRL_HINT	0xFF8C8880
#define HTML_COLOR_CARET	0xFF202020

static void
html_layout_draw_placeholder(libg_context_t *ctx, libg_rect_t r,
    uint32_t color)
{
	libgStrokeRect(ctx, r, color);
	if (r.height > 14) {
		libgLine(ctx, r.x, r.y + 7, r.x + r.width - 1, r.y + 7,
		    color);
	}
}

/*
 * Non-text geometry first, in one pass, so every rule and cell border ends up
 * beneath the glyphs regardless of the order layout emitted them in.
 */
static void
html_layout_render_boxes(libg_context_t *ctx, const html_layout_t *layout,
    int32_t view_x, int32_t view_y, int32_t view_h, int32_t scroll_y,
    html_image_draw_fn draw, void *draw_user)
{
	const html_layout_box_t	*box;
	libg_rect_t		r;
	int			painted;

	for (box = layout->boxes; box != NULL; box = box->next) {
		r = box->rect;
		r.y = r.y - scroll_y + view_y;
		r.x += view_x;
		if (r.y + r.height < view_y || r.y > view_y + view_h) {
			continue;
		}
		switch (box->kind) {
		case HTML_BOX_FILL:
			libgFillRect(ctx, r, box->color);
			break;
		case HTML_BOX_STROKE:
			libgStrokeRect(ctx, r, box->color);
			break;
		case HTML_BOX_HLINE:
			libgLine(ctx, r.x, r.y, r.x + r.width, r.y,
			    box->color);
			break;
		case HTML_BOX_IMAGE:
			painted = 0;
			if (draw != NULL && box->ref != NULL &&
			    box->ref[0] != '\0') {
				painted = (draw(draw_user, ctx, r,
				    box->ref) == 0);
			}
			if (painted == 0) {
				html_layout_draw_placeholder(ctx, r,
				    box->color);
			}
			break;
		}
	}
}

/*
 * Paints one control: fill, frame, then its text.
 *
 * The text is truncated by character count rather than clipped, because
 * libgSetClip() replaces the active clip instead of intersecting it and there
 * is no way to read the current one back - setting a clip here would silently
 * discard the viewport clip the caller installed, and the rest of the page
 * would paint over the browser chrome.  Truncating is exact anyway: the font is
 * fixed-advance.
 */
static void
html_render_ctrl(libg_context_t *ctx, const html_layout_t *layout,
    const html_ctrl_box_t *c, int32_t view_x, int32_t view_y, int32_t scroll_y)
{
	char		buf[HTML_CTRL_TEXT_MAX];
	libg_rect_t	r;
	const char	*text;
	uint32_t	fg;
	int32_t		inner_w, tx, ty, i, width, caret_x;
	size_t		len, start, caret, n, prev, step, count;
	int		focused, hint;

	r = c->rect;
	r.x += view_x;
	r.y = r.y - scroll_y + view_y;

	if ((c->bg >> 24) != 0) {
		libgFillRect(ctx, r, c->bg);
	}
	if ((c->border >> 24) != 0) {
		/*
		 * Nested strokes rather than a filled ring: a 1px border is the
		 * overwhelming common case and this keeps it a single call,
		 * while a thick border still comes out the right weight.
		 */
		for (i = 0; i < c->border_width && i * 2 < r.height &&
		    i * 2 < r.width; i++) {
			libg_rect_t	b = r;

			b.x += i;
			b.y += i;
			b.width -= i * 2;
			b.height -= i * 2;
			libgStrokeRect(ctx, b, c->border);
		}
	}

	if (c->kind == HTML_CTRL_CHECKBOX || c->kind == HTML_CTRL_RADIO) {
		/* A tick, not a glyph: the 5x7 font has no box-drawing cell. */
		if (html_node_get_attr(c->node, "checked") != NULL) {
			libg_rect_t	t = r;

			t.x += 3;
			t.y += 3;
			t.width -= 6;
			t.height -= 6;
			if (t.width > 0 && t.height > 0) {
				libgFillRect(ctx, t, c->fg);
			}
		}
		return;
	}

	focused = (layout->focus == c);
	hint = 0;
	fg = c->fg;

	if (c->label != NULL) {
		text = c->label;
	} else {
		text = html_node_get_attr(c->node, "value");
		if ((text == NULL || text[0] == '\0') && focused == 0) {
			const char	*ph = html_node_get_attr(c->node,
					    "placeholder");

			if (ph != NULL && ph[0] != '\0') {
				text = ph;
				hint = 1;
				fg = HTML_COLOR_CTRL_HINT;
			}
		}
		if (text == NULL) {
			text = "";
		}
	}

	inner_w = r.width - c->pad_left - c->border_width - 1;
	if (inner_w <= 0) {
		return;
	}
	len = strlen(text);
	caret = focused && !hint ? layout->caret : 0;
	if (caret > len) {
		caret = len;
	}
	while (caret < len && ((unsigned char)text[caret] & 0xc0) == 0x80) {
		caret++;
	}

	/* Fit the prefix on scalar boundaries, using the actual font width. */
	start = caret;
	count = 0;
	while (start != 0) {
		prev = libgUtf8Prev(text, start);
		n = c->password && !hint ? count + 1 : caret - prev;
		if (n >= sizeof(buf)) {
			break;
		}
		if (c->password && !hint) {
			memset(buf, '*', n);
		} else {
			memcpy(buf, text + prev, n);
		}
		buf[n] = '\0';
		if (html_layout_text_width(layout, buf, c->font_px) > inner_w) {
			break;
		}
		start = prev;
		count++;
	}

	n = 0;
	width = caret_x = 0;
	buf[0] = '\0';
	while (start < len) {
		prev = n;
		step = libgUtf8Decode(text + start, NULL);
		count = c->password && !hint ? 1 : step;
		if (step == 0 || n + count >= sizeof(buf)) {
			break;
		}
		if (c->password && !hint) {
			buf[n] = '*';
		} else {
			memcpy(buf + n, text + start, step);
		}
		n += count;
		buf[n] = '\0';
		i = html_layout_text_width(layout, buf, c->font_px);
		if (i > inner_w) {
			buf[prev] = '\0';
			break;
		}
		width = i;
		start += step;
		if (start <= caret) {
			caret_x = width;
		}
	}

	tx = r.x + c->pad_left;
	ty = r.y + c->pad_top;

	/* Button faces are centred; field text is left-aligned at the pad. */
	if (c->label != NULL) {
		int32_t	slack = inner_w - width;

		if (slack > 0) {
			tx += slack / 2;
		}
	}

	if (buf[0] != '\0') {
		libgTextPx(ctx, tx, ty, buf, fg, c->font_px);
	}

	if (focused != 0 && layout->caret_on != 0 && c->label == NULL) {
		html_text_metrics_t	cm;
		int32_t	cx = r.x + c->pad_left +
			    caret_x;
		int32_t	cy0 = ty;
		int32_t	cy1;

		/*
		 * A caret as tall as the glyphs, not as tall as the seven
		 * pixel cell the layout used to assume: with a real font it
		 * has to cover the text it is sitting in.  An em is the
		 * fallback only when the measurer has nothing to say.
		 */
		if (html_layout_text_metrics(layout, "X", c->font_px, &cm) != 0 ||
		    cm.cap_height <= 0) {
			cm.cap_height = c->font_px;
		}
		cy1 = ty + cm.cap_height;

		if (cx >= r.x && cx < r.x + r.width) {
			libgLine(ctx, cx, cy0, cx, cy1, HTML_COLOR_CARET);
		}
	}
}

void
html_layout_render(libg_context_t *ctx, const html_layout_t *layout,
    int32_t view_x, int32_t view_y, int32_t view_w, int32_t view_h,
    int32_t scroll_y, html_image_draw_fn draw, void *draw_user)
{
	const html_layout_line_t	*line;
	int32_t				sx, sy, sh, rule_y, rule_mid;

	(void)view_w;
	if (ctx == NULL || layout == NULL) {
		return;
	}

	html_layout_render_boxes(ctx, layout, view_x, view_y, view_h,
	    scroll_y, draw, draw_user);

	/*
	 * Controls go after the boxes and before the text runs.  They paint
	 * their own label, so ordering them with the boxes would put a page
	 * background fill on top of a button face.
	 */
	{
		const html_ctrl_box_t	*c;

		for (c = layout->ctrls; c != NULL; c = c->next) {
			int32_t	cy = c->rect.y - scroll_y + view_y;

			if (cy + c->rect.height < view_y ||
			    cy > view_y + view_h) {
				continue;
			}
			html_render_ctrl(ctx, layout, c, view_x, view_y,
			    scroll_y);
		}
	}

	for (line = layout->lines; line != NULL; line = line->next) {
		sy = line->y - scroll_y + view_y;
		sh = line->height;
		sx = line->x + view_x;

		/* Clipping check */
		if (sy + sh < view_y || sy > view_y + view_h) {
			continue;
		}

		libgTextPx(ctx, sx, sy, line->text, line->color, line->font_px);
		if (line->bold) {
			libgTextPx(ctx, sx + 1, sy, line->text, line->color,
			    line->font_px);
		}

		/*
		 * The rule goes under the glyphs, not through them: the cap
		 * height comes from the same measurement the line was laid
		 * out with, so a real font puts its underline where the font
		 * would and not seven pixels below the top of the box.
		 */
		if (line->underline || line->strike) {
			html_text_metrics_t	lm;

			if (html_layout_text_metrics(layout, "Xg",
			    line->font_px, &lm) != 0 || lm.cap_height <= 0) {
				lm.cap_height = line->font_px;
			}
			rule_y = sy + lm.cap_height + 1;
			rule_mid = sy + lm.cap_height / 2;
		} else {
			rule_mid = 0;
		}

		if (line->underline) {
			if (rule_y >= view_y && rule_y < view_y + view_h) {
				libgLine(ctx, sx, rule_y, sx + line->width,
				    rule_y, line->color);
			}
		}

		if (line->strike) {
			/*
			 * Through the glyph middle, not the line box middle:
			 * the line box carries leading below the glyphs.
			 */
			rule_y = (rule_mid != 0) ? rule_mid :
			    sy + line->font_px / 2;
			if (rule_y >= view_y && rule_y < view_y + view_h) {
				libgLine(ctx, sx, rule_y, sx + line->width,
				    rule_y, line->color);
			}
		}
	}
}

const char *
html_layout_hit_test(const html_layout_t *layout, int32_t doc_x, int32_t doc_y)
{
	const html_link_box_t *link;

	if (layout == NULL) {
		return (NULL);
	}

	/*
	 * Exact bounds, no slop.  The old +-4px tolerance made adjacent links
	 * in one sentence overlap, so a click near a word boundary opened the
	 * wrong target.  Link rects now cover the glyph run precisely.
	 */
	for (link = layout->links; link != NULL; link = link->next) {
		if (doc_x >= link->rect.x &&
		    doc_x < link->rect.x + link->rect.width &&
		    doc_y >= link->rect.y &&
		    doc_y < link->rect.y + link->rect.height) {
			return (link->href);
		}
	}
	return (NULL);
}
