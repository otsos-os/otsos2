/* !DEFINES!

$define %type struct libg_svg_point as fields x, y
$define %type libg_svg_point_t as struct libg_svg_point
$define %type struct libg_svg_cross as fields x, dir
$define %type libg_svg_cross_t as struct libg_svg_cross
$define %type struct libg_font_resource as font, path, revision and references
$define %type libg_font_state_t as independently watched font and glyph cache
$define %func libg_font_lock as procedure with args void
$define %func libg_font_unlock as procedure with args void
$define %func libg_font_revision_equal as function with args metadata, metadata
$define %func libg_font_acquire as function with args path, previous, out,
	monospace
$define %func libg_font_release as procedure with args resource
$define %func libg_font_is_monospace as function with args font
$define %func libg_font_set as function with args context, state, path, size,
	monospace
$define %func libg_font_size_set as procedure with args context, state, size
$define %func libg_font_state_watch as procedure with args context, state, key,
	fallback, now, monospace
$define %func libg_monospace_ready as procedure with args context
$define %func libg_font_glyph as function with args cache, codepoint, size
$define %func libg_font_metrics as procedure with args state, size, metrics
$define %func libg_monospace_cell as procedure with args context, codepoint,
	size, metrics, x, y, color
$define %func libg_monospace_run as procedure with args context, text, size,
	x, y, color, draw, width, height
$define %func libg_cache_clear as procedure with args cache
$define %func libg_cache_destroy as procedure with args cache
$define %func libg_measure as procedure with args libg_context_t *, const char
	*, int32_t, int32_t *, int32_t *
$define %func libg_mark_dirty as procedure with args libg_context_t *, int32_t,
	int32_t, int32_t, int32_t
$define %func libg_control_key as function with args uint32_t, libg_rect_t,
	uint32_t
$define %func libg_control_changed as function with args libg_context_t *,
	uint32_t, uint32_t
$define %func libg_image_present as function with args void *, const struct
	srapi_region *
$define %func libg_invalid_include as procedure with args libg_context_t *,
	int32_t, int32_t, int32_t, int32_t
$define %func libgInvalidateAll as procedure with args libg_context_t *
$define %func libgValidate as procedure with args libg_context_t *
$define %func libgHostProcessInput as procedure with args libg_context_t *
$define %func libgInvalidateRect as procedure with args libg_context_t *,
	libg_rect_t
$define %func libgInvalidRect as function with args const libg_context_t *
$define %func libgRectIntersects as function with args libg_rect_t, libg_rect_t
$define %func libgRectContains as function with args libg_rect_t, int32_t,
	int32_t
$define %func libgNeedsPaint as function with args const libg_context_t *,
	libg_rect_t
$define %func libgClearInvalid as procedure with args libg_context_t *, uint32_t
$define %func libg_frame_reset as procedure with args libg_context_t *
$define %func libg_from_srapi as function with args int
$define %func libg_abs_i32 as function with args int32_t
$define %func libg_clamp_i32 as function with args int32_t, int32_t, int32_t
$define %func libg_rect_contains as function with args libg_rect_t, int32_t,
	int32_t
$define %func libg_blend as function with args uint32_t, uint32_t
$define %func libgSetClip as procedure with args libg_context_t *, libg_rect_t
$define %func libgGetClip as function with args const libg_context_t *,
	libg_rect_t *
$define %func libgClearClip as procedure with args libg_context_t *
$define %func libg_put_pixel as procedure with args libg_context_t *, int32_t,
	int32_t, uint32_t
$define %func libg_update_mouse as function with args libg_context_t *, const
	struct srapi_input_event *
$define %func libgHandleInput as function with args libg_context_t *, const
	struct srapi_input_event *
$define %func libgHandleText as function with args libg_context_t *, const
	char *, size_t
$define %func libg_poll_input as function with args libg_context_t *
$define %func libg_font_watch as procedure with args libg_context_t *
$define %func libgSetFont as function with args libg_context_t *, const char *,
	int32_t
$define %func libgFontDefault as procedure with args const libg_context_t *,
	char *, size_t
$define %func libgFontSize as function with args const libg_context_t *
$define %func libgSetFontSize as procedure with args libg_context_t *, int32_t
$define %func libgSetMonospaceFont as function with args context, path, size
$define %func libgMonospaceFontSize as function with args context
$define %func libgSetMonospaceFontSize as procedure with args context, size
$define %func libgMonospaceFontRevision as function with args context
$define %func libgMonospaceText as procedure with args context, x, y, text,
	color
$define %func libgMonospaceTextPx as procedure with args context, x, y, text,
	color, size
$define %func libgMeasureMonospaceText as procedure with args context, text,
	size, width, height
$define %func libgMonospaceTextMetrics as procedure with args context, size,
	metrics
$define %func libg_text_px as function with args const libg_context_t *, int32_t
$define %func libg_bitmap_cells as function with args int32_t
$define %func libg_cache_glyph as function with args libg_context_t *, uint32_t,
	uint32_t
$define %func libg_draw_text_cell as procedure with args libg_context_t *,
	int32_t, int32_t, int32_t, uint32_t
$define %func libg_circle_points as procedure with args libg_context_t *,
	int32_t, int32_t, int32_t, int32_t, uint32_t
$define %func libg_draw_centered_text as procedure with args libg_context_t *,
	libg_rect_t, const char *, uint32_t, int32_t
$define %func libg_finish_button_state as function with args libg_context_t *,
	uint32_t, libg_rect_t
$define %func libg_apply_text_input as function with args libg_context_t *, char
	*, size_t
$define %func libgCreate as function with args srapi_device_t *, const
	libg_style_t *, libg_context_t **
$define %func libgCreateForImage as function with args srapi_image_t *, const
	libg_style_t *, libg_context_t **
$define %func libgCreateForTarget as function with args void *, uint32_t,
	uint32_t, uint32_t, libg_present_fn, void *, const libg_style_t *,
	libg_context_t **
$define %func libgResizeTarget as function with args libg_context_t *, void *,
	uint32_t, uint32_t, uint32_t
$define %func libgDestroy as procedure with args libg_context_t *
$define %func libgBegin as function with args libg_context_t *, uint32_t
$define %func libgBeginOverlay as function with args libg_context_t *
$define %func libg_invalid_advance as procedure with args libg_context_t *,
	const struct srapi_region *
$define %func libgPresent as function with args libg_context_t *
$define %func libgWidth as function with args const libg_context_t *
$define %func libgHeight as function with args const libg_context_t *
$define %func libgSetStyle as procedure with args libg_context_t *, const
	libg_style_t *
$define %func libgGetStyle as procedure with args const libg_context_t *,
	libg_style_t *
$define %func libgMousePosition as procedure with args const libg_context_t *,
	int32_t *, int32_t *, uint32_t *
$define %func libgFillRect as procedure with args libg_context_t *, libg_rect_t,
	uint32_t
$define %func libgStrokeRect as procedure with args libg_context_t *,
	libg_rect_t, uint32_t
$define %func libgStrokeRectWidth as procedure with args libg_context_t *,
	libg_rect_t, int32_t, uint32_t
$define %func libgLine as procedure with args libg_context_t *, int32_t,
	int32_t, int32_t, int32_t, uint32_t
$define %func libgFillCircle as procedure with args libg_context_t *, int32_t,
	int32_t, int32_t, uint32_t
$define %func libgStrokeCircle as procedure with args libg_context_t *, int32_t,
	int32_t, int32_t, uint32_t
$define %func libg_svg_sqrt as function with args float
$define %func libg_svg_cross_cmp as function with args const void *, const void
	*
$define %func libg_svg_span as procedure with args libg_context_t *, float,
	float, int, uint32_t
$define %func libg_svg_fill_rule as procedure with args libg_context_t *, const
	libg_svg_point_t *, int, const int *, int, int, uint32_t
$define %func libg_svg_fill_edges as procedure with args libg_context_t *, const
	libg_svg_point_t *, int, const int *, int, uint32_t
$define %func libg_svg_thick_segment as procedure with args libg_context_t *,
	const libg_svg_point_t *, const libg_svg_point_t *, float, uint32_t
$define %func libg_svg_stroke_subpath as procedure with args libg_context_t *,
	const libg_svg_point_t *, int, int, int, float, uint32_t
$define %func libgSvgShape as procedure with args libg_context_t *, const
	svg_shape_t *, const double *
$define %func libgSvgDoc as procedure with args libg_context_t *, const
	svg_doc_t *, libg_rect_t
$define %func libgText as procedure with args libg_context_t *, int32_t,
	int32_t, const char *, uint32_t
$define %func libg_blit_glyph as function with args libg_context_t *,
	libg_cache_entry_t *, int32_t, int32_t, uint32_t, uint32_t
$define %func libgGlyphDraw as function with args libg_context_t *,
	const ttf_glyph_t *, int32_t, int32_t, uint32_t, uint32_t
$define %func libgTextMetrics as procedure with args libg_context_t *, int32_t,
	libg_text_metrics_t *
$define %func libgRowHeight as function with args libg_context_t *, int32_t
$define %func libgLineBoxHeight as function with args libg_context_t *, int32_t,
	int32_t
$define %func libgTextInRect as procedure with args libg_context_t *,
	libg_rect_t, const char *, uint32_t, int32_t
$define %func libgTextPair as procedure with args libg_context_t *, libg_rect_t,
	const char *, const char *, uint32_t, uint32_t, int32_t
$define %func libgUtf8Decode as function with args const char *, uint32_t *
$define %func libgUtf8Encode as function with args uint32_t, char *
$define %func libgUtf8Prev as function with args const char *, size_t
$define %func libgTextPx as procedure with args libg_context_t *, int32_t,
	int32_t, const char *, uint32_t, int32_t
$define %func libgMeasureText as procedure with args libg_context_t *, const
	char *, int32_t, int32_t *, int32_t *
$define %func libgPanel as procedure with args libg_context_t *, libg_rect_t
$define %func libgButton as function with args libg_context_t *, uint32_t,
	libg_rect_t, const char *
$define %func libg_field as function with args libg_context_t *, uint32_t,
	libg_rect_t, char *, size_t, int
$define %func libgTextField as function with args libg_context_t *, uint32_t,
	libg_rect_t, char *, size_t
$define %func libgPasswordField as function with args libg_context_t *,
	uint32_t, libg_rect_t, char *, size_t
$define %func libgSlider as function with args libg_context_t *, uint32_t,
	libg_rect_t, int32_t, int32_t, int32_t *
$define %func libgLerp as function with args int32_t, int32_t, int32_t
$define %func libgBlendColor as function with args uint32_t, uint32_t, int32_t
$define %func libgAnimStart as procedure with args libg_anim_t *, int32_t,
	int32_t, uint32_t, uint32_t, uint64_t
$define %func libgAnimUpdate as function with args libg_anim_t *, uint64_t,
	int32_t *

$define %func libgSetWindowState as procedure with args libg_context_t *,
	int, int

*/

/* !SPACE!

$space %internal libg_measure
$space %export libg_mark_dirty
$space %export libg_control_key
$space %export libg_control_changed
$space %internal libg_image_present
$space %internal libg_invalid_include
$space %export libgInvalidateAll
$space %export libgInvalidateRect
$space %export libgValidate, libgHostProcessInput
$space %export libgInvalidRect
$space %export libgRectIntersects
$space %export libgRectContains
$space %export libgNeedsPaint
$space %export libgClearInvalid
$space %internal libg_frame_reset
$space %internal libg_from_srapi
$space %internal libg_abs_i32
$space %export libg_clamp_i32
$space %export libg_rect_contains
$space %export libg_blend
$space %export libgSetClip
$space %export libgGetClip
$space %export libgClearClip
$space %export libg_put_pixel
$space %internal libg_update_mouse
$space %export libgHandleInput
$space %export libgHandleText
$space %internal libg_poll_input
$space %internal libg_font_lock, libg_font_unlock, libg_font_revision_equal
$space %internal libg_font_acquire, libg_font_release
$space %internal libg_font_is_monospace, libg_font_set, libg_font_size_set
$space %internal libg_font_state_watch, libg_monospace_ready, libg_font_glyph
$space %internal libg_font_metrics, libg_monospace_cell, libg_monospace_run
$space %internal libg_cache_clear, libg_cache_destroy
$space %internal libg_font_watch
$space %export libgSetFont
$space %export libgFontDefault
$space %export libgFontSize
$space %export libgSetFontSize
$space %export libgSetMonospaceFont, libgMonospaceFontSize
$space %export libgSetMonospaceFontSize, libgMonospaceFontRevision
$space %export libgMonospaceText, libgMonospaceTextPx
$space %export libgMeasureMonospaceText, libgMonospaceTextMetrics
$space %internal libg_text_px
$space %internal libg_bitmap_cells
$space %export libg_cache_glyph
$space %internal libg_draw_text_cell
$space %internal libg_circle_points
$space %internal libg_draw_centered_text
$space %internal libg_finish_button_state
$space %internal libg_apply_text_input
$space %export libgCreate
$space %export libgCreateForImage
$space %export libgCreateForTarget
$space %export libgResizeTarget
$space %export libgDestroy
$space %export libgBegin
$space %export libgBeginOverlay
$space %internal libg_invalid_advance
$space %export libgPresent
$space %export libgWidth
$space %export libgHeight
$space %export libgSetStyle
$space %export libgGetStyle
$space %export libgMousePosition
$space %export libgFillRect
$space %export libgStrokeRect
$space %export libgStrokeRectWidth
$space %export libgLine
$space %export libgFillCircle
$space %export libgStrokeCircle
$space %internal libg_svg_sqrt
$space %internal libg_svg_cross_cmp
$space %internal libg_svg_span
$space %internal libg_svg_fill_rule
$space %internal libg_svg_fill_edges
$space %internal libg_svg_thick_segment
$space %internal libg_svg_stroke_subpath
$space %export libgSvgShape
$space %export libgSvgDoc
$space %export libgText
$space %internal libg_blit_glyph
$space %export libgGlyphDraw
$space %export libgTextMetrics
$space %export libgRowHeight
$space %export libgLineBoxHeight
$space %export libgTextInRect
$space %export libgTextPair
$space %export libgUtf8Decode
$space %export libgUtf8Encode
$space %export libgUtf8Prev
$space %export libgTextPx
$space %export libgMeasureText
$space %export libgPanel
$space %export libgButton
$space %internal libg_field
$space %export libgTextField
$space %export libgPasswordField
$space %export libgSlider
$space %export libgLerp
$space %export libgBlendColor
$space %export libgAnimStart
$space %export libgAnimUpdate

$space %export libgSetWindowState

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

#include <font.h>
#include <libg.h>
#include <libttf.h>
#include <srapi.h>
#include <native.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "libg_int.h"

static void
libg_measure(libg_context_t *ctx, const char *text, int32_t size_px,
	     int32_t *out_w, int32_t *out_h);

#define LIBG_INPUT_BATCH 32
#define LIBG_KEY_ENTER 0x0028
#define LIBG_KEY_BACKSPACE 0x002a

struct libg_font_resource {
	struct api_fs_stat revision;
	struct libg_font_resource *next;
	ttf_font_t *font;
	char *path;
	size_t references;
	int revision_valid, current;
};

static struct libg_font_resource *libg_fonts;
static uint32_t libg_font_mutex;
static int
libg_font_is_monospace(ttf_font_t *font);

void
libg_mark_dirty(libg_context_t *ctx, int32_t x, int32_t y, int32_t w, int32_t h)
{
	int32_t x2, y2;

	if (ctx == NULL || w <= 0 || h <= 0) {
		return;
	}
	x2 = x + w;
	y2 = y + h;
	if (ctx->clip_valid) {
		if (x < ctx->clip_x0) {
			x = ctx->clip_x0;
		}
		if (y < ctx->clip_y0) {
			y = ctx->clip_y0;
		}
		if (x2 > ctx->clip_x1) {
			x2 = ctx->clip_x1;
		}
		if (y2 > ctx->clip_y1) {
			y2 = ctx->clip_y1;
		}
	}
	if (x < 0) {
		x = 0;
	}
	if (y < 0) {
		y = 0;
	}
	if (x2 > (int32_t)ctx->width) {
		x2 = (int32_t)ctx->width;
	}
	if (y2 > (int32_t)ctx->height) {
		y2 = (int32_t)ctx->height;
	}
	if (x >= x2 || y >= y2) {
		return;
	}
	if (!ctx->dirty_valid) {
		ctx->dirty_x1 = x;
		ctx->dirty_y1 = y;
		ctx->dirty_x2 = x2;
		ctx->dirty_y2 = y2;
		ctx->dirty_valid = 1;
		return;
	}
	if (x < ctx->dirty_x1) {
		ctx->dirty_x1 = x;
	}
	if (y < ctx->dirty_y1) {
		ctx->dirty_y1 = y;
	}
	if (x2 > ctx->dirty_x2) {
		ctx->dirty_x2 = x2;
	}
	if (y2 > ctx->dirty_y2) {
		ctx->dirty_y2 = y2;
	}
}

/*
 * A key that stands for how a control looks: its id, where it is and whatever
 * the caller says decides its colours.  Together with whether the control was
 * painted at all, it is what tells an immediate mode control that it has
 * nothing to draw.
 */
