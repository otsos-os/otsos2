/* !DEFINES!

$define %type libg_context as LibG UI context
$define %func libgFillRoundRect as procedure with args context, rect, radius, color
$define %func libgStrokeRoundRect as procedure with args context, rect, radius, color
$define %func libgElevation as procedure with args context, rect, radius, level
$define %func libgAcrylic as procedure with args context, rect, radius
$define %func libgFocusRing as procedure with args context, rect, radius
$define %func libgTypeSize as function with args type

*/

/* !SPACE!

$space %internal libg_sqrtf, libg_put_cover, libg_corner_cover
$space %internal libg_round_clamp
$space %export libgFillRoundRect, libgStrokeRoundRect, libgElevation
$space %export libgAcrylic, libgFocusRing, libgTypeSize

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


#include <libg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "libg_int.h"

static float
libg_sqrtf(float v)
{
	float	guess;
	int	i, k;

	if (v <= 0.0f) {
		return (0.0f);
	}
	k = 0;
	while (v > 2.0f) {
		v *= 0.25f;
		k++;
	}
	while (v < 0.5f) {
		v *= 4.0f;
		k--;
	}
	guess = v * 0.5f + 0.5f;
	for (i = 0; i < 12; i++) {
		guess = 0.5f * (guess + v / guess);
	}
	while (k > 0) {
		guess *= 2.0f;
		k--;
	}
	while (k < 0) {
		guess *= 0.5f;
		k++;
	}
	return (guess);
}

static int32_t
libg_round_clamp(libg_rect_t rect, int32_t radius)
{
	int32_t	m;

	if (radius <= 0) {
		return (0);
	}
	m = rect.width < rect.height ? rect.width : rect.height;
	m = m / 2;
	if (radius > m) {
		radius = m;
	}
	return (radius);
}

static void
libg_put_cover(libg_context_t *ctx, int32_t x, int32_t y, uint32_t color,
    int32_t cover)
{
	uint32_t	a, out;

	if (cover <= 0) {
		return;
	}
	if (cover >= 255) {
		libg_put_pixel(ctx, x, y, color);
		return;
	}
	a = (color >> 24) & 0xffU;
	a = (a * (uint32_t)cover) / 255U;
	out = (a << 24) | (color & 0x00ffffffU);
	libg_put_pixel(ctx, x, y, out);
}


static int32_t
libg_corner_cover(float px, float py, float cx, float cy, float r)
{
	float	dx, dy, d, t;

	dx = px + 0.5f - cx;
	dy = py + 0.5f - cy;
	d = libg_sqrtf(dx * dx + dy * dy);
	t = r - d + 0.5f;
	if (t <= 0.0f) {
		return (0);
	}
	if (t >= 1.0f) {
		return (255);
	}
	return ((int32_t)(t * 255.0f));
}

void
libgFillRoundRect(libg_context_t *ctx, libg_rect_t rect, int32_t radius,
    uint32_t color)
{
	libg_rect_t	inner;
	int32_t		r, x, y, x0, y0, x1, y1, cover;
	float		tlx, tly, trx, try_, blx, bly, brx, bry, rf;

	if (ctx == NULL || rect.width <= 0 || rect.height <= 0) {
		return;
	}
	r = libg_round_clamp(rect, radius);
	if (r <= 0) {
		libgFillRect(ctx, rect, color);
		return;
	}
	/*
	 * The corners are painted with per pixel coverage, so the rectangle they
	 * cover is reported once here instead of once per pixel.
	 */
	libg_mark_dirty(ctx, rect.x, rect.y, r, r);
	libg_mark_dirty(ctx, rect.x + rect.width - r, rect.y, r, r);
	libg_mark_dirty(ctx, rect.x, rect.y + rect.height - r, r, r);
	libg_mark_dirty(ctx, rect.x + rect.width - r,
	    rect.y + rect.height - r, r, r);

	inner.x = rect.x + r;
	inner.y = rect.y;
	inner.width = rect.width - 2 * r;
	inner.height = rect.height;
	if (inner.width > 0) {
		libgFillRect(ctx, inner, color);
	}
	inner.x = rect.x;
	inner.y = rect.y + r;
	inner.width = r;
	inner.height = rect.height - 2 * r;
	if (inner.height > 0) {
		libgFillRect(ctx, inner, color);
		inner.x = rect.x + rect.width - r;
		libgFillRect(ctx, inner, color);
	}

	tlx = (float)(rect.x + r);
	tly = (float)(rect.y + r);
	trx = (float)(rect.x + rect.width - r);
	try_ = tly;
	blx = tlx;
	bly = (float)(rect.y + rect.height - r);
	brx = trx;
	bry = bly;
	rf = (float)r;

	x0 = rect.x;
	y0 = rect.y;
	x1 = rect.x + r;
	y1 = rect.y + r;
	for (y = y0; y < y1; y++) {
		for (x = x0; x < x1; x++) {
			cover = libg_corner_cover((float)x, (float)y, tlx, tly,
			    rf);
			libg_put_cover(ctx, x, y, color, cover);
		}
	}
	x0 = rect.x + rect.width - r;
	x1 = rect.x + rect.width;
	for (y = y0; y < y1; y++) {
		for (x = x0; x < x1; x++) {
			cover = libg_corner_cover((float)x, (float)y, trx, try_,
			    rf);
			libg_put_cover(ctx, x, y, color, cover);
		}
	}
	y0 = rect.y + rect.height - r;
	y1 = rect.y + rect.height;
	x0 = rect.x;
	x1 = rect.x + r;
	for (y = y0; y < y1; y++) {
		for (x = x0; x < x1; x++) {
			cover = libg_corner_cover((float)x, (float)y, blx, bly,
			    rf);
			libg_put_cover(ctx, x, y, color, cover);
		}
	}
	x0 = rect.x + rect.width - r;
	x1 = rect.x + rect.width;
	for (y = y0; y < y1; y++) {
		for (x = x0; x < x1; x++) {
			cover = libg_corner_cover((float)x, (float)y, brx, bry,
			    rf);
			libg_put_cover(ctx, x, y, color, cover);
		}
	}
}

