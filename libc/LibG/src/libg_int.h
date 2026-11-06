/* !DEFINES!

$define %type struct libg_cache_entry as fields cp, size_ff, gen, used, glyph
$define %type libg_cache_entry_t as struct libg_cache_entry
$define %type struct libg_control_memo as fields id, key, valid
$define %type libg_control_memo_t as struct libg_control_memo
$define %type libg_list_drag_t as optional list capture, drop and callback data
$define %type struct libg_font_resource as shared immutable font ownership
$define %type struct libg_glyph_cache as fields resource, font, entries,
	generation
$define %type libg_glyph_cache_t as struct libg_glyph_cache
$define %type libg_font_state_t as cache, path, registry and size for one face
$define %type struct libg_context as fields device, present, present_userdata,
	surface, cmd, style, font, monospace_font, monospace_active,
	pixels, width, height, pitch, mouse_x, mouse_y, raw_mouse_x,
	raw_mouse_y, mouse_press_x, mouse_press_y, mouse_buttons,
	mouse_pressed, mouse_released,
	have_raw_mouse, hot_id, active_id, focus_id, text_input, text_count,
	backspace_count, submit_pressed, key_pressed, key_mods, wheel_y,
	drag_grab, dirty_x1, dirty_y1, dirty_x2, dirty_y2, dirty_valid,
	invalid_x1, invalid_y1, invalid_x2, invalid_y2, invalid_valid, clip_x0,
	clip_y0, clip_x1, clip_y1, clip_valid, theme, theme_generation,
	host_layout_dirty, control_memo, host_root, host_hot, host_active,
	host_focus, window_active, input_enabled
$define %type struct libg_expr as fields binding, name, negate
$define %type libg_expr_t as struct libg_expr
$define %type struct libg_elem as fields ctx, parent, first, last, next, prev,
	name, text, text_capacity, max_length, caret, anchor, text_scroll,
	readonly, placeholder, image, source, tone, kind, visible, enabled,
	state, style, orient, halign, valign, dock, checked, selected,
	item_count, ncol, nrow, col, row, margin, padding, req_w, req_h, min_w,
	min_h, desired_w, desired_h, arranged, spacing, value, vmin, vmax,
	scroll, content_h, row_height, tab_width, viewport, thumb, col_sizes,
	row_sizes, properties, action_names, handlers, handler_data,
	model_revision, list_model, paint_key, painted, onclick,
	userdata, onpaint, paint_userdata, items, list_drag
$define %func libg_mark_dirty as procedure with args libg_context_t *, int32_t,
	int32_t, int32_t, int32_t
$define %func libg_control_key as function with args uint32_t, libg_rect_t,
	uint32_t
$define %func libg_control_changed as function with args libg_context_t *,
	uint32_t, uint32_t
$define %func libg_blend as function with args uint32_t, uint32_t
$define %func libg_clamp_i32 as function with args int32_t, int32_t, int32_t
$define %func libg_rect_contains as function with args libg_rect_t, int32_t,
	int32_t
$define %func libg_cache_glyph as function with args libg_context_t *, uint32_t,
	uint32_t
$define %func libg_put_pixel as procedure with args libg_context_t *, int32_t,
	int32_t, uint32_t
$define %func libg_style_from_theme as procedure with args const libg_theme_t *,
	libg_style_t *
$define %func libg_theme_from_style as procedure with args const libg_style_t *,
	libg_theme_t *
$define %func libg_elem_measure as procedure with args libg_elem_t *, int32_t,
	int32_t
$define %func libg_elem_arrange as procedure with args libg_elem_t *,
	libg_rect_t
$define %func libg_elem_paint as procedure with args libg_elem_t *
$define %func libg_elem_scan as procedure with args libg_elem_t *
$define %func libg_elem_hit as function with args libg_elem_t *, int32_t,
	int32_t
$define %func libg_elem_clear_state as procedure with args libg_elem_t *
$define %func libg_elem_text_px as function with args const libg_elem_t *
$define %func libg_elem_layout_dirty as procedure with args libg_elem_t *
$define %func libg_elem_available as function with args const libg_elem_t *
$define %func libg_elem_forget as procedure with args libg_elem_t *
$define %func libg_elem_event as procedure with args libg_elem_t *, int
$define %func libg_elem_input as procedure with args libg_context_t *
$define %func libg_elem_binding_write as procedure with args libg_elem_t *, int
$define %func libg_elem_content as function with args const libg_elem_t *
$define %func libg_elem_scroll_geometry as procedure with args libg_elem_t *
$define %func libg_elem_scroll_limit as function with args const libg_elem_t *
$define %func libg_tabs_hit as function with args const libg_elem_t *, int32_t,
	int32_t
$define %func libg_list_drag_press as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libg_list_drag_input as procedure with args libg_context_t *,
	libg_elem_t *
$define %func libg_list_drag_release as procedure with args libg_context_t *,
	libg_elem_t *

*/

