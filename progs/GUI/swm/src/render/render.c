/* !DEFINES!
$define %type render_target_t as pixel target, pitch and screen clipping bounds
$define %func fill_rect as procedure with args const render_target_t *, int32_t,
	int32_t, int32_t, int32_t, uint32_t
$define %func draw_glyph as procedure with args const render_target_t *,
	int32_t, int32_t, char, uint32_t
$define %func draw_text as function with args const render_target_t *, int32_t,
	int32_t, const char *, uint32_t, int32_t
$define %func blend_premul_pixel as function with args uint32_t, uint32_t
$define %func draw_titlebar_chrome as procedure with args swm_state_t *, const
	render_target_t *, swm_surface_t *, int
$define %func damage_empty as function with args const swm_rect_t *
$define %func damage_area as function with args const swm_rect_t *
$define %func damage_union as procedure with args const swm_rect_t *, const
	swm_rect_t *, swm_rect_t *
$define %func damage_fuse_cost as function with args const swm_rect_t *, const
	swm_rect_t *
$define %func damage_contains as function with args const swm_rect_t *, const
	swm_rect_t *
$define %func damage_fuse_pair as procedure with args swm_damage_t *, size_t,
	size_t
$define %func damage_fuse as procedure with args swm_damage_t *, size_t
$define %func swm_damage_reset as procedure with args swm_state_t *
$define %func swm_damage_add as procedure with args swm_state_t *, int32_t,
	int32_t, int32_t, int32_t
$define %func swm_damage_all as procedure with args swm_state_t *
$define %func swm_damage_surface as procedure with args swm_state_t *,
	swm_surface_t *
$define %func title_hash as function with args const char *
$define %func damage_record as procedure with args swm_state_t *, const
	swm_paint_record_t *
$define %func collect_damage as procedure with args swm_state_t *, swm_surface_t
	*
$define %func collect_cursor_damage as procedure with args swm_state_t *
$define %func draw_cursor as procedure with args swm_state_t *, const
	render_target_t *
$define %func composite_rect as procedure with args swm_state_t *,
	render_target_t *, uint32_t, swm_surface_t **, size_t, swm_surface_t *, const
	swm_rect_t *
$define %func swm_render_composite as function with args swm_state_t *,
	srapi_image_t *, uint32_t, swm_rect_t *, size_t
*/
/* !SPACE!
$space %internal fill_rect
$space %internal draw_glyph
$space %internal draw_text
$space %internal blend_premul_pixel
$space %internal draw_titlebar_chrome
$space %internal damage_empty
$space %internal damage_area
$space %internal damage_union
$space %internal damage_fuse_cost
$space %internal damage_contains
$space %internal damage_fuse_pair
$space %internal damage_fuse
$space %export swm_damage_reset
$space %export swm_damage_add
$space %export swm_damage_all
$space %export swm_damage_surface
$space %internal title_hash
$space %internal damage_record
$space %internal collect_damage
$space %internal collect_cursor_damage
$space %internal draw_cursor
$space %internal composite_rect
$space %export swm_render_composite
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

#include "render.h"

#include "../buffer/buffer.h"
#include "../cursor/cursor.h"
#include "../surface/surface.h"
#include "../window/window.h"

#include <string.h>

typedef struct render_target {
	uint32_t *pixels;
	int32_t pitch_px;
	int32_t w, h;
	int32_t cx0, cy0, cx1, cy1;
} render_target_t;

static void
fill_rect(const render_target_t *t, int32_t x, int32_t y, int32_t w, int32_t h,
    uint32_t color)
{
	uint32_t *dr;
	int32_t x0, y0, x1, y1, row, col;

	x0 = x;
	y0 = y;
	x1 = x + w;
	y1 = y + h;
	if (x0 < t->cx0)
		x0 = t->cx0;
	if (y0 < t->cy0)
		y0 = t->cy0;
	if (x1 > t->cx1)
		x1 = t->cx1;
	if (y1 > t->cy1)
		y1 = t->cy1;
	if (x0 >= x1 || y0 >= y1)
		return;
	for (row = y0; row < y1; row++) {
		dr = t->pixels + row * t->pitch_px;
		for (col = x0; col < x1; col++)
			dr[col] = color;
	}
}

static const uint8_t SWM_FONT_5x7[95][7];

static void
draw_glyph(
    const render_target_t *t, int32_t x, int32_t y, char c, uint32_t color)
{
	const uint8_t *g;
	int32_t px, py;
	int idx, gy, gx;
	uint8_t row;

	idx = (c >= 32 && c <= 126) ? (c - 32) : ('?' - 32);
	g = SWM_FONT_5x7[idx];
	for (gy = 0; gy < 7; gy++) {
		row = g[gy];
		for (gx = 0; gx < 5; gx++) {
			if (row & (1 << (4 - gx))) {
				px = x + gx;
				py = y + gy;
				if (px >= t->cx0 && px < t->cx1 &&
				    py >= t->cy0 && py < t->cy1) {
					t->pixels[py * t->pitch_px + px] =
					    color;
				}
			}
		}
	}
}

static int32_t
draw_text(const render_target_t *t, int32_t x, int32_t y, const char *s,
    uint32_t color, int32_t max_w)
{
	int32_t cur;

	cur = x;
	for (; *s; s++) {
		if (cur + 5 > x + max_w)
			break;
		draw_glyph(t, cur, y, *s, color);
		cur += 6;
	}
	return (cur);
}

static uint32_t
blend_premul_pixel(uint32_t dst, uint32_t src)
{
	uint32_t a, inv, rb, g;

	a = src >> 24;
	if (a == 0)
		return (dst);
	if (a == 255)
		return (src);
	inv = 255u - a;
	rb = (src & 0x00FF00FFu) + (((dst & 0x00FF00FFu) * inv) >> 8);
	g = (src & 0x0000FF00u) + (((dst & 0x0000FF00u) * inv) >> 8);
	return (0xFF000000u | (rb & 0x00FF00FFu) | (g & 0x0000FF00u));
}

static void
draw_titlebar_chrome(swm_state_t *swm, const render_target_t *t,
    swm_surface_t *s, int is_focused)
{
	uint32_t bar_color, border_color, text_color;
	int32_t outer_x, outer_y, outer_w, outer_h;
	int32_t bmin, bmax, bclose, by, title_x, title_y, title_max;

	bar_color = is_focused ? 0xFF3A6CB0u : 0xFF333742u;
	border_color = is_focused ? 0xFF5AA0F0u : 0xFF4A4F5Bu;
	text_color = is_focused ? 0xFFFFFFFFu : 0xFFB5BAC4u;
	swm_surface_outer_rect(swm, s, &outer_x, &outer_y, &outer_w, &outer_h);

	fill_rect(t, outer_x, outer_y, outer_w, SWM_BORDER, border_color);
	fill_rect(t, outer_x, outer_y + outer_h - SWM_BORDER, outer_w,
	    SWM_BORDER, border_color);
	fill_rect(t, outer_x, outer_y, SWM_BORDER, outer_h, border_color);
	fill_rect(t, outer_x + outer_w - SWM_BORDER, outer_y, SWM_BORDER,
	    outer_h, border_color);
	fill_rect(t, outer_x + SWM_BORDER, outer_y + SWM_BORDER,
	    outer_w - 2 * SWM_BORDER, SWM_TITLEBAR_H, bar_color);

	swm_surface_titlebar_button_rects(swm, s, &bmin, &bmax, &bclose, &by);
	if ((s->window.flags & SPROT_WINDOW_DIALOG) == 0) {
		fill_rect(t, bmin, by, SWM_BTN_SIZE, SWM_BTN_SIZE, 0xFFD0B040u);
		fill_rect(t, bmax, by, SWM_BTN_SIZE, SWM_BTN_SIZE, 0xFF40C060u);
	}
	fill_rect(t, bclose, by, SWM_BTN_SIZE, SWM_BTN_SIZE, 0xFFE05050u);

	title_x = outer_x + SWM_BORDER + 6;
	title_y = outer_y + SWM_BORDER + (SWM_TITLEBAR_H - 7) / 2;
	title_max =
	    ((s->window.flags & SPROT_WINDOW_DIALOG) != 0 ? bclose : bmin) -
	    title_x - 6;
	if (title_max > 0) {
		draw_text(t, title_x, title_y, s->title, text_color, title_max);
	}
}

/*
 * The damage list.
 *
 * A rectangle is added as it is when it touches nothing already pending, which
 * keeps the list - and therefore the compositing - proportional to what
 * actually changed.  Rectangles that overlap or touch are fused immediately
 * because fusing them costs no extra pixels at all, and when the list is full
 * the pair that costs least to fuse is fused to make room.  Nothing is ever
 * dropped: a rectangle only ever stops being separate, never stops being
 * covered.
 */

