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

#ifndef DRM_RAPI_RAPI_H
#define DRM_RAPI_RAPI_H

#include <drm/drm.h>

#define RAPI_OK 0
#define RAPI_CHANGED 1
#define RAPI_ERR_INVAL -1
#define RAPI_ERR_RANGE -2
#define RAPI_ERR_NOMEM -3
#define RAPI_ERR_NODEV -4
#define RAPI_ERR_BUSY -5
#define RAPI_ERR_STALE -6
#define RAPI_ERR_PRESENT -7

#define RAPI_NONE 0xFFFFFFFFU
/* The root counts toward this bound on recursive layout and drawing. */
#define RAPI_MAX_DEPTH 32U
#define RAPI_RGB(r, g, b)                                                      \
	(0xFF000000U | (((u32)(r) & 255U) << 16) | (((u32)(g) & 255U) << 8) |  \
		((u32)(b) & 255U))

typedef struct rapi_box {
	s32 x, y;
	u32 width, height;
} rapi_box_t;

typedef struct rapi_format {
	u32 red_mask, green_mask, blue_mask, alpha_mask;
	u8 bpp;
} rapi_format_t;

/*
 * The caller owns storage. No renderer may write beyond size or pitch.
 * Keep validated geometry and pixel storage unchanged during drawing.
 */
typedef struct rapi_surface {
	volatile u8 *pixels;
	u64 size;
	u32 width, height, pitch;
	rapi_format_t format;
} rapi_surface_t;

typedef struct rapi_damage {
	rapi_box_t bounds;
	u32 valid;
} rapi_damage_t;

typedef struct rapi_canvas {
	rapi_surface_t *surface;
	rapi_damage_t *damage;
	rapi_box_t clip;
} rapi_canvas_t;

/* Create canvases and change their clip through the checked functions below. */

/* Monochrome bits, most significant bit first in each byte of a row. */
typedef struct rapi_glyph {
	const u8 *bitmap;
	u64 size;
	u32 width, height, stride;
} rapi_glyph_t;

/* Glyph views stay valid throughout a draw; glyphs fit the fixed cell. */
typedef struct rapi_font {
	int (*glyph)(void *cookie, u32 codepoint, rapi_glyph_t *view);
	void *cookie;
	u32 width, height;
} rapi_font_t;

#define RAPI_TEXT_WRAP 0x01U
#define RAPI_TEXT_CENTER 0x02U
#define RAPI_TEXT_RIGHT 0x04U
#define RAPI_TEXT_OPAQUE 0x08U
#define RAPI_TEXT_SECRET 0x10U

typedef struct rapi_text_style {
	const rapi_font_t *font;
	u32 foreground, background, scale, flags;
} rapi_text_style_t;

typedef struct rapi_text_metrics {
	u32 width, height, lines, codepoints;
} rapi_text_metrics_t;

typedef struct rapi_theme {
	u32 background, panel, text, muted, border;
	u32 accent, pressed, danger;
	u32 padding, gap, font_scale;
} rapi_theme_t;

enum rapi_layout_axis {
	RAPI_LAYOUT_ROW,
	RAPI_LAYOUT_COLUMN,
	RAPI_LAYOUT_OVERLAY
};

enum rapi_layout_align {
	RAPI_ALIGN_START,
	RAPI_ALIGN_CENTER,
	RAPI_ALIGN_END,
	RAPI_ALIGN_STRETCH
};

typedef struct rapi_layout {
	u32 width, height, min_width, min_height, max_width, max_height;
	u32 padding, gap, flex, axis, align;
} rapi_layout_t;

/* Positions and selection endpoints are UTF-8 byte boundaries. */
typedef struct rapi_edit {
	char *bytes;
	u32 capacity, length, cursor, anchor, view;
} rapi_edit_t;

/* first_line is a visual row; view_offset preserves it across truncation. */
typedef struct rapi_log_view {
	char *bytes;
	u32 capacity, length, line_count, first_line, dropped, follow;
	u32 view_offset, wrap_columns;
} rapi_log_view_t;

enum rapi_node_kind {
	RAPI_NODE_PANEL,
	RAPI_NODE_LABEL,
	RAPI_NODE_BUTTON,
	RAPI_NODE_EDIT,
	RAPI_NODE_PASSWORD,
	RAPI_NODE_CHECK,
	RAPI_NODE_PROGRESS,
	RAPI_NODE_SCROLL,
	RAPI_NODE_LOG,
	RAPI_NODE_DIALOG
};

