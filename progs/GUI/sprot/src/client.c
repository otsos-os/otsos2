/* !DEFINES!
$define %func sprot_inhibit_shortcuts as function with args sprot_surface_t *,
	int
$define %type struct sprot_connection as session endpoint, display and surface
	registry
$define %type struct sprot_surface as local identity, lifetime, visibility and
	buffer
$define %func connection_mark_dead as procedure with args sprot_connection_t *
$define %func connection_check_error as procedure with args sprot_connection_t *
$define %func set_error as procedure with args const char *, ...
$define %func surface_layout as function with args uint32_t, uint32_t, uint32_t
	*, size_t *
$define %func surface_buffer_capacity as function with args size_t
$define %func surface_buffer_create as function with args size_t, int *, void **
$define %func surface_buffer_destroy as procedure with args int, void *, size_t
$define %func connection_attach_events as function with args sprot_connection_t
	*
$define %func connection_destroy as procedure with args sprot_connection_t *
$define %func send_surface_message as function with args sprot_surface_t *,
	uint16_t, const void *, size_t, int
$define %func apply_surface_created as procedure with args sprot_connection_t *,
	const sprot_body_surface_created_t *
$define %func event_body as function with args const sprot_header_t *, size_t
$define %func text_valid as function with args const sprot_body_text_t *
$define %func decode_event as function with args sprot_connection_t *, const
	sprot_header_t *, const uint8_t *, sprot_event_t *
$define %func coalesce_configures as function with args sprot_connection_t *,
	sprot_event_t *
$define %func sprot_last_error as function with args void
$define %func sprot_keymap_snapshot as function with args sprot_connection_t *,
	sprot_keymap_t *
$define %func sprot_connect as function with args const char *
$define %func sprot_disconnect as procedure with args sprot_connection_t *
$define %func sprot_connection_endpoint as function with args const
	sprot_connection_t *
$define %func sprot_display_width as function with args const sprot_connection_t
	*
$define %func sprot_display_height as function with args const
	sprot_connection_t *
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
$define %func sprot_attach_handle as function with args sprot_surface_t *, int,
	uint32_t, uint32_t, uint32_t, uint32_t, uint32_t
$define %func sprot_commit as function with args sprot_surface_t *
$define %func sprot_resize_surface as function with args sprot_surface_t *,
	uint32_t, uint32_t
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
$define %func sprot_set_cursor_image as function with args sprot_surface_t *,
	int, uint32_t, uint32_t, uint32_t, uint32_t, int32_t, int32_t, uint32_t
$define %func sprot_shell_subscribe as function with args sprot_connection_t *
$define %func sprot_shell_action as function with args sprot_connection_t *,
	uint32_t, uint32_t
$define %func sprot_ping as function with args sprot_connection_t *, uint32_t
$define %func sprot_poll_event as function with args sprot_connection_t *,
	sprot_event_t *, int
*/
/* !SPACE!
$space %export sprot_inhibit_shortcuts
$space %internal connection_mark_dead
$space %internal connection_check_error
$space %internal set_error
$space %internal surface_layout
$space %internal surface_buffer_capacity
$space %internal surface_buffer_create
$space %internal surface_buffer_destroy
$space %internal connection_attach_events
$space %internal connection_destroy
$space %internal send_surface_message
$space %internal apply_surface_created
$space %internal event_body
$space %internal text_valid
$space %internal decode_event
$space %internal coalesce_configures
$space %export sprot_last_error
$space %export sprot_keymap_snapshot
$space %export sprot_connect
$space %export sprot_disconnect
$space %export sprot_connection_endpoint
$space %export sprot_display_width
$space %export sprot_display_height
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
$space %export sprot_attach_handle
$space %export sprot_commit
$space %export sprot_resize_surface
$space %export sprot_damage
$space %export sprot_request_frame
$space %export sprot_request_frame_serial
$space %export sprot_set_title
$space %export sprot_set_role
$space %export sprot_set_visible
$space %export sprot_set_fullscreen
$space %export sprot_set_cursor
$space %export sprot_set_cursor_image
$space %export sprot_shell_subscribe
$space %export sprot_shell_action
$space %export sprot_ping
$space %export sprot_poll_event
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

#include <native.h>
#include <sprot/client.h>

#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct sprot_surface {
	sprot_connection_t *conn;
	uint32_t id;
	uint32_t client_handle;
	uint32_t width;
	uint32_t height;
	uint32_t stride;
	size_t size;
	int shm_handle;
	void *map;
	int attached;
	int dead;
	int visible;
	uint32_t state;
	struct sprot_surface *next;
};

struct sprot_connection {
	sprot_header_t queued_header;
	uint8_t queued_body[SPROT_MAX_MESSAGE - sizeof(sprot_header_t)];
	int endpoint, dead;
	int kq;
	int queued;
	uint32_t serial;
	uint32_t next_handle;
	uint32_t display_width;
	uint32_t display_height;
	uint32_t version_major;
	uint32_t version_minor;
	struct sprot_surface *surfaces;
};

static void
connection_mark_dead(sprot_connection_t *connection)
{
	sprot_surface_t *surface;

	connection->dead = 1;
	for (surface = connection->surfaces; surface != NULL;
	    surface = surface->next) {
		surface->dead = 1;
	}
}

static void
connection_check_error(sprot_connection_t *connection)
{
	if (errno == EPIPE || errno == ENODEV || errno == EBADF) {
		connection_mark_dead(connection);
	}
}

static char sprot_error[256] = "ok";

static void
set_error(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	(void)vsnprintf(sprot_error, sizeof(sprot_error), fmt, ap);
	va_end(ap);
}

static int
surface_layout(uint32_t width, uint32_t height, uint32_t *stride, size_t *size)
{
	uint64_t total;
	uint32_t row;

	if (width == 0 || height == 0 || stride == NULL || size == NULL ||
	    width > UINT32_MAX / sizeof(uint32_t)) {
		errno = EINVAL;
		return (-1);
	}
	row = width * sizeof(uint32_t);
	total = (uint64_t)row * height;
	if (total == 0 || total > UINT32_MAX) {
		errno = EOVERFLOW;
		return (-1);
	}
	*stride = row;
	*size = (size_t)total;
	return (0);
}

static size_t
surface_buffer_capacity(size_t size)
{
	size_t capacity;

	capacity = (size + 4095) & ~(size_t)4095;
	return (capacity <= UINT32_MAX ? capacity : size);
}

static int
surface_buffer_create(size_t size, int *handle, void **map)
{
	void *new_map;
	int new_handle, saved_errno;

	new_handle = -1;
	if (shmGet(SHM_PRIVATE, size, SHM_CREAT | 0600, &new_handle) != 0) {
		return (-1);
	}
	/*
	 * Unlink immediately so process death cannot leave a global owner ref.
	 * Existing native capabilities, including IPC copies, can still map it.
	 */
	if (shmCtl(new_handle, SHM_CTL_RMID, NULL) != 0) {
		saved_errno = errno;
		(void)shmClose(new_handle);
		errno = saved_errno;
		return (-1);
	}
	new_map = shmMap(new_handle, NULL, size, API_MAP_READ | API_MAP_WRITE,
	    API_MAP_SHARED);
	if (new_map == NULL) {
		saved_errno = errno;
		(void)shmClose(new_handle);
		errno = saved_errno;
		return (-1);
	}
	memset(new_map, 0, size);
	*handle = new_handle;
	*map = new_map;
	return (0);
}