static int
damage_empty(const swm_rect_t *r)
{
	return (r->w <= 0 || r->h <= 0);
}

static int64_t
damage_area(const swm_rect_t *r)
{
	if (damage_empty(r))
		return (0);
	return ((int64_t)r->w * (int64_t)r->h);
}

static void
damage_union(const swm_rect_t *a, const swm_rect_t *b, swm_rect_t *out)
{
	int32_t x0, y0, x1, y1;

	x0 = a->x < b->x ? a->x : b->x;
	y0 = a->y < b->y ? a->y : b->y;
	x1 = a->x + a->w > b->x + b->w ? a->x + a->w : b->x + b->w;
	y1 = a->y + a->h > b->y + b->h ? a->y + a->h : b->y + b->h;

	out->x = x0;
	out->y = y0;
	out->w = x1 - x0;
	out->h = y1 - y0;
}

/* How many pixels fusing two rectangles would add to the work. */
static int64_t
damage_fuse_cost(const swm_rect_t *a, const swm_rect_t *b)
{
	swm_rect_t u;

	damage_union(a, b, &u);
	return (damage_area(&u) - damage_area(a) - damage_area(b));
}

static int
damage_contains(const swm_rect_t *outer, const swm_rect_t *inner)
{
	return (inner->x >= outer->x && inner->y >= outer->y &&
	    inner->x + inner->w <= outer->x + outer->w &&
	    inner->y + inner->h <= outer->y + outer->h);
}