uint32_t
libg_control_key(uint32_t id, libg_rect_t rect, uint32_t material)
{
	uint32_t key;

	key = 2166136261u;
	key = (key ^ id) * 16777619u;
	key = (key ^ (uint32_t)rect.x) * 16777619u;
	key = (key ^ (uint32_t)rect.y) * 16777619u;
	key = (key ^ (uint32_t)rect.width) * 16777619u;
	key = (key ^ (uint32_t)rect.height) * 16777619u;
	key = (key ^ material) * 16777619u;
	return (key);
}

int
libg_control_changed(libg_context_t *ctx, uint32_t id, uint32_t key)
{
	libg_control_memo_t *memo;

	if (ctx == NULL || id == 0) {
		/* Anonymous controls are never remembered. */
		return (1);
	}
	memo = &ctx->control_memo[id % LIBG_CONTROL_MEMO];
	if (memo->valid && memo->id == id && memo->key == key) {
		return (0);
	}
	memo->valid = 1;
	memo->id = id;
	memo->key = key;
	return (1);
}

static int
libg_image_present(void *userdata, const struct srapi_region *region)
{
	if (region == NULL) {
		/* Nothing was drawn, so there is nothing to present. */
		return (SRAPI_OK);
	}
	return (srapiImageDamage((srapi_image_t *)userdata, region));
}

static void
libg_invalid_include(libg_context_t *ctx, int32_t x, int32_t y, int32_t w,
		     int32_t h)
{
	int32_t x2, y2;

	if (ctx == NULL || w <= 0 || h <= 0) {
		return;
	}
	x2 = x + w;
	y2 = y + h;
	if (x < 0) {
		x = 0;
	}
	if (y < 0) {
		y = 0;
	}
	if (x2 > (int32_t)ctx->width) {
		x2 = (int32_t)ctx->width;
	}
	if (y2 > (int32_t)ctx->height) {
		y2 = (int32_t)ctx->height;
	}
	if (x >= x2 || y >= y2) {
		return;
	}
	if (!ctx->invalid_valid) {
		ctx->invalid_x1 = x;
		ctx->invalid_y1 = y;
		ctx->invalid_x2 = x2;
		ctx->invalid_y2 = y2;
		ctx->invalid_valid = 1;
		return;
	}
	if (x < ctx->invalid_x1) {
		ctx->invalid_x1 = x;
	}
	if (y < ctx->invalid_y1) {
		ctx->invalid_y1 = y;
	}
	if (x2 > ctx->invalid_x2) {
		ctx->invalid_x2 = x2;
	}
	if (y2 > ctx->invalid_y2) {
		ctx->invalid_y2 = y2;
	}
}

void
libgInvalidateAll(libg_context_t *ctx)
{
	if (ctx == NULL) {
		return;
	}
	ctx->invalid_x1 = 0;
	ctx->invalid_y1 = 0;
	ctx->invalid_x2 = (int32_t)ctx->width;
	ctx->invalid_y2 = (int32_t)ctx->height;
	ctx->invalid_valid = 1;
}

void
libgInvalidateRect(libg_context_t *ctx, libg_rect_t rect)
{
	libg_invalid_include(ctx, rect.x, rect.y, rect.width, rect.height);
}

void
libgValidate(libg_context_t *ctx)
{
	if (ctx != NULL) {
		ctx->invalid_valid = 0;
	}
}

libg_rect_t
libgInvalidRect(const libg_context_t *ctx)
{
	libg_rect_t rect;

	rect.x = 0;
	rect.y = 0;
	rect.width = 0;
	rect.height = 0;
	if (ctx == NULL || !ctx->invalid_valid) {
		return (rect);
	}
	rect.x = ctx->invalid_x1;
	rect.y = ctx->invalid_y1;
	rect.width = ctx->invalid_x2 - ctx->invalid_x1;
	rect.height = ctx->invalid_y2 - ctx->invalid_y1;
	return (rect);
}

int
libgRectIntersects(libg_rect_t a, libg_rect_t b)
{
	if (a.width <= 0 || a.height <= 0 || b.width <= 0 || b.height <= 0) {
		return (0);
	}
	return (a.x < b.x + b.width && b.x < a.x + a.width &&
		a.y < b.y + b.height && b.y < a.y + a.height);
}

int
libgRectContains(libg_rect_t rect, int32_t x, int32_t y)
{
	return (libg_rect_contains(rect, x, y));
}

int
libgNeedsPaint(const libg_context_t *ctx, libg_rect_t rect)
{
	if (ctx == NULL || !ctx->invalid_valid) {
		/*
		 * Nothing changed since the last present, so every pixel on
		 * screen is already the right one.
		 */
		return (0);
	}
	return (libgRectIntersects(rect, libgInvalidRect(ctx)));
}

/*
 * Erases the region that has to be repainted with the background colour.
 *
 * This is what replaces painting the whole surface every frame: the region is
 * exactly what the previous present changed plus whatever the application
 * invalidated, so the work and the damage both shrink to the part of the
 * window that is actually going to look different.
 */
void
libgClearInvalid(libg_context_t *ctx, uint32_t color)
{
	libg_rect_t rect;

	if (ctx == NULL) {
		return;
	}
	rect = libgInvalidRect(ctx);
	if (rect.width <= 0 || rect.height <= 0) {
		return;
	}
	libgFillRect(ctx, rect, color);
}

static void
libg_frame_reset(libg_context_t *ctx)
{
	ctx->hot_id = 0;
	ctx->mouse_pressed = 0;
	ctx->mouse_released = 0;
	ctx->text_count = 0;
	ctx->backspace_count = 0;
	ctx->submit_pressed = 0;
	ctx->key_pressed = 0;
	ctx->wheel_y = 0;
}

void
libgSetWindowState(libg_context_t *ctx, int active, int enabled)
{
	if (ctx == NULL ||
	    (ctx->window_active == (active != 0) &&
		ctx->input_enabled == (enabled != 0))) {
		return;
	}
	ctx->window_active = active != 0;
	ctx->input_enabled = enabled != 0;
	libgResetInput(ctx);
	ctx->mouse_buttons = 0;
	ctx->active_id = ctx->hot_id = 0;
	ctx->host_active = ctx->host_hot = NULL;
	ctx->drag_grab = LIBG_DRAG_NONE;
	libgInvalidateAll(ctx);
}

void
libgHostProcessInput(libg_context_t *ctx)
{
	struct api_timeinfo time;
	uint64_t now;

	if (ctx == NULL || ctx->host_root == NULL) {
		return;
	}
	(void)libgXmlRefresh(ctx->host_root);
	libgHostLayout(ctx);
	libg_elem_clear_state(ctx->host_root);
	if (ctx->input_enabled) {
		libg_elem_input(ctx);
	}
	libg_frame_reset(ctx);
	/* A click handler can detach or replace the retained tree. */
	if (ctx->host_root == NULL) {
		return;
	}
	(void)libgXmlRefresh(ctx->host_root);
	libgHostLayout(ctx);
	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) == 0) {
		now = time.uptime_sec * 1000 + time.uptime_nsec / 1000000;
		ctx->animation_pending =
		    libg_list_animate_tree(ctx->host_root, now);
	}
	libg_elem_scan(ctx->host_root);
}

static int
libg_from_srapi(int ret)
{
	if (ret == SRAPI_OK) {
		return (LIBG_OK);
	}
	if (ret == SRAPI_ERR_NO_MEMORY) {
		return (LIBG_ERR_NOMEM);
	}
	if (ret == SRAPI_ERR_INVALID || ret == SRAPI_ERR_RANGE) {
		return (LIBG_ERR_INVAL);
	}
	return (LIBG_ERR_DRIVER);
}

static int32_t
libg_abs_i32(int32_t value)
{
	return (value < 0 ? -value : value);
}

int32_t
libg_clamp_i32(int32_t value, int32_t min, int32_t max)
{
	if (value < min) {
		return (min);
	}
	if (value > max) {
		return (max);
	}
	return (value);
}

int
libg_rect_contains(libg_rect_t rect, int32_t x, int32_t y)
{
	if (rect.width <= 0 || rect.height <= 0) {
		return (0);
	}
	return (x >= rect.x && y >= rect.y && x < rect.x + rect.width &&
		y < rect.y + rect.height);
}

uint32_t
libg_blend(uint32_t dst, uint32_t src)
{
	uint32_t a, inv, sr, sg, sb, dr, dg, db, r, g, b;

	a = (src >> 24) & 0xff;
	if (a == 0xff) {
		return (src);
	}
	if (a == 0) {
		return (dst);
	}

	inv = 255 - a;
	sr = (src >> 16) & 0xff;
	sg = (src >> 8) & 0xff;
	sb = src & 0xff;
	dr = (dst >> 16) & 0xff;
	dg = (dst >> 8) & 0xff;
	db = dst & 0xff;

	r = (sr * a + dr * inv) / 255;
	g = (sg * a + dg * inv) / 255;
	b = (sb * a + db * inv) / 255;
	return (0xff000000U | (r << 16) | (g << 8) | b);
}

void
libgSetClip(libg_context_t *ctx, libg_rect_t rect)
{
	int64_t right, bottom;

	if (ctx == NULL) {
		return;
	}
	/* An empty viewport clips everything, including after a shrink. */
	right = (int64_t)rect.x + (rect.width > 0 ? rect.width : 0);
	bottom = (int64_t)rect.y + (rect.height > 0 ? rect.height : 0);
	ctx->clip_x0 = libg_clamp_i32(rect.x, 0, (int32_t)ctx->width);
	ctx->clip_y0 = libg_clamp_i32(rect.y, 0, (int32_t)ctx->height);
	ctx->clip_x1 = right < ctx->clip_x0 ? ctx->clip_x0 :
	    right > ctx->width ? (int32_t)ctx->width : (int32_t)right;
	ctx->clip_y1 = bottom < ctx->clip_y0 ? ctx->clip_y0 :
	    bottom > ctx->height ? (int32_t)ctx->height : (int32_t)bottom;
	ctx->clip_valid = 1;
}

int
libgGetClip(const libg_context_t *ctx, libg_rect_t *rect)
{
	if (ctx == NULL || rect == NULL) {
		return (0);
	}
	if (!ctx->clip_valid) {
		*rect = (libg_rect_t){0, 0, (int32_t)ctx->width,
		    (int32_t)ctx->height};
		return (0);
	}
	*rect = (libg_rect_t){ctx->clip_x0, ctx->clip_y0,
	    ctx->clip_x1 - ctx->clip_x0, ctx->clip_y1 - ctx->clip_y0};
	return (1);
}

void
libgClearClip(libg_context_t *ctx)
{
	if (ctx == NULL) {
		return;
	}
	ctx->clip_valid = 0;
}

void
libg_put_pixel(libg_context_t *ctx, int32_t x, int32_t y, uint32_t color)
{
	uint32_t *pixel;

	if (!ctx || !ctx->pixels || x < 0 || y < 0 ||
	    x >= (int32_t)ctx->width || y >= (int32_t)ctx->height) {
		return;
	}
	if (ctx->clip_valid != 0 && (x < ctx->clip_x0 || y < ctx->clip_y0 ||
				     x >= ctx->clip_x1 || y >= ctx->clip_y1)) {
		return;
	}
	pixel = (uint32_t *)(void *)(ctx->pixels + (uint32_t)y * ctx->pitch +
				     (uint32_t)x * sizeof(uint32_t));

	switch ((color >> 24) & 0xff) {
	case 0xff:
		*pixel = color;
		break;
	case 0x00:
		return;
	default:
		*pixel = libg_blend(*pixel, color);
		break;
	}
}

