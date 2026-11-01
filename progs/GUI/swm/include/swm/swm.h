/* !DEFINES!
$define %type swm_state_t as display, clients, windows, focus, input and shell
	snapshots
$define %type swm_client_t as authenticated session and dynamic surface
	lifecycle queues
$define %type swm_surface_t as buffer, geometry, ownership, modality and
	delivery state
$define %type swm_output_t as display backend state
$define %type swm_buffer_t as mapped shared buffer and compositor pixel copy
$define %type swm_interact_t as move and resize capture mode
$define %type swm_rect_t as signed screen rectangle
$define %type swm_damage_t as bounded list of screen damage rectangles
$define %type swm_stats_t as composition and display publication counters
$define %type swm_paint_record_t as last painted content and chrome state
$define %func swm_autostart as procedure with args struct swm_state *
*/
/* !SPACE!
$space %export swm_autostart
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

#ifndef ONETOOL_LIBS_GUI_SWM_INTERNAL_H
#define ONETOOL_LIBS_GUI_SWM_INTERNAL_H

#include <srapi.h>
#include <sprot/sprot.h>

#include <stddef.h>
#include <stdint.h>

struct swm_state;
/* Called once, after the compositor has published the Sprot service. */
void
swm_autostart(struct swm_state *swm);

#define SWM_CLIENT_CHUNK 8
#define SWM_SURFACE_CHUNK 32
#define SWM_MAX_TREE_DEPTH 64
#define SWM_MAX_CLIENT_SURFACES 4096
#define SWM_TITLEBAR_H 22
#define SWM_BORDER 2
#define SWM_BTN_SIZE 14

/*
 * Damage is a list of rectangles, not one box, because the things that change
 * together are rarely adjacent: two icon cells across the desktop from each
 * other, or a panel and a window, would otherwise be recomposited with the
 * whole span between them.  The list is short and bounded; when it fills up the
 * two rectangles that cost least to fuse are fused, so the amount of extra
 * pixels is never more than a bound the caller can reason about.
 */
#define SWM_DAMAGE_RECT_MAX 16

/*
 * Publish the completed frame once. Composition still uses separate damage
 * rectangles; only the region submitted to scanout is fused into one box.
 */
#define SWM_PRESENT_RECT_MAX 1
#define SWM_DAMAGE_FUSE_PIXELS 32768

typedef struct swm_client swm_client_t;
typedef struct swm_output swm_output_t;
typedef struct swm_buffer swm_buffer_t;
typedef struct swm_keyboard swm_keyboard_t;

typedef enum swm_interact {
	SWM_INTERACT_NONE = 0,
	SWM_INTERACT_MOVE = 1,
	SWM_INTERACT_RESIZE = 2
} swm_interact_t;
typedef struct swm_rect {
	int32_t x;
	int32_t y;
	int32_t w;
	int32_t h;
} swm_rect_t;

typedef struct swm_damage {
	swm_rect_t rect[SWM_DAMAGE_RECT_MAX];
	size_t count;
} swm_damage_t;

typedef struct swm_stats {
	uint64_t primary_commits;
	uint64_t primary_frames;
	uint64_t primary_pixels;
	uint64_t cursor_commits;
	uint64_t cursor_moves;
	uint64_t composite_count;
	uint64_t composite_pixels;
	uint64_t composite_rects;
	uint64_t composite_us;
	uint32_t report_ms;
	uint64_t report_primary_commits;
	uint64_t report_primary_frames;
	uint64_t report_cursor_commits;
} swm_stats_t;

typedef struct swm_paint_record {
	swm_rect_t outer;
	const void *pixels;
	uint32_t content_serial;
	uint32_t title_hash;
	int painted;
	int focused;
	int has_chrome;
} swm_paint_record_t;

