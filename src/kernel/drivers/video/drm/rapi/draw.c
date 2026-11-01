/* !DEFINES!

$define %type rapi_canvas_t as clipped surface and accumulated damage

$define %func rapi_draw_pixel as procedure with args rapi_canvas_t *canvas, s32
	x, s32 y, u32 color
$define %func rapi_draw_fill as procedure with args rapi_canvas_t *canvas,
	rapi_box_t box, u32 color
$define %func rapi_draw_frame as procedure with args rapi_canvas_t *canvas,
	rapi_box_t box, u32 width, u32 color
$define %func line_outcode as function with args rapi_box_t clip, s64 x, s64 y
$define %func line_fraction as function with args s64 delta, s64 distance, s64
	denominator
$define %func line_clip as function with args rapi_box_t clip, s64 *x0, s64 *y0,
	s64 *x1, s64 *y1
$define %func rapi_draw_line as procedure with args rapi_canvas_t *canvas, s32
	ax, s32 ay, s32 bx, s32 by, u32 color
$define %func format_equal as function with args const rapi_format_t *a, const
	rapi_format_t *b
$define %func rapi_draw_blit as function with args rapi_canvas_t *canvas, const
	rapi_surface_t *source, rapi_box_t source_box, s32 x, s32 y, u8 opacity,
	int blend
$define %func rapi_draw_scroll as function with args rapi_canvas_t *canvas,
	rapi_box_t box, s32 dx, s32 dy, u32 color

*/

/* !SPACE!

$space %export rapi_draw_pixel
$space %export rapi_draw_fill
$space %export rapi_draw_frame
$space %internal line_outcode
$space %internal line_fraction
$space %internal line_clip
$space %export rapi_draw_line
$space %internal format_equal
$space %export rapi_draw_blit
$space %export rapi_draw_scroll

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

#include <drm/rapi/internal.h>
#include <mlibc/mlibc.h>

void
rapi_draw_pixel(rapi_canvas_t *canvas, s32 x, s32 y, u32 color)
{
	rapi_box_t box;

	if (canvas == NULL || canvas->surface == NULL ||
		!rapi_box_contains(canvas->clip, x, y)) {
		return;
	}
	rapi_pixel_write(canvas->surface, (u32)x, (u32)y, color);
	box.x = x;
	box.y = y;
	box.width = 1;
	box.height = 1;
	rapi_damage_add(canvas->damage, box);
}

void
rapi_draw_fill(rapi_canvas_t *canvas, rapi_box_t box, u32 color)
{
	rapi_box_t visible;
	volatile u8 *row, *pixel;
	u32 raw, x, y, bytes, i;

	if (canvas == NULL || canvas->surface == NULL ||
		!rapi_box_intersect(canvas->clip, box, &visible)) {
		return;
	}
	raw = rapi_pixel_pack(&canvas->surface->format, color);
	bytes = canvas->surface->format.bpp / 8;
	for (y = 0; y < visible.height; y++) {
		row = canvas->surface->pixels +
		      (u64)((u32)visible.y + y) * canvas->surface->pitch +
		      (u64)(u32)visible.x * bytes;
		if (bytes == 4 && ((u64)row & 3U) == 0) {
			for (x = 0; x < visible.width; x++) {
				((volatile u32 *)row)[x] = raw;
			}
		} else if (bytes == 2 && ((u64)row & 1U) == 0) {
			for (x = 0; x < visible.width; x++) {
				((volatile u16 *)row)[x] = (u16)raw;
			}
		} else {
			for (x = 0; x < visible.width; x++) {
				pixel = row + (u64)x * bytes;
				for (i = 0; i < bytes; i++) {
					pixel[i] = (u8)(raw >> (i * 8));
				}
			}
		}
	}
	rapi_damage_add(canvas->damage, visible);
}

void
rapi_draw_frame(rapi_canvas_t *canvas, rapi_box_t box, u32 width, u32 color)
{
	rapi_box_t edge;
	s64 position;

	if (width == 0 || box.width == 0 || box.height == 0) {
		return;
	}
	if ((u64)width * 2 >= box.width || (u64)width * 2 >= box.height) {
		rapi_draw_fill(canvas, box, color);
		return;
	}
	edge = box;
	edge.height = width;
	rapi_draw_fill(canvas, edge, color);
	position = (s64)box.y + box.height - width;
	if (position <= 0x7FFFFFFFLL) {
		edge.y = (s32)position;
		rapi_draw_fill(canvas, edge, color);
	}
	edge = box;
	edge.width = width;
	rapi_draw_fill(canvas, edge, color);
	position = (s64)box.x + box.width - width;
	if (position <= 0x7FFFFFFFLL) {
		edge.x = (s32)position;
		rapi_draw_fill(canvas, edge, color);
	}
}

static u32
line_outcode(rapi_box_t clip, s64 x, s64 y)
{
	u32 code;

	code = 0;
	if (x < clip.x) {
		code |= 1U;
	} else if (x >= (s64)clip.x + clip.width) {
		code |= 2U;
	}
	if (y < clip.y) {
		code |= 4U;
	} else if (y >= (s64)clip.y + clip.height) {
		code |= 8U;
	}
	return (code);
}

/* Products of two 32-bit endpoint differences fit unsigned 64-bit. */
static s64
line_fraction(s64 delta, s64 distance, s64 denominator)
{
	u64 product, divisor;
	int negative;

	negative = (delta < 0) ^ (distance < 0) ^ (denominator < 0);
	product = (u64)(delta < 0 ? -delta : delta) *
		  (u64)(distance < 0 ? -distance : distance);
	divisor = (u64)(denominator < 0 ? -denominator : denominator);
	if (divisor == 0) {
		return (0);
	}
	product /= divisor;
	return (negative ? -(s64)product : (s64)product);
}