#define RAPI_NODE_VISIBLE 0x001U
#define RAPI_NODE_ENABLED 0x002U
#define RAPI_NODE_FOCUSABLE 0x004U
#define RAPI_NODE_WRAP 0x008U
#define RAPI_NODE_SECRET 0x010U
#define RAPI_NODE_CHECKED 0x020U
#define RAPI_NODE_DEFAULT 0x040U
#define RAPI_NODE_CANCEL 0x080U

/*
 * Parents are array indices; ids belong to the caller's action namespace.
 * Scroll containers use row or column layout; overlay layout is stationary.
 */
typedef struct rapi_node {
	rapi_layout_t layout;
	rapi_box_t bounds, clip;
	const char *text;
	rapi_edit_t *edit;
	rapi_log_view_t *log;
	u32 kind, id, parent, flags, text_length;
	u32 content_width, content_height, value, maximum;
	s32 scroll_x, scroll_y;
} rapi_node_t;

/*
 * The caller serializes mutations and operations on this state. Structural
 * changes are validated before layout, drawing and input traversal. Content
 * pointers and caller-owned arrays must remain valid until the operation ends.
 * Relayout after changing a node's kind, parent, visibility or constraints.
 */
typedef struct rapi_ui {
	rapi_node_t *nodes;
	const rapi_theme_t *theme;
	const rapi_font_t *font;
	rapi_box_t bounds;
	u32 count, root, focus, hover, pressed, modal, saved_focus;
	u32 dirty, pointer_buttons;
} rapi_ui_t;

enum rapi_event_kind {
	RAPI_EVENT_KEY,
	RAPI_EVENT_TEXT,
	RAPI_EVENT_POINTER,
	RAPI_EVENT_WHEEL,
	RAPI_EVENT_CANCEL
};

enum rapi_key {
	RAPI_KEY_BACKSPACE = 8,
	RAPI_KEY_TAB = 9,
	RAPI_KEY_ENTER = 13,
	RAPI_KEY_ESCAPE = 27,
	RAPI_KEY_SPACE = 32,
	RAPI_KEY_DELETE = 0x100,
	RAPI_KEY_LEFT,
	RAPI_KEY_RIGHT,
	RAPI_KEY_UP,
	RAPI_KEY_DOWN,
	RAPI_KEY_HOME,
	RAPI_KEY_END,
	RAPI_KEY_PAGE_UP,
	RAPI_KEY_PAGE_DOWN
};

#define RAPI_MOD_SHIFT 0x01U
#define RAPI_MOD_CTRL 0x02U
#define RAPI_MOD_ALT 0x04U
#define RAPI_BUTTON_LEFT 0x01U

/* Pointer coordinates are absolute; a positive wheel delta scrolls up. */
typedef struct rapi_event {
	u32 kind, key, text, modifiers, buttons, down;
	s32 x, y, wheel;
} rapi_event_t;

enum rapi_action_kind {
	RAPI_ACTION_NONE,
	RAPI_ACTION_ACTIVATE,
	RAPI_ACTION_CHANGE,
	RAPI_ACTION_SUBMIT,
	RAPI_ACTION_CANCEL
};

typedef struct rapi_action {
	u32 kind, node, id;
} rapi_action_t;

enum rapi_backend { RAPI_BACKEND_NONE, RAPI_BACKEND_EVR, RAPI_BACKEND_DRM };

/* Zero-initialize before open. Failed release preserves ownership for retry. */
typedef struct rapi_display {
	rapi_surface_t surface;
	rapi_damage_t damage;
	void *private;
	u64 early_state[12];
	u32 generation, backend;
} rapi_display_t;

struct evr_backend;

/*
 * Emergency operations use only prepared EVR resources and caller storage.
 * Quiesce peer CPUs before begin; ordinary display use cannot resume later.
 * Use permanent font data and bounded text when drawing a panic screen.
 */
typedef struct rapi_emergency {
	rapi_surface_t surface;
	rapi_damage_t damage;
	const struct evr_backend *backend;
	u64 physical;
	u32 lease, visible;
} rapi_emergency_t;

int
rapi_format_init(rapi_format_t *format, u8 bpp, u32 red, u32 green, u32 blue,
	u32 alpha);
int
rapi_format_default(rapi_format_t *format, u8 bpp, int alpha);
int
rapi_surface_validate(const rapi_surface_t *surface);
int
rapi_surface_init(rapi_surface_t *surface, volatile void *pixels, u64 size,
	u32 width, u32 height, u32 pitch, const rapi_format_t *format);
int
rapi_box_intersect(rapi_box_t a, rapi_box_t b, rapi_box_t *out);
int
rapi_box_contains(rapi_box_t box, s32 x, s32 y);
void
rapi_damage_reset(rapi_damage_t *damage);
void
rapi_damage_add(rapi_damage_t *damage, rapi_box_t box);
int
rapi_canvas_init(rapi_canvas_t *canvas, rapi_surface_t *surface,
	rapi_damage_t *damage);
