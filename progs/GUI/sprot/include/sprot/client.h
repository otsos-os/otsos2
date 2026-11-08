/* !DEFINES!
$define %func sprot_inhibit_shortcuts as function with args sprot_surface_t *,
	int
$define %type sprot_connection_t as Sprot session and local surface registry
$define %type sprot_surface_t as surface identity, state and shared buffer
$define %type sprot_event_kind_t as decoded event kinds with stable public
	numbers
$define %type sprot_event_t as event kind, target, serial and decoded payload
$define %func sprot_connect as function with args const char *
$define %func sprot_disconnect as procedure with args sprot_connection_t *
$define %func sprot_connection_endpoint as function with args const
	sprot_connection_t *
$define %func sprot_display_width as function with args const sprot_connection_t
	*
$define %func sprot_display_height as function with args const
	sprot_connection_t *
$define %func sprot_last_error as function with args void
$define %func sprot_create_surface as function with args sprot_connection_t *,
	uint32_t, uint32_t
$define %func sprot_destroy_surface as procedure with args sprot_surface_t *
$define %func sprot_surface_pixels as function with args sprot_surface_t *
$define %func sprot_surface_width as function with args const sprot_surface_t *
$define %func sprot_surface_height as function with args const sprot_surface_t *
$define %func sprot_surface_stride as function with args const sprot_surface_t *
$define %func sprot_surface_id as function with args const sprot_surface_t *
$define %func sprot_surface_connection as function with args const
	sprot_surface_t *
$define %func sprot_surface_client_handle as function with args const
	sprot_surface_t *
$define %func sprot_surface_state as function with args const sprot_surface_t *
$define %func sprot_surface_alive as function with args const sprot_surface_t *
$define %func sprot_surface_visible as function with args const sprot_surface_t
	*
$define %func sprot_window_options_init as procedure with args
	sprot_window_options_t *
$define %func sprot_set_window_options as function with args sprot_surface_t *,
	const sprot_window_options_t *
$define %func sprot_activate_surface as function with args sprot_surface_t *
$define %func sprot_commit as function with args sprot_surface_t *
$define %func sprot_resize_surface as function with args sprot_surface_t *,
	uint32_t, uint32_t
$define %func sprot_attach_handle as function with args sprot_surface_t *, int,
	uint32_t, uint32_t, uint32_t, uint32_t, uint32_t
$define %func sprot_damage as function with args sprot_surface_t *, int32_t,
	int32_t, uint32_t, uint32_t
$define %func sprot_request_frame as function with args sprot_surface_t *
$define %func sprot_request_frame_serial as function with args sprot_surface_t
	*, uint32_t *
$define %func sprot_set_title as function with args sprot_surface_t *, const
	char *
$define %func sprot_set_role as function with args sprot_surface_t *, uint32_t,
	uint32_t, int32_t, int32_t
$define %func sprot_set_visible as function with args sprot_surface_t *, int
$define %func sprot_set_fullscreen as function with args sprot_surface_t *, int
$define %func sprot_set_cursor as function with args sprot_surface_t *, uint32_t
$define %func sprot_keymap_snapshot as function with args sprot_connection_t *,
	sprot_keymap_t *
$define %func sprot_set_cursor_image as function with args sprot_surface_t *,
	int, uint32_t, uint32_t, uint32_t, uint32_t, int32_t, int32_t, uint32_t
$define %func sprot_shell_subscribe as function with args sprot_connection_t *
$define %func sprot_shell_action as function with args sprot_connection_t *,
	uint32_t, uint32_t
$define %func sprot_poll_event as function with args sprot_connection_t *,
	sprot_event_t *, int
$define %func sprot_ping as function with args sprot_connection_t *, uint32_t
*/
/* !SPACE!
$space %export sprot_inhibit_shortcuts
$space %export sprot_connect
$space %export sprot_disconnect
$space %export sprot_connection_endpoint
$space %export sprot_display_width
$space %export sprot_display_height
$space %export sprot_last_error
$space %export sprot_create_surface
$space %export sprot_destroy_surface
$space %export sprot_surface_pixels
$space %export sprot_surface_width
$space %export sprot_surface_height
$space %export sprot_surface_stride
$space %export sprot_surface_id
$space %export sprot_surface_connection
$space %export sprot_surface_client_handle
$space %export sprot_surface_state
$space %export sprot_surface_alive
$space %export sprot_surface_visible
$space %export sprot_window_options_init
$space %export sprot_set_window_options
$space %export sprot_activate_surface
$space %export sprot_commit
$space %export sprot_resize_surface
$space %export sprot_attach_handle
$space %export sprot_damage
$space %export sprot_request_frame
$space %export sprot_request_frame_serial
$space %export sprot_set_title
$space %export sprot_set_role
$space %export sprot_set_visible
$space %export sprot_set_fullscreen
$space %export sprot_set_cursor
$space %export sprot_keymap_snapshot
$space %export sprot_set_cursor_image
$space %export sprot_shell_subscribe
$space %export sprot_shell_action
$space %export sprot_poll_event
$space %export sprot_ping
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

#ifndef ONETOOL_LIBS_GUI_SPROT_CLIENT_H
#define ONETOOL_LIBS_GUI_SPROT_CLIENT_H

#include <sprot/sprot.h>

#include <stdint.h>

typedef struct sprot_connection sprot_connection_t;
typedef struct sprot_surface sprot_surface_t;

typedef enum {
	SPROT_EVENT_NONE = 0,
	SPROT_EVENT_WELCOME,
	SPROT_EVENT_SURFACE_CREATED,
	SPROT_EVENT_SURFACE_CONFIGURE,
	SPROT_EVENT_SURFACE_CLOSE,
	SPROT_EVENT_SURFACE_FRAME,
	SPROT_EVENT_POINTER_MOTION,
	SPROT_EVENT_POINTER_BUTTON,
	SPROT_EVENT_POINTER_ENTER,
	SPROT_EVENT_POINTER_LEAVE,
	SPROT_EVENT_POINTER_AXIS,
	SPROT_EVENT_KEY,
	SPROT_EVENT_SHELL_WINDOW,
	SPROT_EVENT_SHELL_REMOVE,
	SPROT_EVENT_SHELL_WORKAREA,
	SPROT_EVENT_PONG,
	SPROT_EVENT_ERROR,
	SPROT_EVENT_DISCONNECT,
	SPROT_EVENT_SURFACE_FOCUS,
	SPROT_EVENT_SURFACE_DESTROYED,
	SPROT_EVENT_SHELL_SYNC,
	SPROT_EVENT_TEXT,
} sprot_event_kind_t;

typedef struct {
	sprot_event_kind_t kind;
	uint32_t serial;
	uint32_t object_id;
	union {
		sprot_body_welcome_t welcome;
		sprot_body_surface_created_t surface_created;
		sprot_body_configure_t configure;
		sprot_body_frame_t frame;
		sprot_body_surface_focus_t focus;
		sprot_body_pointer_motion_t pointer_motion;
		sprot_body_pointer_button_t pointer_button;
		sprot_body_pointer_axis_t pointer_axis;
		sprot_body_key_t key;
		sprot_body_text_t text;
		sprot_body_shell_window_t shell_window;
		sprot_body_shell_workarea_t shell_workarea;
		sprot_body_shell_sync_t shell_sync;
		struct {
			uint32_t code;
			char message[128];
		} error;
	} u;
} sprot_event_t;

sprot_connection_t *
sprot_connect(const char *service_name);
void
sprot_disconnect(sprot_connection_t *conn);
int
sprot_connection_endpoint(const sprot_connection_t *conn);
uint32_t
sprot_display_width(const sprot_connection_t *conn);
uint32_t
sprot_display_height(const sprot_connection_t *conn);
const char *
sprot_last_error(void);

sprot_surface_t *
sprot_create_surface(sprot_connection_t *conn, uint32_t width, uint32_t height);
void
sprot_destroy_surface(sprot_surface_t *surface);
uint32_t *
sprot_surface_pixels(sprot_surface_t *surface);
uint32_t
sprot_surface_width(const sprot_surface_t *surface);
uint32_t
sprot_surface_height(const sprot_surface_t *surface);
uint32_t
sprot_surface_stride(const sprot_surface_t *surface);
uint32_t
sprot_surface_id(const sprot_surface_t *surface);
sprot_connection_t *
sprot_surface_connection(const sprot_surface_t *surface);
uint32_t
sprot_surface_client_handle(const sprot_surface_t *surface);
uint32_t
sprot_surface_state(const sprot_surface_t *surface);
int
sprot_surface_alive(const sprot_surface_t *surface);
/* Desired visibility after the last successful set; independent of minimize. */
int
sprot_surface_visible(const sprot_surface_t *surface);
void
sprot_window_options_init(sprot_window_options_t *options);
int
sprot_set_window_options(
    sprot_surface_t *surface, const sprot_window_options_t *options);