static void
surface_buffer_destroy(int handle, void *map, size_t size)
{
	if (map != NULL && size != 0) {
		(void)memUnmap(map, size);
	}
	if (handle >= 0) {
		(void)shmClose(handle);
	}
}

static int
connection_attach_events(sprot_connection_t *conn)
{
	struct kevent change;

	conn->kq = eventKqueue();
	if (conn->kq < 0) {
		return (-1);
	}
	memset(&change, 0, sizeof(change));
	change.ident = (uint64_t)conn->endpoint;
	change.filter = EVFILT_IPC;
	change.flags = EV_ADD | EV_CLEAR;
	change.fflags = NOTE_IPC_READ | NOTE_IPC_HUP;
	if (eventWait(conn->kq, &change, 1, NULL, 0, -1) < 0) {
		(void)eventClose(conn->kq);
		conn->kq = -1;
		return (-1);
	}
	return (0);
}

static void
connection_destroy(sprot_connection_t *conn)
{
	if (conn == NULL) {
		return;
	}
	if (conn->kq >= 0) {
		(void)eventClose(conn->kq);
	}
	if (conn->endpoint >= 0) {
		(void)entityClose(conn->endpoint);
	}
	free(conn);
}

static int
send_surface_message(sprot_surface_t *surface, uint16_t type, const void *body,
    size_t body_len, int handle)
{
	sprot_header_t hdr;
	int result;

	if (surface == NULL || surface->conn == NULL || surface->id == 0) {
		errno = EINVAL;
		return (-1);
	}
	if (surface->dead) {
		errno = ENODEV;
		return (-1);
	}
	memset(&hdr, 0, sizeof(hdr));
	hdr.type = type;
	hdr.object_id = surface->id;
	hdr.serial = surface->conn->serial++;
	if (type == SPROT_REQ_SURFACE_COMMIT ||
	    type == SPROT_REQ_SET_CURSOR_IMAGE ||
	    type == SPROT_REQ_SURFACE_SET_WINDOW ||
	    type == SPROT_REQ_SURFACE_SET_ROLE) {
		result = sprot_call_message(
		    surface->conn->endpoint, &hdr, body, body_len, handle);
	} else {
		result = sprot_send_message(
		    surface->conn->endpoint, &hdr, body, body_len, handle);
	}
	if (result < 0) {
		connection_check_error(surface->conn);
	}
	return (result);
}

static void
apply_surface_created(
    sprot_connection_t *conn, const sprot_body_surface_created_t *body)
{
	sprot_surface_t *surface;

	for (surface = conn->surfaces; surface != NULL;
	    surface = surface->next) {
		if (surface->client_handle == body->client_handle) {
			surface->id = body->surface_id;
			return;
		}
	}
}

static int
event_body(const sprot_header_t *hdr, size_t need)
{
	return (
	    hdr->length >= sizeof(*hdr) && hdr->length - sizeof(*hdr) >= need);
}

