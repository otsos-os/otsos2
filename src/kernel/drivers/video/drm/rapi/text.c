/* !DEFINES!

$define %type rapi_font_t as bounded monochrome glyph provider
$define %type rapi_glyph_t as bitmap view with byte stride and storage length

$define %func default_glyph as function with args void *cookie, u32 codepoint,
	rapi_glyph_t *view
$define %func rapi_font_default as function with args void
$define %func rapi_utf8_decode as function with args const char *text, u32
	length, u32 *consumed
$define %func rapi_font_validate as function with args const rapi_font_t *font,
	u32 scale
$define %func text_style_resolve as function with args const rapi_text_style_t
	*style, const rapi_font_t **font, u32 *scale
$define %func rapi_text_line as function with args const char *text, u32 length,
	u32 limit, u32 flags, u32 *consumed, u32 *columns
$define %func rapi_text_measure as function with args const char *text, u32
	length, const rapi_text_style_t *style, u32 width, rapi_text_metrics_t
	*metrics
$define %func rapi_draw_glyph as procedure with args rapi_canvas_t *canvas, s32
	x, s32 y, u32 codepoint, const rapi_text_style_t *style
$define %func rapi_draw_text as procedure with args rapi_canvas_t *canvas,
	rapi_box_t box, const char *text, u32 length, const rapi_text_style_t
	*style

*/

/* !SPACE!

$space %internal default_glyph
$space %export rapi_font_default
$space %export rapi_utf8_decode
$space %internal rapi_font_validate
$space %internal text_style_resolve
$space %internal rapi_text_line
$space %export rapi_text_measure
$space %export rapi_draw_glyph
$space %export rapi_draw_text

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

#include <kernel/drivers/video/font.h>
#include <drm/rapi/internal.h>
#include <mlibc/mlibc.h>

static int
default_glyph(void *cookie, u32 codepoint, rapi_glyph_t *view)
{
	const u8 *bitmap;

	(void)cookie;
	bitmap = video_font_glyph(codepoint);
	if (bitmap == NULL) {
		return (RAPI_ERR_INVAL);
	}
	view->bitmap = bitmap;
	view->size = 16;
	view->width = 8;
	view->height = 16;
	view->stride = 1;
	return (RAPI_OK);
}

static const rapi_font_t default_font = {
	.glyph = default_glyph, .width = 8, .height = 16};

const rapi_font_t *
rapi_font_default(void)
{
	return (&default_font);
}

u32
rapi_utf8_decode(const char *text, u32 length, u32 *consumed)
{
	u32 codepoint, need, minimum, i;
	u8 first, next;

	if (consumed != NULL) {
		*consumed = 0;
	}
	if (text == NULL || length == 0) {
		return (0);
	}
	first = (u8)text[0];
	if (consumed != NULL) {
		*consumed = 1;
	}
	if (first < 0x80) {
		return (first);
	}
	if (first >= 0xC2 && first <= 0xDF) {
		need = 2;
		codepoint = first & 0x1F;
		minimum = 0x80;
	} else if (first >= 0xE0 && first <= 0xEF) {
		need = 3;
		codepoint = first & 0x0F;
		minimum = 0x800;
	} else if (first >= 0xF0 && first <= 0xF4) {
		need = 4;
		codepoint = first & 0x07;
		minimum = 0x10000;
	} else {
		return (0xFFFDU);
	}
	if (length < need) {
		return (0xFFFDU);
	}
	for (i = 1; i < need; i++) {
		next = (u8)text[i];
		if ((next & 0xC0) != 0x80) {
			return (0xFFFDU);
		}
		codepoint = (codepoint << 6) | (next & 0x3F);
	}
	if (codepoint < minimum || codepoint > 0x10FFFF ||
		(codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
		return (0xFFFDU);
	}
	if (consumed != NULL) {
		*consumed = need;
	}
	return (codepoint);
}

int
rapi_font_validate(const rapi_font_t *font, u32 scale)
{
	if (font == NULL || font->glyph == NULL || font->width == 0 ||
		font->height == 0 || scale == 0 ||
		(u64)font->width * scale > 0x7FFFFFFFU ||
		(u64)font->height * scale > 0x7FFFFFFFU) {
		return (RAPI_ERR_INVAL);
	}
	return (RAPI_OK);
}

static int
text_style_resolve(const rapi_text_style_t *style, const rapi_font_t **font,
	u32 *scale)
{
	if (style == NULL || font == NULL || scale == NULL) {
		return (RAPI_ERR_INVAL);
	}
	*font = style->font != NULL ? style->font : &default_font;
	*scale = style->scale != 0 ? style->scale : 1;
	return (rapi_font_validate(*font, *scale));
}

/* Return a whole line or a hard wrap; consumed includes its line delimiter. */
u32
rapi_text_line(const char *text, u32 length, u32 limit, u32 flags,
	u32 *consumed, u32 *columns)
{
	u32 position, bytes, codepoint, count, advance;

	position = 0;
	count = 0;
	while (position < length) {
		codepoint = rapi_utf8_decode(text + position, length - position,
			&bytes);
		if (codepoint == '\n') {
			*consumed = position + bytes;
			*columns = count;
			return (position);
		}
		advance = codepoint == '\r' ? 0 : 1;
		if (codepoint == '\t' && (flags & RAPI_TEXT_SECRET) == 0) {
			advance = 4 - count % 4;
		}
		if ((flags & RAPI_TEXT_WRAP) != 0 && limit != 0 && count != 0 &&
			advance > limit - count) {
			break;
		}
		if (count > 0xFFFFFFFFU - advance) {
			break;
		}
		count += advance;
		position += bytes;
		if ((flags & RAPI_TEXT_WRAP) != 0 && limit != 0 &&
			count >= limit) {
			if (position < length && text[position] == '\n') {
				*consumed = position + 1;
				*columns = count;
				return (position);
			}
			break;
		}
	}
	*consumed = position;
	*columns = count;
	return (position);
}