void
libgStrokeRoundRect(libg_context_t *ctx, libg_rect_t rect, int32_t radius,
    uint32_t color)
{
	libg_rect_t	part;
	int32_t		r, x, y, cover, inner;
	float		tlx, tly, trx, try_, blx, bly, brx, bry, rf, ir;

	if (ctx == NULL || rect.width <= 2 || rect.height <= 2) {
		libgStrokeRect(ctx, rect, color);
		return;
	}
	libg_mark_dirty(ctx, rect.x, rect.y, rect.width, rect.height);
	r = libg_round_clamp(rect, radius);
	if (r <= 0) {
		libgStrokeRect(ctx, rect, color);
		return;
	}

	part = rect;
	part.x = rect.x + r;
	part.width = rect.width - 2 * r;
	part.height = 1;
	libgFillRect(ctx, part, color);
	part.y = rect.y + rect.height - 1;
	libgFillRect(ctx, part, color);

	part.x = rect.x;
	part.y = rect.y + r;
	part.width = 1;
	part.height = rect.height - 2 * r;
	libgFillRect(ctx, part, color);
	part.x = rect.x + rect.width - 1;
	libgFillRect(ctx, part, color);

	tlx = (float)(rect.x + r);
	tly = (float)(rect.y + r);
	trx = (float)(rect.x + rect.width - r);
	try_ = tly;
	blx = tlx;
	bly = (float)(rect.y + rect.height - r);
	brx = trx;
	bry = bly;
	rf = (float)r;
	ir = r > 1 ? (float)(r - 1) : 0.0f;

	for (y = rect.y; y < rect.y + r; y++) {
		for (x = rect.x; x < rect.x + r; x++) {
			cover = libg_corner_cover((float)x, (float)y, tlx, tly,
			    rf);
			inner = libg_corner_cover((float)x, (float)y, tlx, tly,
			    ir);
			if (cover > inner) {
				libg_put_cover(ctx, x, y, color, cover - inner);
			}
		}
		for (x = rect.x + rect.width - r; x < rect.x + rect.width; x++) {
			cover = libg_corner_cover((float)x, (float)y, trx, try_,
			    rf);
			inner = libg_corner_cover((float)x, (float)y, trx, try_,
			    ir);
			if (cover > inner) {
				libg_put_cover(ctx, x, y, color, cover - inner);
			}
		}
	}
	for (y = rect.y + rect.height - r; y < rect.y + rect.height; y++) {
		for (x = rect.x; x < rect.x + r; x++) {
			cover = libg_corner_cover((float)x, (float)y, blx, bly,
			    rf);
			inner = libg_corner_cover((float)x, (float)y, blx, bly,
			    ir);
			if (cover > inner) {
				libg_put_cover(ctx, x, y, color, cover - inner);
			}
		}
		for (x = rect.x + rect.width - r; x < rect.x + rect.width; x++) {
			cover = libg_corner_cover((float)x, (float)y, brx, bry,
			    rf);
			inner = libg_corner_cover((float)x, (float)y, brx, bry,
			    ir);
			if (cover > inner) {
				libg_put_cover(ctx, x, y, color, cover - inner);
			}
		}
	}
}

void
libgElevation(libg_context_t *ctx, libg_rect_t rect, int32_t radius, int level)
{
	libg_rect_t	shadow;
	uint32_t	c;
	int		i, n;

	if (ctx == NULL || level <= 0) {
		return;
	}
	n = level > 3 ? 3 : level;
	for (i = n; i >= 1; i--) {
		shadow = rect;
		shadow.x -= i;
		shadow.y += i;
		shadow.width += 2 * i;
		shadow.height += i;
		c = (uint32_t)(28 * i) << 24;
		libgFillRoundRect(ctx, shadow, radius + i, c | 0x000000U);
	}
}

void
libgAcrylic(libg_context_t *ctx, libg_rect_t rect, int32_t radius)
{
	uint32_t	tint;

	if (ctx == NULL) {
		return;
	}
	tint = ctx->theme.acrylic;
	if (tint == 0) {
		tint = 0xcc1c1c1cU;
	}
	libgFillRoundRect(ctx, rect, radius, tint);
}

void
libgFocusRing(libg_context_t *ctx, libg_rect_t rect, int32_t radius)
{
	libg_rect_t	outer;
	uint32_t	color;

	if (ctx == NULL) {
		return;
	}
	color = ctx->theme.focus != 0 ? ctx->theme.focus : 0xff0078d4U;
	outer.x = rect.x - 3;
	outer.y = rect.y - 3;
	outer.width = rect.width + 6;
	outer.height = rect.height + 6;
	libgStrokeRoundRect(ctx, outer, radius + 3, color);
}

int32_t
libgTypeSize(int type)
{
	switch (type) {
	case LIBG_TYPE_CAPTION:
		return (12);
	case LIBG_TYPE_BODY_STRONG:
		return (14);
	case LIBG_TYPE_SUBTITLE:
		return (20);
	case LIBG_TYPE_TITLE:
		return (28);
	default:
		return (14);
	}
}