/* !SPACE!

$space %export libg_mark_dirty
$space %export libg_elem_scan
$space %export libg_control_key
$space %export libg_control_changed
$space %export libg_blend
$space %export libg_clamp_i32
$space %export libg_rect_contains
$space %export libg_cache_glyph
$space %export libg_put_pixel
$space %export libg_style_from_theme
$space %export libg_theme_from_style
$space %export libg_elem_measure
$space %export libg_elem_arrange
$space %export libg_elem_paint
$space %export libg_elem_hit
$space %export libg_elem_clear_state
$space %export libg_elem_text_px
$space %export libg_elem_layout_dirty
$space %export libg_elem_available
$space %export libg_elem_forget
$space %export libg_elem_event
$space %export libg_elem_input
$space %export libg_elem_binding_write
$space %export libg_elem_content
$space %export libg_elem_scroll_geometry
$space %export libg_elem_scroll_limit
$space %export libg_tabs_hit
$space %export libg_list_drag_press, libg_list_drag_input
$space %export libg_list_drag_release
$space %export libg_list_animate_tree, libg_list_row_at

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

#ifndef LIBG_INT_H
#define LIBG_INT_H

#include <libg.h>
#include <libttf.h>
#include <stddef.h>
#include <stdint.h>

#define LIBG_TEXT_INPUT_MAX 32
#define LIBG_LIST_DETAIL_SPACING 2
/*
 * Immediate mode controls have no element to compare against, so they remember
 * what they last drew in a small table keyed by their id.  An unchanged control
 * then costs nothing and, more importantly, reports no damage.
 */
#define LIBG_CONTROL_MEMO 32
#define LIBG_MOUSE_LEFT SRAPI_MOUSE_LEFT
#define LIBG_GLYPH_CACHE_SIZE 256

typedef struct libg_cache_entry {
	uint32_t cp;
	uint32_t size_ff;
	uint32_t gen;
	int used;
	ttf_glyph_t *glyph;
} libg_cache_entry_t;

typedef struct libg_control_memo {
	uint32_t id;
	uint32_t key;
	int valid;
} libg_control_memo_t;

typedef struct libg_list_drag {
	libg_click_fn handler;
	void *userdata;
	float *positions, *origins, *targets;
	size_t motion_count;
	uint64_t scroll_ms, motion_ms, tick_ms;
	int animating;
	char action[64];
	int32_t press_x, press_y, last_y, offset, motion_height;
	int source, insertion, dragging, from, to;
} libg_list_drag_t;

typedef struct libg_glyph_cache {
	struct libg_font_resource *resource;
	ttf_font_t *font;
	libg_cache_entry_t entries[LIBG_GLYPH_CACHE_SIZE];
	uint32_t generation;
} libg_glyph_cache_t;

typedef struct libg_font_state {
	libg_glyph_cache_t *cache;
	char path[512];
	uint64_t generation, poll_ms, revision;
	int reg;
	int32_t size;
} libg_font_state_t;