static int
text_valid(const sprot_body_text_t *text)
{
	const unsigned char *bytes;
	uint32_t pos, codepoint, remaining, minimum;

	if (text->length == 0 || text->length > SPROT_TEXT_MAX) {
		return (0);
	}
	bytes = (const unsigned char *)text->utf8;
	pos = 0;
	while (pos < text->length) {
		codepoint = bytes[pos++];
		remaining = 0;
		minimum = 0;
		if (codepoint >= 0xc2 && codepoint <= 0xdf) {
			codepoint &= 0x1f;
			remaining = 1;
			minimum = 0x80;
		} else if (codepoint >= 0xe0 && codepoint <= 0xef) {
			codepoint &= 0x0f;
			remaining = 2;
			minimum = 0x800;
		} else if (codepoint >= 0xf0 && codepoint <= 0xf4) {
			codepoint &= 0x07;
			remaining = 3;
			minimum = 0x10000;
		} else if (codepoint >= 0x80) {
			return (0);
		}
		if (remaining > text->length - pos) {
			return (0);
		}
		while (remaining-- != 0) {
			if ((bytes[pos] & 0xc0) != 0x80) {
				return (0);
			}
			codepoint = (codepoint << 6) | (bytes[pos++] & 0x3f);
		}
		if (codepoint < minimum || codepoint < 0x20 ||
		    (codepoint >= 0x7f && codepoint <= 0x9f) ||
		    (codepoint >= 0xd800 && codepoint <= 0xdfff) ||
		    codepoint > 0x10ffff) {
			return (0);
		}
	}
	return (1);
}

static int
decode_event(sprot_connection_t *conn, const sprot_header_t *hdr,
    const uint8_t *body, sprot_event_t *event)
{
	sprot_body_surface_created_t created;
	sprot_body_error_t error;
	sprot_surface_t *surface;
	size_t body_len, message_len;

	memset(event, 0, sizeof(*event));
	event->serial = hdr->serial;
	event->object_id = hdr->object_id;
	switch (hdr->type) {
	case SPROT_EVT_WELCOME:
		if (!event_body(hdr, sizeof(event->u.welcome))) {
			break;
		}
		memcpy(&event->u.welcome, body, sizeof(event->u.welcome));
		event->kind = SPROT_EVENT_WELCOME;
		return (0);
	case SPROT_EVT_SURFACE_CREATED:
		if (!event_body(hdr, sizeof(created))) {
			break;
		}
		memcpy(&created, body, sizeof(created));
		apply_surface_created(conn, &created);
		event->u.surface_created = created;
		event->kind = SPROT_EVENT_SURFACE_CREATED;
		return (0);
	case SPROT_EVT_SURFACE_CONFIGURE:
		if (!event_body(hdr, sizeof(event->u.configure))) {
			break;
		}
		memcpy(&event->u.configure, body, sizeof(event->u.configure));
		for (surface = conn->surfaces; surface != NULL;
		    surface = surface->next) {
			if (surface->id == hdr->object_id) {
				surface->state = event->u.configure.state;
				break;
			}
		}
		event->kind = SPROT_EVENT_SURFACE_CONFIGURE;
		return (0);
	case SPROT_EVT_SURFACE_CLOSE:
		event->kind = SPROT_EVENT_SURFACE_CLOSE;
		return (0);
	case SPROT_EVT_SURFACE_DESTROYED:
		for (surface = conn->surfaces; surface != NULL;
		    surface = surface->next) {
			if (surface->id == hdr->object_id) {
				surface->dead = 1;
				break;
			}
		}
		event->kind = SPROT_EVENT_SURFACE_DESTROYED;
		return (0);
	case SPROT_EVT_SURFACE_FOCUS:
		if (!event_body(hdr, sizeof(event->u.focus))) {
			break;
		}
		memcpy(&event->u.focus, body, sizeof(event->u.focus));
		for (surface = conn->surfaces; surface != NULL;
		    surface = surface->next) {
			if (surface->id == hdr->object_id) {
				surface->state = event->u.focus.state;
				break;
			}
		}
		event->kind = SPROT_EVENT_SURFACE_FOCUS;
		return (0);
	case SPROT_EVT_SURFACE_FRAME:
		if (!event_body(hdr, sizeof(event->u.frame))) {
			break;
		}
		memcpy(&event->u.frame, body, sizeof(event->u.frame));
		event->kind = SPROT_EVENT_SURFACE_FRAME;
		return (0);
	case SPROT_EVT_POINTER_MOTION:
	case SPROT_EVT_POINTER_ENTER:
		if (!event_body(hdr, sizeof(event->u.pointer_motion))) {
			break;
		}
		memcpy(&event->u.pointer_motion, body,
		    sizeof(event->u.pointer_motion));
		event->kind = hdr->type == SPROT_EVT_POINTER_ENTER
		    ? SPROT_EVENT_POINTER_ENTER
		    : SPROT_EVENT_POINTER_MOTION;
		return (0);
	case SPROT_EVT_POINTER_BUTTON:
		if (!event_body(hdr, sizeof(event->u.pointer_button))) {
			break;
		}
		memcpy(&event->u.pointer_button, body,
		    sizeof(event->u.pointer_button));
		event->kind = SPROT_EVENT_POINTER_BUTTON;
		return (0);
	case SPROT_EVT_POINTER_LEAVE:
		event->kind = SPROT_EVENT_POINTER_LEAVE;
		return (0);
	case SPROT_EVT_POINTER_AXIS:
		if (!event_body(hdr, sizeof(event->u.pointer_axis))) {
			break;
		}
		memcpy(&event->u.pointer_axis, body,
		    sizeof(event->u.pointer_axis));
		event->kind = SPROT_EVENT_POINTER_AXIS;
		return (0);
	case SPROT_EVT_KEY:
		if (!event_body(hdr, sizeof(event->u.key))) {
			break;
		}
		memcpy(&event->u.key, body, sizeof(event->u.key));
		event->kind = SPROT_EVENT_KEY;
		return (0);
	case SPROT_EVT_TEXT:
		if (!event_body(hdr, sizeof(event->u.text))) {
			break;
		}
		memcpy(&event->u.text, body, sizeof(event->u.text));
		if (!text_valid(&event->u.text)) {
			break;
		}
		event->u.text.utf8[event->u.text.length] = '\0';
		event->kind = SPROT_EVENT_TEXT;
		return (0);
	case SPROT_EVT_SHELL_WINDOW:
		if (!event_body(hdr, sizeof(event->u.shell_window))) {
			break;
		}
		memcpy(&event->u.shell_window, body,
		    sizeof(event->u.shell_window));
		event->kind = SPROT_EVENT_SHELL_WINDOW;
		return (0);
	case SPROT_EVT_SHELL_REMOVE:
		event->kind = SPROT_EVENT_SHELL_REMOVE;
		return (0);
	case SPROT_EVT_SHELL_SYNC:
		if (!event_body(hdr, sizeof(event->u.shell_sync))) {
			break;
		}
		memcpy(&event->u.shell_sync, body, sizeof(event->u.shell_sync));
		event->kind = SPROT_EVENT_SHELL_SYNC;
		return (0);
	case SPROT_EVT_SHELL_WORKAREA:
		if (!event_body(hdr, sizeof(event->u.shell_workarea))) {
			break;
		}
		memcpy(&event->u.shell_workarea, body,
		    sizeof(event->u.shell_workarea));
		event->kind = SPROT_EVENT_SHELL_WORKAREA;
		return (0);
	case SPROT_EVT_PONG:
		event->kind = SPROT_EVENT_PONG;
		return (0);
	case SPROT_EVT_ERROR:
		if (!event_body(hdr, sizeof(error))) {
			break;
		}
		memcpy(&error, body, sizeof(error));
		body_len = hdr->length - sizeof(*hdr);
		message_len = error.length;
		if (message_len > body_len - sizeof(error)) {
			break;
		}
		if (message_len >= sizeof(event->u.error.message)) {
			message_len = sizeof(event->u.error.message) - 1;
		}
		event->u.error.code = error.code;
		memcpy(
		    event->u.error.message, body + sizeof(error), message_len);
		event->u.error.message[message_len] = '\0';
		event->kind = SPROT_EVENT_ERROR;
		return (0);
	default:
		event->kind = SPROT_EVENT_NONE;
		return (0);
	}
	errno = EBADMSG;
	return (-1);
}