static void
damage_fuse_pair(swm_damage_t *damage, size_t i, size_t j)
{
	swm_rect_t fused;

	damage_union(&damage->rect[i], &damage->rect[j], &fused);
	damage->rect[i] = fused;
	damage->rect[j] = damage->rect[damage->count - 1];
	damage->count--;
}

/*
 * Fuses the cheapest pair until the list is down to `limit` rectangles, and
 * then keeps going while fusing costs less than a commit's worth of scanout
 * pixels.  Fewer commits is not automatically better - each one is a syscall
 * and a full reload of the KMS state - but a fusing that adds more than
 * SWM_DAMAGE_FUSE_PIXELS of scanout is worth more than the commit it saves.
 */
static void
damage_fuse(swm_damage_t *damage, size_t limit)
{
	while (damage->count > 1) {
		size_t i, j, bi, bj;
		int64_t best, cost;

		bi = bj = 0;
		best = -1;

		for (i = 0; i < damage->count; i++) {
			for (j = i + 1; j < damage->count; j++) {
				cost = damage_fuse_cost(
				    &damage->rect[i], &damage->rect[j]);
				if (best < 0 || cost < best) {
					best = cost;
					bi = i;
					bj = j;
				}
			}
		}
		if (damage->count <= limit && best > SWM_DAMAGE_FUSE_PIXELS)
			break;
		damage_fuse_pair(damage, bi, bj);
	}
}

void
swm_damage_reset(swm_state_t *swm)
{
	if (swm == NULL)
		return;
	swm->damage.count = 0;
}