static int
line_clip(rapi_box_t clip, s64 *x0, s64 *y0, s64 *x1, s64 *y1)
{
	s64 x, y, edge;
	u32 first, last, code, iterations;

	if (clip.width == 0 || clip.height == 0) {
		return (0);
	}
	for (iterations = 0; iterations < 16; iterations++) {
		first = line_outcode(clip, *x0, *y0);
		last = line_outcode(clip, *x1, *y1);
		if ((first | last) == 0) {
			return (1);
		}
		if ((first & last) != 0) {
			return (0);
		}
		code = first != 0 ? first : last;
		if ((code & (4U | 8U)) != 0) {
			edge = (code & 4U) != 0 ? clip.y
						: (s64)clip.y + clip.height - 1;
			x = *x0 +
			    line_fraction(*x1 - *x0, edge - *y0, *y1 - *y0);
			y = edge;
		} else {
			edge = (code & 1U) != 0 ? clip.x
						: (s64)clip.x + clip.width - 1;
			y = *y0 +
			    line_fraction(*y1 - *y0, edge - *x0, *x1 - *x0);
			x = edge;
		}
		if (code == first) {
			*x0 = x;
			*y0 = y;
		} else {
			*x1 = x;
			*y1 = y;
		}
	}
	return (0);
}

void
rapi_draw_line(rapi_canvas_t *canvas, s32 ax, s32 ay, s32 bx, s32 by, u32 color)
{
	rapi_box_t bounds;
	s64 x0, y0, x1, y1, dx, dy, sx, sy, error, twice;

	if (canvas == NULL || canvas->surface == NULL) {
		return;
	}
	x0 = ax;
	y0 = ay;
	x1 = bx;
	y1 = by;
	if (!line_clip(canvas->clip, &x0, &y0, &x1, &y1)) {
		return;
	}
	bounds.x = (s32)(x0 < x1 ? x0 : x1);
	bounds.y = (s32)(y0 < y1 ? y0 : y1);
	bounds.width = (u32)(x0 < x1 ? x1 - x0 + 1 : x0 - x1 + 1);
	bounds.height = (u32)(y0 < y1 ? y1 - y0 + 1 : y0 - y1 + 1);
	dx = x1 > x0 ? x1 - x0 : x0 - x1;
	dy = y1 > y0 ? y0 - y1 : y1 - y0;
	sx = x0 < x1 ? 1 : -1;
	sy = y0 < y1 ? 1 : -1;
	error = dx + dy;
	for (;;) {
		rapi_pixel_write(canvas->surface, (u32)x0, (u32)y0, color);
		if (x0 == x1 && y0 == y1) {
			break;
		}
		twice = error * 2;
		if (twice >= dy) {
			error += dy;
			x0 += sx;
		}
		if (twice <= dx) {
			error += dx;
			y0 += sy;
		}
	}
	rapi_damage_add(canvas->damage, bounds);
}

static int
format_equal(const rapi_format_t *a, const rapi_format_t *b)
{
	return (a->bpp == b->bpp && a->red_mask == b->red_mask &&
		a->green_mask == b->green_mask &&
		a->blue_mask == b->blue_mask && a->alpha_mask == b->alpha_mask);
}