int
rapi_text_measure(const char *text, u32 length, const rapi_text_style_t *style,
	u32 width, rapi_text_metrics_t *metrics)
{
	const rapi_font_t *font;
	u64 pixels, height;
	u32 scale, position, consumed, columns, limit;
	u32 lines, largest, bytes, codepoint, count;
	u32 glyph_width, glyph_height;
	int rc;

	if (metrics == NULL || (text == NULL && length != 0) ||
		(length != 0 && length - 1 > ~0ULL - (u64)text)) {
		return (RAPI_ERR_INVAL);
	}
	memset(metrics, 0, sizeof(*metrics));
	rc = text_style_resolve(style, &font, &scale);
	if (rc != RAPI_OK) {
		return (rc);
	}
	glyph_width = font->width * scale;
	glyph_height = font->height * scale;
	limit = width / glyph_width;
	if (width != 0 && limit == 0) {
		limit = 1;
	}
	position = 0;
	lines = 0;
	largest = 0;
	do {
		(void)rapi_text_line(text != NULL ? text + position : NULL,
			length - position, limit, style->flags, &consumed,
			&columns);
		if (columns > largest) {
			largest = columns;
		}
		lines++;
		position += consumed;
		if (consumed == 0) {
			break;
		}
	} while (position < length);
	if (length != 0 && text[length - 1] == '\n') {
		if (lines == 0xFFFFFFFFU) {
			return (RAPI_ERR_RANGE);
		}
		lines++;
	}
	pixels = (u64)largest * glyph_width;
	height = (u64)lines * glyph_height;
	if (pixels > 0xFFFFFFFFU || height > 0xFFFFFFFFU) {
		return (RAPI_ERR_RANGE);
	}
	count = 0;
	for (position = 0; position < length; position += bytes) {
		codepoint = rapi_utf8_decode(text + position, length - position,
			&bytes);
		if (codepoint != '\n' && codepoint != '\r') {
			count++;
		}
	}
	metrics->width = (u32)pixels;
	metrics->height = (u32)height;
	metrics->lines = lines;
	metrics->codepoints = count;
	return (RAPI_OK);
}