const char *
sprot_last_error(void)
{
	return (sprot_error);
}

sprot_connection_t *
sprot_connect(const char *service_name)
{
	sprot_body_welcome_t welcome;
	sprot_body_hello_t hello;
	sprot_connection_t *conn;
	sprot_header_t hdr;
	int handle, ret;

	if (service_name == NULL || service_name[0] == '\0') {
		service_name = SPROT_DEFAULT_SERVICE;
	}
	conn = calloc(1, sizeof(*conn));
	if (conn == NULL) {
		set_error("sprot: out of memory");
		return (NULL);
	}
	conn->endpoint = -1;
	conn->kq = -1;
	conn->endpoint = ipcConnect(service_name, 0);
	if (conn->endpoint < 0) {
		set_error(
		    "sprot: connect %s: %s", service_name, strerror(errno));
		connection_destroy(conn);
		return (NULL);
	}
	if (connection_attach_events(conn) != 0) {
		set_error("sprot: kqueue: %s", strerror(errno));
		connection_destroy(conn);
		return (NULL);
	}
	conn->serial = 1;
	conn->next_handle = 1;
	memset(&hdr, 0, sizeof(hdr));
	hdr.type = SPROT_REQ_HELLO;
	hdr.serial = conn->serial++;
	hello.version_major = SPROT_VERSION_MAJOR;
	hello.version_minor = SPROT_VERSION_MINOR;
	if (sprot_send_message(
		conn->endpoint, &hdr, &hello, sizeof(hello), -1) != 0) {
		set_error("sprot: send HELLO: %s", strerror(errno));
		connection_destroy(conn);
		return (NULL);
	}
	handle = -1;
	ret = sprot_recv_message(
	    conn->endpoint, &hdr, &welcome, sizeof(welcome), &handle);
	if (handle >= 0) {
		(void)entityClose(handle);
	}
	if (ret != (int)sizeof(welcome) || hdr.type != SPROT_EVT_WELCOME ||
	    welcome.version_major != SPROT_VERSION_MAJOR ||
	    welcome.version_minor < SPROT_VERSION_MINOR) {
		set_error("sprot: invalid WELCOME");
		connection_destroy(conn);
		errno = EPROTO;
		return (NULL);
	}
	conn->display_width = welcome.display_width;
	conn->display_height = welcome.display_height;
	conn->version_major = welcome.version_major;
	conn->version_minor = welcome.version_minor;
	return (conn);
}

void
sprot_disconnect(sprot_connection_t *conn)
{
	if (conn == NULL) {
		return;
	}
	while (conn->surfaces != NULL) {
		sprot_destroy_surface(conn->surfaces);
	}
	connection_destroy(conn);
}

int
sprot_connection_endpoint(const sprot_connection_t *conn)
{
	return (conn != NULL ? conn->endpoint : -1);
}

uint32_t
sprot_display_width(const sprot_connection_t *conn)
{
	return (conn != NULL ? conn->display_width : 0);
}

uint32_t
sprot_display_height(const sprot_connection_t *conn)
{
	return (conn != NULL ? conn->display_height : 0);
}