static int
libg_update_mouse(libg_context_t *ctx, const struct srapi_input_event *event)
{
	int32_t dx, dy;

	if (!ctx || !event) {
		return (LIBG_ERR_INVAL);
	}

	if ((event->flags & SRAPI_MOUSE_ABSOLUTE) != 0) {
		ctx->mouse_x = libg_clamp_i32(
		    event->x, 0, ctx->width > 0 ? (int32_t)ctx->width - 1 : 0);
		ctx->mouse_y = libg_clamp_i32(
		    event->y, 0,
		    ctx->height > 0 ? (int32_t)ctx->height - 1 : 0);
		ctx->raw_mouse_x = event->x;
		ctx->raw_mouse_y = event->y;
		ctx->have_raw_mouse = 0;
		return (LIBG_OK);
	}

	if (ctx->have_raw_mouse) {
		dx = event->x - ctx->raw_mouse_x;
		dy = event->y - ctx->raw_mouse_y;
	} else {
		dx = event->dx;
		dy = event->dy;
		ctx->have_raw_mouse = 1;
	}
	ctx->raw_mouse_x = event->x;
	ctx->raw_mouse_y = event->y;

	ctx->mouse_x = libg_clamp_i32(
	    ctx->mouse_x + dx, 0, ctx->width > 0 ? (int32_t)ctx->width - 1 : 0);
	ctx->mouse_y =
	    libg_clamp_i32(ctx->mouse_y + dy, 0,
			   ctx->height > 0 ? (int32_t)ctx->height - 1 : 0);
	return (LIBG_OK);
}

int
libgHandleInput(libg_context_t *ctx, const struct srapi_input_event *event)
{
	uint32_t old_buttons;
	int ret;

	if (ctx == NULL || event == NULL) {
		return (LIBG_ERR_INVAL);
	}
	if (!ctx->input_enabled) {
		return (LIBG_OK);
	}
	if (event->type == SRAPI_INPUT_MOUSE) {
		if ((event->flags & SRAPI_MOUSE_WHEEL) != 0) {
			ctx->wheel_y += event->dz;
		}
		old_buttons = ctx->mouse_buttons;
		ret = libg_update_mouse(ctx, event);
		if (ret != LIBG_OK) {
			return (ret);
		}
		if ((event->flags & SRAPI_MOUSE_BUTTON) != 0) {
			ctx->mouse_buttons = event->buttons;
		}
		if ((ctx->mouse_buttons & LIBG_MOUSE_LEFT) != 0 &&
		    (old_buttons & LIBG_MOUSE_LEFT) == 0) {
			ctx->mouse_pressed = 1;
			ctx->mouse_press_x = ctx->mouse_x;
			ctx->mouse_press_y = ctx->mouse_y;
		}
		if ((ctx->mouse_buttons & LIBG_MOUSE_LEFT) == 0 &&
		    (old_buttons & LIBG_MOUSE_LEFT) != 0) {
			ctx->mouse_released = 1;
		}
	} else if (event->type == SRAPI_INPUT_KEYBOARD &&
		   (event->flags & (SRAPI_KEY_PRESS | SRAPI_KEY_REPEAT)) != 0) {
		ctx->key_pressed = event->key;
		ctx->key_mods = event->mods;
		if (event->key == LIBG_KEY_ENTER || event->ch == '\n' ||
		    event->ch == '\r') {
			ctx->submit_pressed = 1;
		} else if (event->key == LIBG_KEY_BACKSPACE ||
			   event->ch == '\b') {
			ctx->backspace_count++;
		} else if (event->ch >= 32 && event->ch != 127 &&
			   (event->mods & (SRAPI_MOD_CTRL | SRAPI_MOD_SUPER)) ==
			       0 &&
			   ctx->text_count + LIBG_UTF8_MAX <
			       LIBG_TEXT_INPUT_MAX) {
			ctx->text_count += (uint32_t)libgUtf8Encode(
			    event->ch, ctx->text_input + ctx->text_count);
			ctx->text_input[ctx->text_count] = '\0';
		}
	}
	return (LIBG_OK);
}

int
libgHandleText(libg_context_t *ctx, const char *utf8, size_t length)
{
	char glyph[LIBG_UTF8_MAX + 1];
	size_t pos, available, step, accepted;
	uint32_t codepoint;

	if (ctx == NULL || (utf8 == NULL && length != 0)) {
		return (LIBG_ERR_INVAL);
	}
	if (!ctx->input_enabled) {
		return (LIBG_OK);
	}
	pos = accepted = 0;
	while (pos < length) {
		available = length - pos;
		if (available > LIBG_UTF8_MAX) {
			available = LIBG_UTF8_MAX;
		}
		memcpy(glyph, utf8 + pos, available);
		glyph[available] = '\0';
		step = libgUtf8Decode(glyph, &codepoint);
		if (step == 0 || codepoint < 0x20 ||
		    (codepoint >= 0x7f && codepoint <= 0x9f)) {
			return (LIBG_ERR_INVAL);
		}
		pos += step;
		if (ctx->text_count + pos < LIBG_TEXT_INPUT_MAX) {
			accepted = pos;
		}
	}
	if (accepted != 0) {
		memcpy(ctx->text_input + ctx->text_count, utf8, accepted);
		ctx->text_count += (uint32_t)accepted;
		ctx->text_input[ctx->text_count] = '\0';
	}
	return (LIBG_OK);
}

static int
libg_poll_input(libg_context_t *ctx)
{
	struct srapi_input_event events[32];
	uint32_t i;
	int ret;

	libgResetInput(ctx);

	ret = srapiPollInput(ctx->device, events, LIBG_INPUT_BATCH);
	if (ret < 0) {
		return (libg_from_srapi(ret));
	}

	for (i = 0; i < (uint32_t)ret; i++) {
		(void)libgHandleInput(ctx, &events[i]);
	}
	ctx->text_input[ctx->text_count] = '\0';
	return (LIBG_OK);
}

static void
libg_font_lock(void)
{
	while (__atomic_exchange_n(&libg_font_mutex, 1, __ATOMIC_ACQUIRE)) {
		(void)futexWait((uint64_t)(uintptr_t)&libg_font_mutex, 1);
	}
}

static void
libg_font_unlock(void)
{
	__atomic_store_n(&libg_font_mutex, 0, __ATOMIC_RELEASE);
	(void)futexWake((uint64_t)(uintptr_t)&libg_font_mutex, 1);
}

static int
libg_font_revision_equal(const struct api_fs_stat *a,
    const struct api_fs_stat *b)
{
	return (a->type == b->type && a->size == b->size &&
	    a->mtime == b->mtime && a->ctime == b->ctime);
}

static int
libg_font_acquire(const char *path, struct libg_font_resource *previous,
    struct libg_font_resource **out, int monospace)
{
	struct api_fs_stat before, after;
	struct libg_font_resource *resource, *other;
	size_t length;
	int result, valid;

	*out = NULL;
	length = strlen(path);
	libg_font_lock();
	valid = fsStat(path, &before, 0) == 0;
	for (resource = libg_fonts; resource != NULL;
	    resource = resource->next) {
		if (resource != previous && resource->current && valid &&
		    resource->revision_valid &&
		    strcmp(resource->path, path) == 0 &&
		    libg_font_revision_equal(&resource->revision, &before)) {
			if (monospace &&
			    !libg_font_is_monospace(resource->font)) {
				libg_font_unlock();
				return (LIBG_ERR_INVAL);
			}
			if (resource->references == SIZE_MAX) {
				libg_font_unlock();
				return (LIBG_ERR_NOMEM);
			}
			resource->references++;
			*out = resource;
			libg_font_unlock();
			return (LIBG_OK);
		}
	}
	resource = calloc(1, sizeof(*resource));
	if (resource == NULL) {
		libg_font_unlock();
		return (LIBG_ERR_NOMEM);
	}
	resource->path = malloc(length + 1);
	if (resource->path == NULL) {
		free(resource);
		libg_font_unlock();
		return (LIBG_ERR_NOMEM);
	}
	memcpy(resource->path, path, length + 1);
	/* Serialize file loads to avoid duplicate font data. */
	result = ttfLoadFile(path, &resource->font);
	if (result != TTF_OK) {
		free(resource->path);
		free(resource);
		libg_font_unlock();
		return (result == TTF_ERR_NOMEM ? LIBG_ERR_NOMEM
		    : result == TTF_ERR_IO ? LIBG_ERR_DRIVER : LIBG_ERR_PARSE);
	}
	if (monospace && !libg_font_is_monospace(resource->font)) {
		ttfFree(resource->font);
		free(resource->path);
		free(resource);
		libg_font_unlock();
		return (LIBG_ERR_INVAL);
	}
	if (valid && fsStat(path, &after, 0) == 0 &&
	    libg_font_revision_equal(&before, &after)) {
		resource->revision = after;
		resource->revision_valid = 1;
	}
	/* Old contexts retain the font until they change or are destroyed. */
	for (other = libg_fonts; other != NULL; other = other->next) {
		if (strcmp(other->path, path) == 0) {
			other->current = 0;
		}
	}
	resource->references = 1;
	resource->current = 1;
	resource->next = libg_fonts;
	libg_fonts = resource;
	*out = resource;
	libg_font_unlock();
	return (LIBG_OK);
}

static void
libg_font_release(struct libg_font_resource *resource)
{
	struct libg_font_resource **link;

	if (resource == NULL) {
		return;
	}
	libg_font_lock();
	if (--resource->references != 0) {
		libg_font_unlock();
		return;
	}
	for (link = &libg_fonts; *link != resource; link = &(*link)->next) {
	}
	*link = resource->next;
	libg_font_unlock();
	ttfFree(resource->font);
	free(resource->path);
	free(resource);
}

static void
libg_cache_clear(libg_glyph_cache_t *cache)
{
	uint32_t i;

	for (i = 0; i < LIBG_GLYPH_CACHE_SIZE; i++) {
		ttfGlyphFree(cache->entries[i].glyph);
	}
	memset(cache->entries, 0, sizeof(cache->entries));
	cache->generation = 0;
}

static void
libg_cache_destroy(libg_glyph_cache_t *cache)
{
	if (cache != NULL) {
		libg_cache_clear(cache);
		libg_font_release(cache->resource);
		free(cache);
	}
}

static int
libg_font_is_monospace(ttf_font_t *font)
{
	ttf_metrics_h_t metrics;
	ttf_glyph_id glyph;
	uint32_t cp, advance;

	advance = 0;
	for (cp = ' '; cp <= '~'; cp++) {
		glyph = ttfGlyphIndex(font, cp);
		if (glyph == TTF_GLYPH_MISSING ||
		    ttfGlyphMetrics(font, glyph, &metrics) != TTF_OK ||
		    metrics.advance_width == 0) {
			return (0);
		}
		if (cp == ' ') {
			advance = metrics.advance_width;
		} else if (metrics.advance_width != advance) {
			return (0);
		}
	}
	return (1);
}

static int
libg_font_set(libg_context_t *ctx, libg_font_state_t *state,
    const char *path, int32_t size_px, int monospace)
{
	struct libg_font_resource *resource, *previous;
	libg_glyph_cache_t *cache;
	int ret;

	if (path == NULL || path[0] == '\0') {
		libg_cache_destroy(state->cache);
		state->cache = NULL;
		state->path[0] = '\0';
	} else {
		if (strlen(path) >= sizeof(state->path)) {
			return (LIBG_ERR_INVAL);
		}
		cache = state->cache;
		previous = cache != NULL ? cache->resource : NULL;
		if (cache == NULL) {
			cache = calloc(1, sizeof(*cache));
			if (cache == NULL) {
				return (LIBG_ERR_NOMEM);
			}
		}
		ret = libg_font_acquire(path, previous, &resource, monospace);
		if (ret != LIBG_OK) {
			if (cache != state->cache) {
				free(cache);
			}
			return (ret);
		}
		libg_cache_clear(cache);
		cache->resource = resource;
		cache->font = resource->font;
		state->cache = cache;
		snprintf(state->path, sizeof(state->path), "%s",
		    resource->path);
		libg_font_release(previous);
	}
	state->size = size_px > 0 ? size_px : LIBG_DEFAULT_FONT_SIZE_EM;
	state->revision++;
	ctx->theme_generation++;
	ctx->host_layout_dirty = 1;
	libgInvalidateAll(ctx);
	return (LIBG_OK);
}

static void
libg_font_state_watch(libg_context_t *ctx, libg_font_state_t *state,
    const char *key, const char *fallback, uint64_t now, int monospace)
{
	char path[512];
	struct api_fs_stat metadata;
	struct libg_font_resource *resource;
	uint64_t generation, after;
	uint32_t size;
	int attempt, result;

	if (now < state->poll_ms) {
		return;
	}
	state->poll_ms = now + 500;
	if (state->reg < 0) {
		state->reg = regOpen("libg", key, API_REG_OPEN_READ, 1);
	}
	if (state->reg < 0) {
		if (state->cache == NULL) {
			(void)libg_font_set(ctx, state, fallback,
			    LIBG_DEFAULT_FONT_SIZE_EM, monospace);
		}
		return;
	}
	for (attempt = 0; attempt < 3; attempt++) {
		if (regGeneration(state->reg, &generation) != 0 ||
		    generation == state->generation) {
			return;
		}
		if (regGetString(state->reg, "Path", path, sizeof(path)) != 0 ||
		    path[0] == '\0' ||
		    regGetU32(state->reg, "Size", &size) != 0 ||
		    size == 0 || size > 512) {
			return;
		}
		if (regGeneration(state->reg, &after) != 0) {
			return;
		}
		if (generation != after) {
			continue;
		}
		/* Ignore unrelated hive edits when this face is unchanged. */
		resource = state->cache != NULL ? state->cache->resource : NULL;
		if (resource != NULL && state->size == (int32_t)size &&
		    strcmp(state->path, path) == 0 &&
		    resource->revision_valid &&
		    fsStat(path, &metadata, 0) == 0 &&
		    libg_font_revision_equal(&resource->revision, &metadata)) {
			state->generation = after;
			return;
		}
		result = libg_font_set(ctx, state, path, (int32_t)size,
		    monospace);
		if (result != LIBG_OK) {
			return;
		}
		state->generation = after;
		return;
	}
}

