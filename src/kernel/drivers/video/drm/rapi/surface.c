/* !DEFINES!

$define %type rapi_surface_t as bounded pixel memory with channel masks
$define %type rapi_box_t as signed origin and unsigned pixel extent

$define %func mask_contiguous as function with args u32 mask
$define %func rapi_format_init as function with args rapi_format_t *format, u8
	bpp, u32 red, u32 green, u32 blue, u32 alpha
$define %func rapi_format_default as function with args rapi_format_t *format,
	u8 bpp, int alpha
$define %func rapi_surface_validate as function with args const rapi_surface_t
	*surface
$define %func rapi_surface_init as function with args rapi_surface_t *surface,
	volatile void *pixels, u64 size, u32 width, u32 height, u32 pitch, const
	rapi_format_t *format
$define %func rapi_box_intersect as function with args rapi_box_t a, rapi_box_t
	b, rapi_box_t *out
$define %func rapi_box_contains as function with args rapi_box_t box, s32 x, s32
	y
$define %func rapi_damage_reset as procedure with args rapi_damage_t *damage
$define %func rapi_damage_add as procedure with args rapi_damage_t *damage,
	rapi_box_t box
$define %func rapi_canvas_init as function with args rapi_canvas_t *canvas,
	rapi_surface_t *surface, rapi_damage_t *damage
$define %func rapi_canvas_clip as procedure with args rapi_canvas_t *canvas,
	rapi_box_t clip
$define %func channel_decode as function with args u32 raw, u32 mask
$define %func channel_encode as function with args u32 value, u32 mask
$define %func rapi_pixel_pack as function with args const rapi_format_t *format,
	u32 color
$define %func rapi_pixel_read as function with args const rapi_surface_t
	*surface, u32 x, u32 y
$define %func rapi_pixel_write as procedure with args rapi_surface_t *surface,
	u32 x, u32 y, u32 color
$define %func rapi_color_blend as function with args u32 destination, u32
	source, u8 opacity
$define %func rapi_position as function with args s64 position
$define %func rapi_box_inset as function with args rapi_box_t box, u32 padding

*/