void
swm_damage_add(swm_state_t *swm, int32_t x, int32_t y, int32_t w, int32_t h)
{
	swm_rect_t rect;
	size_t i;
	int pass;

	if (swm == NULL || w <= 0 || h <= 0)
		return;
	/* Clip to the display up front: damage outside the mode is not damage. */
	if (x < 0) {
		w += x;
		x = 0;
	}
	if (y < 0) {
		h += y;
		y = 0;
	}
	if (x >= (int32_t)swm->display_w || y >= (int32_t)swm->display_h)
		return;
	if (x + w > (int32_t)swm->display_w)
		w = (int32_t)swm->display_w - x;
	if (y + h > (int32_t)swm->display_h)
		h = (int32_t)swm->display_h - y;
	if (w <= 0 || h <= 0)
		return;
	rect.x = x;
	rect.y = y;
	rect.w = w;
	rect.h = h;

	/*
     * Fold the new rectangle into whatever is already pending.  Dropping a
     * rectangle that the new one covers restarts the scan, since the new one
     * may now cover or touch others; fusing with one stores the fused
     * rectangle in the list and ends the scan, because at that point the
     * pending list already holds exactly this rectangle.
     */
	for (pass = 0; pass <= SWM_DAMAGE_RECT_MAX; pass++) {
		int folded;

		folded = 0;

		for (i = 0; i < swm->damage.count; i++) {
			swm_rect_t *other;

			other = &swm->damage.rect[i];

			if (damage_contains(other, &rect))
				return;
			if (damage_contains(&rect, other)) {
				*other =
				    swm->damage.rect[swm->damage.count - 1];
				swm->damage.count--;
				folded = 1;
				break;
			}
			if (damage_fuse_cost(other, &rect) <= 0) {
				/*
                 * Overlapping or touching: the fused rectangle covers exactly
                 * the same pixels, so there is no reason to keep them apart.
                 */
				damage_union(other, &rect, &rect);
				*other = rect;
				folded = 1;
				break;
			}
		}
		if (!folded)
			break;
	}

	if (swm->damage.count == SWM_DAMAGE_RECT_MAX) {
		swm_damage_t *d;
		size_t bi, bj;
		int64_t best;

		d = &swm->damage;
		bi = 0;
		bj = 1;
		best = damage_fuse_cost(&d->rect[0], &d->rect[1]);

		for (i = 0; i < d->count; i++) {
			size_t j;

			for (j = i + 1; j < d->count; j++) {
				int64_t cost;

				cost =
				    damage_fuse_cost(&d->rect[i], &d->rect[j]);
				if (cost < best) {
					best = cost;
					bi = i;
					bj = j;
				}
			}
		}
		damage_fuse_pair(d, bi, bj);
	}
	swm->damage.rect[swm->damage.count++] = rect;
}

void
swm_damage_all(swm_state_t *swm)
{
	if (swm == NULL)
		return;
	swm->damage.count = 0;
	swm_damage_add(
	    swm, 0, 0, (int32_t)swm->display_w, (int32_t)swm->display_h);
}

/*
 * The rectangle a surface occupies on screen, including its chrome.  Used
 * before a surface goes away, because once it is gone its rectangle can no
 * longer be derived from the surface list.
 */
void
swm_damage_surface(swm_state_t *swm, swm_surface_t *surface)
{
	size_t i;
	int32_t x, y, w, h;

	if (swm == NULL || surface == NULL)
		return;
	if (swm_surface_is_visible(swm, surface)) {
		swm_surface_outer_rect(swm, surface, &x, &y, &w, &h);
		swm_damage_add(swm, x, y, w, h);
	}
	for (i = 0; i < swm->surface_count; i++) {
		swm_surface_t *child;

		child = swm->surfaces[i];

		if (child == surface ||
		    !swm_surface_role_is_child(child->role) ||
		    child->parent_id != surface->id)
			continue;
		swm_damage_surface(swm, child);
	}
}

static uint32_t
title_hash(const char *s)
{
	uint32_t hash;

	hash = 2166136261u;
	for (; *s; s++) {
		hash ^= (uint8_t)*s;
		hash *= 16777619u;
	}
	return (hash);
}

static void
damage_record(swm_state_t *swm, const swm_paint_record_t *rec)
{
	if (rec->painted) {
		swm_damage_add(swm, rec->outer.x, rec->outer.y, rec->outer.w,
		    rec->outer.h);
	}
}