void
rapi_draw_glyph(rapi_canvas_t *canvas, s32 x, s32 y, u32 codepoint,
	const rapi_text_style_t *style)
{
	rapi_glyph_t glyph;
	rapi_box_t cell, visible, dot;
	const rapi_font_t *font;
	u64 row_bytes, required, address;
	s64 px, py;
	u32 scale, row, column, first_row, last_row;
	u32 first_column, last_column;
	u8 bits;

	if (canvas == NULL || canvas->surface == NULL ||
		text_style_resolve(style, &font, &scale) != RAPI_OK) {
		return;
	}
	cell.x = x;
	cell.y = y;
	cell.width = font->width * scale;
	cell.height = font->height * scale;
	if (!rapi_box_intersect(canvas->clip, cell, &visible)) {
		return;
	}
	if ((style->flags & RAPI_TEXT_SECRET) != 0) {
		codepoint = '*';
	}
	if ((style->flags & RAPI_TEXT_OPAQUE) != 0) {
		rapi_draw_fill(canvas, cell, style->background);
	}
	memset(&glyph, 0, sizeof(glyph));
	if (font->glyph(font->cookie, codepoint, &glyph) != RAPI_OK) {
		memset(&glyph, 0, sizeof(glyph));
		if (font->glyph(font->cookie, '?', &glyph) != RAPI_OK) {
			return;
		}
	}
	row_bytes = ((u64)glyph.width + 7) / 8;
	if (glyph.bitmap == NULL || glyph.width == 0 || glyph.height == 0 ||
		glyph.width > font->width || glyph.height > font->height ||
		row_bytes > glyph.stride) {
		return;
	}
	required = (u64)(glyph.height - 1) * glyph.stride + row_bytes;
	address = (u64)glyph.bitmap;
	if (glyph.size < required || glyph.size - 1 > ~0ULL - address) {
		return;
	}
	first_row = (u32)(((s64)visible.y - y) / scale);
	last_row = (u32)(((s64)visible.y - y + visible.height + scale - 1) /
			 scale);
	first_column = (u32)(((s64)visible.x - x) / scale);
	last_column =
		(u32)(((s64)visible.x - x + visible.width + scale - 1) / scale);
	if (last_row > glyph.height) {
		last_row = glyph.height;
	}
	if (last_column > glyph.width) {
		last_column = glyph.width;
	}
	dot.width = scale;
	dot.height = scale;
	for (row = first_row; row < last_row; row++) {
		py = (s64)y + (s64)row * scale;
		if (py > 0x7FFFFFFFLL) {
			break;
		}
		dot.y = (s32)py;
		for (column = first_column; column < last_column; column++) {
			bits = glyph.bitmap[(u64)row * glyph.stride +
					    column / 8];
			if ((bits & (0x80U >> (column % 8))) == 0) {
				continue;
			}
			px = (s64)x + (s64)column * scale;
			if (px > 0x7FFFFFFFLL) {
				break;
			}
			dot.x = (s32)px;
			rapi_draw_fill(canvas, dot, style->foreground);
		}
	}
}

void
rapi_draw_text(rapi_canvas_t *canvas, rapi_box_t box, const char *text,
	u32 length, const rapi_text_style_t *style)
{
	rapi_canvas_t local;
	rapi_box_t visible;
	const rapi_font_t *font;
	s64 px, py, offset;
	u32 scale, limit, position, consumed, columns, line_length;
	u32 at, bytes, codepoint, column, line, glyph_width;
	u32 glyph_height;

	if (canvas == NULL || canvas->surface == NULL || text == NULL ||
		(length != 0 && length - 1 > ~0ULL - (u64)text) ||
		text_style_resolve(style, &font, &scale) != RAPI_OK ||
		!rapi_box_intersect(canvas->clip, box, &visible)) {
		return;
	}
	local = *canvas;
	local.clip = visible;
	glyph_width = font->width * scale;
	glyph_height = font->height * scale;
	limit = box.width / glyph_width;
	if (limit == 0) {
		limit = 1;
	}
	position = 0;
	line = 0;
	while (position < length) {
		line_length = rapi_text_line(text + position, length - position,
			limit, style->flags, &consumed, &columns);
		if (consumed == 0) {
			break;
		}
		py = (s64)box.y + (s64)line * glyph_height;
		if (py > 0x7FFFFFFFLL || py >= (s64)box.y + box.height) {
			break;
		}
		offset = 0;
		if ((style->flags & RAPI_TEXT_CENTER) != 0) {
			offset = ((s64)box.width - (s64)columns * glyph_width) /
				 2;
		} else if ((style->flags & RAPI_TEXT_RIGHT) != 0) {
			offset = (s64)box.width - (s64)columns * glyph_width;
		}
		if (offset < 0) {
			offset = 0;
		}
		column = 0;
		for (at = 0; at < line_length; at += bytes) {
			codepoint = rapi_utf8_decode(text + position + at,
				line_length - at, &bytes);
			if (codepoint == '\r') {
				continue;
			}
			if (codepoint == '\t' &&
				(style->flags & RAPI_TEXT_SECRET) == 0) {
				column += 4 - column % 4;
				continue;
			}
			px = (s64)box.x + offset + (s64)column * glyph_width;
			if (px >= -0x80000000LL && px <= 0x7FFFFFFFLL) {
				rapi_draw_glyph(&local, (s32)px, (s32)py,
					codepoint, style);
			}
			column++;
		}
		position += consumed;
		line++;
	}
}
