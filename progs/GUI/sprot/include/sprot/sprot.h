/* !DEFINES!
$define %type sprot_header_t as message type, length, object and correlation
	serial
$define %type sprot_msg_type_t as Sprot request and event numbers
$define %type sprot_body_hello_t as client protocol version
$define %type sprot_body_welcome_t as display geometry and server protocol
	version
$define %type sprot_body_surface_create_t as buffer dimensions and local
	creation handle
$define %type sprot_body_surface_created_t as assigned surface ID and local
	handle
$define %type sprot_body_surface_attach_t as shared buffer geometry and pixel
	format
$define %type sprot_body_surface_damage_t as changed content rectangle
$define %type sprot_body_pointer_motion_t as absolute coordinates within a
	surface
$define %type sprot_body_pointer_button_t as button mask and transition
$define %type sprot_body_pointer_axis_t as horizontal and vertical wheel deltas
$define %type sprot_body_key_t as scan code, transition and modifiers
$define %type sprot_body_text_t as committed UTF-8 text for a focused surface
$define %type sprot_body_error_t as error code and following text length
$define %type sprot_body_set_title_t as following window title length
$define %type sprot_body_surface_set_role_t as surface role and positioned
	parent
$define %type sprot_window_options_t as owner, modality, size limits and
	application ID
$define %type sprot_body_surface_cancel_t as local handle of a pending creation
$define %type sprot_body_surface_focus_t as activation, blocking and modifier
	state
$define %type sprot_body_surface_set_visible_t as desired surface visibility
$define %type sprot_body_shortcuts_t as focused surface shortcut inhibition
$define %type sprot_body_surface_set_fullscreen_t as desired fullscreen state
$define %type sprot_body_set_cursor_t as standard cursor selection
$define %type sprot_body_set_cursor_image_t as custom cursor buffer and hotspot
$define %type sprot_body_shell_subscribe_t as shell subscription flags
$define %type sprot_body_shell_action_t as shell operation and target window ID
$define %type sprot_body_shell_window_t as window identity, state and
	authenticated process
$define %type sprot_body_shell_workarea_t as desktop area excluding the panel
$define %type sprot_body_shell_sync_t as window snapshot generation and
	completion
$define %type sprot_body_configure_t as requested content geometry and window
	state
$define %type sprot_body_frame_t as published frame time and request serial
$define %type sprot_keymap_t as native Unicode keyboard snapshot
$define %type sprot_keymap_query_t as generation-checked physical key range
$define %type sprot_keymap_reply_t as one bounded keyboard snapshot range
$define %func sprot_call_keymap as function with args int,
	const sprot_header_t *, const sprot_keymap_query_t *, sprot_keymap_reply_t *
$define %func sprot_send_message as function with args int, const sprot_header_t
	*, const void *, size_t, int
$define %func sprot_call_message as function with args int, const sprot_header_t
	*, const void *, size_t, int
$define %func sprot_call_surface_create as function with args int, const
	sprot_header_t *, const sprot_body_surface_create_t *, uint32_t *
$define %func sprot_recv_message as function with args int, sprot_header_t *,
	void *, size_t, int *
$define %func sprot_send_message_to as function with args int, uint64_t, const
	sprot_header_t *, const void *, size_t, int
$define %func sprot_recv_message_from as function with args int, uint64_t *,
	sprot_header_t *, void *, size_t, int *, uint32_t
$define %func sprot_recv_message_from_cred as function with args int, uint64_t
	*, struct api_ipc_cred *, sprot_header_t *, void *, size_t, int *, uint32_t
$define %func sprot_recv_request as function with args int, uint64_t *, uint64_t
	*, struct api_ipc_cred *, sprot_header_t *, void *, size_t, int *, uint32_t
$define %func sprot_msg_type_name as function with args uint16_t
*/
/* !SPACE!
$space %export sprot_send_message
$space %export sprot_call_message
$space %export sprot_call_surface_create
$space %export sprot_call_keymap
$space %export sprot_recv_message
$space %export sprot_send_message_to
$space %export sprot_recv_message_from
$space %export sprot_recv_message_from_cred
$space %export sprot_recv_request
$space %export sprot_msg_type_name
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

#ifndef ONETOOL_LIBS_GUI_SPROT_H
#define ONETOOL_LIBS_GUI_SPROT_H

#include <stddef.h>
#include <stdint.h>

struct api_ipc_cred;

#define SPROT_VERSION_MAJOR 0
#define SPROT_VERSION_MINOR 10
#define SPROT_DEFAULT_SERVICE "system.gui.swm"
#define SPROT_MAX_MESSAGE 1024
#define SPROT_PIXEL_FORMAT_BGRA8888 0u
#define SPROT_MAX_TITLE 127
#define SPROT_MAX_APP_ID 63
#define SPROT_TEXT_MAX 32

typedef struct {
	uint16_t type;
	uint16_t flags;
	uint32_t length;
	uint32_t object_id;
	uint32_t serial;
} sprot_header_t;

#define SPROT_FLAG_HAS_HANDLE (1u << 0)
#define SPROT_FLAG_HAS_FD SPROT_FLAG_HAS_HANDLE

typedef enum {
	SPROT_REQ_HELLO = 0x0001,
	SPROT_REQ_SURFACE_CREATE = 0x0010,
	SPROT_REQ_SURFACE_ATTACH = 0x0011,
	SPROT_REQ_SURFACE_DAMAGE = 0x0012,
	SPROT_REQ_SURFACE_COMMIT = 0x0013,
	SPROT_REQ_SURFACE_DESTROY = 0x0014,
	SPROT_REQ_SURFACE_FRAME = 0x0015,
	SPROT_REQ_SURFACE_SET_TITLE = 0x0016,
	SPROT_REQ_SURFACE_SET_ROLE = 0x0017,
	SPROT_REQ_SURFACE_SET_VISIBLE = 0x001A,
	SPROT_REQ_SURFACE_SET_FULLSCREEN = 0x001B,
	SPROT_REQ_SURFACE_SET_WINDOW = 0x001C,
	SPROT_REQ_SURFACE_ACTIVATE = 0x001D,
	SPROT_REQ_SURFACE_CANCEL = 0x001E,
	SPROT_REQ_SURFACE_CREATE_SYNC = 0x001F,
	SPROT_REQ_SET_CURSOR = 0x0018,
	SPROT_REQ_SET_CURSOR_IMAGE = 0x0019,
	SPROT_REQ_SHELL_SUBSCRIBE = 0x0020,
	SPROT_REQ_SHELL_ACTION = 0x0021,
	SPROT_REQ_SURFACE_INHIBIT_SHORTCUTS = 0x0022,
	SPROT_REQ_KEYMAP_QUERY = 0x0023,
	SPROT_REQ_PING = 0x0080,

	SPROT_EVT_WELCOME = 0x4001,
	SPROT_EVT_SURFACE_CREATED = 0x4010,
	SPROT_EVT_SURFACE_CONFIGURE = 0x4011,
	SPROT_EVT_SURFACE_CLOSE = 0x4012,
	SPROT_EVT_SURFACE_FRAME = 0x4013,
	SPROT_EVT_SURFACE_FOCUS = 0x4014,
	SPROT_EVT_SURFACE_DESTROYED = 0x4015,
	SPROT_EVT_POINTER_MOTION = 0x4020,
	SPROT_EVT_POINTER_BUTTON = 0x4021,
	SPROT_EVT_KEY = 0x4022,
	SPROT_EVT_POINTER_ENTER = 0x4023,
	SPROT_EVT_POINTER_LEAVE = 0x4024,
	SPROT_EVT_POINTER_AXIS = 0x4025,
	SPROT_EVT_TEXT = 0x4026,
	SPROT_EVT_SHELL_WINDOW = 0x4030,
	SPROT_EVT_SHELL_REMOVE = 0x4031,
	SPROT_EVT_SHELL_WORKAREA = 0x4032,
	SPROT_EVT_SHELL_SYNC = 0x4033,
	SPROT_EVT_PONG = 0x4080,
	SPROT_EVT_ERROR = 0x40FF,
} sprot_msg_type_t;

#define SPROT_KEYMAP_KEYS 256u
#define SPROT_KEYMAP_LEVELS 4u
#define SPROT_KEYMAP_CHUNK 16u

typedef struct {
	uint64_t generation;
	uint32_t symbols[SPROT_KEYMAP_KEYS][SPROT_KEYMAP_LEVELS];
	uint8_t flags[SPROT_KEYMAP_KEYS];
	char id[32], name[96];
} sprot_keymap_t;

typedef struct {
	uint64_t generation;
	uint32_t first, count;
} sprot_keymap_query_t;

typedef struct {
	int32_t status;
	uint32_t first, count, reserved;
	uint64_t generation;
	uint32_t symbols[SPROT_KEYMAP_CHUNK][SPROT_KEYMAP_LEVELS];
	uint8_t flags[SPROT_KEYMAP_CHUNK];
	char id[32], name[96];
} sprot_keymap_reply_t;

typedef struct {
	uint32_t version_major;
	uint32_t version_minor;
} sprot_body_hello_t;

typedef struct {
	uint32_t display_width;
	uint32_t display_height;
	uint32_t version_major;
	uint32_t version_minor;
} sprot_body_welcome_t;

typedef struct {
	uint32_t width;
	uint32_t height;
	uint32_t format;
	uint32_t client_handle;
} sprot_body_surface_create_t;

typedef struct {
	uint32_t surface_id;
	uint32_t client_handle;
} sprot_body_surface_created_t;

typedef struct {
	uint32_t width;
	uint32_t height;
	uint32_t stride;
	uint32_t buffer_size;
	uint32_t format;
} sprot_body_surface_attach_t;

typedef struct {
	int32_t x;
	int32_t y;
	uint32_t width;
	uint32_t height;
} sprot_body_surface_damage_t;

typedef struct {
	int32_t x;
	int32_t y;
} sprot_body_pointer_motion_t;

typedef struct {
	uint32_t button;
	uint32_t state;
} sprot_body_pointer_button_t;

typedef struct {
	int32_t dx;
	int32_t dy;
} sprot_body_pointer_axis_t;

typedef struct {
	uint32_t scancode;
	uint32_t state;
	uint32_t modifiers;
} sprot_body_key_t;

/* Key events carry physical usages; printable input arrives only as text. */
typedef struct {
	uint32_t length;
	char utf8[SPROT_TEXT_MAX + 1];
} sprot_body_text_t;