static void
libg_font_watch(libg_context_t *ctx)
{
	struct api_timeinfo time;
	uint64_t now;

	if (sysTimeInfo(&time) != 0) {
		return;
	}
	now = time.uptime_sec * 1000 + time.uptime_nsec / 1000000;
	libg_font_state_watch(ctx, &ctx->font, "Font", LIBG_DEFAULT_FONT,
	    now, 0);
	if (ctx->monospace_active) {
		libg_font_state_watch(ctx, &ctx->monospace_font,
		    "MonospaceFont", LIBG_DEFAULT_MONOSPACE_FONT, now, 1);
	}
}

static void
libg_monospace_ready(libg_context_t *ctx)
{
	if (ctx != NULL && !ctx->monospace_active) {
		ctx->monospace_active = 1;
		libg_font_watch(ctx);
	}
}

int
libgSetFont(libg_context_t *ctx, const char *path, int32_t size_px)
{
	if (ctx == NULL) {
		return (LIBG_ERR_INVAL);
	}
	return (libg_font_set(ctx, &ctx->font, path, size_px, 0));
}

int
libgSetMonospaceFont(libg_context_t *ctx, const char *path, int32_t size_px)
{
	if (ctx == NULL) {
		return (LIBG_ERR_INVAL);
	}
	libg_monospace_ready(ctx);
	return (libg_font_set(ctx, &ctx->monospace_font, path, size_px, 1));
}

void
libgFontDefault(const libg_context_t *ctx, char *path, size_t cap)
{
	if (path != NULL && cap != 0) {
		snprintf(path, cap, "%s",
		    ctx != NULL && ctx->font.path[0] != '\0' ? ctx->font.path :
		    LIBG_DEFAULT_FONT);
	}
}

int32_t
libgFontSize(const libg_context_t *ctx)
{
	return (ctx != NULL && ctx->font.size > 0 ? ctx->font.size :
	    LIBG_DEFAULT_FONT_SIZE_EM);
}

int32_t
libgMonospaceFontSize(const libg_context_t *ctx)
{
	return (ctx != NULL && ctx->monospace_font.size > 0 ?
	    ctx->monospace_font.size : LIBG_DEFAULT_FONT_SIZE_EM);
}

uint64_t
libgMonospaceFontRevision(const libg_context_t *ctx)
{
	return (ctx != NULL ? ctx->monospace_font.revision : 0);
}

static void
libg_font_size_set(libg_context_t *ctx, libg_font_state_t *state,
    int32_t size_px)
{
	if (size_px <= 0 || state->size == size_px) {
		return;
	}
	state->size = size_px;
	state->revision++;
	ctx->theme_generation++;
	ctx->host_layout_dirty = 1;
	libgInvalidateAll(ctx);
}

void
libgSetFontSize(libg_context_t *ctx, int32_t size_px)
{
	if (ctx != NULL) {
		libg_font_size_set(ctx, &ctx->font, size_px);
	}
}

void
libgSetMonospaceFontSize(libg_context_t *ctx, int32_t size_px)
{
	if (ctx != NULL) {
		libg_monospace_ready(ctx);
		libg_font_size_set(ctx, &ctx->monospace_font, size_px);
	}
}

/*
 * Resolve a requested text size.  A caller that has no opinion about size
 * asks for it with a non-positive request and gets the context's own
 * default em, which is the size libgText draws at; everything else is
 * taken at face value, in pixels.
 */
static int32_t
libg_text_px(const libg_context_t *ctx, int32_t size_px)
{
	if (size_px > 0) {
		return (size_px);
	}
	return (libgFontSize(ctx));
}

/*
 * The embedded bitmap font is one fixed 5x7 cell, so a pixel size is
 * realised by drawing that cell as a square block of whole cells.  This is
 * the fallback used only when no TrueType face is loaded.
 */
static int32_t
libg_bitmap_cells(int32_t size_px)
{
	int32_t cells;

	cells = (size_px + LIBG_FONT_HEIGHT / 2) / LIBG_FONT_HEIGHT;
	if (cells < 1) {
		cells = 1;
	}
	return (cells);
}

static libg_cache_entry_t *
libg_font_glyph(libg_glyph_cache_t *cache, uint32_t cp, uint32_t size_ff)
{
	libg_cache_entry_t *entry;
	uint32_t i, lru;
	int found;
	float px;
	ttf_glyph_id gid;

	if (cache == NULL || cache->font == NULL) {
		return (NULL);
	}

	found = -1;
	lru = 0;
	for (i = 0; i < LIBG_GLYPH_CACHE_SIZE; i++) {
		entry = &cache->entries[i];
		if (entry->used == 0) {
			if (found < 0) {
				found = (int)i;
			}
			continue;
		}
		if (entry->cp == cp && entry->size_ff == size_ff) {
			entry->gen = ++cache->generation;
			return (entry);
		}
		if (entry->gen < cache->entries[lru].gen &&
		    cache->entries[lru].used != 0) {
			lru = i;
		}
	}
	if (found < 0) {
		lru = 0;
		for (i = 0; i < LIBG_GLYPH_CACHE_SIZE; i++) {
			if (cache->entries[i].used == 0 ||
			    cache->entries[i].gen < cache->entries[lru].gen) {
				lru = i;
			}
		}
		found = (int)lru;
	}

	entry = &cache->entries[found];
	if (entry->glyph) {
		ttfGlyphFree(entry->glyph);
		entry->glyph = NULL;
	}

	px = (float)(size_ff / 65536.0);
	if (px <= 0.0f) {
		px = 1.0f;
	}

	gid = ttfGlyphIndex(cache->font, cp);
	if (gid == TTF_GLYPH_MISSING) {
		if (cp != 0)
			gid = 0;
	}

	{
		ttf_glyph_t *g;
		float s;

		g = NULL;
		s = ttfScaleForSize(cache->font, px);
		if (ttfRenderGlyph(cache->font, gid, s, &g) == TTF_OK) {
			entry->glyph = g;
		}
	}
	entry->cp = cp;
	entry->size_ff = size_ff;
	entry->used = 1;
	entry->gen = ++cache->generation;
	return (entry);
}

libg_cache_entry_t *
libg_cache_glyph(libg_context_t *ctx, uint32_t cp, uint32_t size_ff)
{
	return (ctx != NULL ? libg_font_glyph(ctx->font.cache, cp, size_ff) :
	    NULL);
}

static void
libg_draw_text_cell(libg_context_t *ctx, int32_t x, int32_t y, int32_t cells,
		    uint32_t color)
{
	int32_t ix, iy;

	for (iy = 0; iy < cells; iy++) {
		for (ix = 0; ix < cells; ix++) {
			libg_put_pixel(ctx, x + ix, y + iy, color);
		}
	}
	libg_mark_dirty(ctx, x, y, cells, cells);
}

static void
libg_circle_points(libg_context_t *ctx, int32_t cx, int32_t cy, int32_t x,
		   int32_t y, uint32_t color)
{
	libg_put_pixel(ctx, cx + x, cy + y, color);
	libg_put_pixel(ctx, cx + y, cy + x, color);
	libg_put_pixel(ctx, cx - y, cy + x, color);
	libg_put_pixel(ctx, cx - x, cy + y, color);
	libg_put_pixel(ctx, cx - x, cy - y, color);
	libg_put_pixel(ctx, cx - y, cy - x, color);
	libg_put_pixel(ctx, cx + y, cy - x, color);
	libg_put_pixel(ctx, cx + x, cy - y, color);
}

static void
libg_draw_centered_text(libg_context_t *ctx, libg_rect_t rect, const char *text,
			uint32_t color, int32_t size_px)
{
	libg_text_metrics_t tm;
	int32_t tw, th, x, y;

	size_px = libg_text_px(ctx, size_px);
	libgTextMetrics(ctx, size_px, &tm);
	libg_measure(ctx, text, size_px, &tw, &th);
	x = rect.x + (rect.width - tw) / 2;
	y = rect.y + (rect.height - tm.cap_height) / 2;
	libgTextPx(ctx, x, y, text, color, size_px);
}

static uint32_t
libg_finish_button_state(libg_context_t *ctx, uint32_t id, libg_rect_t rect)
{
	uint32_t state;
	int inside;

	state = LIBG_WIDGET_NONE;
	inside = libg_rect_contains(rect, ctx->mouse_x, ctx->mouse_y);
	if (inside) {
		ctx->hot_id = id;
		state |= LIBG_WIDGET_HOT;
	}
	if (id != 0 && inside && ctx->mouse_pressed) {
		ctx->active_id = id;
	}
	if (id != 0 && ctx->mouse_released && ctx->active_id == id) {
		if (inside) {
			state |= LIBG_WIDGET_CLICKED;
		}
		ctx->active_id = 0;
	}
	if (ctx->active_id == id &&
	    (ctx->mouse_buttons & LIBG_MOUSE_LEFT) == 0 &&
	    !ctx->mouse_pressed) {
		ctx->active_id = 0;
	}
	return (state);
}

static uint32_t
libg_apply_text_input(libg_context_t *ctx, char *buf, size_t cap)
{
	size_t len, pos, step;
	uint32_t i, state;

	state = LIBG_WIDGET_NONE;
	if (!buf || cap == 0) {
		return (state);
	}
	len = strlen(buf);
	for (i = 0; i < ctx->backspace_count; i++) {
		if (len == 0) {
			break;
		}
		len = libgUtf8Prev(buf, len);
		buf[len] = '\0';
		state |= LIBG_WIDGET_CHANGED;
	}
	for (pos = 0; pos < ctx->text_count; pos += step) {
		step = libgUtf8Decode(ctx->text_input + pos, NULL);
		if (step == 0 || len + step >= cap) {
			break;
		}
		memcpy(buf + len, ctx->text_input + pos, step);
		len += step;
		buf[len] = '\0';
		state |= LIBG_WIDGET_CHANGED;
	}
	if (ctx->submit_pressed) {
		state |= LIBG_WIDGET_SUBMIT;
	}
	return (state);
}

int
libgCreate(srapi_device_t *device, const libg_style_t *style,
	   libg_context_t **out)
{
	struct srapi_device_info info;
	struct srapi_surface_desc sdesc;
	libg_context_t *ctx;
	void *pixels;
	uint32_t pitch;
	int ret;

	if (!device || !out) {
		return (LIBG_ERR_INVAL);
	}
	*out = NULL;
	memset(&info, 0, sizeof(info));
	ret = srapiDeviceInfo(device, &info);
	if (ret != SRAPI_OK || info.width == 0 || info.height == 0) {
		return (libg_from_srapi(ret));
	}

	ctx = calloc(1, sizeof(*ctx));
	if (!ctx) {
		return (LIBG_ERR_NOMEM);
	}
	ctx->font.reg = ctx->monospace_font.reg = -1;
	ctx->window_active = ctx->input_enabled = 1;
	ctx->font.generation = ctx->monospace_font.generation = UINT64_MAX;
	ctx->font.size = ctx->monospace_font.size = LIBG_DEFAULT_FONT_SIZE_EM;
	ctx->device = device;
	ctx->width = info.width;
	ctx->height = info.height;
	ctx->mouse_x = (int32_t)(info.width / 2);
	ctx->mouse_y = (int32_t)(info.height / 2);
	ctx->drag_grab = LIBG_DRAG_NONE;
	libgThemeDark(&ctx->theme);
	libg_style_from_theme(&ctx->theme, &ctx->style);
	if (style) {
		ctx->style = *style;
		libg_theme_from_style(style, &ctx->theme);
	}

	memset(&sdesc, 0, sizeof(sdesc));
	sdesc.width = info.width;
	sdesc.height = info.height;
	sdesc.format = SRAPI_SURFACE_FORMAT_ARGB8888;
	ret = srapiCreateSurface(device, &sdesc, &ctx->surface);
	if (ret != SRAPI_OK) {
		free(ctx);
		return (libg_from_srapi(ret));
	}
	ret = srapiCreateCommandBuffer(device, &ctx->cmd);
	if (ret != SRAPI_OK) {
		srapiDestroySurface(ctx->surface);
		free(ctx);
		return (libg_from_srapi(ret));
	}
	pixels = NULL;
	pitch = 0;
	ret = srapiMapSurface(ctx->surface, &pixels, &pitch);
	if (ret != SRAPI_OK || !pixels || pitch == 0) {
		srapiDestroyCommandBuffer(ctx->cmd);
		srapiDestroySurface(ctx->surface);
		free(ctx);
		return (libg_from_srapi(ret));
	}
	ctx->pixels = pixels;
	ctx->pitch = pitch;
	libgInvalidateAll(ctx);
	*out = ctx;

	libg_font_watch(ctx);
	return (LIBG_OK);
}

int
libgCreateForImage(srapi_image_t *image, const libg_style_t *style,
		   libg_context_t **out)
{
	if (image == NULL || out == NULL || srapiImagePixels(image) == NULL ||
	    srapiImageWidth(image) == 0 || srapiImageHeight(image) == 0 ||
	    srapiImagePitch(image) <
		srapiImageWidth(image) * sizeof(uint32_t) ||
	    srapiImageBpp(image) != 32) {
		return (LIBG_ERR_INVAL);
	}
	return (
	    libgCreateForTarget(srapiImagePixels(image), srapiImageWidth(image),
				srapiImageHeight(image), srapiImagePitch(image),
				libg_image_present, image, style, out));
}