sprot_surface_t *
sprot_create_surface(sprot_connection_t *conn, uint32_t width, uint32_t height)
{
	sprot_body_surface_create_t body;
	sprot_surface_t *surface;
	sprot_header_t hdr;
	int error;

	if (conn == NULL || conn->dead) {
		errno = EPIPE;
		return (NULL);
	}
	if (conn->next_handle == 0) {
		errno = EOVERFLOW;
		return (NULL);
	}
	surface = calloc(1, sizeof(*surface));
	if (surface == NULL) {
		set_error("sprot: out of memory");
		return (NULL);
	}
	surface->shm_handle = -1;
	if (surface_layout(width, height, &surface->stride, &surface->size) !=
	    0) {
		set_error("sprot: create surface layout: %s", strerror(errno));
		free(surface);
		return (NULL);
	}
	surface->size = surface_buffer_capacity(surface->size);
	if (surface_buffer_create(surface->size, &surface->shm_handle,
	    &surface->map) != 0) {
		set_error("sprot: create surface buffer: %s", strerror(errno));
		free(surface);
		return (NULL);
	}
	surface->conn = conn;
	surface->width = width;
	surface->height = height;
	surface->client_handle = conn->next_handle++;
	surface->visible = 1;
	memset(&hdr, 0, sizeof(hdr));
	hdr.type = SPROT_REQ_SURFACE_CREATE_SYNC;
	hdr.serial = conn->serial++;
	body.width = width;
	body.height = height;
	body.format = SPROT_PIXEL_FORMAT_BGRA8888;
	body.client_handle = surface->client_handle;
	if (sprot_call_surface_create(
		conn->endpoint, &hdr, &body, &surface->id) != 0) {
		error = errno;
		set_error("sprot: send SURFACE_CREATE: %s", strerror(errno));
		connection_check_error(conn);
		surface->dead = conn->dead || error == EEXIST;
		/* Cancel an allocation whose synchronous reply timed out. */
		sprot_destroy_surface(surface);
		errno = error;
		return (NULL);
	}
	surface->next = conn->surfaces;
	conn->surfaces = surface;
	return (surface);
}

void
sprot_destroy_surface(sprot_surface_t *surface)
{
	sprot_body_surface_cancel_t body;
	sprot_header_t header;
	sprot_connection_t *conn;
	sprot_surface_t **link;

	if (surface == NULL) {
		return;
	}
	conn = surface->conn;
	if (conn != NULL && !surface->dead && surface->id != 0) {
		(void)send_surface_message(
		    surface, SPROT_REQ_SURFACE_DESTROY, NULL, 0, -1);
	} else if (conn != NULL && !surface->dead) {
		/* CREATE and CANCEL are ordered on the same IPC connection. */
		memset(&header, 0, sizeof(header));
		header.type = SPROT_REQ_SURFACE_CANCEL;
		header.serial = conn->serial++;
		body.client_handle = surface->client_handle;
		(void)sprot_send_message(
		    conn->endpoint, &header, &body, sizeof(body), -1);
	}
	if (conn != NULL) {
		for (link = &conn->surfaces; *link != NULL;
		    link = &(*link)->next) {
			if (*link == surface) {
				*link = surface->next;
				break;
			}
		}
	}
	surface_buffer_destroy(
	    surface->shm_handle, surface->map, surface->size);
	free(surface);
}

uint32_t *
sprot_surface_pixels(sprot_surface_t *surface)
{
	return (surface != NULL ? surface->map : NULL);
}

uint32_t
sprot_surface_width(const sprot_surface_t *surface)
{
	return (surface != NULL ? surface->width : 0);
}

uint32_t
sprot_surface_height(const sprot_surface_t *surface)
{
	return (surface != NULL ? surface->height : 0);
}

uint32_t
sprot_surface_stride(const sprot_surface_t *surface)
{
	return (surface != NULL ? surface->stride : 0);
}

uint32_t
sprot_surface_id(const sprot_surface_t *surface)
{
	return (surface != NULL ? surface->id : 0);
}

sprot_connection_t *
sprot_surface_connection(const sprot_surface_t *surface)
{
	return (surface != NULL ? surface->conn : NULL);
}

uint32_t
sprot_surface_client_handle(const sprot_surface_t *surface)
{
	return (surface != NULL ? surface->client_handle : 0);
}

uint32_t
sprot_surface_state(const sprot_surface_t *surface)
{
	return (surface != NULL ? surface->state : 0);
}

int
sprot_surface_alive(const sprot_surface_t *surface)
{
	return (surface != NULL && !surface->dead);
}

int
sprot_surface_visible(const sprot_surface_t *surface)
{
	return (sprot_surface_alive(surface) && surface->visible);
}

void
sprot_window_options_init(sprot_window_options_t *options)
{
	if (options != NULL) {
		memset(options, 0, sizeof(*options));
		options->min_width = 64;
		options->min_height = 48;
	}
}

int
sprot_set_window_options(
    sprot_surface_t *surface, const sprot_window_options_t *options)
{
	if (options == NULL || (options->flags & ~SPROT_WINDOW_FLAGS) != 0 ||
	    memchr(options->app_id, '\0', sizeof(options->app_id)) == NULL ||
	    (options->max_width != 0 &&
		options->min_width > options->max_width) ||
	    (options->max_height != 0 &&
		options->min_height > options->max_height)) {
		errno = EINVAL;
		return (-1);
	}
	return (send_surface_message(surface, SPROT_REQ_SURFACE_SET_WINDOW,
	    options, sizeof(*options), -1));
}