struct libg_context {
	int window_active, input_enabled, animation_pending;
	srapi_device_t *device;
	libg_present_fn present;
	void *present_userdata;
	srapi_surface_t *surface;
	srapi_cmd_buffer_t *cmd;
	libg_style_t style;
	libg_font_state_t font, monospace_font;
	int monospace_active;
	uint8_t *pixels;
	uint32_t width;
	uint32_t height;
	uint32_t pitch;
	int32_t mouse_x;
	int32_t mouse_y;
	int32_t raw_mouse_x;
	int32_t raw_mouse_y;
	int32_t mouse_press_x, mouse_press_y;
	uint32_t mouse_buttons;
	int mouse_pressed;
	int mouse_released;
	int have_raw_mouse;
	uint32_t hot_id;
	uint32_t active_id;
	uint32_t focus_id;
	char text_input[LIBG_TEXT_INPUT_MAX];
	uint32_t text_count;
	uint32_t backspace_count;
	int submit_pressed;
	uint32_t key_pressed;
	uint32_t key_mods;
	int32_t wheel_y;

	int32_t drag_grab;
	int32_t dirty_x1, dirty_y1, dirty_x2, dirty_y2;
	int dirty_valid;
	/*
	 * The region that has to be repainted this frame: what the last frame
	 * changed, plus anything the application invalidated since.  It is the
	 * whole basis of partial repainting, because a pixel that did not change
	 * since the last present is still correct in the target and does not
	 * need to be drawn again.
	 */
	int32_t invalid_x1, invalid_y1, invalid_x2, invalid_y2;
	int invalid_valid;
	int32_t clip_x0, clip_y0, clip_x1, clip_y1;
	int clip_valid;
	libg_theme_t theme;
	/*
	 * Bumped whenever the theme or the font changes, because both decide
	 * what an element looks like.  It is part of every element's paint key,
	 * so a style change repaints the tree without any element having been
	 * touched.
	 */
	uint32_t theme_generation;
	int host_layout_dirty;
	libg_control_memo_t control_memo[LIBG_CONTROL_MEMO];
	libg_elem_t *host_root;
	libg_elem_t *host_hot;
	libg_elem_t *host_active;
	libg_elem_t *host_focus;
};

#define LIBG_ELEM_NAME_MAX 32
#define LIBG_ELEM_TEXT_MAX 4096
#define LIBG_GRID_MAX 16
#define LIBG_PROP_TEXT 0
#define LIBG_PROP_ENABLED 1
#define LIBG_PROP_VISIBLE 2
#define LIBG_PROP_CHECKED 3
#define LIBG_PROP_VALUE 4
#define LIBG_PROP_SELECTED 5
#define LIBG_PROP_ITEMS 6
#define LIBG_PROP_SOURCE 7
#define LIBG_PROP_COUNT 8
#define LIBG_EVENT_CLICK 0
#define LIBG_EVENT_CHANGE 1
#define LIBG_EVENT_SUBMIT 2
#define LIBG_EVENT_COUNT 3

typedef struct libg_expr {
	const libg_binding_t *binding;
	char name[64];
	int negate;
} libg_expr_t;