int
libgCreateForTarget(void *pixels, uint32_t width, uint32_t height,
		    uint32_t pitch, libg_present_fn present, void *userdata,
		    const libg_style_t *style, libg_context_t **out)
{
	libg_context_t *ctx;

	if (pixels == NULL || width == 0 || height == 0 || width > INT32_MAX ||
	    height > INT32_MAX || (uint64_t)width * sizeof(uint32_t) > pitch ||
	    out == NULL) {
		return (LIBG_ERR_INVAL);
	}
	*out = NULL;
	ctx = calloc(1, sizeof(*ctx));
	if (ctx == NULL) {
		return (LIBG_ERR_NOMEM);
	}
	ctx->font.reg = ctx->monospace_font.reg = -1;
	ctx->window_active = ctx->input_enabled = 1;
	ctx->font.generation = ctx->monospace_font.generation = UINT64_MAX;
	ctx->font.size = ctx->monospace_font.size = LIBG_DEFAULT_FONT_SIZE_EM;
	ctx->pixels = pixels;
	ctx->width = width;
	ctx->height = height;
	ctx->pitch = pitch;
	ctx->present = present;
	ctx->present_userdata = userdata;
	ctx->mouse_x = (int32_t)(width / 2);
	ctx->mouse_y = (int32_t)(height / 2);
	ctx->drag_grab = LIBG_DRAG_NONE;
	libgThemeDark(&ctx->theme);
	libg_style_from_theme(&ctx->theme, &ctx->style);
	if (style != NULL) {
		ctx->style = *style;
		libg_theme_from_style(style, &ctx->theme);
	}
	libgInvalidateAll(ctx);
	*out = ctx;
	libg_font_watch(ctx);
	return (LIBG_OK);
}

int
libgResizeTarget(libg_context_t *ctx, void *pixels, uint32_t width,
		 uint32_t height, uint32_t pitch)
{
	if (ctx == NULL || ctx->device != NULL || pixels == NULL ||
	    width == 0 || height == 0 || width > INT32_MAX ||
	    height > INT32_MAX || (uint64_t)width * sizeof(uint32_t) > pitch) {
		return (LIBG_ERR_INVAL);
	}
	if (ctx->width == width && ctx->height == height &&
	    ctx->pitch == pitch) {
		if (ctx->pixels != pixels) {
			ctx->pixels = pixels;
			libgInvalidateAll(ctx);
		}
		return (LIBG_OK);
	}
	ctx->pixels = pixels;
	ctx->width = width;
	ctx->height = height;
	ctx->pitch = pitch;
	ctx->host_layout_dirty = 1;
	ctx->host_active = ctx->host_hot = NULL;
	ctx->active_id = ctx->hot_id = 0;
	ctx->drag_grab = LIBG_DRAG_NONE;
	/* Geometry invalidates pointer grabs; keep queued text and focus. */
	ctx->mouse_buttons = 0;
	ctx->mouse_pressed = ctx->mouse_released = 0;
	ctx->wheel_y = ctx->have_raw_mouse = 0;
	ctx->mouse_x = libg_clamp_i32(ctx->mouse_x, -1, (int32_t)width - 1);
	ctx->mouse_y = libg_clamp_i32(ctx->mouse_y, -1, (int32_t)height - 1);
	ctx->clip_valid = 0;
	ctx->dirty_valid = 0;
	memset(ctx->control_memo, 0, sizeof(ctx->control_memo));
	libgInvalidateAll(ctx);
	return (LIBG_OK);
}

void
libgDestroy(libg_context_t *ctx)
{
	if (!ctx) {
		return;
	}
	if (ctx->font.reg >= 0) {
		(void)regClose(ctx->font.reg);
	}
	if (ctx->monospace_font.reg >= 0) {
		(void)regClose(ctx->monospace_font.reg);
	}
	if (ctx->host_root != NULL) {
		libgElemDestroy(ctx->host_root);
		ctx->host_root = NULL;
	}
	libg_cache_destroy(ctx->font.cache);
	libg_cache_destroy(ctx->monospace_font.cache);
	if (ctx->surface) {
		srapiUnmapSurface(ctx->surface);
	}
	if (ctx->cmd) {
		srapiDestroyCommandBuffer(ctx->cmd);
	}
	if (ctx->surface) {
		srapiDestroySurface(ctx->surface);
	}
	free(ctx);
}

int
libgBegin(libg_context_t *ctx, uint32_t clear_color)
{
	int ret;

	if (!ctx) {
		return (LIBG_ERR_INVAL);
	}
	libg_font_watch(ctx);
	ctx->hot_id = 0;
	if (ctx->device != NULL) {
		ret = libg_poll_input(ctx);
		if (ret != LIBG_OK) {
			return (ret);
		}
	}

	/*
	 * Only the region that has to change is erased.  The rest of the surface
	 * still holds exactly what the target is showing, so writing the clear
	 * colour over it would be work with no visible effect - and would report
	 * the whole window as damaged, which is what made every frame of every
	 * program a full-screen repaint.
	 */
	libgClearInvalid(ctx, clear_color);
	return (LIBG_OK);
}

int
libgBeginOverlay(libg_context_t *ctx)
{
	if (ctx == NULL || ctx->pixels == NULL) {
		return (LIBG_ERR_INVAL);
	}
	libg_font_watch(ctx);
	ctx->hot_id = 0;
	return (LIBG_OK);
}

/*
 * The frame has been presented, so whatever it changed is exactly what has to
 * be repainted next time: the target now shows these pixels and nothing else
 * has to move.  An empty frame leaves nothing to repaint until the program
 * asks for something.
 */
static void
libg_invalid_advance(libg_context_t *ctx, const struct srapi_region *region)
{
	if (region == NULL || region->width == 0 || region->height == 0) {
		ctx->invalid_valid = 0;
		return;
	}
	ctx->invalid_x1 = (int32_t)region->x;
	ctx->invalid_y1 = (int32_t)region->y;
	ctx->invalid_x2 = (int32_t)(region->x + region->width);
	ctx->invalid_y2 = (int32_t)(region->y + region->height);
	ctx->invalid_valid = 1;
}

int
libgPresent(libg_context_t *ctx)
{
	struct srapi_region src, dst, region;
	const struct srapi_region *region_ptr;
	int ret;

	if (ctx == NULL) {
		return (LIBG_ERR_INVAL);
	}

	if (ctx->host_root != NULL) {
		libgHostTick(ctx);
	}

	region_ptr = NULL;
	if (ctx->dirty_valid) {
		region.x = (uint32_t)ctx->dirty_x1;
		region.y = (uint32_t)ctx->dirty_y1;
		region.width = (uint32_t)(ctx->dirty_x2 - ctx->dirty_x1);
		region.height = (uint32_t)(ctx->dirty_y2 - ctx->dirty_y1);
		region_ptr = &region;
	}
	ctx->dirty_valid = 0;
	libg_invalid_advance(ctx, region_ptr);

	/* Reset one-shot input impulses after widgets have processed the frame */
	libg_frame_reset(ctx);

	if (ctx->present != NULL) {
		return (libg_from_srapi(
		    ctx->present(ctx->present_userdata, region_ptr)));
	}
	if (ctx->device == NULL) {
		/* Borrowed memory targets are updated by the drawing operations. */
		return (LIBG_OK);
	}
	if (ctx->cmd == NULL || ctx->surface == NULL) {
		return (LIBG_ERR_INVAL);
	}
	if (region_ptr == NULL) {
		/* Nothing was drawn, so the target is already up to date. */
		return (LIBG_OK);
	}
	/*
	 * The surface is copied to the target one to one and only where it
	 * changed.  Copying the whole surface every frame made the driver blit
	 * the whole screen even when a single glyph had moved.
	 */
	src = *region_ptr;
	dst = *region_ptr;
	ret = srapiCmdBegin(ctx->cmd);
	if (ret != SRAPI_OK) {
		return (libg_from_srapi(ret));
	}
	ret = srapiCmdBlitSurface(ctx->cmd, ctx->surface, &src, &dst, 0);
	if (ret != SRAPI_OK) {
		return (libg_from_srapi(ret));
	}
	ret = srapiCmdPresent(ctx->cmd);
	if (ret != SRAPI_OK) {
		return (libg_from_srapi(ret));
	}
	ret = srapiCmdEnd(ctx->cmd);
	if (ret != SRAPI_OK) {
		return (libg_from_srapi(ret));
	}
	return (libg_from_srapi(srapiSubmit(ctx->cmd)));
}

uint32_t
libgWidth(const libg_context_t *ctx)
{
	return (ctx ? ctx->width : 0);
}

uint32_t
libgHeight(const libg_context_t *ctx)
{
	return (ctx ? ctx->height : 0);
}

void
libgSetStyle(libg_context_t *ctx, const libg_style_t *style)
{
	if (!ctx || !style) {
		return;
	}
	ctx->style = *style;
	libg_theme_from_style(style, &ctx->theme);
	ctx->theme_generation++;
	ctx->host_layout_dirty = 1;
	libgInvalidateAll(ctx);
}

void
libgGetStyle(const libg_context_t *ctx, libg_style_t *out)
{
	if (!ctx || !out) {
		return;
	}
	*out = ctx->style;
}

void
libgMousePosition(const libg_context_t *ctx, int32_t *out_x, int32_t *out_y,
		  uint32_t *out_buttons)
{
	if (out_x) {
		*out_x = ctx ? ctx->mouse_x : 0;
	}
	if (out_y) {
		*out_y = ctx ? ctx->mouse_y : 0;
	}
	if (out_buttons) {
		*out_buttons = ctx ? ctx->mouse_buttons : 0;
	}
}

void
libgFillRect(libg_context_t *ctx, libg_rect_t rect, uint32_t color)
{
	uint32_t *p;
	uint32_t alpha;
	int32_t x0, y0, x1, y1, x, y;

	if (!ctx || !ctx->pixels || rect.width <= 0 || rect.height <= 0) {
		return;
	}
	x0 = rect.x;
	y0 = rect.y;
	x1 = rect.x + rect.width;
	y1 = rect.y + rect.height;
	if (ctx->clip_valid != 0) {
		if (x0 < ctx->clip_x0) {
			x0 = ctx->clip_x0;
		}
		if (y0 < ctx->clip_y0) {
			y0 = ctx->clip_y0;
		}
		if (x1 > ctx->clip_x1) {
			x1 = ctx->clip_x1;
		}
		if (y1 > ctx->clip_y1) {
			y1 = ctx->clip_y1;
		}
		if (x0 >= x1 || y0 >= y1) {
			return;
		}
	}
	if (x0 < 0) {
		x0 = 0;
	}
	if (y0 < 0) {
		y0 = 0;
	}
	if (x1 > (int32_t)ctx->width) {
		x1 = (int32_t)ctx->width;
	}
	if (y1 > (int32_t)ctx->height) {
		y1 = (int32_t)ctx->height;
	}
	if (x0 >= x1 || y0 >= y1) {
		return;
	}
	alpha = (color >> 24) & 0xff;
	if (alpha == 0) {
		return;
	}
	libg_mark_dirty(ctx, x0, y0, x1 - x0, y1 - y0);

	for (y = y0; y < y1; y++) {
		p = (uint32_t *)(void *)(ctx->pixels +
					 (uint32_t)y * ctx->pitch +
					 (uint32_t)x0 * sizeof(uint32_t));
		if (alpha == 0xff) {
			for (x = x0; x < x1; x++) {
				p[x - x0] = color;
			}
		} else {
			for (x = x0; x < x1; x++) {
				*p = libg_blend(*p, color);
				p++;
			}
		}
	}
}

void
libgStrokeRect(libg_context_t *ctx, libg_rect_t rect, uint32_t color)
{
	libg_rect_t part;

	if (!ctx || rect.width <= 0 || rect.height <= 0) {
		return;
	}

	part = rect;
	part.height = 1;
	libgFillRect(ctx, part, color);
	part.y = rect.y + rect.height - 1;
	libgFillRect(ctx, part, color);

	part.x = rect.x;
	part.y = rect.y;
	part.width = 1;
	part.height = rect.height;
	libgFillRect(ctx, part, color);
	part.x = rect.x + rect.width - 1;
	libgFillRect(ctx, part, color);
}

void
libgStrokeRectWidth(libg_context_t *ctx, libg_rect_t rect, int32_t width,
    uint32_t color)
{
	libg_rect_t part;

	if (ctx == NULL || width <= 0 || rect.width <= 0 || rect.height <= 0 ||
	    (int64_t)rect.x + rect.width > INT32_MAX ||
	    (int64_t)rect.y + rect.height > INT32_MAX) {
		return;
	}
	if ((int64_t)width * 2 >= rect.width ||
	    (int64_t)width * 2 >= rect.height) {
		libgFillRect(ctx, rect, color);
		return;
	}
	part = rect;
	part.height = width;
	libgFillRect(ctx, part, color);
	part.y = rect.y + rect.height - width;
	libgFillRect(ctx, part, color);

	part.x = rect.x;
	part.y = rect.y + width;
	part.width = width;
	part.height = rect.height - 2 * width;
	libgFillRect(ctx, part, color);
	part.x = rect.x + rect.width - width;
	libgFillRect(ctx, part, color);
}

void
libgLine(libg_context_t *ctx, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
	 uint32_t color)
{
	int32_t dx, dy, sx, sy, err, e2;

	if (!ctx) {
		return;
	}

	dx = libg_abs_i32(x1 - x0);
	dy = -libg_abs_i32(y1 - y0);
	sx = x0 < x1 ? 1 : -1;
	sy = y0 < y1 ? 1 : -1;
	err = dx + dy;

	libg_mark_dirty(ctx, x0 < x1 ? x0 : x1, y0 < y1 ? y0 : y1,
			libg_abs_i32(x1 - x0) + 1, libg_abs_i32(y1 - y0) + 1);
	for (;;) {
		libg_put_pixel(ctx, x0, y0, color);
		if (x0 == x1 && y0 == y1) {
			break;
		}
		e2 = err * 2;
		if (e2 >= dy) {
			err += dy;
			x0 += sx;
		}
		if (e2 <= dx) {
			err += dx;
			y0 += sy;
		}
	}
}

void
libgFillCircle(libg_context_t *ctx, int32_t cx, int32_t cy, int32_t radius,
	       uint32_t color)
{
	int32_t x, y, r2;

	if (!ctx || radius <= 0) {
		return;
	}
	libg_mark_dirty(ctx, cx - radius, cy - radius, 2 * radius + 1,
			2 * radius + 1);
	r2 = radius * radius;
	for (y = -radius; y <= radius; y++) {
		for (x = -radius; x <= radius; x++) {
			if (x * x + y * y <= r2) {
				libg_put_pixel(ctx, cx + x, cy + y, color);
			}
		}
	}
}