int
sprot_activate_surface(sprot_surface_t *surface)
{
	return (send_surface_message(
	    surface, SPROT_REQ_SURFACE_ACTIVATE, NULL, 0, -1));
}

int
sprot_attach_handle(sprot_surface_t *surface, int handle, uint32_t width,
    uint32_t height, uint32_t stride, uint32_t buffer_size, uint32_t format)
{
	sprot_body_surface_attach_t body;
	uint64_t minimum;

	minimum = (uint64_t)stride * height;
	if (surface == NULL || surface->conn == NULL || surface->id == 0 ||
	    handle < 0 || width == 0 || height == 0 ||
	    width > UINT32_MAX / sizeof(uint32_t) ||
	    stride < width * sizeof(uint32_t) || minimum > UINT32_MAX ||
	    buffer_size < minimum || format != SPROT_PIXEL_FORMAT_BGRA8888) {
		errno = EINVAL;
		return (-1);
	}
	body.width = width;
	body.height = height;
	body.stride = stride;
	body.buffer_size = buffer_size;
	body.format = format;
	if (send_surface_message(surface, SPROT_REQ_SURFACE_ATTACH, &body,
		sizeof(body), handle) != 0) {
		set_error("sprot: send SURFACE_ATTACH: %s", strerror(errno));
		return (-1);
	}
	surface->attached = 1;
	return (0);
}

int
sprot_commit(sprot_surface_t *surface)
{
	if (surface == NULL || surface->conn == NULL || surface->id == 0) {
		errno = EINVAL;
		return (-1);
	}
	if (!surface->attached &&
	    sprot_attach_handle(surface, surface->shm_handle, surface->width,
		surface->height, surface->stride, (uint32_t)surface->size,
		SPROT_PIXEL_FORMAT_BGRA8888) != 0) {
		return (-1);
	}
	return (send_surface_message(
	    surface, SPROT_REQ_SURFACE_COMMIT, NULL, 0, -1));
}

int
sprot_resize_surface(sprot_surface_t *surface, uint32_t width, uint32_t height)
{
	size_t new_size, capacity, required;
	void *new_map;
	uint32_t new_stride;
	int new_handle, changed, replaced, saved_errno, result;

	if (surface == NULL || surface->conn == NULL || surface->dead) {
		errno = ENODEV;
		return (-1);
	}
	if (surface_layout(width, height, &new_stride, &new_size) != 0) {
		return (-1);
	}
	changed = surface->width != width || surface->height != height;
	required = surface_buffer_capacity(new_size);
	capacity = required;
	if ((surface->state & SPROT_SURFACE_STATE_RESIZING) != 0) {
		capacity = surface->size;
		if (required > capacity) {
			capacity += capacity / 2;
			if (capacity < required || capacity > UINT32_MAX) {
				capacity = required;
			}
			capacity = surface_buffer_capacity(capacity);
		}
	}
	replaced = 0;
	if (capacity != surface->size) {
		new_handle = -1;
		new_map = NULL;
		saved_errno = errno;
		result = surface_buffer_create(capacity, &new_handle, &new_map);
		if (result != 0 && capacity > required &&
		    required > surface->size) {
			capacity = required;
			result = surface_buffer_create(capacity, &new_handle,
			    &new_map);
		}
		if (result != 0) {
			if (required > surface->size) {
				set_error("sprot: resize surface buffer: %s",
				    strerror(errno));
				return (-1);
			}
			/* Trimming is optional; the old buffer still fits. */
			errno = saved_errno;
		} else {
			if (!changed) {
				memcpy(new_map, surface->map, new_size);
			}
			surface_buffer_destroy(surface->shm_handle,
			    surface->map, surface->size);
			surface->shm_handle = new_handle;
			surface->map = new_map;
			surface->size = capacity;
			replaced = 1;
		}
	}
	if (changed && !replaced) {
		memset(surface->map, 0, new_size);
	}
	surface->width = width;
	surface->height = height;
	surface->stride = new_stride;
	if (changed || replaced) {
		surface->attached = 0;
	}
	return (0);
}

int
sprot_damage(sprot_surface_t *surface, int32_t x, int32_t y, uint32_t width,
    uint32_t height)
{
	sprot_body_surface_damage_t body;

	body.x = x;
	body.y = y;
	body.width = width;
	body.height = height;
	return (send_surface_message(
	    surface, SPROT_REQ_SURFACE_DAMAGE, &body, sizeof(body), -1));
}

int
sprot_request_frame(sprot_surface_t *surface)
{
	return (sprot_request_frame_serial(surface, NULL));
}

int
sprot_request_frame_serial(sprot_surface_t *surface, uint32_t *serial)
{
	sprot_header_t header;

	if (surface == NULL || surface->conn == NULL || surface->id == 0 ||
	    surface->dead) {
		errno = ENODEV;
		return (-1);
	}
	memset(&header, 0, sizeof(header));
	header.type = SPROT_REQ_SURFACE_FRAME;
	header.object_id = surface->id;
	header.serial = surface->conn->serial++;
	if (sprot_send_message(surface->conn->endpoint, &header, NULL, 0, -1) !=
	    0) {
		return (-1);
	}
	if (serial != NULL) {
		*serial = header.serial;
	}
	return (0);
}