typedef struct swm_surface {
	sprot_window_options_t window;
	uint64_t modal_order;
	uint32_t focus_state;
	int mapped, close_pending;
	sprot_body_configure_t configure;
	int configure_pending;
	uint32_t geometry_width, geometry_height;
	swm_client_t *owner;
	swm_buffer_t *buffer;
	swm_buffer_t *pending_buffer;
	size_t buffer_size;

	swm_paint_record_t paint;
	uint32_t id;
	uint32_t client_handle;
	uint32_t width;
	uint32_t height;
	uint32_t stride;
	uint32_t role;
	uint32_t parent_id;
	uint32_t saved_width;
	uint32_t saved_height;
	int32_t rel_x;
	int32_t rel_y;
	int32_t pos_x;
	int32_t pos_y;
	int32_t saved_pos_x;
	int32_t saved_pos_y;
	int in_use;
	int buffer_has_alpha;
	int has_pending;
	int committed;
	int visible;
	int minimized;
	int maximized;
	int fullscreen;
	int shortcuts_inhibited;
	int wants_frame;
	uint32_t frame_serial;
	uint64_t z;
	swm_rect_t damage;
	swm_rect_t pending_damage;
	int damage_valid;
	int pending_damage_valid, pending_damage_full;
	uint32_t content_serial;
	char title[128];
} swm_surface_t;

struct swm_client {
	char app_id[SPROT_MAX_APP_ID + 1];
	swm_surface_t **surfaces;
	size_t surface_capacity;
	uint32_t *destroyed_ids;
	size_t destroyed_count, destroyed_capacity;
	uint32_t version_minor;
	uint64_t peer;
	uint32_t pid;
	uint32_t uid;
	uint32_t gid;
	int in_use;
	int has_hello, welcome_pending;
	int has_cred;
	int is_shell;
	int surface_count;
};

typedef struct swm_state {
	swm_keyboard_t *keyboard;
	swm_surface_t *focused_surface;
	swm_surface_t *keyboard_popup;
	uint64_t next_modal_order;
	sprot_body_shell_window_t *shell_snapshot;
	size_t shell_snapshot_count, shell_snapshot_cursor;
	uint64_t shell_generation;
	int shell_snapshot_active;
	swm_output_t *output;
	swm_buffer_t *cursor_buffer;
	swm_surface_t *grab_surface;
	swm_surface_t *button_grab_surface;
	swm_surface_t *chrome_surface;
	swm_surface_t *hovered_surface;
	swm_client_t *shell_client;
	swm_surface_t *shell_surface;
	uint64_t frame_count;
	uint32_t display_w;
	uint32_t display_h;
	uint32_t current_cursor;
	uint32_t modifiers;
	uint32_t mouse_buttons;
	uint32_t chrome_button;
	uint32_t next_surface_id;
	int32_t mouse_x;
	int32_t mouse_y;
	int32_t input_raw_x;
	int32_t input_raw_y;
	int32_t cursor_hotspot_x;
	int32_t cursor_hotspot_y;
	int32_t grab_offset_x;
	int32_t grab_offset_y;
	int32_t resize_mouse_x, resize_mouse_y;
	swm_rect_t resize_rect;
	uint32_t resize_edges;
	int32_t next_cascade_x;
	int32_t next_cascade_y;
	int ipc;
	int kq;
	int de_pid;
	int de_handle;
	int de_restarts;
	int cursor_visible;
	int input_have_raw;
	int mouse_left_down;
	int interaction;
	int should_quit;
	uint64_t next_z;
	int shell_dirty;
	swm_damage_t damage;
	swm_rect_t cursor_prev;
	int cursor_prev_valid;
	uint32_t *cursor_staging;
	uint32_t cursor_generation;
	uint32_t cursor_key;
	int cursor_key_valid;
	int cursor_force_upload;
	int cursor_hw_ok;
	int cursor_plane_on;
	int32_t cursor_plane_x;
	int32_t cursor_plane_y;
	uint64_t cursor_plane_commits;
	swm_stats_t stats;
	swm_client_t **clients;
	size_t client_count;
	size_t client_capacity;
	swm_surface_t **surfaces;
	size_t surface_count;
	size_t surface_capacity;
	swm_surface_t **z_order;
	size_t z_capacity;
} swm_state_t;

#endif