int
rapi_draw_blit(rapi_canvas_t *canvas, const rapi_surface_t *source,
	rapi_box_t source_box, s32 x, s32 y, u8 opacity, int blend)
{
	rapi_box_t written;
	rapi_surface_t *destination;
	const volatile u8 *input;
	volatile u8 *output;
	u64 start, end, source_start, source_end;
	s64 sx, sy, dx, dy, width, height, shift;
	s64 row, column, row_start, row_end, step, column_step;
	u32 color, bytes, i;
	int same, overlap;

	if (canvas == NULL || canvas->surface == NULL ||
		rapi_surface_validate(source) != RAPI_OK) {
		return (RAPI_ERR_INVAL);
	}
	destination = canvas->surface;
	sx = source_box.x;
	sy = source_box.y;
	dx = x;
	dy = y;
	width = source_box.width;
	height = source_box.height;
	if (sx < 0) {
		shift = -sx;
		sx = 0;
		dx += shift;
		width -= shift;
	}
	if (sy < 0) {
		shift = -sy;
		sy = 0;
		dy += shift;
		height -= shift;
	}
	if (dx < canvas->clip.x) {
		shift = canvas->clip.x - dx;
		dx += shift;
		sx += shift;
		width -= shift;
	}
	if (dy < canvas->clip.y) {
		shift = canvas->clip.y - dy;
		dy += shift;
		sy += shift;
		height -= shift;
	}
	shift = (s64)source->width - sx;
	if (width > shift) {
		width = shift;
	}
	shift = (s64)source->height - sy;
	if (height > shift) {
		height = shift;
	}
	shift = (s64)canvas->clip.x + canvas->clip.width - dx;
	if (width > shift) {
		width = shift;
	}
	shift = (s64)canvas->clip.y + canvas->clip.height - dy;
	if (height > shift) {
		height = shift;
	}
	if (width <= 0 || height <= 0 || opacity == 0) {
		return (RAPI_OK);
	}
	start = (u64)destination->pixels;
	end = start + destination->size - 1;
	source_start = (u64)source->pixels;
	source_end = source_start + source->size - 1;
	overlap = start <= source_end && source_start <= end;
	same = format_equal(&destination->format, &source->format);
	if (overlap && (start != source_start ||
			       destination->pitch != source->pitch || !same)) {
		return (RAPI_ERR_INVAL);
	}
	step = overlap && dy > sy ? -1 : 1;
	row_start = step < 0 ? height - 1 : 0;
	row_end = step < 0 ? -1 : height;
	column_step = overlap && dy == sy && dx > sx ? -1 : 1;
	bytes = destination->format.bpp / 8;
	for (row = row_start; row != row_end; row += step) {
		if (same && !blend && opacity == 255) {
			input = source->pixels +
				(u64)(sy + row) * source->pitch +
				(u64)sx * bytes;
			output = destination->pixels +
				 (u64)(dy + row) * destination->pitch +
				 (u64)dx * bytes;
			if (column_step < 0) {
				for (column = width * bytes; column > 0;
					column--) {
					output[column - 1] = input[column - 1];
				}
			} else {
				for (i = 0; (u64)i < (u64)width * bytes; i++) {
					output[i] = input[i];
				}
			}
			continue;
		}
		column = column_step < 0 ? width - 1 : 0;
		while (column >= 0 && column < width) {
			color = rapi_pixel_read(source, (u32)(sx + column),
				(u32)(sy + row));
			if (blend || opacity != 255) {
				color = rapi_color_blend(
					rapi_pixel_read(destination,
						(u32)(dx + column),
						(u32)(dy + row)),
					color, opacity);
			}
			rapi_pixel_write(destination, (u32)(dx + column),
				(u32)(dy + row), color);
			column += column_step;
		}
	}
	written.x = (s32)dx;
	written.y = (s32)dy;
	written.width = (u32)width;
	written.height = (u32)height;
	rapi_damage_add(canvas->damage, written);
	return (RAPI_OK);
}

int
rapi_draw_scroll(rapi_canvas_t *canvas, rapi_box_t box, s32 dx, s32 dy,
	u32 color)
{
	rapi_box_t visible, source, exposed;
	s64 abs_x, abs_y;
	s32 x, y;
	int rc;

	if (canvas == NULL || canvas->surface == NULL) {
		return (RAPI_ERR_INVAL);
	}
	if (!rapi_box_intersect(canvas->clip, box, &visible) ||
		(dx == 0 && dy == 0)) {
		return (RAPI_OK);
	}
	abs_x = dx < 0 ? -(s64)dx : dx;
	abs_y = dy < 0 ? -(s64)dy : dy;
	if (abs_x >= visible.width || abs_y >= visible.height) {
		rapi_draw_fill(canvas, visible, color);
		return (RAPI_OK);
	}
	source = visible;
	x = visible.x;
	y = visible.y;
	if (dx < 0) {
		source.x -= dx;
	} else {
		x += dx;
	}
	if (dy < 0) {
		source.y -= dy;
	} else {
		y += dy;
	}
	source.width -= (u32)abs_x;
	source.height -= (u32)abs_y;
	rc = rapi_draw_blit(canvas, canvas->surface, source, x, y, 255, 0);
	if (rc != RAPI_OK) {
		return (rc);
	}
	if (dx != 0) {
		exposed = visible;
		exposed.width = (u32)abs_x;
		if (dx < 0) {
			exposed.x = visible.x + (s32)visible.width + dx;
		}
		rapi_draw_fill(canvas, exposed, color);
	}
	if (dy != 0) {
		exposed = visible;
		exposed.height = (u32)abs_y;
		if (dy < 0) {
			exposed.y = visible.y + (s32)visible.height + dy;
		}
		rapi_draw_fill(canvas, exposed, color);
	}
	return (RAPI_OK);
}