int
sprot_set_title(sprot_surface_t *surface, const char *title)
{
	sprot_body_set_title_t body;
	uint8_t payload[sizeof(body) + SPROT_MAX_TITLE];
	size_t length;

	if (title == NULL) {
		title = "";
	}
	length = strlen(title);
	if (length > SPROT_MAX_TITLE) {
		length = SPROT_MAX_TITLE;
	}
	body.length = (uint32_t)length;
	memcpy(payload, &body, sizeof(body));
	memcpy(payload + sizeof(body), title, length);
	return (send_surface_message(surface, SPROT_REQ_SURFACE_SET_TITLE,
	    payload, sizeof(body) + length, -1));
}

int
sprot_set_role(sprot_surface_t *surface, uint32_t role, uint32_t parent_id,
    int32_t x, int32_t y)
{
	sprot_body_surface_set_role_t body;

	body.role = role;
	body.parent_id = parent_id;
	body.x = x;
	body.y = y;
	return (send_surface_message(
	    surface, SPROT_REQ_SURFACE_SET_ROLE, &body, sizeof(body), -1));
}

int
sprot_set_visible(sprot_surface_t *surface, int visible)
{
	sprot_body_surface_set_visible_t body;
	int result;

	body.visible = visible != 0;
	result = send_surface_message(
	    surface, SPROT_REQ_SURFACE_SET_VISIBLE, &body, sizeof(body), -1);
	if (result == 0) {
		surface->visible = body.visible;
	}
	return (result);
}

int
sprot_inhibit_shortcuts(sprot_surface_t *surface, int inhibited)
{
	sprot_body_shortcuts_t body;

	if (surface == NULL || surface->conn == NULL || surface->id == 0) {
		errno = EINVAL;
		return (-1);
	}
	body.inhibited = inhibited != 0;
	return (send_surface_message(surface,
	    SPROT_REQ_SURFACE_INHIBIT_SHORTCUTS, &body, sizeof(body), -1));
}

int
sprot_set_fullscreen(sprot_surface_t *surface, int fullscreen)
{
	sprot_body_surface_set_fullscreen_t body;

	if (surface == NULL || surface->conn == NULL || surface->id == 0) {
		errno = EINVAL;
		return (-1);
	}
	body.fullscreen = fullscreen != 0;
	return (send_surface_message(surface, SPROT_REQ_SURFACE_SET_FULLSCREEN,
	    &body, sizeof(body), -1));
}

int
sprot_set_cursor(sprot_surface_t *surface, uint32_t cursor_type)
{
	sprot_body_set_cursor_t body;

	body.cursor_type = cursor_type;
	return (send_surface_message(
	    surface, SPROT_REQ_SET_CURSOR, &body, sizeof(body), -1));
}

int
sprot_set_cursor_image(sprot_surface_t *surface, int handle, uint32_t width,
    uint32_t height, uint32_t stride, uint32_t buffer_size, int32_t hotspot_x,
    int32_t hotspot_y, uint32_t visible)
{
	sprot_body_set_cursor_image_t body;
	uint64_t minimum;

	minimum = (uint64_t)stride * height;
	if (visible != 0 &&
	    (handle < 0 || width == 0 || height == 0 ||
		width > UINT32_MAX / sizeof(uint32_t) ||
		stride < width * sizeof(uint32_t) || minimum > UINT32_MAX ||
		buffer_size < minimum)) {
		errno = EINVAL;
		return (-1);
	}
	memset(&body, 0, sizeof(body));
	body.width = width;
	body.height = height;
	body.stride = stride;
	body.buffer_size = buffer_size;
	body.hotspot_x = hotspot_x;
	body.hotspot_y = hotspot_y;
	body.visible = visible != 0;
	body.format = SPROT_PIXEL_FORMAT_BGRA8888;
	return (send_surface_message(surface, SPROT_REQ_SET_CURSOR_IMAGE, &body,
	    sizeof(body), visible != 0 ? handle : -1));
}