void
rapi_canvas_clip(rapi_canvas_t *canvas, rapi_box_t clip);
void
rapi_draw_pixel(rapi_canvas_t *canvas, s32 x, s32 y, u32 color);
void
rapi_draw_fill(rapi_canvas_t *canvas, rapi_box_t box, u32 color);
void
rapi_draw_frame(rapi_canvas_t *canvas, rapi_box_t box, u32 width, u32 color);
void
rapi_draw_line(rapi_canvas_t *canvas, s32 ax, s32 ay, s32 bx, s32 by,
	u32 color);
/* Aliased copies require the same storage origin, pitch and pixel format. */
int
rapi_draw_blit(rapi_canvas_t *canvas, const rapi_surface_t *source,
	rapi_box_t source_box, s32 x, s32 y, u8 opacity, int blend);
int
rapi_draw_scroll(rapi_canvas_t *canvas, rapi_box_t box, s32 dx, s32 dy,
	u32 color);
const rapi_font_t *
rapi_font_default(void);
/* Invalid input consumes one byte and produces U+FFFD. */
u32
rapi_utf8_decode(const char *text, u32 length, u32 *consumed);
int
rapi_text_measure(const char *text, u32 length, const rapi_text_style_t *style,
	u32 width, rapi_text_metrics_t *metrics);
void
rapi_draw_glyph(rapi_canvas_t *canvas, s32 x, s32 y, u32 codepoint,
	const rapi_text_style_t *style);
void
rapi_draw_text(rapi_canvas_t *canvas, rapi_box_t box, const char *text,
	u32 length, const rapi_text_style_t *style);
const rapi_theme_t *
rapi_theme_default(void);
int
rapi_edit_init(rapi_edit_t *edit, char *bytes, u32 capacity);
int
rapi_edit_set(rapi_edit_t *edit, const char *text, u32 length);
void
rapi_edit_clear(rapi_edit_t *edit);
int
rapi_log_init(rapi_log_view_t *log, char *bytes, u32 capacity);
int
rapi_log_append(rapi_log_view_t *log, const char *text, u32 length);
void
rapi_log_clear(rapi_log_view_t *log);
void
rapi_node_init(rapi_node_t *node, u32 kind, u32 id, u32 parent);
int
rapi_ui_init(rapi_ui_t *ui, rapi_node_t *nodes, u32 count, u32 root,
	const rapi_theme_t *theme);
int
rapi_ui_layout(rapi_ui_t *ui, rapi_box_t bounds);
int
rapi_ui_focus(rapi_ui_t *ui, u32 node);
int
rapi_ui_modal(rapi_ui_t *ui, u32 node);
u32
rapi_ui_hit(const rapi_ui_t *ui, s32 x, s32 y);
void
rapi_ui_draw(rapi_ui_t *ui, rapi_canvas_t *canvas);
int
rapi_ui_dispatch(rapi_ui_t *ui, const rapi_event_t *event,
	rapi_action_t *action);
int
rapi_display_open(rapi_display_t *display);
int
rapi_display_refresh(rapi_display_t *display);
int
rapi_display_present(rapi_display_t *display);
int
rapi_display_release(rapi_display_t *display);
int
rapi_emergency_begin(rapi_emergency_t *emergency);
/* Publishes damage and retains the lease for later diagnostic updates. */
int
rapi_emergency_end(rapi_emergency_t *emergency);

/*
 * Checked GEM raster adapters over the reusable kernel RAPI surface library.
 * These preserve the DRM_OP_RAPI_* numeric ABI and raw pixel color convention.
 * They modify memory only; KMS presentation remains a separate operation.
 */
typedef struct rapi_rect {
	u32 x, y, width, height;
} rapi_rect_t;

int
rapi_put_pixel(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp, u32 x, u32 y,
	u32 color);
int
rapi_fill_rect(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp, rapi_rect_t rect,
	u32 color);
int
rapi_clear(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp, u32 color);
int
rapi_blit(drm_gem_buffer_t *source, u32 source_pitch, u8 bpp,
	rapi_rect_t source_rect, drm_gem_buffer_t *destination,
	u32 destination_pitch, u32 x, u32 y);
int
rapi_blend_argb32_to_raw(const drm_framebuffer_t *source, u8 *destination,
	u32 destination_pitch, u8 destination_bpp, u32 width, u32 height, s32 x,
	s32 y, rapi_rect_t *dirty);
int
rapi_scroll_up(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp, u32 lines,
	u32 color);
int
rapi_glyph(drm_gem_buffer_t *buffer, u32 pitch, u8 bpp, u32 x, u32 y,
	char character, u32 foreground, u32 background);

#endif