void
libgStrokeCircle(libg_context_t *ctx, int32_t cx, int32_t cy, int32_t radius,
		 uint32_t color)
{
	int32_t x, y, err;

	if (!ctx || radius <= 0) {
		return;
	}
	libg_mark_dirty(ctx, cx - radius, cy - radius, 2 * radius + 1,
			2 * radius + 1);
	x = radius;
	y = 0;
	err = 0;
	while (x >= y) {
		libg_circle_points(ctx, cx, cy, x, y, color);
		y++;
		if (err <= 0) {
			err += 2 * y + 1;
		}
		if (err > 0) {
			x--;
			err -= 2 * x + 1;
		}
	}
}

typedef struct libg_svg_point {
	float x;
	float y;
} libg_svg_point_t;

typedef struct libg_svg_cross {
	float x;
	int dir;
} libg_svg_cross_t;

static float
libg_svg_sqrt(float v)
{
	float guess;
	int i, k;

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
	for (i = 0; i < 24; i++) {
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

static int
libg_svg_cross_cmp(const void *pa, const void *pb)
{
	const libg_svg_cross_t *a, *b;

	a = pa;
	b = pb;

	if (a->x < b->x) {
		return (-1);
	}
	if (a->x > b->x) {
		return (1);
	}
	return (0);
}

static void
libg_svg_span(libg_context_t *ctx, float x0, float x1, int y, uint32_t color)
{
	int32_t xa, xb, x;

	if (color < 0xff000000u) {
		return;
	}
	xa = (int32_t)x0;
	if ((float)xa < x0) {
		xa++;
	}
	xb = (int32_t)x1;
	if (xa < 0) {
		xa = 0;
	}
	if (xb > (int32_t)ctx->width) {
		xb = (int32_t)ctx->width;
	}
	if (xb <= xa || y < 0 || y >= (int32_t)ctx->height) {
		return;
	}
	libg_mark_dirty(ctx, xa, y, xb - xa, 1);
	for (x = xa; x < xb; x++) {
		libg_put_pixel(ctx, x, y, color);
	}
}

static void
libg_svg_fill_rule(libg_context_t *ctx, const libg_svg_point_t *pts, int npts,
		   const int *subs, int nsubs, int parity, uint32_t color);

static void
libg_svg_fill_edges(libg_context_t *ctx, const libg_svg_point_t *pts, int npts,
		    const int *subs, int nsubs, uint32_t color)
{
	return (libg_svg_fill_rule(ctx, pts, npts, subs, nsubs, 0, color));
}

static void
libg_svg_fill_rule(libg_context_t *ctx, const libg_svg_point_t *pts, int npts,
		   const int *subs, int nsubs, int parity, uint32_t color)
{
	libg_svg_cross_t *cross;
	int row, y0, y1, k, n, wind, s, i, s0, s1e, j;
	float miny, maxy, yc, t, span_x;

	if (ctx == NULL || pts == NULL || subs == NULL || nsubs <= 0 ||
	    npts < 3) {
		return;
	}

	cross =
	    (libg_svg_cross_t *)malloc((size_t)npts * sizeof(libg_svg_cross_t));
	if (cross == NULL) {
		return;
	}

	miny = maxy = pts[0].y;
	for (i = 1; i < npts; i++) {
		if (pts[i].y < miny) {
			miny = pts[i].y;
		}
		if (pts[i].y > maxy) {
			maxy = pts[i].y;
		}
	}

	y0 = (int)(miny - 0.5f) + 1;
	y1 = (int)(maxy - 0.5f);
	for (row = y0; row <= y1; row++) {
		if (row < 0) {
			continue;
		}
		if (row >= (int32_t)ctx->height) {
			break;
		}
		yc = (float)row + 0.5f;

		n = 0;
		for (s = 0; s < nsubs; s++) {
			s0 = subs[s];
			s1e = (s + 1 < nsubs) ? subs[s + 1] : npts;
			if (s1e - s0 < 2) {
				continue;
			}
			for (i = s0; i < s1e; i++) {
				j = (i + 1 < s1e) ? i + 1 : s0;
				if ((pts[i].y <= yc) == (pts[j].y <= yc)) {
					continue;
				}
				t = (yc - pts[i].y) / (pts[j].y - pts[i].y);
				cross[n].x =
				    pts[i].x + t * (pts[j].x - pts[i].x);
				cross[n].dir = (pts[j].y > pts[i].y) ? 1 : -1;
				n++;
			}
		}
		if (n < 2) {
			continue;
		}
		qsort(cross, (size_t)n, sizeof(libg_svg_cross_t),
		      libg_svg_cross_cmp);

		wind = 0;
		span_x = 0.0f;
		if (parity != 0) {
			for (k = 0; k + 1 < n; k += 2) {
				libg_svg_span(ctx, cross[k].x, cross[k + 1].x,
					      row, color);
			}
			continue;
		}
		for (k = 0; k < n; k++) {
			if (wind == 0) {
				span_x = cross[k].x;
			}
			wind += cross[k].dir;
			if (wind == 0) {
				libg_svg_span(ctx, span_x, cross[k].x, row,
					      color);
			}
		}
	}
	free(cross);
}

static void
libg_svg_thick_segment(libg_context_t *ctx, const libg_svg_point_t *p0,
		       const libg_svg_point_t *p1, float width, uint32_t color)
{
	libg_svg_point_t quad[4];
	static const int subs[1] = {0};
	float dx, dy, len, nx, ny;

	dx = p1->x - p0->x;
	dy = p1->y - p0->y;
	len = libg_svg_sqrt(dx * dx + dy * dy);
	if (len < 0.0001f) {
		return;
	}
	nx = -dy / len * width * 0.5f;
	ny = dx / len * width * 0.5f;

	quad[0].x = p0->x + nx;
	quad[0].y = p0->y + ny;
	quad[1].x = p1->x + nx;
	quad[1].y = p1->y + ny;
	quad[2].x = p1->x - nx;
	quad[2].y = p1->y - ny;
	quad[3].x = p0->x - nx;
	quad[3].y = p0->y - ny;

	libg_svg_fill_edges(ctx, quad, 4, subs, 1, color);
}

static void
libg_svg_stroke_subpath(libg_context_t *ctx, const libg_svg_point_t *pts,
			int s0, int s1e, int loop, float width, uint32_t color)
{
	const libg_svg_point_t *p, *q;
	int32_t r;
	int i;

	if (s1e - s0 < 2) {
		return;
	}

	for (i = s0; i + 1 < s1e; i++) {
		libg_svg_thick_segment(ctx, &pts[i], &pts[i + 1], width, color);
	}
	if (loop != 0 && s1e - s0 >= 3) {
		libg_svg_thick_segment(ctx, &pts[s1e - 1], &pts[s0], width,
				       color);
	}

	r = (int32_t)(width * 0.5f) + 1;
	for (i = s0; i < s1e; i++) {
		p = &pts[i];
		q = NULL;
		if (i + 1 < s1e) {
			q = &pts[i + 1];
		} else if (loop != 0) {
			q = &pts[s0];
		}
		(void)q;
		libgFillCircle(ctx, (int32_t)(p->x + 0.5f),
			       (int32_t)(p->y + 0.5f), r, color);
	}
}

void
libgSvgShape(libg_context_t *ctx, const svg_shape_t *shape, const double m[6])
{
	libg_svg_point_t *scr;
	double x, y;
	uint32_t col;
	float width;
	int i, a, s, s0, s1e;

	if (ctx == NULL || shape == NULL || m == NULL || shape->npts < 2 ||
	    shape->nsubs < 1) {
		return;
	}

	scr = (libg_svg_point_t *)malloc((size_t)shape->npts *
					 sizeof(libg_svg_point_t));
	if (scr == NULL) {
		return;
	}
	for (i = 0; i < shape->npts; i++) {
		x = shape->pts[i * 2];
		y = shape->pts[i * 2 + 1];
		scr[i].x = (float)(m[0] * x + m[2] * y + m[4]);
		scr[i].y = (float)(m[1] * x + m[3] * y + m[5]);
	}

	if ((shape->flags & SVG_FILL) != 0) {
		a = (int)(shape->fill_opacity * 255.0 + 0.5);
		if (a > 255) {
			a = 255;
		}
		if (a > 0) {
			col = ((uint32_t)a << 24) | (shape->fill & 0xffffffu);
			libg_svg_fill_rule(
			    ctx, scr, shape->npts, shape->subs, shape->nsubs,
			    (shape->flags & SVG_EVENODD) != 0, col);
		}
	}

	if ((shape->flags & SVG_STROKE) != 0) {
		width =
		    (float)(shape->stroke_width * (m[0] < 0.0 ? -m[0] : m[0]));
		a = (int)(shape->stroke_opacity * 255.0 + 0.5);
		if (a > 255) {
			a = 255;
		}
		if (width >= 0.05f && a > 0) {
			col = ((uint32_t)a << 24) | (shape->stroke & 0xffffffu);
			for (s = 0; s < shape->nsubs; s++) {
				s0 = shape->subs[s];
				s1e = (s + 1 < shape->nsubs)
					  ? shape->subs[s + 1]
					  : shape->npts;
				libg_svg_stroke_subpath(
				    ctx, scr, s0, s1e,
				    (shape->flags & SVG_CLOSED) != 0, width,
				    col);
			}
		}
	}

	free(scr);
}

void
libgSvgDoc(libg_context_t *ctx, const svg_doc_t *doc, libg_rect_t rect)
{
	double m[6];
	int i;

	if (ctx == NULL || doc == NULL || rect.width <= 0 || rect.height <= 0) {
		return;
	}
	if (svg_view_transform(doc, (double)rect.width, (double)rect.height,
			       m) != 0) {
		return;
	}
	m[4] += rect.x;
	m[5] += rect.y;
	for (i = 0; i < doc->nshapes; i++) {
		libgSvgShape(ctx, &doc->shapes[i], m);
	}
}

void
libgText(libg_context_t *ctx, int32_t x, int32_t y, const char *text,
	 uint32_t color)
{
	libgTextPx(ctx, x, y, text, color, 0);
}

static int32_t
libg_blit_glyph(libg_context_t *ctx, libg_cache_entry_t *entry, int32_t x,
		int32_t y, uint32_t color, uint32_t flags)
{
	ttf_glyph_t *g;
	const uint32_t *src;
	int32_t sx, sy, dx, dy, advance;

	if (!entry || !entry->glyph) {
		return (0);
	}
	g = entry->glyph;
	advance = ttfGlyphAdvance(g);
	src = ttfGlyphPixels(g);
	libg_mark_dirty(ctx, x + ttfGlyphLeft(g), y - ttfGlyphTop(g),
			ttfGlyphWidth(g), ttfGlyphHeight(g));

	for (sy = 0; sy < ttfGlyphHeight(g); sy++) {
		for (sx = 0; sx < ttfGlyphWidth(g); sx++) {
			uint32_t cov;
			uint8_t a;

			dx = x + ttfGlyphLeft(g) + sx;
			dy = y - ttfGlyphTop(g) + sy;
			if (dx < 0 || dy < 0 || dx >= (int32_t)ctx->width ||
			    dy >= (int32_t)ctx->height) {
				continue;
			}
			cov = src[sy * ttfGlyphWidth(g) + sx];
			a = (uint8_t)(cov >> 24);
			if (flags & LIBG_GLYPH_MONOCHROME) {
				a = a >= 128 ? 255 : 0;
			}
			if (a == 0) {
				continue;
			}
			if (a == 255) {
				libg_put_pixel(ctx, dx, dy,
					       (color & 0x00FFFFFFu) |
						   0xFF000000u);
			} else {
				uint32_t tinted;

				tinted =
				    (color & 0x00FFFFFFu) | ((uint32_t)a << 24);
				libg_put_pixel(ctx, dx, dy, tinted);
			}
		}
	}
	return (advance);
}

int32_t
libgGlyphDraw(libg_context_t *ctx, const ttf_glyph_t *glyph, int32_t x,
    int32_t baseline, uint32_t color, uint32_t flags)
{
	libg_cache_entry_t entry;

	if (ctx == NULL || glyph == NULL || (flags & ~LIBG_GLYPH_MONOCHROME) != 0) {
		return (LIBG_ERR_INVAL);
	}
	memset(&entry, 0, sizeof(entry));
	entry.glyph = (ttf_glyph_t *)glyph;
	return (libg_blit_glyph(ctx, &entry, x, baseline, color, flags));
}

static void
libg_font_metrics(const libg_font_state_t *state, int32_t size_px,
    libg_text_metrics_t *out)
{
	ttf_metrics_h_t hm;
	ttf_font_metrics_t fm;
	libg_glyph_cache_t *cache;
	ttf_glyph_id gid;
	uint32_t upem;
	int32_t cells;
	float px;

	if (out == NULL) {
		return;
	}
	memset(out, 0, sizeof(*out));
	if (size_px <= 0) {
		size_px = state != NULL && state->size > 0 ? state->size :
		    LIBG_DEFAULT_FONT_SIZE_EM;
	}
	px = (float)size_px;
	out->px = px;
	cache = state != NULL ? state->cache : NULL;
	if (cache != NULL && cache->font != NULL) {
		(void)ttfFontMetrics(cache->font, px, &fm);
		out->ascent = fm.ascent;
		out->descent = fm.descent;
		out->line_height = fm.line_height;
		out->cell_w = (int32_t)(px * 0.6f);
		upem = ttfUnitsPerEm(cache->font);
		gid = ttfGlyphIndex(cache->font, 'M');
		if (upem > 0 && gid != TTF_GLYPH_MISSING &&
		    ttfGlyphMetrics(cache->font, gid, &hm) == TTF_OK &&
		    hm.advance_width > 0) {
			out->cell_w = (int32_t)((float)hm.advance_width /
			    (float)upem * px + 0.5f);
		}
	} else {
		cells = libg_bitmap_cells(size_px);
		out->ascent = LIBG_FONT_HEIGHT * cells;
		out->line_height = (LIBG_FONT_HEIGHT + 2) * cells;
		out->cell_w = LIBG_FONT_ADVANCE * cells;
	}
	if (out->cell_w < 1) {
		out->cell_w = 1;
	}
	if (out->line_height < 1) {
		out->line_height = 1;
	}
	out->cap_height = out->ascent + out->descent;
	out->row_height = out->cap_height + 8;
}

void
libgTextMetrics(libg_context_t *ctx, int32_t size_px, libg_text_metrics_t *out)
{
	libg_font_metrics(ctx != NULL ? &ctx->font : NULL, size_px, out);
}

void
libgMonospaceTextMetrics(libg_context_t *ctx, int32_t size_px,
    libg_text_metrics_t *out)
{
	libg_monospace_ready(ctx);
	libg_font_metrics(ctx != NULL ? &ctx->monospace_font : NULL,
	    size_px, out);
	if (out != NULL) {
		out->row_height = out->line_height;
	}
}

int32_t
libgRowHeight(libg_context_t *ctx, int32_t size_px)
{
	libg_text_metrics_t tm;

	libgTextMetrics(ctx, size_px, &tm);
	return (tm.row_height);
}

int32_t
libgLineBoxHeight(libg_context_t *ctx, int32_t size_px, int32_t pad)
{
	libg_text_metrics_t tm;

	if (pad < 0) {
		pad = 0;
	}
	libgTextMetrics(ctx, size_px, &tm);
	return (tm.cap_height + 2 * pad);
}

void
libgTextInRect(libg_context_t *ctx, libg_rect_t rect, const char *text,
	       uint32_t color, int32_t size_px)
{
	libg_text_metrics_t tm;
	int32_t w, h, y;

	if (!ctx || !text || text[0] == '\0') {
		return;
	}
	size_px = libg_text_px(ctx, size_px);
	libgTextMetrics(ctx, size_px, &tm);
	libgMeasureText(ctx, text, size_px, &w, &h);
	y = rect.y + (rect.height - tm.cap_height) / 2;
	if (y < rect.y) {
		y = rect.y;
	}
	libgTextPx(ctx, rect.x, y, text, color, size_px);
}

void
libgTextPair(libg_context_t *ctx, libg_rect_t rect, const char *label,
	     const char *value, uint32_t label_color, uint32_t value_color,
	     int32_t size_px)
{
	libg_text_metrics_t tm;
	int32_t row_h, y;

	if (!ctx) {
		return;
	}
	size_px = libg_text_px(ctx, size_px);
	libgTextMetrics(ctx, size_px, &tm);

	row_h = tm.cap_height;
	y = rect.y;

	if (label && label[0] != '\0' && y + row_h <= rect.y + rect.height) {
		libgTextPx(ctx, rect.x, y, label, label_color, size_px);
	}
	y += row_h;
	if (value && value[0] != '\0' && y + row_h <= rect.y + rect.height) {
		libgTextPx(ctx, rect.x, y, value, value_color, size_px);
	}
}

static void
libg_measure(libg_context_t *ctx, const char *text, int32_t size_px,
	     int32_t *out_w, int32_t *out_h)
{
	int32_t max_w, line_w, h;
	int has_font;

	max_w = 0;
	line_w = 0;
	h = 0;
	has_font = ctx && ctx->font.cache && ctx->font.cache->font;
	size_px = libg_text_px(ctx, size_px);

	if (has_font) {
		libg_text_metrics_t tm;
		ttf_font_t *font;
		float size;
		uint32_t prev_gid;
		int first;

		libgTextMetrics(ctx, size_px, &tm);
		font = ctx->font.cache->font;
		size = tm.px;
		h = tm.line_height;
		prev_gid = TTF_GLYPH_MISSING;
		first = 1;
		{
			const char *p;

			p = text ? text : "";
			while (*p != '\0') {
				size_t step;
				uint32_t cp, gid;
				int32_t adv;

				step = libgUtf8Decode(p, &cp);
				if (step == 0) {
					cp = LIBG_UTF8_INVALID;
					step = 1;
				}
				p += step;
				if (cp == '\n') {
					if (line_w > max_w)
						max_w = line_w;
					line_w = 0;
					h += tm.line_height;
					prev_gid = TTF_GLYPH_MISSING;
					continue;
				}
				gid = ttfGlyphIndex(font, cp);
				if (gid == TTF_GLYPH_MISSING)
					gid = 0;
				if (!first && prev_gid != TTF_GLYPH_MISSING) {
					int32_t kern;

					kern = ttfGlyphKerning(font, prev_gid,
							       gid);
					line_w +=
					    (int32_t)((float)kern /
						      ttfUnitsPerEm(font) *
						      size);
				}
				adv = 0;
				{
					ttf_metrics_h_t m;

					if (ttfGlyphMetrics(font, gid, &m) ==
					    TTF_OK)
						adv =
						    (int32_t)((float)m.advance_width /
								  ttfUnitsPerEm(
								      font) *
								  size +
							      0.5f);
				}
				line_w += adv;
				prev_gid = gid;
				first = 0;
			}
		}
		if (line_w > max_w)
			max_w = line_w;
	} else {
		libg_text_metrics_t tm;
		const char *p;

		libgTextMetrics(ctx, size_px, &tm);
		p = text ? text : "";
		h = tm.line_height;
		while (*p != '\0') {
			size_t step;
			uint32_t cp;

			step = libgUtf8Decode(p, &cp);
			if (step == 0) {
				cp = LIBG_UTF8_INVALID;
				step = 1;
			}
			p += step;
			if (cp == '\n') {
				if (line_w > max_w)
					max_w = line_w;
				line_w = 0;
				h += tm.line_height;
				continue;
			}
			line_w +=
			    LIBG_FONT_ADVANCE * libg_bitmap_cells(size_px);
		}
		if (line_w > max_w)
			max_w = line_w;
	}

	if (out_w)
		*out_w = max_w;
	if (out_h)
		*out_h = h;
}

size_t
libgUtf8Decode(const char *text, uint32_t *out_cp)
{
	const unsigned char *p;
	size_t len, i;
	uint32_t cp;

	if (out_cp != NULL) {
		*out_cp = LIBG_UTF8_INVALID;
	}
	if (text == NULL || *text == '\0') {
		return (0);
	}

	p = (const unsigned char *)text;
	if (p[0] < 0x80u) {
		if (out_cp != NULL) {
			*out_cp = p[0];
		}
		return (1);
	}
	if ((p[0] & 0xE0u) == 0xC0u) {
		len = 2;
		cp = p[0] & 0x1Fu;
	} else if ((p[0] & 0xF0u) == 0xE0u) {
		len = 3;
		cp = p[0] & 0x0Fu;
	} else if ((p[0] & 0xF8u) == 0xF0u) {
		len = 4;
		cp = p[0] & 0x07u;
	} else {
		return (0);
	}

	for (i = 1; i < len; i++) {
		if ((p[i] & 0xC0u) != 0x80u) {
			return (0);
		}
		cp = (cp << 6) | (p[i] & 0x3Fu);
	}

	if ((len == 2 && cp < 0x80u) || (len == 3 && cp < 0x800u) ||
	    (len == 4 && cp < 0x10000u)) {
		return (0);
	}
	if (cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu)) {
		return (0);
	}
	if (out_cp != NULL) {
		*out_cp = cp;
	}
	return (len);
}

size_t
libgUtf8Encode(uint32_t cp, char out[LIBG_UTF8_MAX])
{
	if (out == NULL || cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu)) {
		return (0);
	}
	if (cp < 0x80u) {
		out[0] = (char)cp;
		return (1);
	}
	if (cp < 0x800u) {
		out[0] = (char)(0xC0u | (cp >> 6));
		out[1] = (char)(0x80u | (cp & 0x3Fu));
		return (2);
	}
	if (cp < 0x10000u) {
		out[0] = (char)(0xE0u | (cp >> 12));
		out[1] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
		out[2] = (char)(0x80u | (cp & 0x3Fu));
		return (3);
	}
	out[0] = (char)(0xF0u | (cp >> 18));
	out[1] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
	out[2] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
	out[3] = (char)(0x80u | (cp & 0x3Fu));
	return (4);
}

