/* !DEFINES!

$define %type x4_xcb_extension_t as owned per-connection extension discovery
$define %type x4_xcb_event_t as owned wire event with full request sequence
$define %type xcb_connection_t as XCB view of the existing Xlib SHM connection
$define %func setup_create as function with args x4_display_t *
$define %func event_queue as procedure with args xcb_connection_t *,
	const void *, size_t, uint64_t
$define %func event_read as function with args xcb_connection_t *, int, int
$define %func sequence_expand as function with args xcb_connection_t *, uint32_t
$define %func reply_take as function with args xcb_connection_t *, uint64_t,
	void **, xcb_generic_error_t **
$define %func native_wire as function with args const XEvent *, xEvent *
$define %func connection_failed as function with args int
$define %func x4XcbInit as function with args x4_display_t *
$define %func x4XcbClose as procedure with args x4_display_t *
$define %func x4XcbWireEvent as function with args x4_display_t *,
	const void *, size_t
$define %func x4XcbNativeEvent as function with args x4_display_t *,
	const XEvent *
$define %func x4XcbHasEvents as function with args x4_display_t *
$define %func XGetXCBConnection as function with args Display *
$define %func XSetEventQueueOwner as procedure with args Display *, int
$define %func xcb_connect as function with args const char *, int *
$define %func xcb_connect_to_display_with_auth_info as function with args
	const char *, xcb_auth_info_t *, int *
$define %func xcb_connect_to_fd as function with args int, xcb_auth_info_t *
$define %func xcb_disconnect as procedure with args xcb_connection_t *
$define %func xcb_connection_has_error as function with args xcb_connection_t *
$define %func xcb_get_setup as function with args xcb_connection_t *
$define %func xcb_get_file_descriptor as function with args xcb_connection_t *
$define %func xcb_get_maximum_request_length as function with args
	xcb_connection_t *
$define %func xcb_prefetch_maximum_request_length as procedure with args
	xcb_connection_t *
$define %func xcb_generate_id as function with args xcb_connection_t *
$define %func xcb_flush as function with args xcb_connection_t *
$define %func xcb_get_extension_data as function with args xcb_connection_t *,
	xcb_extension_t *
$define %func xcb_prefetch_extension_data as procedure with args
	xcb_connection_t *, xcb_extension_t *
$define %func xcb_send_request64 as function with args xcb_connection_t *, int,
	struct iovec *, const xcb_protocol_request_t *
$define %func xcb_send_request as function with args xcb_connection_t *, int,
	struct iovec *, const xcb_protocol_request_t *
$define %func xcb_send_request_with_fds64 as function with args
	xcb_connection_t *, int, struct iovec *, const xcb_protocol_request_t *,
	unsigned int, int *
$define %func xcb_send_request_with_fds as function with args
	xcb_connection_t *, int, struct iovec *, const xcb_protocol_request_t *,
	unsigned int, int *
$define %func xcb_send_fd as procedure with args xcb_connection_t *, int
$define %func xcb_get_reply_fds as function with args xcb_connection_t *,
	void *, size_t
$define %func xcb_poll_for_reply64 as function with args xcb_connection_t *,
	uint64_t, void **, xcb_generic_error_t **
$define %func xcb_poll_for_reply as function with args xcb_connection_t *,
	unsigned int, void **, xcb_generic_error_t **
$define %func xcb_wait_for_reply64 as function with args xcb_connection_t *,
	uint64_t, xcb_generic_error_t **
$define %func xcb_wait_for_reply as function with args xcb_connection_t *,
	unsigned int, xcb_generic_error_t **
$define %func xcb_request_check as function with args xcb_connection_t *,
	xcb_void_cookie_t
$define %func xcb_discard_reply64 as procedure with args xcb_connection_t *,
	uint64_t
$define %func xcb_discard_reply as procedure with args xcb_connection_t *,
	unsigned int
$define %func xcb_poll_for_event as function with args xcb_connection_t *
$define %func xcb_poll_for_queued_event as function with args xcb_connection_t *
$define %func xcb_wait_for_event as function with args xcb_connection_t *
$define %func xcb_register_for_special_xge as function with args
	xcb_connection_t *, xcb_extension_t *, uint32_t, uint32_t *
$define %func xcb_unregister_for_special_event as procedure with args
	xcb_connection_t *, xcb_special_event_t *
$define %func xcb_poll_for_special_event as function with args
	xcb_connection_t *, xcb_special_event_t *
$define %func xcb_wait_for_special_event as function with args
	xcb_connection_t *, xcb_special_event_t *
$define %func xcb_take_socket as function with args xcb_connection_t *,
	void (*)(void *), void *, int, uint64_t *
$define %func xcb_writev as function with args xcb_connection_t *,
	struct iovec *, int, uint64_t
$define %func xcb_total_read as function with args xcb_connection_t *
$define %func xcb_total_written as function with args xcb_connection_t *

*/