int
sprot_activate_surface(sprot_surface_t *surface);
int
sprot_commit(sprot_surface_t *surface);
/*
 * May replace the pixel mapping even at unchanged dimensions when trimming
 * resize headroom. Refresh borrowed pixel pointers after every successful call.
 */
int
sprot_resize_surface(sprot_surface_t *surface, uint32_t width, uint32_t height);
int
sprot_attach_handle(sprot_surface_t *surface, int handle, uint32_t width,
    uint32_t height, uint32_t stride, uint32_t buffer_size, uint32_t format);
int
sprot_damage(
    sprot_surface_t *surface, int32_t x, int32_t y, uint32_t w, uint32_t h);
int
sprot_request_frame(sprot_surface_t *surface);
int
sprot_request_frame_serial(sprot_surface_t *surface, uint32_t *serial);
int
sprot_set_title(sprot_surface_t *surface, const char *title);
int
sprot_set_role(sprot_surface_t *surface, uint32_t role, uint32_t parent_id,
    int32_t x, int32_t y);
int
sprot_set_visible(sprot_surface_t *surface, int visible);
/* Effective only while this surface receives keyboard input. */
int
sprot_inhibit_shortcuts(sprot_surface_t *surface, int inhibited);
int
sprot_set_fullscreen(sprot_surface_t *surface, int fullscreen);
int
sprot_set_cursor(sprot_surface_t *surface, uint32_t cursor_type);
/* Destination is unchanged if the selected keymap changes during the read. */
int
sprot_keymap_snapshot(sprot_connection_t *connection, sprot_keymap_t *map);
int
sprot_set_cursor_image(sprot_surface_t *surface, int handle, uint32_t width,
    uint32_t height, uint32_t stride, uint32_t buffer_size, int32_t hotspot_x,
    int32_t hotspot_y, uint32_t visible);
int
sprot_shell_subscribe(sprot_connection_t *conn);
int
sprot_shell_action(
    sprot_connection_t *conn, uint32_t action, uint32_t target_id);

int
sprot_poll_event(
    sprot_connection_t *conn, sprot_event_t *out_event, int timeout_ms);
int
sprot_ping(sprot_connection_t *conn, uint32_t serial);

#endif