size_t
libgUtf8Prev(const char *text, size_t offset)
{
	const unsigned char *p;
	size_t i, start;

	if (text == NULL || offset == 0) {
		return (0);
	}
	p = (const unsigned char *)text;
	i = offset - 1;
	start = (offset > LIBG_UTF8_MAX) ? offset - LIBG_UTF8_MAX : 0;
	while (i > start && (p[i] & 0xC0u) == 0x80u) {
		i--;
	}
	if ((p[i] & 0xC0u) == 0x80u) {
		return (offset - 1);
	}
	return (i);
}

/*
 * Draw one line of text at an exact pixel size.  Every size in LibG is a
 * length in whole pixels; a size of zero or less means the context's
 * default em, which is what libgText uses.
 */
void
libgTextPx(libg_context_t *ctx, int32_t x, int32_t y, const char *text,
	   uint32_t color, int32_t size_px)
{
	libg_text_metrics_t tm;
	const char *p;
	size_t step;
	int32_t origin_x, pen_x;
	uint32_t cp;
	float px;
	uint32_t size_ff, prev_gid;
	int first, has_font;

	if (!ctx || !text) {
		return;
	}
	size_px = libg_text_px(ctx, size_px);

	libgTextMetrics(ctx, size_px, &tm);

	has_font = ctx->font.cache && ctx->font.cache->font;
	if (!has_font) {
		int32_t cells, row, col;
		uint32_t bits;

		cells = libg_bitmap_cells(size_px);
		origin_x = x;
		p = text;
		while (*p != '\0') {
			step = libgUtf8Decode(p, &cp);
			if (step == 0) {
				cp = LIBG_UTF8_INVALID;
				step = 1;
			}
			p += step;
			if (cp == '\n') {
				x = origin_x;
				y += tm.line_height;
				continue;
			}
			if (cp == '\t') {
				x += LIBG_FONT_ADVANCE * cells * 4;
				continue;
			}
			for (row = 0; row < LIBG_FONT_HEIGHT; row++) {
				bits = libg_font_row(cp, row);
				for (col = 0; col < LIBG_FONT_WIDTH; col++) {
					if ((bits & (1U << (LIBG_FONT_WIDTH -
							    1 - col))) != 0) {
						libg_draw_text_cell(
						    ctx, x + col * cells,
						    y + row * cells, cells,
						    color);
					}
				}
			}
			x += LIBG_FONT_ADVANCE * cells;
		}
		return;
	}

	px = tm.px;
	size_ff = (uint32_t)(px * 65536.0f);

	y += tm.ascent;

	origin_x = x;
	pen_x = x;
	prev_gid = TTF_GLYPH_MISSING;
	first = 1;
	p = text;
	while (*p != '\0') {
		libg_cache_entry_t *entry;
		uint32_t gid;
		int32_t adv, kern;

		step = libgUtf8Decode(p, &cp);
		if (step == 0) {
			cp = LIBG_UTF8_INVALID;
			step = 1;
		}
		p += step;

		if (cp == '\n') {
			pen_x = origin_x;
			y += tm.line_height;
			prev_gid = TTF_GLYPH_MISSING;
			first = 1;
			continue;
		}
		if (cp == '\t') {
			pen_x += (int32_t)(px * 4.0f);
			prev_gid = TTF_GLYPH_MISSING;
			continue;
		}

		gid = ttfGlyphIndex(ctx->font.cache->font, cp);
		if (gid == TTF_GLYPH_MISSING) {
			gid = 0;
		}

		kern = 0;
		if (!first && prev_gid != TTF_GLYPH_MISSING) {
			kern = ttfGlyphKerning(ctx->font.cache->font,
			    prev_gid, gid);
			kern = (int32_t)((float)kern /
			    ttfUnitsPerEm(ctx->font.cache->font) * px);
		}
		pen_x += kern;

		entry = libg_cache_glyph(ctx, cp, size_ff);
		if (entry && entry->glyph) {
			adv = libg_blit_glyph(ctx, entry, pen_x, y, color, 0);
		} else {
			adv = 0;
		}
		pen_x += adv;
		prev_gid = gid;
		first = 0;
	}
}

static void
libg_monospace_cell(libg_context_t *ctx, uint32_t cp, int32_t size_px,
    const libg_text_metrics_t *metrics, int32_t x, int32_t y, uint32_t color)
{
	libg_rect_t saved, clip;
	libg_cache_entry_t *entry;
	int64_t right, bottom;
	uint32_t bits, size_ff;
	int32_t row, col, cells;
	int clipped;

	if (ctx == NULL) {
		return;
	}
	clipped = libgGetClip(ctx, &saved);
	right = (int64_t)x + metrics->cell_w;
	bottom = (int64_t)y + metrics->line_height;
	clip.x = x > saved.x ? x : saved.x;
	clip.y = y > saved.y ? y : saved.y;
	if (right > (int64_t)saved.x + saved.width) {
		right = (int64_t)saved.x + saved.width;
	}
	if (bottom > (int64_t)saved.y + saved.height) {
		bottom = (int64_t)saved.y + saved.height;
	}
	if (right <= clip.x || bottom <= clip.y) {
		return;
	}
	clip.width = (int32_t)(right - clip.x);
	clip.height = (int32_t)(bottom - clip.y);
	libgSetClip(ctx, clip);
	if (ctx->monospace_font.cache != NULL) {
		size_ff = (uint32_t)((float)size_px * 65536.0f);
		entry = libg_font_glyph(ctx->monospace_font.cache, cp, size_ff);
		(void)libg_blit_glyph(ctx, entry, x, y + metrics->ascent,
				      color, 0);
	} else {
		cells = libg_bitmap_cells(size_px);
		for (row = 0; row < LIBG_FONT_HEIGHT; row++) {
			bits = libg_font_row(cp, row);
			for (col = 0; col < LIBG_FONT_WIDTH; col++) {
				if ((bits & (1U <<
				    (LIBG_FONT_WIDTH - col - 1))) != 0) {
					libg_draw_text_cell(ctx,
					    x + col * cells, y + row * cells,
					    cells, color);
				}
			}
		}
	}
	if (clipped) {
		libgSetClip(ctx, saved);
	} else {
		libgClearClip(ctx);
	}
}