/* !SPACE!

$space %internal setup_create, event_queue, event_read, native_wire
$space %internal sequence_expand, reply_take, connection_failed
$space %internal x4XcbInit, x4XcbClose, x4XcbWireEvent, x4XcbNativeEvent
$space %internal x4XcbHasEvents
$space %export XGetXCBConnection, XSetEventQueueOwner
$space %export xcb_connect, xcb_connect_to_display_with_auth_info
$space %export xcb_connect_to_fd, xcb_disconnect, xcb_connection_has_error
$space %export xcb_get_setup, xcb_get_file_descriptor
$space %export xcb_get_maximum_request_length
$space %export xcb_prefetch_maximum_request_length, xcb_generate_id, xcb_flush
$space %export xcb_get_extension_data, xcb_prefetch_extension_data
$space %export xcb_send_request64, xcb_send_request
$space %export xcb_send_request_with_fds64, xcb_send_request_with_fds
$space %export xcb_send_fd, xcb_get_reply_fds
$space %export xcb_poll_for_reply64, xcb_poll_for_reply
$space %export xcb_wait_for_reply64, xcb_wait_for_reply, xcb_request_check
$space %export xcb_discard_reply64, xcb_discard_reply
$space %export xcb_poll_for_event, xcb_poll_for_queued_event, xcb_wait_for_event
$space %export xcb_register_for_special_xge, xcb_unregister_for_special_event
$space %export xcb_poll_for_special_event, xcb_wait_for_special_event
$space %export xcb_take_socket, xcb_writev, xcb_total_read, xcb_total_written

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

#include "xlib_internal.h"

#include <xcb/xcbext.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct x4_xcb_extension {
	struct x4_xcb_extension *next;
	char *name;
	xcb_query_extension_reply_t reply;
} x4_xcb_extension_t;

typedef struct x4_xcb_event {
	struct x4_xcb_event *next;
	xcb_generic_event_t *event;
} x4_xcb_event_t;

struct xcb_connection_t {
	x4_display_t *display;
	xcb_setup_t *setup;
	x4_xcb_extension_t *extensions;
	x4_wire_reply_t *replies;
	x4_xcb_event_t *head, *tail;
	uint64_t read, written;
	int error, owns_events;
};

_Static_assert(sizeof(xEvent) == sizeof(xcb_raw_generic_event_t),
    "core wire event size");
_Static_assert(offsetof(XKeyEvent, state) == offsetof(XButtonEvent, state) &&
    offsetof(XKeyEvent, state) == offsetof(XMotionEvent, state),
    "input event common fields");
_Static_assert(offsetof(XKeyEvent, same_screen) ==
    offsetof(XMotionEvent, same_screen), "input event screen field");

#define X4_XLIB_OWNS_EVENTS 0
#define X4_XCB_OWNS_EVENTS 1

static xcb_setup_t *
setup_create(x4_display_t *display)
{
	xcb_setup_t *setup;
	xcb_screen_t *screen;
	xcb_format_t *format;
	xcb_depth_t *depth;
	xcb_visualtype_t *visual;
	unsigned char *cursor;
	const Visual *source;
	size_t length, vendor;
	int i, j;

	vendor = strlen(display->public.vendor);
	length = sizeof(*setup) + ((vendor + 3) & ~(size_t)3) +
	    (size_t)display->public.nformats * sizeof(*format) + sizeof(*screen);
	for (i = 0; i < display->screen.ndepths; i++) {
		length += sizeof(*depth) +
		    (size_t)display->screen.depths[i].nvisuals * sizeof(*visual);
	}
	setup = calloc(1, length);
	if (setup == NULL) {
		return (NULL);
	}
	setup->status = 1;
	setup->protocol_major_version = display->public.proto_major_version;
	setup->protocol_minor_version = display->public.proto_minor_version;
	setup->length = (uint16_t)((length - 8) / 4);
	setup->release_number = display->public.release;
	setup->resource_id_base = (uint32_t)display->public.resource_base;
	setup->resource_id_mask = (uint32_t)display->public.resource_mask;
	setup->vendor_len = (uint16_t)vendor;
	setup->maximum_request_length = display->public.max_request_size;
	setup->roots_len = 1;
	setup->pixmap_formats_len = (uint8_t)display->public.nformats;
	setup->image_byte_order = (uint8_t)display->public.byte_order;
	setup->bitmap_format_bit_order = (uint8_t)display->public.bitmap_bit_order;
	setup->bitmap_format_scanline_unit = (uint8_t)display->public.bitmap_unit;
	setup->bitmap_format_scanline_pad = (uint8_t)display->public.bitmap_pad;
	setup->min_keycode = (uint8_t)display->public.min_keycode;
	setup->max_keycode = (uint8_t)display->public.max_keycode;
	cursor = (unsigned char *)(setup + 1);
	memcpy(cursor, display->public.vendor, vendor);
	cursor += (vendor + 3) & ~(size_t)3;
	format = (xcb_format_t *)cursor;
	for (i = 0; i < display->public.nformats; i++) {
		format[i].depth = display->public.pixmap_format[i].depth;
		format[i].bits_per_pixel =
		    display->public.pixmap_format[i].bits_per_pixel;
		format[i].scanline_pad = display->public.pixmap_format[i].scanline_pad;
	}
	cursor += (size_t)display->public.nformats * sizeof(*format);
	screen = (xcb_screen_t *)cursor;
	screen->root = (uint32_t)display->screen.root;
	screen->default_colormap = (uint32_t)display->screen.cmap;
	screen->white_pixel = (uint32_t)display->screen.white_pixel;
	screen->black_pixel = (uint32_t)display->screen.black_pixel;
	screen->width_in_pixels = (uint16_t)display->screen.width;
	screen->height_in_pixels = (uint16_t)display->screen.height;
	screen->width_in_millimeters = (uint16_t)display->screen.mwidth;
	screen->height_in_millimeters = (uint16_t)display->screen.mheight;
	screen->min_installed_maps = (uint16_t)display->screen.min_maps;
	screen->max_installed_maps = (uint16_t)display->screen.max_maps;
	screen->root_visual = (uint32_t)display->visual.visualid;
	screen->root_depth = (uint8_t)display->screen.root_depth;
	screen->allowed_depths_len = (uint8_t)display->screen.ndepths;
	cursor += sizeof(*screen);
	for (i = 0; i < display->screen.ndepths; i++) {
		depth = (xcb_depth_t *)cursor;
		depth->depth = (uint8_t)display->screen.depths[i].depth;
		depth->visuals_len = (uint16_t)display->screen.depths[i].nvisuals;
		cursor += sizeof(*depth);
		for (j = 0; j < depth->visuals_len; j++) {
			visual = (xcb_visualtype_t *)cursor;
			source = &display->screen.depths[i].visuals[j];
			visual->visual_id = (uint32_t)source->visualid;
			visual->_class = (uint8_t)source->class;
			visual->bits_per_rgb_value = (uint8_t)source->bits_per_rgb;
			visual->colormap_entries = (uint16_t)source->map_entries;
			visual->red_mask = (uint32_t)source->red_mask;
			visual->green_mask = (uint32_t)source->green_mask;
			visual->blue_mask = (uint32_t)source->blue_mask;
			cursor += sizeof(*visual);
		}
	}
	return (setup);
}

int
x4XcbInit(x4_display_t *display)
{
	xcb_connection_t *connection;

	connection = calloc(1, sizeof(*connection));
	if (connection == NULL) {
		return (-1);
	}
	connection->setup = setup_create(display);
	if (connection->setup == NULL) {
		free(connection);
		return (-1);
	}
	connection->display = display;
	display->xcb = connection;
	return (0);
}

void
x4XcbClose(x4_display_t *display)
{
	xcb_connection_t *connection;
	x4_xcb_extension_t *extension;
	x4_xcb_event_t *event;
	x4_wire_reply_t *reply;

	connection = display->xcb;
	if (connection == NULL) {
		return;
	}
	display->xcb = NULL;
	while (connection->extensions != NULL) {
		extension = connection->extensions;
		connection->extensions = extension->next;
		free(extension->name);
		free(extension);
	}
	while (connection->replies != NULL) {
		reply = connection->replies;
		connection->replies = reply->next;
		free(reply->bytes);
		free(reply);
	}
	while (connection->head != NULL) {
		event = connection->head;
		connection->head = event->next;
		free(event->event);
		free(event);
	}
	free(connection->setup);
	free(connection);
}

xcb_connection_t *
XGetXCBConnection(Display *public)
{
	return (public != NULL ? ((x4_display_t *)public)->xcb : NULL);
}

void
XSetEventQueueOwner(Display *public, int owner)
{
	xcb_connection_t *connection;

	XLockDisplay(public);
	connection = XGetXCBConnection(public);
	if (connection != NULL && (owner == X4_XLIB_OWNS_EVENTS ||
	    owner == X4_XCB_OWNS_EVENTS)) {
		connection->owns_events = owner == X4_XCB_OWNS_EVENTS;
	}
	XUnlockDisplay(public);
}

static xcb_connection_t *
connection_failed(int error)
{
	xcb_connection_t *connection;

	connection = calloc(1, sizeof(*connection));
	if (connection != NULL) {
		connection->error = error;
	}
	return (connection);
}

xcb_connection_t *
xcb_connect(const char *name, int *screen)
{
	Display *display;

	if (screen != NULL) {
		*screen = 0;
	}
	display = XOpenDisplay(name);
	if (display == NULL) {
		return (connection_failed(XCB_CONN_ERROR));
	}
	XSetEventQueueOwner(display, X4_XCB_OWNS_EVENTS);
	return (XGetXCBConnection(display));
}

xcb_connection_t *
xcb_connect_to_display_with_auth_info(const char *name,
    xcb_auth_info_t *auth, int *screen)
{
	if (auth != NULL && (auth->namelen != 0 || auth->datalen != 0)) {
		return (connection_failed(XCB_CONN_ERROR));
	}
	return (xcb_connect(name, screen));
}

xcb_connection_t *
xcb_connect_to_fd(int fd, xcb_auth_info_t *auth)
{
	(void)auth;
	(void)close(fd);
	return (connection_failed(XCB_CONN_ERROR));
}

void
xcb_disconnect(xcb_connection_t *connection)
{
	if (connection == NULL) {
		return;
	}
	if (connection->display != NULL) {
		(void)XCloseDisplay(&connection->display->public);
	} else {
		free(connection);
	}
}

int
xcb_connection_has_error(xcb_connection_t *connection)
{
	int error;

	if (connection == NULL) {
		return (XCB_CONN_ERROR);
	}
	error = __atomic_load_n(&connection->error, __ATOMIC_ACQUIRE);
	if (error == 0 && connection->display != NULL) {
		XLockDisplay(&connection->display->public);
		if (connection->display->dead ||
		    !x4ServerAlive(connection->display->connection)) {
			error = XCB_CONN_ERROR;
		}
		XUnlockDisplay(&connection->display->public);
	}
	return (error);
}

const xcb_setup_t *
xcb_get_setup(xcb_connection_t *connection)
{
	return (connection != NULL ? connection->setup : NULL);
}

int
xcb_get_file_descriptor(xcb_connection_t *connection)
{
	return (connection != NULL && connection->display != NULL ?
	    connection->display->public.fd : -1);
}

uint32_t
xcb_get_maximum_request_length(xcb_connection_t *connection)
{
	return (connection != NULL && connection->setup != NULL ?
	    connection->setup->maximum_request_length : 0);
}

void
xcb_prefetch_maximum_request_length(xcb_connection_t *connection)
{
	(void)connection;
}

uint32_t
xcb_generate_id(xcb_connection_t *connection)
{
	Display *display;
	uint32_t id;

	if (xcb_connection_has_error(connection)) {
		return (UINT32_MAX);
	}
	display = &connection->display->public;
	XLockDisplay(display);
	id = (uint32_t)display->resource_alloc(display);
	XUnlockDisplay(display);
	return (id);
}

int
xcb_flush(xcb_connection_t *connection)
{
	Display *display;
	int result;

	if (xcb_connection_has_error(connection)) {
		return (0);
	}
	display = &connection->display->public;
	XLockDisplay(display);
	_XFlush(display);
	result = !connection->display->dead;
	XUnlockDisplay(display);
	return (result);
}

const xcb_query_extension_reply_t *
xcb_get_extension_data(xcb_connection_t *connection, xcb_extension_t *extension)
{
	x4_xcb_extension_t *entry;
	xQueryExtensionReply reply;
	xQueryExtensionReq *request;
	Display *display;
	size_t length;

	if (xcb_connection_has_error(connection) || extension == NULL ||
	    extension->name == NULL) {
		return (NULL);
	}
	display = &connection->display->public;
	XLockDisplay(display);
	for (entry = connection->extensions; entry != NULL; entry = entry->next) {
		if (strcmp(entry->name, extension->name) == 0) {
			XUnlockDisplay(display);
			return (&entry->reply);
		}
	}
	length = strlen(extension->name);
	entry = length <= UINT16_MAX ? calloc(1, sizeof(*entry)) : NULL;
	if (entry != NULL) {
		entry->name = strdup(extension->name);
	}
	if (entry == NULL || entry->name == NULL) {
		free(entry);
		__atomic_store_n(&connection->error, XCB_CONN_CLOSED_MEM_INSUFFICIENT,
		    __ATOMIC_RELEASE);
		XUnlockDisplay(display);
		return (NULL);
	}
	request = _XGetRequest(display, X_QueryExtension, sizeof(*request));
	if (request != NULL) {
		request->nbytes = (CARD16)length;
		request->length += (CARD16)((length + 3) / 4);
	}
	if (request == NULL || x4WireData(display, entry->name, length) != 0 ||
	    !_XReply(display, (xReply *)&reply, 0, True)) {
		free(entry->name);
		free(entry);
		__atomic_store_n(&connection->error, XCB_CONN_ERROR, __ATOMIC_RELEASE);
		XUnlockDisplay(display);
		return (NULL);
	}
	memcpy(&entry->reply, &reply, sizeof(entry->reply));
	entry->next = connection->extensions;
	connection->extensions = entry;
	XUnlockDisplay(display);
	return (&entry->reply);
}

void
xcb_prefetch_extension_data(xcb_connection_t *connection,
    xcb_extension_t *extension)
{
	(void)xcb_get_extension_data(connection, extension);
}

static void
event_queue(xcb_connection_t *connection, const void *bytes, size_t length,
    uint64_t serial)
{
	x4_xcb_event_t *entry;
	unsigned char *data;
	uint32_t full;

	entry = calloc(1, sizeof(*entry));
	data = length >= 32 && length <= SIZE_MAX - 4 ? malloc(length + 4) : NULL;
	if (entry == NULL || data == NULL) {
		free(entry);
		free(data);
		connection->display->dead = 1;
		x4WakeDisplay(connection->display);
		return;
	}
	memcpy(data, bytes, 32);
	full = (uint32_t)serial;
	memcpy(data + 32, &full, 4);
	memcpy(data + 36, (const unsigned char *)bytes + 32, length - 32);
	entry->event = (xcb_generic_event_t *)data;
	if (connection->tail != NULL) {
		connection->tail->next = entry;
	} else {
		connection->head = entry;
		x4WakeDisplay(connection->display);
	}
	connection->tail = entry;
	x4SignalInput(connection->display->connection);
}

uint64_t
xcb_send_request64(xcb_connection_t *connection, int flags,
    struct iovec *vector, const xcb_protocol_request_t *request)
{
	const xcb_query_extension_reply_t *extension;
	x4_wire_reply_t *reply;
	x4_display_t *display;
	unsigned char *bytes;
	size_t index, length, offset;
	uint64_t serial;
	uint16_t units;
	int result, previous;

	if (xcb_connection_has_error(connection) || vector == NULL ||
	    request == NULL) {
		return (0);
	}
	if (flags & ~(XCB_REQUEST_CHECKED | XCB_REQUEST_RAW |
	    XCB_REQUEST_DISCARD_REPLY | XCB_REQUEST_REPLY_FDS)) {
		errno = EINVAL;
		return (0);
	}
	if (flags & XCB_REQUEST_REPLY_FDS) {
		__atomic_store_n(&connection->error, XCB_CONN_CLOSED_FDPASSING_FAILED,
		    __ATOMIC_RELEASE);
		return (0);
	}
	display = connection->display;
	XLockDisplay(&display->public);
	extension = NULL;
	if (!(flags & XCB_REQUEST_RAW) && request->ext != NULL) {
		extension = xcb_get_extension_data(connection, request->ext);
		if (extension == NULL || !extension->present) {
			__atomic_store_n(&connection->error,
			    XCB_CONN_CLOSED_EXT_NOTSUPPORTED, __ATOMIC_RELEASE);
			XUnlockDisplay(&display->public);
			return (0);
		}
	}
	length = 0;
	for (index = 0; index < request->count; index++) {
		if (vector[index].iov_len > UINT16_MAX * 4u - length) {
			__atomic_store_n(&connection->error,
			    XCB_CONN_CLOSED_REQ_LEN_EXCEED, __ATOMIC_RELEASE);
			XUnlockDisplay(&display->public);
			return (0);
		}
		length += vector[index].iov_len;
	}
	if (length < 4 || (length & 3) != 0) {
		errno = EINVAL;
		XUnlockDisplay(&display->public);
		return (0);
	}
	bytes = calloc(1, length);
	if (bytes == NULL) {
		__atomic_store_n(&connection->error, XCB_CONN_CLOSED_MEM_INSUFFICIENT,
		    __ATOMIC_RELEASE);
		XUnlockDisplay(&display->public);
		return (0);
	}
	offset = 0;
	for (index = 0; index < request->count; index++) {
		if (vector[index].iov_base != NULL && vector[index].iov_len != 0) {
			memcpy(bytes + offset, vector[index].iov_base,
			    vector[index].iov_len);
		}
		offset += vector[index].iov_len;
	}
	if (!(flags & XCB_REQUEST_RAW)) {
		bytes[0] = extension != NULL ? extension->major_opcode :
		    request->opcode;
		if (extension != NULL) {
			bytes[1] = request->opcode;
		}
		units = (uint16_t)(length / 4);
		memcpy(bytes + 2, &units, 2);
	} else {
		memcpy(&units, bytes + 2, 2);
		if ((size_t)units * 4 != length) {
			free(bytes);
			errno = EINVAL;
			XUnlockDisplay(&display->public);
			return (0);
		}
	}
	_XFlush(&display->public);
	serial = ++display->public.request;
	previous = display->wire_flushing;
	display->wire_flushing = 1;
	result = x4WireExchange(display, bytes, length, serial, &reply);
	display->wire_flushing = previous;
	free(bytes);
	if (result != 0) {
		display->dead = 1;
		__atomic_store_n(&connection->error, XCB_CONN_ERROR, __ATOMIC_RELEASE);
		x4WakeDisplay(display);
		XUnlockDisplay(&display->public);
		return (0);
	}
	connection->written += length;
	display->public.last_request_read = (unsigned long)serial;
	if (reply != NULL) {
		connection->read += reply->length;
		if (flags & XCB_REQUEST_DISCARD_REPLY) {
			free(reply->bytes);
			free(reply);
		} else if (reply->bytes[0] == 0 && !(flags & XCB_REQUEST_CHECKED)) {
			if (connection->owns_events) {
				event_queue(connection, reply->bytes, reply->length, serial);
			} else {
				(void)_XError(&display->public, (xError *)reply->bytes);
			}
			free(reply->bytes);
			free(reply);
		} else {
			reply->next = connection->replies;
			connection->replies = reply;
		}
	}
	x4AfterRequest(&display->public);
	XUnlockDisplay(&display->public);
	return (serial);
}

unsigned int
xcb_send_request(xcb_connection_t *connection, int flags, struct iovec *vector,
    const xcb_protocol_request_t *request)
{
	return ((unsigned int)xcb_send_request64(connection, flags, vector, request));
}

uint64_t
xcb_send_request_with_fds64(xcb_connection_t *connection, int flags,
    struct iovec *vector, const xcb_protocol_request_t *request,
    unsigned int count, int *fds)
{
	unsigned int index;

	if (count == 0) {
		return (xcb_send_request64(connection, flags, vector, request));
	}
	for (index = 0; fds != NULL && index < count; index++) {
		(void)close(fds[index]);
	}
	if (connection != NULL) {
		__atomic_store_n(&connection->error, XCB_CONN_CLOSED_FDPASSING_FAILED,
		    __ATOMIC_RELEASE);
	}
	return (0);
}

unsigned int
xcb_send_request_with_fds(xcb_connection_t *connection, int flags,
    struct iovec *vector, const xcb_protocol_request_t *request,
    unsigned int count, int *fds)
{
	return ((unsigned int)xcb_send_request_with_fds64(connection, flags,
	    vector, request, count, fds));
}

void
xcb_send_fd(xcb_connection_t *connection, int fd)
{
	(void)close(fd);
	if (connection != NULL) {
		__atomic_store_n(&connection->error, XCB_CONN_CLOSED_FDPASSING_FAILED,
		    __ATOMIC_RELEASE);
	}
}

int *
xcb_get_reply_fds(xcb_connection_t *connection, void *reply, size_t length)
{
	(void)connection;
	(void)reply;
	(void)length;
	errno = ENOTSUP;
	return (NULL);
}

static uint64_t
sequence_expand(xcb_connection_t *connection, uint32_t sequence)
{
	uint64_t current, expanded;

	current = connection->display->public.request;
	expanded = (current & ~UINT64_C(0xffffffff)) | sequence;
	if (expanded > current && expanded >= UINT64_C(0x100000000)) {
		expanded -= UINT64_C(0x100000000);
	}
	return (expanded);
}

static int
reply_take(xcb_connection_t *connection, uint64_t serial, void **result,
    xcb_generic_error_t **error)
{
	x4_wire_reply_t *reply, **link;
	xcb_generic_error_t *failure;

	*result = NULL;
	if (error != NULL) {
		*error = NULL;
	}
	for (link = &connection->replies; *link != NULL; link = &(*link)->next) {
		reply = *link;
		if (reply->serial != serial) {
			continue;
		}
		*link = reply->next;
		if (reply->bytes[0] == 0) {
			if (error != NULL) {
				failure = calloc(1, sizeof(*failure));
				if (failure != NULL) {
					memcpy(failure, reply->bytes, 32);
					failure->full_sequence = (uint32_t)serial;
					*error = failure;
				} else {
					__atomic_store_n(&connection->error,
					    XCB_CONN_CLOSED_MEM_INSUFFICIENT,
					    __ATOMIC_RELEASE);
				}
			}
			free(reply->bytes);
		} else {
			*result = reply->bytes;
		}
		free(reply);
		return (1);
	}
	return (serial != 0 && serial <= connection->display->public.request);
}

int
xcb_poll_for_reply64(xcb_connection_t *connection, uint64_t sequence,
    void **reply, xcb_generic_error_t **error)
{
	int result;

	if (reply == NULL) {
		return (0);
	}
	*reply = NULL;
	if (error != NULL) {
		*error = NULL;
	}
	if (connection == NULL || connection->display == NULL) {
		return (0);
	}
	XLockDisplay(&connection->display->public);
	result = reply_take(connection, sequence, reply, error);
	XUnlockDisplay(&connection->display->public);
	return (result);
}

int
xcb_poll_for_reply(xcb_connection_t *connection, unsigned int sequence,
    void **reply, xcb_generic_error_t **error)
{
	int result;

	if (connection == NULL || connection->display == NULL) {
		return (xcb_poll_for_reply64(connection, sequence, reply, error));
	}
	XLockDisplay(&connection->display->public);
	result = xcb_poll_for_reply64(connection,
	    sequence_expand(connection, sequence), reply, error);
	XUnlockDisplay(&connection->display->public);
	return (result);
}

void *
xcb_wait_for_reply64(xcb_connection_t *connection, uint64_t sequence,
    xcb_generic_error_t **error)
{
	void *reply;

	(void)xcb_poll_for_reply64(connection, sequence, &reply, error);
	return (reply);
}

void *
xcb_wait_for_reply(xcb_connection_t *connection, unsigned int sequence,
    xcb_generic_error_t **error)
{
	void *reply;

	(void)xcb_poll_for_reply(connection, sequence, &reply, error);
	return (reply);
}

xcb_generic_error_t *
xcb_request_check(xcb_connection_t *connection, xcb_void_cookie_t cookie)
{
	xcb_generic_error_t *error;
	void *reply;

	reply = xcb_wait_for_reply(connection, cookie.sequence, &error);
	free(reply);
	return (error);
}

void
xcb_discard_reply64(xcb_connection_t *connection, uint64_t sequence)
{
	xcb_generic_error_t *error;
	void *reply;

	(void)xcb_poll_for_reply64(connection, sequence, &reply, &error);
	free(reply);
	free(error);
}

void
xcb_discard_reply(xcb_connection_t *connection, unsigned int sequence)
{
	xcb_generic_error_t *error;
	void *reply;

	(void)xcb_poll_for_reply(connection, sequence, &reply, &error);
	free(reply);
	free(error);
}

int
x4XcbWireEvent(x4_display_t *display, const void *bytes, size_t length)
{
	xGenericReply header;
	uint64_t serial;

	if (display->xcb == NULL || !display->xcb->owns_events) {
		return (0);
	}
	memcpy(&header, bytes, sizeof(header));
	serial = _XSetLastRequestRead(&display->public, &header);
	display->xcb->read += length;
	event_queue(display->xcb, bytes, length, serial);
	return (1);
}

int
x4XcbHasEvents(x4_display_t *display)
{
	return (display->xcb != NULL && display->xcb->head != NULL);
}

static int
native_wire(const XEvent *event, xEvent *wire)
{
	memset(wire, 0, sizeof(*wire));
	wire->u.u.type = (BYTE)(event->type | (event->xany.send_event ? 0x80 : 0));
	wire->u.u.sequenceNumber = (CARD16)event->xany.serial;
	switch (event->type) {
	case KeyPress:
	case KeyRelease:
	case ButtonPress:
	case ButtonRelease:
	case MotionNotify: {
		xcb_key_press_event_t *input;

		input = (xcb_key_press_event_t *)wire;
		input->detail = (uint8_t)(event->type == MotionNotify ?
		    event->xmotion.is_hint : event->xkey.keycode);
		input->time = (uint32_t)event->xkey.time;
		input->root = (uint32_t)event->xkey.root;
		input->event = (uint32_t)event->xkey.window;
		input->child = (uint32_t)event->xkey.subwindow;
		input->root_x = (int16_t)event->xkey.x_root;
		input->root_y = (int16_t)event->xkey.y_root;
		input->event_x = (int16_t)event->xkey.x;
		input->event_y = (int16_t)event->xkey.y;
		input->state = (uint16_t)event->xkey.state;
		input->same_screen = (uint8_t)event->xkey.same_screen;
		break;
	}
	case EnterNotify:
	case LeaveNotify: {
		xcb_enter_notify_event_t *crossing;

		crossing = (xcb_enter_notify_event_t *)wire;
		crossing->detail = (uint8_t)event->xcrossing.detail;
		crossing->time = (uint32_t)event->xcrossing.time;
		crossing->root = (uint32_t)event->xcrossing.root;
		crossing->event = (uint32_t)event->xcrossing.window;
		crossing->child = (uint32_t)event->xcrossing.subwindow;
		crossing->root_x = (int16_t)event->xcrossing.x_root;
		crossing->root_y = (int16_t)event->xcrossing.y_root;
		crossing->event_x = (int16_t)event->xcrossing.x;
		crossing->event_y = (int16_t)event->xcrossing.y;
		crossing->state = (uint16_t)event->xcrossing.state;
		crossing->mode = (uint8_t)event->xcrossing.mode;
		crossing->same_screen_focus = (uint8_t)(
		    (event->xcrossing.same_screen ? 2 : 0) |
		    (event->xcrossing.focus ? 1 : 0));
		break;
	}
	case FocusIn:
	case FocusOut: {
		xcb_focus_in_event_t *focus;

		focus = (xcb_focus_in_event_t *)wire;
		focus->detail = (uint8_t)event->xfocus.detail;
		focus->event = (uint32_t)event->xfocus.window;
		focus->mode = (uint8_t)event->xfocus.mode;
		break;
	}
	case Expose: {
		xcb_expose_event_t *expose;

		expose = (xcb_expose_event_t *)wire;
		expose->window = (uint32_t)event->xexpose.window;
		expose->x = (uint16_t)event->xexpose.x;
		expose->y = (uint16_t)event->xexpose.y;
		expose->width = (uint16_t)event->xexpose.width;
		expose->height = (uint16_t)event->xexpose.height;
		expose->count = (uint16_t)event->xexpose.count;
		break;
	}
	case GraphicsExpose: {
		xcb_graphics_exposure_event_t *expose;

		expose = (xcb_graphics_exposure_event_t *)wire;
		expose->drawable = (uint32_t)event->xgraphicsexpose.drawable;
		expose->x = (uint16_t)event->xgraphicsexpose.x;
		expose->y = (uint16_t)event->xgraphicsexpose.y;
		expose->width = (uint16_t)event->xgraphicsexpose.width;
		expose->height = (uint16_t)event->xgraphicsexpose.height;
		expose->minor_opcode = (uint16_t)event->xgraphicsexpose.minor_code;
		expose->major_opcode = (uint8_t)event->xgraphicsexpose.major_code;
		expose->count = (uint16_t)event->xgraphicsexpose.count;
		break;
	}
	case NoExpose: {
		xcb_no_exposure_event_t *expose;

		expose = (xcb_no_exposure_event_t *)wire;
		expose->drawable = (uint32_t)event->xnoexpose.drawable;
		expose->minor_opcode = (uint16_t)event->xnoexpose.minor_code;
		expose->major_opcode = (uint8_t)event->xnoexpose.major_code;
		break;
	}
	case ConfigureNotify: {
		xcb_configure_notify_event_t *configure;

		configure = (xcb_configure_notify_event_t *)wire;
		configure->event = (uint32_t)event->xconfigure.event;
		configure->window = (uint32_t)event->xconfigure.window;
		configure->above_sibling = (uint32_t)event->xconfigure.above;
		configure->x = (int16_t)event->xconfigure.x;
		configure->y = (int16_t)event->xconfigure.y;
		configure->width = (uint16_t)event->xconfigure.width;
		configure->height = (uint16_t)event->xconfigure.height;
		configure->border_width = (uint16_t)event->xconfigure.border_width;
		configure->override_redirect = event->xconfigure.override_redirect;
		break;
	}
	case MapNotify: {
		xcb_map_notify_event_t *map;

		map = (xcb_map_notify_event_t *)wire;
		map->event = (uint32_t)event->xmap.event;
		map->window = (uint32_t)event->xmap.window;
		map->override_redirect = event->xmap.override_redirect;
		break;
	}
	case UnmapNotify: {
		xcb_unmap_notify_event_t *unmap;

		unmap = (xcb_unmap_notify_event_t *)wire;
		unmap->event = (uint32_t)event->xunmap.event;
		unmap->window = (uint32_t)event->xunmap.window;
		unmap->from_configure = event->xunmap.from_configure;
		break;
	}
	case DestroyNotify: {
		xcb_destroy_notify_event_t *destroy;

		destroy = (xcb_destroy_notify_event_t *)wire;
		destroy->event = (uint32_t)event->xdestroywindow.event;
		destroy->window = (uint32_t)event->xdestroywindow.window;
		break;
	}
	default:
		return (_XUnknownNativeEvent(event->xany.display, (XEvent *)event,
		    wire));
	}
	return (1);
}

int
x4XcbNativeEvent(x4_display_t *display, const XEvent *event)
{
	xEvent wire;

	if (display->xcb == NULL || !display->xcb->owns_events) {
		return (0);
	}
	if (!native_wire(event, &wire)) {
		return (0);
	}
	event_queue(display->xcb, &wire, sizeof(wire), event->xany.serial);
	return (1);
}

static xcb_generic_event_t *
event_read(xcb_connection_t *connection, int pump, int wait)
{
	struct pollfd ready;
	x4_xcb_event_t *entry;
	xcb_generic_event_t *result;
	Display *display;
	int status;

	if (connection == NULL || connection->display == NULL) {
		return (NULL);
	}
	display = &connection->display->public;
	ready.fd = display->fd;
	ready.events = POLLIN;
	ready.revents = 0;
	for (;;) {
		XLockDisplay(display);
		if (pump) {
			(void)x4PumpEvents(connection->display);
		}
		entry = connection->head;
		if (entry != NULL) {
			connection->head = entry->next;
			if (connection->head == NULL) {
				connection->tail = NULL;
			}
			result = entry->event;
			free(entry);
			XUnlockDisplay(display);
			return (result);
		}
		status = connection->display->dead ||
		    __atomic_load_n(&connection->error, __ATOMIC_ACQUIRE) != 0;
		XUnlockDisplay(display);
		if (!wait || status) {
			return (NULL);
		}
		status = poll(&ready, 1, 1000);
		if (status < 0 && errno != EINTR) {
			return (NULL);
		}
	}
}

xcb_generic_event_t *
xcb_poll_for_event(xcb_connection_t *connection)
{
	return (event_read(connection, 1, 0));
}

xcb_generic_event_t *
xcb_poll_for_queued_event(xcb_connection_t *connection)
{
	return (event_read(connection, 0, 0));
}

xcb_generic_event_t *
xcb_wait_for_event(xcb_connection_t *connection)
{
	return (event_read(connection, 1, 1));
}

xcb_special_event_t *
xcb_register_for_special_xge(xcb_connection_t *connection,
    xcb_extension_t *extension, uint32_t id, uint32_t *stamp)
{
	(void)connection;
	(void)extension;
	(void)id;
	(void)stamp;
	errno = ENOTSUP;
	return (NULL);
}

void
xcb_unregister_for_special_event(xcb_connection_t *connection,
    xcb_special_event_t *event)
{
	(void)connection;
	(void)event;
}

xcb_generic_event_t *
xcb_poll_for_special_event(xcb_connection_t *connection,
    xcb_special_event_t *event)
{
	(void)connection;
	(void)event;
	errno = ENOTSUP;
	return (NULL);
}

xcb_generic_event_t *
xcb_wait_for_special_event(xcb_connection_t *connection,
    xcb_special_event_t *event)
{
	return (xcb_poll_for_special_event(connection, event));
}

int
xcb_take_socket(xcb_connection_t *connection, void (*callback)(void *),
    void *closure, int flags, uint64_t *sent)
{
	(void)connection;
	(void)callback;
	(void)closure;
	(void)flags;
	(void)sent;
	errno = ENOTSUP;
	return (0);
}

int
xcb_writev(xcb_connection_t *connection, struct iovec *vector, int count,
    uint64_t requests)
{
	(void)connection;
	(void)vector;
	(void)count;
	(void)requests;
	errno = ENOTSUP;
	return (0);
}

uint64_t
xcb_total_read(xcb_connection_t *connection)
{
	uint64_t result;

	if (connection == NULL || connection->display == NULL) {
		return (0);
	}
	XLockDisplay(&connection->display->public);
	result = connection->read;
	XUnlockDisplay(&connection->display->public);
	return (result);
}

uint64_t
xcb_total_written(xcb_connection_t *connection)
{
	uint64_t result;

	if (connection == NULL || connection->display == NULL) {
		return (0);
	}
	XLockDisplay(&connection->display->public);
	result = connection->written;
	XUnlockDisplay(&connection->display->public);
	return (result);
}