typedef struct {
	uint32_t code;
	uint32_t length;
} sprot_body_error_t;

typedef struct {
	uint32_t length;
} sprot_body_set_title_t;

typedef struct {
	uint32_t role;
	uint32_t parent_id;
	int32_t x;
	int32_t y;
} sprot_body_surface_set_role_t;

/* Ownership applies to toplevel windows; parent_id positions child surfaces. */
typedef struct sprot_window_options {
	uint32_t owner_id;
	uint32_t flags;
	uint32_t min_width, min_height;
	uint32_t max_width, max_height;
	char app_id[SPROT_MAX_APP_ID + 1];
} sprot_window_options_t;

typedef struct {
	uint32_t client_handle;
} sprot_body_surface_cancel_t;

typedef struct {
	uint32_t state;
	uint32_t modifiers;
} sprot_body_surface_focus_t;

typedef struct {
	uint32_t visible;
} sprot_body_surface_set_visible_t;

typedef struct {
	uint32_t inhibited;
} sprot_body_shortcuts_t;

typedef struct {
	uint32_t fullscreen;
} sprot_body_surface_set_fullscreen_t;

typedef struct {
	uint32_t cursor_type;
} sprot_body_set_cursor_t;

typedef struct {
	uint32_t width;
	uint32_t height;
	uint32_t stride;
	uint32_t buffer_size;
	int32_t hotspot_x;
	int32_t hotspot_y;
	uint32_t visible;
	uint32_t format;
} sprot_body_set_cursor_image_t;