static void
collect_damage(swm_state_t *swm, swm_surface_t *focused)
{
	swm_paint_record_t old, now;
	size_t i;

	for (i = 0; i < swm->surface_count; i++) {
		swm_surface_t *s;
		int32_t ox, oy, ow, oh;

		s = swm->surfaces[i];
		old = s->paint;
		memset(&now, 0, sizeof(now));

		if (swm_surface_is_visible(swm, s)) {
			swm_surface_outer_rect(swm, s, &ox, &oy, &ow, &oh);
			now.outer.x = ox;
			now.outer.y = oy;
			now.outer.w = ow;
			now.outer.h = oh;
			now.has_chrome = (!s->fullscreen &&
			    !swm_surface_role_is_child(s->role) &&
			    !swm_surface_role_is_panel(s->role));
			now.focused = (s == focused);
			now.pixels = (s->buffer != NULL)
			    ? swm_buffer_pixels(s->buffer)
			    : NULL;
			now.content_serial = s->content_serial;
			now.title_hash = title_hash(s->title);
			now.painted = 1;
		}
		s->paint = now;

		if (!now.painted) {
			damage_record(swm, &old);
			s->damage_valid = 0;
			continue;
		}
		if (!old.painted) {
			damage_record(swm, &now);
			continue;
		}
		if (old.outer.x != now.outer.x || old.outer.y != now.outer.y ||
		    old.outer.w != now.outer.w || old.outer.h != now.outer.h ||
		    old.focused != now.focused ||
		    old.has_chrome != now.has_chrome ||
		    old.title_hash != now.title_hash ||
		    old.pixels != now.pixels) {
			damage_record(swm, &old);
			damage_record(swm, &now);
			continue;
		}

		if (old.content_serial != now.content_serial) {
			int32_t ex, ey, ew, eh;

			swm_surface_effective_rect(swm, s, &ex, &ey, &ew, &eh);
			if (s->damage_valid) {
				int32_t dx, dy, dw, dh;

				dx = ex + s->damage.x;
				dy = ey + s->damage.y;
				dw = s->damage.w;
				dh = s->damage.h;
				if (dx < ex) {
					dw -= ex - dx;
					dx = ex;
				}
				if (dy < ey) {
					dh -= ey - dy;
					dy = ey;
				}
				if (dx + dw > ex + ew)
					dw = ex + ew - dx;
				if (dy + dh > ey + eh)
					dh = ey + eh - dy;
				swm_damage_add(swm, dx, dy, dw, dh);
			} else {
				swm_damage_add(swm, ex, ey, ew, eh);
			}
			s->damage_valid = 0;
		}
	}
}

/*
 * Whether the pointer is part of the frame.
 *
 * With a cursor plane the pointer is never composed and never damages
 * anything, so a mouse move costs one commit of a 24x24 plane.  Without one
 * the pointer is part of the frame, and then a move does have to damage the
 * rectangle it left and the rectangle it arrived at - and only those.
 */
static void
collect_cursor_damage(swm_state_t *swm)
{
	swm_rect_t now;
	int changed, moved;

	if (swm_cursor_hardware(swm)) {
		(void)swm_cursor_changed(swm);
		swm->cursor_prev_valid = 0;
		return;
	}
	swm_cursor_rect(swm, &now);
	if (now.w <= 0 || now.h <= 0) {
		swm->cursor_prev_valid = 0;
		return;
	}
	changed = swm_cursor_changed(swm);
	moved = !swm->cursor_prev_valid || swm->cursor_prev.x != now.x ||
	    swm->cursor_prev.y != now.y || swm->cursor_prev.w != now.w ||
	    swm->cursor_prev.h != now.h;
	if (!changed && !moved)
		return;

	swm_damage_add(swm, now.x, now.y, now.w, now.h);
	if (swm->cursor_prev_valid) {
		swm_damage_add(swm, swm->cursor_prev.x, swm->cursor_prev.y,
		    swm->cursor_prev.w, swm->cursor_prev.h);
	}
	swm->cursor_prev = now;
	swm->cursor_prev_valid = 1;
}