/* !SPACE!

$space %internal mask_contiguous
$space %export rapi_format_init
$space %export rapi_format_default
$space %export rapi_surface_validate
$space %export rapi_surface_init
$space %export rapi_box_intersect
$space %export rapi_box_contains
$space %export rapi_damage_reset
$space %export rapi_damage_add
$space %export rapi_canvas_init
$space %export rapi_canvas_clip
$space %internal channel_decode
$space %internal channel_encode
$space %internal rapi_pixel_pack
$space %internal rapi_pixel_read
$space %internal rapi_pixel_write
$space %internal rapi_color_blend
$space %internal rapi_position
$space %internal rapi_box_inset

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

static int
mask_contiguous(u32 mask)
{
	if (mask == 0) {
		return (0);
	}
	while ((mask & 1U) == 0) {
		mask >>= 1;
	}
	return ((mask & (mask + 1U)) == 0);
}

int
rapi_format_init(rapi_format_t *format, u8 bpp, u32 red, u32 green, u32 blue,
	u32 alpha)
{
	u32 used, valid;

	if (format == NULL || (bpp != 16 && bpp != 24 && bpp != 32)) {
		return (RAPI_ERR_INVAL);
	}
	valid = bpp == 32 ? 0xFFFFFFFFU : (1U << bpp) - 1U;
	used = red | green | blue | alpha;
	if ((used & ~valid) != 0 || (red & green) != 0 || (red & blue) != 0 ||
		(green & blue) != 0 || ((red | green | blue) & alpha) != 0 ||
		!mask_contiguous(red) || !mask_contiguous(green) ||
		!mask_contiguous(blue) ||
		(alpha != 0 && !mask_contiguous(alpha))) {
		return (RAPI_ERR_INVAL);
	}
	format->red_mask = red;
	format->green_mask = green;
	format->blue_mask = blue;
	format->alpha_mask = alpha;
	format->bpp = bpp;
	return (RAPI_OK);
}

int
rapi_format_default(rapi_format_t *format, u8 bpp, int alpha)
{
	if (bpp == 16) {
		return (rapi_format_init(format, bpp, 0xF800U, 0x07E0U, 0x001FU,
			0));
	}
	return (rapi_format_init(format, bpp, 0x00FF0000U, 0x0000FF00U,
		0x000000FFU, bpp == 32 && alpha ? 0xFF000000U : 0));
}

int
rapi_surface_validate(const rapi_surface_t *surface)
{
	rapi_format_t format;
	u64 row, required, address;

	if (surface == NULL || surface->pixels == NULL || surface->width == 0 ||
		surface->height == 0 || surface->width > 0x7FFFFFFFU ||
		surface->height > 0x7FFFFFFFU || surface->pitch == 0 ||
		rapi_format_init(&format, surface->format.bpp,
			surface->format.red_mask, surface->format.green_mask,
			surface->format.blue_mask,
			surface->format.alpha_mask) != RAPI_OK) {
		return (RAPI_ERR_INVAL);
	}
	row = (u64)surface->width * (surface->format.bpp / 8);
	if (row > surface->pitch) {
		return (RAPI_ERR_RANGE);
	}
	required = (u64)(surface->height - 1) * surface->pitch + row;
	address = (u64)surface->pixels;
	if (surface->size < required || surface->size - 1 > ~0ULL - address) {
		return (RAPI_ERR_RANGE);
	}
	return (RAPI_OK);
}

int
rapi_surface_init(rapi_surface_t *surface, volatile void *pixels, u64 size,
	u32 width, u32 height, u32 pitch, const rapi_format_t *format)
{
	rapi_surface_t candidate;
	int rc;

	if (surface == NULL || format == NULL) {
		return (RAPI_ERR_INVAL);
	}
	memset(&candidate, 0, sizeof(candidate));
	candidate.pixels = pixels;
	candidate.size = size;
	candidate.width = width;
	candidate.height = height;
	candidate.pitch = pitch;
	candidate.format = *format;
	rc = rapi_surface_validate(&candidate);
	if (rc != RAPI_OK) {
		memset(surface, 0, sizeof(*surface));
		return (rc);
	}
	*surface = candidate;
	return (RAPI_OK);
}

int
rapi_box_intersect(rapi_box_t a, rapi_box_t b, rapi_box_t *out)
{
	s64 x0, y0, x1, y1, right, bottom;

	if (out == NULL) {
		return (0);
	}
	x0 = a.x > b.x ? a.x : b.x;
	y0 = a.y > b.y ? a.y : b.y;
	x1 = (s64)a.x + a.width;
	y1 = (s64)a.y + a.height;
	right = (s64)b.x + b.width;
	bottom = (s64)b.y + b.height;
	if (right < x1) {
		x1 = right;
	}
	if (bottom < y1) {
		y1 = bottom;
	}
	out->x = (s32)x0;
	out->y = (s32)y0;
	out->width = 0;
	out->height = 0;
	if (a.width == 0 || a.height == 0 || b.width == 0 || b.height == 0 ||
		x1 <= x0 || y1 <= y0) {
		return (0);
	}
	out->width = (u32)(x1 - x0);
	out->height = (u32)(y1 - y0);
	return (1);
}

int
rapi_box_contains(rapi_box_t box, s32 x, s32 y)
{
	return (box.width != 0 && box.height != 0 && x >= box.x && y >= box.y &&
		(s64)x < (s64)box.x + box.width &&
		(s64)y < (s64)box.y + box.height);
}

void
rapi_damage_reset(rapi_damage_t *damage)
{
	if (damage != NULL) {
		memset(damage, 0, sizeof(*damage));
	}
}

void
rapi_damage_add(rapi_damage_t *damage, rapi_box_t box)
{
	s64 x0, y0, x1, y1, edge;

	if (damage == NULL || box.width == 0 || box.height == 0) {
		return;
	}
	if (!damage->valid) {
		damage->bounds = box;
		damage->valid = 1;
		return;
	}
	x0 = damage->bounds.x < box.x ? damage->bounds.x : box.x;
	y0 = damage->bounds.y < box.y ? damage->bounds.y : box.y;
	x1 = (s64)damage->bounds.x + damage->bounds.width;
	y1 = (s64)damage->bounds.y + damage->bounds.height;
	edge = (s64)box.x + box.width;
	if (edge > x1) {
		x1 = edge;
	}
	edge = (s64)box.y + box.height;
	if (edge > y1) {
		y1 = edge;
	}
	damage->bounds.x = (s32)x0;
	damage->bounds.y = (s32)y0;
	damage->bounds.width =
		x1 - x0 > 0xFFFFFFFFLL ? 0xFFFFFFFFU : (u32)(x1 - x0);
	damage->bounds.height =
		y1 - y0 > 0xFFFFFFFFLL ? 0xFFFFFFFFU : (u32)(y1 - y0);
}

int
rapi_canvas_init(rapi_canvas_t *canvas, rapi_surface_t *surface,
	rapi_damage_t *damage)
{
	int rc;

	if (canvas == NULL) {
		return (RAPI_ERR_INVAL);
	}
	memset(canvas, 0, sizeof(*canvas));
	rc = rapi_surface_validate(surface);
	if (rc != RAPI_OK) {
		return (rc);
	}
	canvas->surface = surface;
	canvas->damage = damage;
	canvas->clip.width = surface->width;
	canvas->clip.height = surface->height;
	return (RAPI_OK);
}

void
rapi_canvas_clip(rapi_canvas_t *canvas, rapi_box_t clip)
{
	rapi_box_t bounds;

	if (canvas == NULL || canvas->surface == NULL) {
		return;
	}
	bounds.x = 0;
	bounds.y = 0;
	bounds.width = canvas->surface->width;
	bounds.height = canvas->surface->height;
	(void)rapi_box_intersect(bounds, clip, &canvas->clip);
}

static u32
channel_decode(u32 raw, u32 mask)
{
	u64 value, maximum;

	if (mask == 0) {
		return (255);
	}
	raw &= mask;
	while ((mask & 1U) == 0) {
		mask >>= 1;
		raw >>= 1;
	}
	value = raw;
	maximum = mask;
	return ((u32)((value * 255 + maximum / 2) / maximum));
}

static u32
channel_encode(u32 value, u32 mask)
{
	u64 maximum;
	u32 shift;

	if (mask == 0) {
		return (0);
	}
	shift = 0;
	while ((mask & 1U) == 0) {
		mask >>= 1;
		shift++;
	}
	maximum = mask;
	return ((u32)((value * maximum + 127) / 255) << shift);
}

u32
rapi_pixel_pack(const rapi_format_t *format, u32 color)
{
	return (channel_encode((color >> 16) & 255, format->red_mask) |
		channel_encode((color >> 8) & 255, format->green_mask) |
		channel_encode(color & 255, format->blue_mask) |
		channel_encode(color >> 24, format->alpha_mask));
}

u32
rapi_pixel_read(const rapi_surface_t *surface, u32 x, u32 y)
{
	const volatile u8 *pixel;
	u64 offset;
	u32 raw, i;

	offset = (u64)y * surface->pitch + (u64)x * (surface->format.bpp / 8);
	pixel = surface->pixels + offset;
	raw = 0;
	for (i = 0; i < surface->format.bpp / 8; i++) {
		raw |= (u32)pixel[i] << (i * 8);
	}
	return ((channel_decode(raw, surface->format.alpha_mask) << 24) |
		(channel_decode(raw, surface->format.red_mask) << 16) |
		(channel_decode(raw, surface->format.green_mask) << 8) |
		channel_decode(raw, surface->format.blue_mask));
}

void
rapi_pixel_write(rapi_surface_t *surface, u32 x, u32 y, u32 color)
{
	volatile u8 *pixel;
	u64 offset;
	u32 raw, i;

	offset = (u64)y * surface->pitch + (u64)x * (surface->format.bpp / 8);
	pixel = surface->pixels + offset;
	raw = rapi_pixel_pack(&surface->format, color);
	for (i = 0; i < surface->format.bpp / 8; i++) {
		pixel[i] = (u8)(raw >> (i * 8));
	}
}

u32
rapi_color_blend(u32 destination, u32 source, u8 opacity)
{
	u32 a, da, inverse, denominator, result, shift, sc, dc;

	a = ((source >> 24) * opacity + 127) / 255;
	if (a == 0) {
		return (destination);
	}
	if (a == 255) {
		return (source | 0xFF000000U);
	}
	da = destination >> 24;
	inverse = 255 - a;
	denominator = a * 255 + da * inverse;
	result = ((denominator + 127) / 255) << 24;
	for (shift = 0; shift < 24; shift += 8) {
		sc = (source >> shift) & 255;
		dc = (destination >> shift) & 255;
		dc = (sc * a * 255 + dc * da * inverse + denominator / 2) /
		     denominator;
		result |= dc << shift;
	}
	return (result);
}

s32
rapi_position(s64 position)
{
	if (position < -0x80000000LL) {
		return (-0x7FFFFFFF - 1);
	}
	if (position > 0x7FFFFFFFLL) {
		return (0x7FFFFFFF);
	}
	return ((s32)position);
}

rapi_box_t
rapi_box_inset(rapi_box_t box, u32 padding)
{
	u32 limit;

	limit = box.width < box.height ? box.width : box.height;
	if (padding > limit / 2) {
		padding = limit / 2;
	}
	box.x = rapi_position((s64)box.x + padding);
	box.y = rapi_position((s64)box.y + padding);
	box.width -= padding * 2;
	box.height -= padding * 2;
	return (box);
}