static void
libg_monospace_run(libg_context_t *ctx, const char *text, int32_t size_px,
    int32_t x, int32_t y, uint32_t color, int draw,
    int32_t *out_w, int32_t *out_h)
{
	libg_text_metrics_t metrics;
	const char *p;
	size_t step;
	int64_t columns, maximum, rows, px, py, width, height;
	uint32_t cp;

	libgMonospaceTextMetrics(ctx, size_px, &metrics);
	size_px = (int32_t)metrics.px;
	columns = maximum = 0;
	rows = 1;
	p = text != NULL ? text : "";
	while (*p != '\0') {
		step = libgUtf8Decode(p, &cp);
		if (step == 0) {
			cp = LIBG_UTF8_INVALID;
			step = 1;
		}
		p += step;
		if (cp == '\n') {
			columns = 0;
			rows++;
		} else if (cp == '\t') {
			columns = (columns + 8) & ~7LL;
		} else {
			px = (int64_t)x + columns * metrics.cell_w;
			py = (int64_t)y + (rows - 1) * metrics.line_height;
			if (draw && ctx != NULL && px >= INT32_MIN &&
			    px <= INT32_MAX && py >= INT32_MIN &&
			    py <= INT32_MAX) {
				libg_monospace_cell(ctx, cp, size_px, &metrics,
				    (int32_t)px, (int32_t)py, color);
			}
			columns++;
		}
		if (columns > maximum) {
			maximum = columns;
		}
	}
	width = maximum * metrics.cell_w;
	height = rows * metrics.line_height;
	if (out_w != NULL) {
		*out_w = width > INT32_MAX ? INT32_MAX : (int32_t)width;
	}
	if (out_h != NULL) {
		*out_h = height > INT32_MAX ? INT32_MAX : (int32_t)height;
	}
}

void
libgMonospaceText(libg_context_t *ctx, int32_t x, int32_t y,
    const char *text, uint32_t color)
{
	libgMonospaceTextPx(ctx, x, y, text, color, 0);
}

void
libgMonospaceTextPx(libg_context_t *ctx, int32_t x, int32_t y,
    const char *text, uint32_t color, int32_t size_px)
{
	if (ctx != NULL && text != NULL) {
		libg_monospace_run(ctx, text, size_px, x, y, color, 1,
		    NULL, NULL);
	}
}

void
libgMeasureMonospaceText(libg_context_t *ctx, const char *text,
    int32_t size_px, int32_t *out_w, int32_t *out_h)
{
	libg_monospace_run(ctx, text, size_px, 0, 0, 0, 0, out_w, out_h);
}

void
libgMeasureText(libg_context_t *ctx, const char *text, int32_t size_px,
		int32_t *out_w, int32_t *out_h)
{

	libg_measure(ctx, text, size_px, out_w, out_h);
}

void
libgPanel(libg_context_t *ctx, libg_rect_t rect)
{
	if (!ctx) {
		return;
	}
	libgElevation(ctx, rect, ctx->theme.corner_overlay, 1);
	libgFillRoundRect(ctx, rect, ctx->theme.corner_overlay,
			  ctx->theme.card);
	libgStrokeRoundRect(ctx, rect, ctx->theme.corner_overlay,
			    ctx->theme.card_stroke);
}

uint32_t
libgButton(libg_context_t *ctx, uint32_t id, libg_rect_t rect,
	   const char *label)
{
	uint32_t state, fill, material, key;

	if (!ctx) {
		return (LIBG_WIDGET_NONE);
	}
	state = libg_finish_button_state(ctx, id, rect);
	fill = ctx->style.control;
	if (ctx->active_id == id && id != 0) {
		fill = ctx->style.control_active;
	} else if (ctx->hot_id == id && id != 0) {
		fill = ctx->style.control_hot;
	}

	/*
	 * The state machine above always runs - a button that is not drawn still
	 * has to report a click - but the drawing only happens when the button
	 * looks different or its pixels have to be painted again anyway.
	 */
	material = fill ^ ctx->style.text ^ (uint32_t)ctx->theme.corner_control;
	material = (material ^ ctx->theme_generation) * 16777619u;
	key = libg_control_key(id, rect, material);
	if (libgNeedsPaint(ctx, rect) || libg_control_changed(ctx, id, key)) {
		libgFillRoundRect(ctx, rect, ctx->theme.corner_control, fill);
		libgStrokeRoundRect(ctx, rect, ctx->theme.corner_control,
				    ctx->theme.stroke);
		libg_draw_centered_text(ctx, rect, label, ctx->style.text, 0);
	}
	return (state);
}

#define LIBG_MASK_MAX 64

static uint32_t
libg_field(libg_context_t *ctx, uint32_t id, libg_rect_t rect, char *buf,
	   size_t cap, int mask)
{
	char dots[65];
	libg_rect_t caret;
	const char *shown;
	size_t i, n;
	uint32_t state, color, material, key;
	int32_t tw, th, top;
	int inside;

	if (!ctx || !buf || cap == 0) {
		return (LIBG_WIDGET_NONE);
	}

	inside = libg_rect_contains(rect, ctx->mouse_x, ctx->mouse_y);
	if (inside) {
		ctx->hot_id = id;
	}
	if (id != 0 && ctx->mouse_pressed) {
		if (inside) {
			ctx->focus_id = id;
		} else if (ctx->focus_id == id) {
			ctx->focus_id = 0;
		}
	}

	state = LIBG_WIDGET_NONE;
	if (ctx->focus_id == id && id != 0 && ctx->input_enabled) {
		state |= libg_apply_text_input(ctx, buf, cap);
	}

	shown = buf;
	if (mask) {
		n = 0;
		while (n < LIBG_MASK_MAX && buf[n] != '\0') {
			n++;
		}
		for (i = 0; i < n; i++) {
			dots[i] = '*';
		}
		dots[n] = '\0';
		shown = dots;
	}

	color = ctx->focus_id == id && ctx->window_active
	    ? ctx->style.field_focus
	    : ctx->style.field;
	material =
	    color ^ ctx->style.text ^ (uint32_t)ctx->theme.corner_control;
	material = (material ^ ctx->theme_generation) * 16777619u;
	for (i = 0; shown[i] != '\0'; i++) {
		material = (material ^ (uint8_t)shown[i]) * 16777619u;
	}
	material = (material ^ (uint32_t)ctx->focus_id) * 16777619u;
	material = (material ^ (uint32_t)ctx->window_active) * 16777619u;
	key = libg_control_key(id, rect, material);
	if (!libgNeedsPaint(ctx, rect) && !libg_control_changed(ctx, id, key)) {
		return (state);
	}

	libgFillRoundRect(ctx, rect, ctx->theme.corner_control, color);
	libgStrokeRoundRect(ctx, rect, ctx->theme.corner_control,
			    ctx->theme.stroke);

	/*
	 * The field, the caret and the baseline all take their size from the
	 * context's default em, so they agree by construction.
	 */
	{
		libg_text_metrics_t tm;
		int32_t size_px;

		size_px = libgFontSize(ctx);
		libgTextMetrics(ctx, size_px, &tm);
		top = rect.y + (rect.height - tm.cap_height) / 2;
		libgTextPx(ctx, rect.x + 8, top, shown, ctx->style.text,
			   size_px);
	}

	if (ctx->focus_id == id && id != 0 && ctx->window_active) {
		libg_measure(ctx, shown, libgFontSize(ctx), &tw, &th);
		caret.x = rect.x + 8 + tw;
		caret.y = rect.y + (rect.height - th) / 2;
		caret.width = 2;
		caret.height = th;
		libgFillRect(ctx, caret, ctx->style.accent_hot);
	}
	return (state);
}

uint32_t
libgTextField(libg_context_t *ctx, uint32_t id, libg_rect_t rect, char *buf,
	      size_t cap)
{
	return (libg_field(ctx, id, rect, buf, cap, 0));
}

uint32_t
libgPasswordField(libg_context_t *ctx, uint32_t id, libg_rect_t rect, char *buf,
		  size_t cap)
{
	return (libg_field(ctx, id, rect, buf, cap, 1));
}

uint32_t
libgSlider(libg_context_t *ctx, uint32_t id, libg_rect_t rect, int32_t min,
	   int32_t max, int32_t *value)
{
	libg_rect_t track, fill, knob;
	int64_t range, pos, next;
	uint32_t state, material, key;
	int32_t old;
	int inside;

	if (!ctx || !value || max <= min) {
		return (LIBG_WIDGET_NONE);
	}

	inside = libg_rect_contains(rect, ctx->mouse_x, ctx->mouse_y);
	if (inside) {
		ctx->hot_id = id;
	}
	if (id != 0 && inside && ctx->mouse_pressed) {
		ctx->active_id = id;
	}

	state = LIBG_WIDGET_NONE;
	old = *value;
	*value = libg_clamp_i32(*value, min, max);
	range = (int64_t)max - min;

	if (ctx->active_id == id && id != 0 &&
	    (ctx->mouse_buttons & LIBG_MOUSE_LEFT) != 0) {
		next = ((int64_t)(ctx->mouse_x - rect.x) * range) /
		       (rect.width > 1 ? rect.width - 1 : 1);
		*value = libg_clamp_i32(min + (int32_t)next, min, max);
	}
	if (ctx->mouse_released && ctx->active_id == id) {
		ctx->active_id = 0;
	}
	if (*value != old) {
		state |= LIBG_WIDGET_CHANGED;
	}

	track.x = rect.x;
	track.y = rect.y + rect.height / 2 - 3;
	track.width = rect.width;
	track.height = 6;
	fill = track;
	pos = ((int64_t)(*value - min) * rect.width) / range;
	fill.width = (int32_t)pos;
	if (fill.width < 0) {
		fill.width = 0;
	}
	if (fill.width > rect.width) {
		fill.width = rect.width;
	}
	knob.x = rect.x + fill.width - 6;
	knob.y = rect.y + rect.height / 2 - 6;
	knob.width = 12;
	knob.height = 12;

	material = (uint32_t)fill.width ^ (uint32_t)track.width ^
		   (uint32_t)ctx->theme.control ^ (uint32_t)ctx->theme.accent ^
		   (uint32_t)ctx->theme.focus ^ (uint32_t)ctx->theme.text ^
		   (uint32_t)(ctx->active_id == id ? 1 : 0) ^
		   ctx->theme_generation;
	key = libg_control_key(id, rect, material);
	if (libgNeedsPaint(ctx, rect) || libg_control_changed(ctx, id, key)) {
		libgFillRoundRect(ctx, track, 3, ctx->theme.control);
		libgFillRoundRect(ctx, fill, 3, ctx->theme.accent);
		libgFillCircle(ctx, knob.x + 6, knob.y + 6, 7,
			       ctx->active_id == id ? ctx->theme.focus
						    : ctx->theme.text);
		libgStrokeCircle(ctx, knob.x + 6, knob.y + 6, 7,
				 ctx->theme.stroke);
	}
	return (state);
}

int32_t
libgLerp(int32_t a, int32_t b, int32_t progress_256)
{
	if (progress_256 <= 0) {
		return (a);
	}
	if (progress_256 >= 256) {
		return (b);
	}
	return (a + ((b - a) * progress_256) / 256);
}

uint32_t
libgBlendColor(uint32_t c1, uint32_t c2, int32_t alpha_256)
{
	uint32_t a1, r1, g1, b1, a2, r2, g2, b2, a, r, g, b;

	if (alpha_256 <= 0) {
		return (c1);
	}
	if (alpha_256 >= 256) {
		return (c2);
	}
	a1 = (c1 >> 24) & 0xff;
	r1 = (c1 >> 16) & 0xff;
	g1 = (c1 >> 8) & 0xff;
	b1 = c1 & 0xff;

	a2 = (c2 >> 24) & 0xff;
	r2 = (c2 >> 16) & 0xff;
	g2 = (c2 >> 8) & 0xff;
	b2 = c2 & 0xff;

	a = (a1 * (256 - (uint32_t)alpha_256) + a2 * (uint32_t)alpha_256) / 256;
	r = (r1 * (256 - (uint32_t)alpha_256) + r2 * (uint32_t)alpha_256) / 256;
	g = (g1 * (256 - (uint32_t)alpha_256) + g2 * (uint32_t)alpha_256) / 256;
	b = (b1 * (256 - (uint32_t)alpha_256) + b2 * (uint32_t)alpha_256) / 256;

	return ((a << 24) | (r << 16) | (g << 8) | b);
}

void
libgAnimStart(libg_anim_t *anim, int32_t from, int32_t to, uint32_t duration_ms,
	      uint32_t easing, uint64_t now_ms)
{
	if (!anim) {
		return;
	}
	anim->from = from;
	anim->to = to;
	anim->current = from;
	anim->start_ms = now_ms;
	anim->duration_ms = duration_ms > 0 ? duration_ms : 1;
	anim->easing = easing;
	anim->active = 1;
}

int
libgAnimUpdate(libg_anim_t *anim, uint64_t now_ms, int32_t *out_val)
{
	uint64_t elapsed;
	int32_t p, eased;

	if (!anim || !anim->active) {
		if (anim && out_val) {
			*out_val = anim->current;
		}
		return (0);
	}
	if (now_ms <= anim->start_ms) {
		anim->current = anim->from;
		if (out_val) {
			*out_val = anim->current;
		}
		return (1);
	}
	elapsed = now_ms - anim->start_ms;
	if (elapsed >= anim->duration_ms) {
		anim->current = anim->to;
		anim->active = 0;
		if (out_val) {
			*out_val = anim->current;
		}
		return (0);
	}
	p = (int32_t)((elapsed * 256) / anim->duration_ms);
	switch (anim->easing) {
	case LIBG_EASE_IN:
		eased = (p * p) / 256;
		break;
	case LIBG_EASE_OUT:
		eased = 256 - ((256 - p) * (256 - p)) / 256;
		break;
	case LIBG_EASE_IN_OUT:
		if (p < 128) {
			eased = (2 * p * p) / 256;
		} else {
			eased = 256 - (2 * (256 - p) * (256 - p)) / 256;
		}
		break;
	default:
		eased = p;
		break;
	}
	anim->current = libgLerp(anim->from, anim->to, eased);
	if (out_val) {
		*out_val = anim->current;
	}
	return (1);
}