/* Blends the pointer into a frame that is being composed (no cursor plane). */
static void
draw_cursor(swm_state_t *swm, const render_target_t *t)
{
	swm_buffer_t *buffer;

	buffer = swm->cursor_buffer;
	if (buffer != NULL && swm->cursor_visible) {
		const uint32_t *src;

		src = swm_buffer_pixels(buffer);
		swm_cursor_blend_image(t->pixels, t->pitch_px, t->cx0, t->cy0,
		    t->cx1, t->cy1, swm->mouse_x, swm->mouse_y, src,
		    (int32_t)swm_buffer_width(buffer),
		    (int32_t)swm_buffer_height(buffer),
		    (int32_t)(swm_buffer_stride(buffer) / 4u),
		    swm->cursor_hotspot_x, swm->cursor_hotspot_y);
		return;
	}
	swm_cursor_blend_sprite(t->pixels, t->pitch_px, t->cx0, t->cy0, t->cx1,
	    t->cy1, swm->mouse_x, swm->mouse_y, swm->current_cursor);
}

/*
 * Composites one rectangle: the background, then every surface that overlaps
 * it in z order, each clipped to the rectangle on both sides, and finally the
 * pointer when it is the compositor's to draw.
 */
static void
composite_rect(swm_state_t *swm, render_target_t *target, uint32_t bg_color,
    swm_surface_t **list, size_t n, swm_surface_t *focused,
    const swm_rect_t *rect)
{
	size_t i;
	int32_t cx0, cy0, cx1, cy1;

	cx0 = rect->x;
	cy0 = rect->y;
	cx1 = rect->x + rect->w;
	cy1 = rect->y + rect->h;

	if (cx0 < 0)
		cx0 = 0;
	if (cy0 < 0)
		cy0 = 0;
	if (cx1 > target->w)
		cx1 = target->w;
	if (cy1 > target->h)
		cy1 = target->h;
	if (cx0 >= cx1 || cy0 >= cy1)
		return;
	target->cx0 = cx0;
	target->cy0 = cy0;
	target->cx1 = cx1;
	target->cy1 = cy1;

	fill_rect(target, cx0, cy0, cx1 - cx0, cy1 - cy0, bg_color);

	for (i = 0; i < n; i++) {
		swm_surface_t *s;
		const uint32_t *src, *sr;
		uint32_t *dr;
		int32_t ox, oy, ow, oh;
		int32_t ex, ey, ew, eh, src_pitch_px, src_w, src_h;
		int32_t sx0, sy0, w, h, dx, dy, row, col;
		int blend_child;

		s = list[i];
		swm_surface_outer_rect(swm, s, &ox, &oy, &ow, &oh);
		if (ox >= cx1 || oy >= cy1 || ox + ow <= cx0 ||
		    oy + oh <= cy0) {
			continue;
		}
		if (!s->fullscreen && !swm_surface_role_is_child(s->role) &&
		    !swm_surface_role_is_panel(s->role) &&
		    !swm_surface_role_is_desktop(s->role)) {
			draw_titlebar_chrome(swm, target, s, s == focused);
		}

		if (s->buffer == NULL)
			continue;
		swm_surface_effective_rect(swm, s, &ex, &ey, &ew, &eh);
		src_pitch_px = (int32_t)(swm_buffer_stride(s->buffer) / 4u);
		src = (const uint32_t *)swm_buffer_pixels(s->buffer);
		src_w = (int32_t)s->width;
		src_h = (int32_t)s->height;
		if (src == NULL)
			continue;
		sx0 = sy0 = 0;
		w = src_w < ew ? src_w : ew;
		h = src_h < eh ? src_h : eh;
		dx = ex;
		dy = ey;

		if (dx < cx0) {
			sx0 = cx0 - dx;
			w -= sx0;
			dx = cx0;
		}
		if (dy < cy0) {
			sy0 = cy0 - dy;
			h -= sy0;
			dy = cy0;
		}
		if (dx + w > cx1)
			w = cx1 - dx;
		if (dy + h > cy1)
			h = cy1 - dy;
		if (w > 0 && h > 0 && sx0 < src_w && sy0 < src_h) {
			blend_child = swm_surface_role_is_child(s->role) &&
			    s->buffer_has_alpha;
			for (row = 0; row < h; row++) {
				sr = src + (sy0 + row) * src_pitch_px + sx0;
				dr = target->pixels +
				    (dy + row) * target->pitch_px + dx;
				if (blend_child) {
					for (col = 0; col < w; col++) {
						dr[col] = blend_premul_pixel(
						    dr[col], sr[col]);
					}
				} else {
					memcpy(dr, sr, (size_t)w * 4u);
				}
			}
		}
	}
	if (!swm_cursor_hardware(swm)) {
		draw_cursor(swm, target);
	}
	swm->stats.composite_pixels +=
	    (uint64_t)(cx1 - cx0) * (uint64_t)(cy1 - cy0);
	swm->stats.composite_rects++;
}