struct libg_elem {
	libg_context_t *ctx;
	libg_elem_t *parent;
	libg_elem_t *first;
	libg_elem_t *last;
	libg_elem_t *next;
	libg_elem_t *prev;
	char name[LIBG_ELEM_NAME_MAX];
	char *text;
	size_t text_capacity;
	size_t max_length;
	size_t caret;
	size_t anchor;
	int32_t text_scroll;
	int readonly;
	char placeholder[128];
	libg_image_t *image;
	char *source;
	int tone;
	int kind;
	int visible;
	int enabled;
	int state;
	int style;
	int orient;
	int halign;
	int valign;
	int dock;
	int checked;
	int selected;
	int item_count;
	int ncol;
	int nrow;
	int col;
	int row;
	libg_thickness_t margin;
	libg_thickness_t padding;
	int32_t req_w;
	int32_t req_h;
	int32_t min_w;
	int32_t min_h;
	int32_t desired_w;
	int32_t desired_h;
	libg_rect_t arranged;
	int32_t spacing;
	int32_t value;
	int32_t vmin;
	int32_t vmax;
	int32_t scroll;
	int32_t content_h;
	int32_t row_height;
	int32_t tab_width;
	libg_rect_t viewport;
	libg_rect_t thumb;
	int32_t col_sizes[LIBG_GRID_MAX];
	int32_t row_sizes[LIBG_GRID_MAX];
	libg_expr_t properties[LIBG_PROP_COUNT];
	char action_names[LIBG_EVENT_COUNT][64];
	libg_click_fn handlers[LIBG_EVENT_COUNT];
	void *handler_data[LIBG_EVENT_COUNT];
	uint64_t model_revision;
	const libg_list_model_t *list_model;
	/*
	 * Visual state observed by the retained renderer.  A change contributes
	 * this element's bounds to the damage; painting then restores every
	 * visible layer that intersects it, through transparent containers too.
	 */
	uint32_t paint_key;
	int painted;
	libg_click_fn onclick;
	void *userdata;
	libg_paint_fn onpaint;
	void *paint_userdata;
	libg_list_row_t *items;
	libg_list_drag_t *list_drag;
};

#define LIBG_DRAG_NONE (-1)

int
libg_list_animate_tree(libg_elem_t *elem, uint64_t now);
int
libg_list_row_at(const libg_elem_t *elem, int32_t y);
void
libg_list_drag_press(libg_context_t *ctx, libg_elem_t *elem);
void
libg_list_drag_input(libg_context_t *ctx, libg_elem_t *elem);
void
libg_list_drag_release(libg_context_t *ctx, libg_elem_t *elem);

void
libg_mark_dirty(libg_context_t *ctx, int32_t x, int32_t y, int32_t w,
		int32_t h);
uint32_t
libg_control_key(uint32_t id, libg_rect_t rect, uint32_t material);
int
libg_control_changed(libg_context_t *ctx, uint32_t id, uint32_t key);
uint32_t
libg_blend(uint32_t dst, uint32_t src);
int32_t
libg_clamp_i32(int32_t value, int32_t min, int32_t max);
int
libg_rect_contains(libg_rect_t rect, int32_t x, int32_t y);

libg_cache_entry_t *
libg_cache_glyph(libg_context_t *ctx, uint32_t cp, uint32_t size_ff);
void
libg_put_pixel(libg_context_t *ctx, int32_t x, int32_t y, uint32_t color);
void
libg_style_from_theme(const libg_theme_t *theme, libg_style_t *out);
void
libg_theme_from_style(const libg_style_t *style, libg_theme_t *out);
void
libg_elem_measure(libg_elem_t *elem, int32_t avail_w, int32_t avail_h);
void
libg_elem_arrange(libg_elem_t *elem, libg_rect_t slot);
void
libg_elem_paint(libg_elem_t *elem);
void
libg_elem_scan(libg_elem_t *elem);
libg_elem_t *
libg_elem_hit(libg_elem_t *elem, int32_t x, int32_t y);
void
libg_elem_clear_state(libg_elem_t *elem);
int32_t
libg_elem_text_px(const libg_elem_t *elem);
void
libg_elem_layout_dirty(libg_elem_t *elem);
int
libg_elem_available(const libg_elem_t *elem);
void
libg_elem_forget(libg_elem_t *elem);
void
libg_elem_event(libg_elem_t *elem, int event);
void
libg_elem_input(libg_context_t *ctx);
void
libg_elem_binding_write(libg_elem_t *elem, int prop);
libg_rect_t
libg_elem_content(const libg_elem_t *elem);
void
libg_elem_scroll_geometry(libg_elem_t *elem);
int32_t
libg_elem_scroll_limit(const libg_elem_t *elem);
int
libg_tabs_hit(const libg_elem_t *elem, int32_t x, int32_t y);

#endif