int
sprot_shell_subscribe(sprot_connection_t *conn)
{
	sprot_body_shell_subscribe_t body;
	sprot_header_t hdr;

	if (conn == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(&body, 0, sizeof(body));
	memset(&hdr, 0, sizeof(hdr));
	hdr.type = SPROT_REQ_SHELL_SUBSCRIBE;
	hdr.serial = conn->serial++;
	return (
	    sprot_send_message(conn->endpoint, &hdr, &body, sizeof(body), -1));
}

int
sprot_shell_action(
    sprot_connection_t *conn, uint32_t action, uint32_t target_id)
{
	sprot_body_shell_action_t body;
	sprot_header_t hdr;

	if (conn == NULL || action < SPROT_SHELL_ACTION_FOCUS ||
	    action > SPROT_SHELL_ACTION_CLOSE) {
		errno = EINVAL;
		return (-1);
	}
	memset(&body, 0, sizeof(body));
	body.action = action;
	body.target_id = target_id;
	memset(&hdr, 0, sizeof(hdr));
	hdr.type = SPROT_REQ_SHELL_ACTION;
	hdr.serial = conn->serial++;
	return (
	    sprot_send_message(conn->endpoint, &hdr, &body, sizeof(body), -1));
}

int
sprot_ping(sprot_connection_t *conn, uint32_t serial)
{
	sprot_header_t hdr;

	if (conn == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(&hdr, 0, sizeof(hdr));
	hdr.type = SPROT_REQ_PING;
	hdr.serial = serial;
	return (sprot_send_message(conn->endpoint, &hdr, NULL, 0, -1));
}

int
sprot_keymap_snapshot(sprot_connection_t *connection, sprot_keymap_t *map)
{
	sprot_keymap_t snapshot;
	sprot_keymap_reply_t reply;
	sprot_keymap_query_t query;
	sprot_header_t header;
	uint32_t first;

	if (connection == NULL || map == NULL || connection->dead) {
		errno = EINVAL;
		return (-1);
	}
	memset(&snapshot, 0, sizeof(snapshot));
	memset(&query, 0, sizeof(query));
	memset(&header, 0, sizeof(header));
	header.type = SPROT_REQ_KEYMAP_QUERY;
	for (first = 0; first < SPROT_KEYMAP_KEYS; first += query.count) {
		query.first = first;
		query.count = SPROT_KEYMAP_KEYS - first;
		if (query.count > SPROT_KEYMAP_CHUNK) {
			query.count = SPROT_KEYMAP_CHUNK;
		}
		header.serial = connection->serial++;
		if (sprot_call_keymap(connection->endpoint, &header, &query,
		    &reply) != 0) {
			return (-1);
		}
		query.generation = reply.generation;
		memcpy(&snapshot.symbols[first], reply.symbols,
		    (size_t)query.count * sizeof(snapshot.symbols[0]));
		memcpy(&snapshot.flags[first], reply.flags, query.count);
		if (first == 0) {
			snapshot.generation = reply.generation;
			memcpy(snapshot.id, reply.id, sizeof(snapshot.id));
			memcpy(snapshot.name, reply.name, sizeof(snapshot.name));
		}
	}
	*map = snapshot;
	return (0);
}

static int
coalesce_configures(sprot_connection_t *conn, sprot_event_t *event)
{
	sprot_header_t header;
	uint8_t body[SPROT_MAX_MESSAGE - sizeof(sprot_header_t)];
	int handle, ret, count;

	/* Preserve ordering at every input, frame or other surface event. */
	for (count = 0; count < 32; count++) {
		handle = -1;
		ret = sprot_recv_message_from(conn->endpoint, NULL, &header,
		    body, sizeof(body), &handle, IPC_MSG_NONBLOCK);
		if (ret < 0) {
			if (errno == EAGAIN) {
				return (0);
			}
			connection_check_error(conn);
			return (-1);
		}
		if (handle >= 0) {
			(void)entityClose(handle);
			errno = EBADMSG;
			return (-1);
		}
		if (header.type != SPROT_EVT_SURFACE_CONFIGURE ||
		    header.object_id != event->object_id) {
			conn->queued_header = header;
			memcpy(conn->queued_body, body,
			    header.length - sizeof(header));
			conn->queued = 1;
			return (0);
		}
		if (decode_event(conn, &header, body, event) != 0) {
			return (-1);
		}
	}
	return (0);
}

int
sprot_poll_event(sprot_connection_t *conn, sprot_event_t *event, int timeout_ms)
{
	struct kevent kev;
	sprot_header_t hdr;
	uint8_t body[SPROT_MAX_MESSAGE - sizeof(sprot_header_t)];
	int handle, ret;

	if (conn == NULL || event == NULL || timeout_ms < -1) {
		errno = EINVAL;
		return (-1);
	}
	if (conn->dead) {
		errno = EPIPE;
		return (-1);
	}
	handle = -1;
	if (conn->queued) {
		hdr = conn->queued_header;
		memcpy(body, conn->queued_body, hdr.length - sizeof(hdr));
		conn->queued = 0;
		ret = 0;
	} else {
		ret = sprot_recv_message_from(conn->endpoint, NULL, &hdr, body,
		    sizeof(body), &handle, IPC_MSG_NONBLOCK);
	}
	if (ret < 0 && errno != EAGAIN) {
		connection_check_error(conn);
		set_error("sprot: receive event: %s", strerror(errno));
		return (-1);
	}
	if (ret < 0) {
		memset(&kev, 0, sizeof(kev));
		ret = eventWait(conn->kq, NULL, 0, &kev, 1, timeout_ms);
		if (ret < 0) {
			connection_check_error(conn);
			set_error("sprot: wait event: %s", strerror(errno));
			return (-1);
		}
		if (ret == 0) {
			return (0);
		}
		if ((kev.fflags & NOTE_IPC_READ) == 0 &&
		    (kev.fflags & NOTE_IPC_HUP) != 0) {
			memset(event, 0, sizeof(*event));
			event->kind = SPROT_EVENT_DISCONNECT;
			connection_mark_dead(conn);
			return (1);
		}
		ret = sprot_recv_message_from(conn->endpoint, NULL, &hdr, body,
		    sizeof(body), &handle, IPC_MSG_NONBLOCK);
		if (ret < 0) {
			if (errno == EAGAIN) {
				if ((kev.fflags & NOTE_IPC_HUP) != 0) {
					memset(event, 0, sizeof(*event));
					event->kind = SPROT_EVENT_DISCONNECT;
					connection_mark_dead(conn);
					return (1);
				}
				return (0);
			}
			connection_check_error(conn);
			set_error("sprot: receive event: %s", strerror(errno));
			return (-1);
		}
	}
	if (handle >= 0) {
		(void)entityClose(handle);
		errno = EBADMSG;
		return (-1);
	}
	if (decode_event(conn, &hdr, body, event) != 0) {
		set_error("sprot: malformed %s", sprot_msg_type_name(hdr.type));
		return (-1);
	}
	if (event->kind == SPROT_EVENT_SURFACE_CONFIGURE &&
	    coalesce_configures(conn, event) != 0) {
		set_error("sprot: receive configure: %s", strerror(errno));
		return (-1);
	}
	return (1);
}