typedef struct {
	uint32_t flags;
} sprot_body_shell_subscribe_t;

typedef struct {
	uint32_t action;
	uint32_t target_id;
} sprot_body_shell_action_t;

typedef struct {
	uint32_t id;
	uint32_t state;
	int32_t x;
	int32_t y;
	uint32_t width;
	uint32_t height;
	char title[64];
	uint32_t pid;
	uint32_t owner_id;
	uint32_t flags;
	char app_id[SPROT_MAX_APP_ID + 1];
} sprot_body_shell_window_t;

typedef struct {
	int32_t x;
	int32_t y;
	uint32_t width;
	uint32_t height;
} sprot_body_shell_workarea_t;

typedef struct {
	uint64_t generation;
	uint32_t complete;
	uint32_t reserved;
} sprot_body_shell_sync_t;

typedef struct {
	uint32_t width;
	uint32_t height;
	uint32_t state;
	uint32_t serial;
} sprot_body_configure_t;

typedef struct {
	uint32_t time_ms;
	uint32_t serial;
} sprot_body_frame_t;

#define SPROT_BUTTON_STATE_RELEASED 0u
#define SPROT_BUTTON_STATE_PRESSED 1u

#define SPROT_KEY_STATE_RELEASED 0u
#define SPROT_KEY_STATE_PRESSED 1u