size_t
swm_render_composite(swm_state_t *swm, srapi_image_t *image, uint32_t bg_color,
    swm_rect_t *out_rects, size_t max_rects)
{
	render_target_t target;
	swm_damage_t plan;
	swm_surface_t **list, *focused;
	uint32_t *dst;
	size_t n, count, i;
	int32_t dst_w, dst_h, dst_pitch_px;

	n = 0;
	if (out_rects != NULL && max_rects > 0)
		out_rects[0].w = 0;
	if (swm == NULL || image == NULL)
		return (0);
	dst = srapiImagePixels(image);
	if (dst == NULL)
		return (0);
	dst_w = (int32_t)srapiImageWidth(image);
	dst_h = (int32_t)srapiImageHeight(image);
	dst_pitch_px = (int32_t)(srapiImagePitch(image) / 4u);

	list = swm_surface_z_order(swm, &n);
	focused = swm_window_focused(swm);

	collect_damage(swm, focused);
	collect_cursor_damage(swm);

	target.pixels = dst;
	target.pitch_px = dst_pitch_px;
	target.w = dst_w;
	target.h = dst_h;
	target.cx0 = 0;
	target.cy0 = 0;
	target.cx1 = 0;
	target.cy1 = 0;

	count = swm->damage.count;
	for (i = 0; i < count; i++) {
		composite_rect(swm, &target, bg_color, list, n, focused,
		    &swm->damage.rect[i]);
	}
	plan = swm->damage;
	plan.count = count;
	swm_damage_reset(swm);
	if (count == 0 || max_rects == 0)
		return (0);

	/*
     * Presenting is one atomic commit per rectangle, so the list is fused
     * down first; the fused rectangles cover pixels that were not recomposited
     * only where nothing changed, which is exactly what the scanout already
     * holds.
     */
	if (plan.count > max_rects)
		damage_fuse(&plan, max_rects);
	if (plan.count > max_rects)
		plan.count = max_rects;
	for (i = 0; i < plan.count; i++) {
		out_rects[i] = plan.rect[i];
	}
	return (plan.count);
}

#define GS(a, b, c, d, e, f, g) { a, b, c, d, e, f, g }
static const uint8_t SWM_FONT_5x7[95][7] = {
	GS(0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00),
	GS(0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04),
	GS(0x0A, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00),
	GS(0x0A, 0x1F, 0x0A, 0x0A, 0x0A, 0x1F, 0x0A),
	GS(0x04, 0x0F, 0x14, 0x0E, 0x05, 0x1E, 0x04),
	GS(0x19, 0x19, 0x02, 0x04, 0x08, 0x13, 0x13),
	GS(0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D),
	GS(0x04, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00),
	GS(0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02),
	GS(0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08),
	GS(0x00, 0x0A, 0x04, 0x1F, 0x04, 0x0A, 0x00),
	GS(0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00),
	GS(0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x08),
	GS(0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00),
	GS(0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04),
	GS(0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10),
	GS(0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E),
	GS(0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E),
	GS(0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F),
	GS(0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E),
	GS(0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02),
	GS(0x1F, 0x10, 0x1E, 0x01, 0x01, 0x01, 0x1E),
	GS(0x0E, 0x10, 0x10, 0x1E, 0x11, 0x11, 0x0E),
	GS(0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10),
	GS(0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E),
	GS(0x0E, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E),
	GS(0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00),
	GS(0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x08),
	GS(0x01, 0x02, 0x04, 0x08, 0x04, 0x02, 0x01),
	GS(0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00),
	GS(0x10, 0x08, 0x04, 0x02, 0x04, 0x08, 0x10),
	GS(0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04),
	GS(0x0E, 0x11, 0x17, 0x15, 0x17, 0x10, 0x0E),
	GS(0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11),
	GS(0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E),
	GS(0x0F, 0x10, 0x10, 0x10, 0x10, 0x10, 0x0F),
	GS(0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E),
	GS(0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F),
	GS(0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10),
	GS(0x0F, 0x10, 0x10, 0x13, 0x11, 0x11, 0x0F),
	GS(0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11),
	GS(0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E),
	GS(0x01, 0x01, 0x01, 0x01, 0x01, 0x11, 0x0E),
	GS(0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11),
	GS(0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F),
	GS(0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11),
	GS(0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11),
	GS(0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E),
	GS(0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10),
	GS(0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D),
	GS(0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11),
	GS(0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E),
	GS(0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04),
	GS(0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E),
	GS(0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04),
	GS(0x11, 0x11, 0x11, 0x11, 0x15, 0x15, 0x0A),
	GS(0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11),
	GS(0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04),
	GS(0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F),
	GS(0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E),
	GS(0x10, 0x08, 0x08, 0x04, 0x02, 0x02, 0x01),
	GS(0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E),
	GS(0x04, 0x0A, 0x11, 0x00, 0x00, 0x00, 0x00),
	GS(0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F),
	GS(0x08, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00),
	GS(0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F),
	GS(0x10, 0x10, 0x1E, 0x11, 0x11, 0x11, 0x1E),
	GS(0x00, 0x00, 0x0F, 0x10, 0x10, 0x10, 0x0F),
	GS(0x01, 0x01, 0x0F, 0x11, 0x11, 0x11, 0x0F),
	GS(0x00, 0x00, 0x0E, 0x11, 0x1F, 0x10, 0x0E),
	GS(0x06, 0x09, 0x08, 0x1C, 0x08, 0x08, 0x08),
	GS(0x00, 0x00, 0x0F, 0x11, 0x0F, 0x01, 0x0E),
	GS(0x10, 0x10, 0x1E, 0x11, 0x11, 0x11, 0x11),
	GS(0x04, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E),
	GS(0x02, 0x00, 0x06, 0x02, 0x02, 0x12, 0x0C),
	GS(0x10, 0x10, 0x12, 0x14, 0x18, 0x14, 0x12),
	GS(0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E),
	GS(0x00, 0x00, 0x1A, 0x15, 0x15, 0x15, 0x15),
	GS(0x00, 0x00, 0x1E, 0x11, 0x11, 0x11, 0x11),
	GS(0x00, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E),
	GS(0x00, 0x00, 0x1E, 0x11, 0x1E, 0x10, 0x10),
	GS(0x00, 0x00, 0x0F, 0x11, 0x0F, 0x01, 0x01),
	GS(0x00, 0x00, 0x16, 0x19, 0x10, 0x10, 0x10),
	GS(0x00, 0x00, 0x0F, 0x10, 0x0E, 0x01, 0x1E),
	GS(0x08, 0x08, 0x1C, 0x08, 0x08, 0x09, 0x06),
	GS(0x00, 0x00, 0x11, 0x11, 0x11, 0x11, 0x0F),
	GS(0x00, 0x00, 0x11, 0x11, 0x11, 0x0A, 0x04),
	GS(0x00, 0x00, 0x11, 0x11, 0x15, 0x15, 0x0A),
	GS(0x00, 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11),
	GS(0x00, 0x00, 0x11, 0x11, 0x0F, 0x01, 0x0E),
	GS(0x00, 0x00, 0x1F, 0x02, 0x04, 0x08, 0x1F),
	GS(0x02, 0x04, 0x04, 0x08, 0x04, 0x04, 0x02),
	GS(0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04),
	GS(0x08, 0x04, 0x04, 0x02, 0x04, 0x04, 0x08),
	GS(0x09, 0x15, 0x12, 0x00, 0x00, 0x00, 0x00),
};