#define SPROT_SURFACE_ROLE_TOPLEVEL 0u
#define SPROT_SURFACE_ROLE_POPUP 1u
#define SPROT_SURFACE_ROLE_SUBSURFACE 2u
#define SPROT_SURFACE_ROLE_PANEL 3u
#define SPROT_SURFACE_ROLE_DESKTOP 4u

#define SPROT_WINDOW_MODAL (1u << 0)
#define SPROT_WINDOW_DIALOG (1u << 1)
#define SPROT_WINDOW_CENTER_OWNER (1u << 2)
#define SPROT_WINDOW_FLAGS                                                     \
	(SPROT_WINDOW_MODAL | SPROT_WINDOW_DIALOG | SPROT_WINDOW_CENTER_OWNER)

#define SPROT_SHELL_ACTION_FOCUS 1u
#define SPROT_SHELL_ACTION_MINIMIZE 2u
#define SPROT_SHELL_ACTION_TILE 3u
#define SPROT_SHELL_ACTION_CASCADE 4u
#define SPROT_SHELL_ACTION_MINIMIZE_ALL 5u
#define SPROT_SHELL_ACTION_QUIT 6u
#define SPROT_SHELL_ACTION_CLOSE 7u

#define SPROT_CURSOR_ARROW 0u
#define SPROT_CURSOR_IBEAM 1u
#define SPROT_CURSOR_HAND 2u

#define SPROT_SURFACE_STATE_NORMAL 0u
#define SPROT_SURFACE_STATE_MAXIMIZED (1u << 0)
#define SPROT_SURFACE_STATE_MINIMIZED (1u << 1)
#define SPROT_SURFACE_STATE_FOCUSED (1u << 2)
#define SPROT_SURFACE_STATE_FULLSCREEN (1u << 3)
#define SPROT_SURFACE_STATE_BLOCKED (1u << 4)
#define SPROT_SURFACE_STATE_RESIZING (1u << 5)

#define SPROT_ERROR_PROTOCOL 0x0001
#define SPROT_ERROR_INVALID_ARG 0x0002
#define SPROT_ERROR_OUT_OF_MEMORY 0x0003
#define SPROT_ERROR_LIMIT 0x0004
#define SPROT_ERROR_ACCESS 0x0005

int
sprot_send_message(int endpoint, const sprot_header_t *header, const void *body,
    size_t body_len, int attach_handle);
/* Source SHM must stay unchanged until the publication call returns. */
int
sprot_call_message(int endpoint, const sprot_header_t *header, const void *body,
    size_t body_len, int attach_handle);
int
sprot_call_surface_create(int endpoint, const sprot_header_t *header,
    const sprot_body_surface_create_t *body, uint32_t *surface_id);
int
sprot_call_keymap(int endpoint, const sprot_header_t *header,
    const sprot_keymap_query_t *query, sprot_keymap_reply_t *reply);
int
sprot_recv_message(int endpoint, sprot_header_t *header_out, void *body_out,
    size_t body_cap, int *received_handle);

int
sprot_send_message_to(int endpoint, uint64_t peer, const sprot_header_t *header,
    const void *body, size_t body_len, int attach_handle);
int
sprot_recv_message_from(int endpoint, uint64_t *peer,
    sprot_header_t *header_out, void *body_out, size_t body_cap,
    int *received_handle, uint32_t flags);
int
sprot_recv_message_from_cred(int endpoint, uint64_t *peer,
    struct api_ipc_cred *cred, sprot_header_t *header_out, void *body_out,
    size_t body_cap, int *received_handle, uint32_t flags);
int
sprot_recv_request(int endpoint, uint64_t *peer, uint64_t *request_id,
    struct api_ipc_cred *cred, sprot_header_t *header_out, void *body_out,
    size_t body_cap, int *received_handle, uint32_t flags);

const char *
sprot_msg_type_name(uint16_t type);

#endif
