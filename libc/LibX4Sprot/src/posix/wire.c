/* !DEFINES!

$define %func wire_transfer as function with args x4_display_t *display, const
	void *bytes, size_t length, unsigned long serial
$define %func x4WireExchange as function with args x4_display_t *,
	const void *, size_t, unsigned long, x4_wire_reply_t **
$define %func wire_append as function with args Display *public, const void
	*bytes, size_t length
$define %func x4WireData as function with args Display *public, const void
	*bytes, size_t length
$define %func x4WireDrain as procedure with args Display *public
$define %func _XGetRequest as function with args Display *public, CARD8
	opcode, size_t length
$define %func _XFlush as procedure with args Display *public
$define %func _XSend as procedure with args Display *public, const char
	*bytes, long length
$define %func _XData32 as function with args Display *public, const long
	*values, unsigned length
$define %func _XReply as function with args Display *public, xReply *result,
	int extra, Bool discard
$define %func _XRead as function with args Display *public, char *bytes, long
	length
$define %func _XReadPad as procedure with args Display *public, char *bytes,
	long length
$define %func _XRead32 as procedure with args Display *public, long *values,
	long length
$define %func _XEatData as procedure with args Display *display, unsigned long
	length
$define %func _XEatDataWords as procedure with args Display *display, unsigned
	long words
$define %func _XAllocID as function with args Display *display
$define %func _XAllocIDs as procedure with args Display *display, XID *ids,
	int count
$define %func _XAllocScratch as function with args Display *display, unsigned
	long size
$define %func _XAllocTemp as function with args Display *display, unsigned
	long size
$define %func _XFreeTemp as procedure with args Display *display, char *bytes,
	unsigned long size
$define %func _XVIDtoVisual as function with args Display *display, VisualID
	id
$define %func _XSetLastRequestRead as function with args Display *display,
	xGenericReply *reply
$define %func _XError as function with args Display *display, xError *wire
$define %func _XIOError as function with args Display *display
$define %func _XDeqAsyncHandler as procedure with args Display *display,
	_XAsyncHandler *handler
$define %func _XAsyncErrorHandler as function with args Display *display,
	xReply *reply, char *bytes, int length, XPointer data
$define %func _XGetAsyncReply as function with args Display *display, char
	*result, xReply *reply, char *bytes, int length, int extra, Bool discard
$define %func _XGetAsyncData as procedure with args Display *display, char
	*result, char *bytes, int length, int skip, int count, int discard
$define %func _XWireToEvent as function with args Display *display, XEvent
	*event, xEvent *wire
$define %func _XUnknownWireEvent as function with args Display *display,
	XEvent *event, xEvent *wire
$define %func _XUnknownNativeEvent as function with args Display *display,
	XEvent *event, xEvent *wire
$define %func _XEnq as procedure with args Display *display, xEvent *wire
$define %func _XDeq as procedure with args Display *display, _XQEvent
	*previous, _XQEvent *entry
$define %func _XEventsQueued as function with args Display *display, int mode
$define %func _XReadEvents as procedure with args Display *display
$define %func x4WireClose as procedure with args x4_display_t *display

*/

/* !SPACE!

$space %internal wire_transfer, wire_append
$space %internal x4WireExchange
$space %internal x4WireData, x4WireDrain
$space %export _XGetRequest, _XFlush, _XSend, _XData32, _XReply
$space %export _XRead, _XReadPad, _XRead32, _XEatData, _XEatDataWords
$space %export _XAllocID, _XAllocIDs, _XAllocScratch, _XAllocTemp, _XFreeTemp
$space %export _XVIDtoVisual, _XSetLastRequestRead, _XError, _XIOError
$space %export _XDeqAsyncHandler, _XAsyncErrorHandler, _XGetAsyncReply
$space %export _XGetAsyncData, _XWireToEvent, _XUnknownWireEvent
$space %export _XUnknownNativeEvent, _XEnq, _XDeq, _XEventsQueued,
	_XReadEvents
$space %internal x4WireClose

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

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int
x4WireExchange(x4_display_t *display, const void *bytes, size_t length,
    unsigned long serial, x4_wire_reply_t **result)
{
	x4_packet_t reply;
	unsigned char body[X4_PACKET_BYTES];
	x4_wire_reply_t *entry;
	uint32_t header[4], read_args[2], total;
	xGenericReply generic;
	size_t offset, chunk;

	*result = NULL;
	if (length < 4 || length > UINT32_MAX) {
		return (-1);
	}
	header[0] = (uint32_t)length;
	header[2] = (uint32_t)serial;
	header[3] = (uint32_t)(serial >> 32);
	for (offset = 0; offset < length; offset += chunk) {
		chunk = length - offset;
		if (chunk > sizeof(body) - sizeof(header)) {
			chunk = sizeof(body) - sizeof(header);
		}
		header[1] = (uint32_t)offset;
		memcpy(body, header, sizeof(header));
		memcpy(body + sizeof(header),
		    (const unsigned char *)bytes + offset, chunk);
		if (x4Rpc(display, X4_OP_X11_CHUNK, 0, body,
		    sizeof(header) + chunk, &reply) != 0) {
			return (-1);
		}
	}
	if (reply.length != X4_PACKET_HEADER + sizeof(total)) {
		return (-1);
	}
	memcpy(&total, reply.data, sizeof(total));
	if (total == 0) {
		return (0);
	}
	if (total < 32) {
		return (-1);
	}
	entry = calloc(1, sizeof(*entry));
	if (entry == NULL) {
		return (-1);
	}
	entry->bytes = malloc(total);
	if (entry->bytes == NULL) {
		free(entry);
		return (-1);
	}
	entry->length = total;
	entry->serial = serial;
	for (offset = 0; offset < total; offset += chunk) {
		chunk = total - offset;
		if (chunk > X4_PACKET_BYTES) {
			chunk = X4_PACKET_BYTES;
		}
		read_args[0] = (uint32_t)offset;
		read_args[1] = (uint32_t)chunk;
		if (x4Rpc(display, X4_OP_X11_READ, 0, read_args,
		    sizeof(read_args), &reply) != 0 ||
		    reply.length != X4_PACKET_HEADER + chunk) {
			free(entry->bytes);
			free(entry);
			return (-1);
		}
		memcpy(entry->bytes + offset, reply.data, chunk);
	}
	memcpy(&generic, entry->bytes, sizeof(generic));
	if (generic.sequenceNumber != (CARD16)serial ||
	    (generic.type == 0 ? total != 32 :
	    generic.type != X_Reply || (uint64_t)generic.length * 4 + 32 != total)) {
		free(entry->bytes);
		free(entry);
		return (-1);
	}
	*result = entry;
	return (0);
}

static int
wire_transfer(x4_display_t *display, const void *bytes, size_t length,
    unsigned long serial)
{
	x4_wire_reply_t *entry;

	if (x4WireExchange(display, bytes, length, serial, &entry) != 0) {
		return (-1);
	}
	if (entry == NULL) {
		return (0);
	}
	if (display->wire_tail != NULL) {
		display->wire_tail->next = entry;
	} else {
		display->wire_head = entry;
	}
	display->wire_tail = entry;
	return (0);
}

void *
_XGetRequest(Display *public, CARD8 opcode, size_t length)
{
	x4_display_t *display;
	xReq *request;
	size_t available;

	display = (x4_display_t *)public;
	if (length < sizeof(*request) || length % 4 != 0 ||
	    length > (size_t)public->max_request_size * 4) {
		errno = EINVAL;
		return (NULL);
	}
	available = (size_t)(public->bufmax - public->bufptr);
	if (length > available) {
		_XFlush(public);
	}
	if (display->dead) {
		return (NULL);
	}
	if (public->bufptr == public->buffer) {
		display->wire_first = public->request + 1;
	}
	request = (xReq *)public->bufptr;
	memset(request, 0, length);
	request->reqType = opcode;
	request->length = (CARD16)(length / 4);
	public->last_req = (char *)request;
	public->bufptr += length;
	public->request++;
	return (request);
}

void
_XFlush(Display *public)
{
	x4_display_t *display;
	_XExtension *extension;
	xReq header;
	size_t offset, length, buffered;
	unsigned long serial;

	display = (x4_display_t *)public;
	if (display->wire_flushing || public->buffer == NULL ||
	    public->bufptr == public->buffer) {
		return;
	}
	display->wire_flushing = 1;
	buffered = (size_t)(public->bufptr - public->buffer);
	for (extension = public->ext_procs; extension != NULL;
	    extension = extension->next) {
		if (extension->before_flush != NULL) {
			extension->before_flush(public, &extension->codes,
			    public->buffer, (long)buffered);
		}
	}
	serial = display->wire_first;
	offset = 0;
	while (offset < buffered && !display->dead) {
		if (buffered - offset < sizeof(header)) {
			display->dead = 1;
			break;
		}
		memcpy(&header, public->buffer + offset, sizeof(header));
		length = (size_t)header.length * 4;
		if (length < sizeof(header) || length > buffered - offset ||
		    wire_transfer(display, public->buffer + offset,
		    length, serial++) != 0) {
			display->dead = 1;
			break;
		}
		offset += length;
	}
	public->bufptr = public->buffer;
	public->last_req = public->buffer;
	display->wire_flushing = 0;
	x4AfterRequest(public);
	if (display->dead) {
		(void)_XIOError(public);
	}
}

static int
wire_append(Display *public, const void *bytes, size_t length)
{
	char *allocation;
	size_t used, capacity, last;

	used = (size_t)(public->bufptr - public->buffer);
	capacity = (size_t)(public->bufmax - public->buffer);
	last = (size_t)(public->last_req - public->buffer);
	if (length > SIZE_MAX - used) {
		return (-1);
	}
	if (used + length > capacity) {
		allocation = realloc(public->buffer, used + length);
		if (allocation == NULL) {
			return (-1);
		}
		public->buffer = allocation;
		public->bufptr = allocation + used;
		public->last_req = allocation + last;
		public->bufmax = allocation + used + length;
	}
	if (bytes != NULL) {
		memcpy(public->bufptr, bytes, length);
	} else {
		memset(public->bufptr, 0, length);
	}
	public->bufptr += length;
	return (0);
}

int
x4WireData(Display *public, const void *bytes, size_t length)
{
	if (wire_append(public, bytes, length) != 0 ||
	    wire_append(public, NULL, (4 - (length & 3)) & 3) != 0) {
		return (-1);
	}
	return (0);
}

void
x4WireDrain(Display *public)
{
	x4_display_t *display;
	x4_wire_reply_t *entry, **link, *previous;
	_XAsyncHandler *handler, *next;
	int handled;

	display = (x4_display_t *)public;
	previous = NULL;
	for (link = &display->wire_head; *link != NULL;) {
		entry = *link;
		handled = 0;
		for (handler = public->async_handlers; handler != NULL;
		    handler = next) {
			next = handler->next;
			if (handler->handler(public, (xReply *)entry->bytes,
			    (char *)entry->bytes, (int)entry->length, handler->data)) {
				handled = 1;
				break;
			}
		}
		if (!handled && entry->bytes[0] == 0) {
			(void)_XError(public, (xError *)entry->bytes);
			handled = 1;
		}
		if (handled) {
			*link = entry->next;
			if (display->wire_tail == entry) {
				display->wire_tail = previous;
			}
			free(entry->bytes);
			free(entry);
		} else {
			previous = entry;
			link = &entry->next;
		}
	}
}

void
_XSend(Display *public, const char *bytes, long length)
{
	if (length < 0 || (length != 0 && bytes == NULL) ||
	    wire_append(public, bytes, (size_t)length) != 0 ||
	    wire_append(public, NULL, (4 - ((size_t)length & 3)) & 3) != 0) {
		(void)_XIOError(public);
		return;
	}
	_XFlush(public);
}

int
_XData32(Display *public, const long *values, unsigned length)
{
	uint32_t packed;
	unsigned offset;

	if (length % 4 != 0 || (length != 0 && values == NULL)) {
		return (-1);
	}
	for (offset = 0; offset < length / 4; offset++) {
		packed = (uint32_t)values[offset];
		if (wire_append(public, &packed, sizeof(packed)) != 0) {
			(void)_XIOError(public);
			return (-1);
		}
	}
	return (0);
}

Status
_XReply(Display *public, xReply *result, int extra, Bool discard)
{
	x4_display_t *display;
	x4_wire_reply_t *entry, **link, *previous;
	_XAsyncHandler *handler, *next;
	size_t count;
	unsigned long serial;
	int handled;

	display = (x4_display_t *)public;
	serial = public->request;
	_XFlush(public);
	if (extra < 0 || display->wire_read != NULL) {
		return (0);
	}
	previous = NULL;
	for (link = &display->wire_head; *link != NULL;) {
		entry = *link;
		if (entry->serial == serial) {
			*link = entry->next;
			if (display->wire_tail == entry) {
				display->wire_tail = previous;
			}
			count = 32u + (size_t)extra * 4u;
			if (entry->bytes[0] == 0) {
				(void)_XError(public, (xError *)entry->bytes);
				free(entry->bytes);
				free(entry);
				return (0);
			}
			if (count > entry->length) {
				free(entry->bytes);
				free(entry);
				(void)_XIOError(public);
				return (0);
			}
			memcpy(result, entry->bytes, count);
			public->last_request_read = entry->serial;
			entry->offset = count;
			if (discard || entry->offset == entry->length) {
				free(entry->bytes);
				free(entry);
			} else {
				display->wire_read = entry;
			}
			return (1);
		}
		handled = 0;
		for (handler = public->async_handlers; handler != NULL;
		    handler = next) {
			next = handler->next;
			if (handler->handler(public, (xReply *)entry->bytes,
			    (char *)entry->bytes, (int)entry->length,
			    handler->data)) {
				handled = 1;
				break;
			}
		}
		if (!handled && entry->bytes[0] == 0) {
			(void)_XError(public, (xError *)entry->bytes);
			handled = 1;
		}
		if (handled) {
			*link = entry->next;
			if (display->wire_tail == entry) {
				display->wire_tail = previous;
			}
			free(entry->bytes);
			free(entry);
		} else {
			previous = entry;
			link = &entry->next;
		}
	}
	return (0);
}

int
_XRead(Display *public, char *bytes, long length)
{
	x4_display_t *display;
	x4_wire_reply_t *entry;

	display = (x4_display_t *)public;
	entry = display->wire_read;
	if (length == 0) {
		return (0);
	}
	if (length < 0 || entry == NULL ||
	    (size_t)length > entry->length - entry->offset) {
		return (_XIOError(public));
	}
	if (bytes != NULL) {
		memcpy(bytes, entry->bytes + entry->offset, (size_t)length);
	}
	entry->offset += (size_t)length;
	if (entry->offset == entry->length) {
		display->wire_read = NULL;
		free(entry->bytes);
		free(entry);
	}
	return (0);
}

void
_XReadPad(Display *public, char *bytes, long length)
{
	if (_XRead(public, bytes, length) == 0) {
		(void)_XRead(public, NULL, (4 - (length & 3)) & 3);
	}
}

void
_XRead32(Display *public, long *values, long length)
{
	uint32_t packed;
	long index;

	if (length < 0 || length % 4 != 0) {
		(void)_XIOError(public);
		return;
	}
	for (index = 0; index < length / 4; index++) {
		(void)_XRead(public, (char *)&packed, sizeof(packed));
		values[index] = (long)packed;
	}
}

void
_XEatData(Display *display, unsigned long length)
{
	if (length > LONG_MAX) {
		(void)_XIOError(display);
		return;
	}
	(void)_XRead(display, NULL, (long)length);
}

void
_XEatDataWords(Display *display, unsigned long words)
{
	if (words > LONG_MAX / 4) {
		(void)_XIOError(display);
		return;
	}
	_XEatData(display, words * 4);
}

XID
_XAllocID(Display *display)
{
	XID result;

	XLockDisplay(display);
	if (display->resource_id >= display->resource_mask) {
		XUnlockDisplay(display);
		return (None);
	}
	result = display->resource_base | ++display->resource_id;
	XUnlockDisplay(display);
	return (result);
}

void
_XAllocIDs(Display *display, XID *ids, int count)
{
	int index;

	for (index = 0; index < count; index++) {
		ids[index] = _XAllocID(display);
	}
}

char *
_XAllocScratch(Display *display, unsigned long size)
{
	char *allocation;

	if (size > display->scratch_length) {
		allocation = realloc(display->scratch_buffer, size);
		if (allocation == NULL) {
			return (NULL);
		}
		display->scratch_buffer = allocation;
		display->scratch_length = size;
	}
	return (display->scratch_buffer);
}

char *
_XAllocTemp(Display *display, unsigned long size)
{
	(void)display;
	return (malloc(size != 0 ? size : 1));
}

void
_XFreeTemp(Display *display, char *bytes, unsigned long size)
{
	(void)display;
	(void)size;
	free(bytes);
}

Visual *
_XVIDtoVisual(Display *display, VisualID id)
{
	Screen *screen;
	int i, j, k;

	for (i = 0; i < display->nscreens; i++) {
		screen = &display->screens[i];
		for (j = 0; j < screen->ndepths; j++) {
			for (k = 0; k < screen->depths[j].nvisuals; k++) {
				if (screen->depths[j].visuals[k].visualid == id) {
					return (&screen->depths[j].visuals[k]);
				}
			}
		}
	}
	return (NULL);
}

unsigned long
_XSetLastRequestRead(Display *display, xGenericReply *reply)
{
	unsigned long sequence;

	sequence = (display->request & ~0xfffful) |
	    reply->sequenceNumber;
	if (sequence > display->request && sequence >= 0x10000ul) {
		sequence -= 0x10000ul;
	}
	if (sequence <= display->request && sequence > display->last_request_read) {
		display->last_request_read = sequence;
	}
	return (sequence);
}

int
_XError(Display *display, xError *wire)
{
	XErrorEvent event;
	_XExtension *extension;
	int result;

	memset(&event, 0, sizeof(event));
	event.display = display;
	event.serial = _XSetLastRequestRead(display, (xGenericReply *)wire);
	event.resourceid = wire->resourceID;
	event.error_code = wire->errorCode;
	event.request_code = wire->majorCode;
	event.minor_code = wire->minorCode;
	for (extension = display->ext_procs; extension != NULL;
	    extension = extension->next) {
		if (extension->error != NULL &&
		    extension->codes.major_opcode == wire->majorCode) {
			result = 0;
			if (extension->error(display, wire,
			    &extension->codes, &result)) {
				return (result);
			}
		}
	}
	if (display->error_vec != NULL &&
	    display->error_vec[wire->errorCode] != NULL) {
		(void)display->error_vec[wire->errorCode](display, &event, wire);
	}
	if (_XErrorFunction != NULL) {
		return (_XErrorFunction(display, &event));
	}
	(void)fprintf(stderr, "LibX4Sprot: X error %u request %u.%u "
	    "on resource %#lx serial %lu\n", event.error_code,
	    event.request_code, event.minor_code, event.resourceid, event.serial);
	return (0);
}

int
_XIOError(Display *display)
{
	((x4_display_t *)display)->dead = 1;
	if (_XIOErrorFunction != NULL) {
		(void)_XIOErrorFunction(display);
	}
	exit(1);
}

void
_XDeqAsyncHandler(Display *display, _XAsyncHandler *handler)
{
	_XAsyncHandler **link;

	for (link = &display->async_handlers; *link != NULL;
	    link = &(*link)->next) {
		if (*link == handler) {
			*link = handler->next;
			return;
		}
	}
}

Bool
_XAsyncErrorHandler(Display *display, xReply *reply, char *bytes,
    int length, XPointer data)
{
	_XAsyncErrorState *state;
	xError *error;
	unsigned long serial;

	(void)bytes;
	(void)length;
	state = (_XAsyncErrorState *)data;
	error = (xError *)reply;
	serial = _XSetLastRequestRead(display, &reply->generic);
	if (error->type != 0 || serial < state->min_sequence_number ||
	    serial > state->max_sequence_number ||
	    (state->error_code != 0 && state->error_code != error->errorCode) ||
	    (state->major_opcode != 0 &&
	    state->major_opcode != error->majorCode) ||
	    (state->minor_opcode != 0 &&
	    state->minor_opcode != error->minorCode)) {
		return (False);
	}
	state->last_error_received = error->errorCode;
	state->error_count++;
	return (True);
}

char *
_XGetAsyncReply(Display *display, char *result, xReply *reply,
    char *bytes, int length, int extra, Bool discard)
{
	size_t count, available, total;
	char *returned;

	if (extra < 0 || length < 0 || (unsigned)extra > reply->generic.length) {
		(void)_XIOError(display);
		return (NULL);
	}
	count = 32u + (size_t)extra * 4u;
	total = 32u + (size_t)reply->generic.length * 4u;
	available = (size_t)length;
	returned = extra == 0 ? (char *)reply : bytes;
	if (extra != 0 && count > available) {
		if (result == NULL) {
			(void)_XIOError(display);
			return (NULL);
		}
		memcpy(result, bytes, available);
		(void)_XRead(display, result + available, (long)(count - available));
		available = count;
		returned = result;
	}
	if (discard && total > available) {
		_XEatData(display, total - available);
	}
	return (returned);
}

void
_XGetAsyncData(Display *display, char *result, char *bytes,
    int length, int skip, int count, int discard)
{
	size_t available, copied, consumed;

	if (skip < 0 || count < 0 || length < 0 || discard < 0) {
		(void)_XIOError(display);
		return;
	}
	available = skip < length ? (size_t)(length - skip) : 0;
	copied = (size_t)count < available ? (size_t)count : available;
	if (result != NULL && copied != 0) {
		memcpy(result, bytes + skip, copied);
	}
	if ((size_t)count > copied) {
		(void)_XRead(display, result != NULL ? result + copied : NULL,
		    (long)((size_t)count - copied));
	}
	consumed = (size_t)count > available ? (size_t)count : available;
	if ((size_t)discard > consumed) {
		_XEatData(display, (size_t)discard - consumed);
	}
}

Bool
_XWireToEvent(Display *display, XEvent *event, xEvent *wire)
{
	uint32_t packed;
	int index;

	memset(event, 0, sizeof(*event));
	event->type = wire->u.u.type & 0x7f;
	event->xany.display = display;
	event->xany.serial = _XSetLastRequestRead(display,
	    (xGenericReply *)wire);
	event->xany.send_event = (wire->u.u.type & 0x80) != 0;
	switch (event->type) {
	case ClientMessage:
		event->xclient.window = wire->u.clientMessage.window;
		event->xclient.message_type = wire->u.clientMessage.u.b.type;
		event->xclient.format = wire->u.u.detail;
		if (event->xclient.format == 8) {
			memcpy(event->xclient.data.b, wire->u.clientMessage.u.b.bytes, 20);
		} else if (event->xclient.format == 16) {
			memcpy(event->xclient.data.s,
			    &wire->u.clientMessage.u.s.shorts0, 20);
		} else if (event->xclient.format == 32) {
			for (index = 0; index < 5; index++) {
				memcpy(&packed, (unsigned char *)
				    &wire->u.clientMessage.u.l.longs0 + index * 4, 4);
				event->xclient.data.l[index] = (long)(int32_t)packed;
			}
		} else {
			return (False);
		}
		break;
	case PropertyNotify:
		event->xproperty.window = wire->u.property.window;
		event->xproperty.atom = wire->u.property.atom;
		event->xproperty.time = wire->u.property.time;
		event->xproperty.state = wire->u.property.state;
		break;
	case SelectionClear:
		event->xselectionclear.window = wire->u.selectionClear.window;
		event->xselectionclear.selection = wire->u.selectionClear.atom;
		event->xselectionclear.time = wire->u.selectionClear.time;
		break;
	case SelectionRequest:
		event->xselectionrequest.owner = wire->u.selectionRequest.owner;
		event->xselectionrequest.requestor =
		    wire->u.selectionRequest.requestor;
		event->xselectionrequest.selection =
		    wire->u.selectionRequest.selection;
		event->xselectionrequest.target = wire->u.selectionRequest.target;
		event->xselectionrequest.property =
		    wire->u.selectionRequest.property;
		event->xselectionrequest.time = wire->u.selectionRequest.time;
		break;
	case SelectionNotify:
		event->xselection.requestor = wire->u.selectionNotify.requestor;
		event->xselection.selection = wire->u.selectionNotify.selection;
		event->xselection.target = wire->u.selectionNotify.target;
		event->xselection.property = wire->u.selectionNotify.property;
		event->xselection.time = wire->u.selectionNotify.time;
		break;
	default:
		return (False);
	}
	return (True);
}

Bool
_XUnknownWireEvent(Display *display, XEvent *event, xEvent *wire)
{
	(void)display;
	(void)event;
	(void)wire;
	return (False);
}

Status
_XUnknownNativeEvent(Display *display, XEvent *event, xEvent *wire)
{
	uint32_t packed;
	int index;

	(void)display;
	memset(wire, 0, sizeof(*wire));
	wire->u.u.type = (BYTE)(event->type | (event->xany.send_event ? 0x80 : 0));
	wire->u.u.sequenceNumber = (CARD16)event->xany.serial;
	switch (event->type) {
	case ClientMessage:
		wire->u.u.detail = (BYTE)event->xclient.format;
		wire->u.clientMessage.window = (CARD32)event->xclient.window;
		wire->u.clientMessage.u.b.type = (CARD32)event->xclient.message_type;
		if (event->xclient.format == 8) {
			memcpy(wire->u.clientMessage.u.b.bytes, event->xclient.data.b, 20);
		} else if (event->xclient.format == 16) {
			memcpy(&wire->u.clientMessage.u.s.shorts0,
			    event->xclient.data.s, 20);
		} else if (event->xclient.format == 32) {
			for (index = 0; index < 5; index++) {
				packed = (uint32_t)event->xclient.data.l[index];
				memcpy((unsigned char *)&wire->u.clientMessage.u.l.longs0 +
				    index * 4, &packed, 4);
			}
		} else {
			return (0);
		}
		return (1);
	case SelectionNotify:
		wire->u.selectionNotify.requestor = (CARD32)event->xselection.requestor;
		wire->u.selectionNotify.selection = (CARD32)event->xselection.selection;
		wire->u.selectionNotify.target = (CARD32)event->xselection.target;
		wire->u.selectionNotify.property = (CARD32)event->xselection.property;
		wire->u.selectionNotify.time = (CARD32)event->xselection.time;
		return (1);
	default:
		return (0);
	}
}

void
_XEnq(Display *display, xEvent *wire)
{
	XEvent event;
	int type;
	Bool result;

	type = wire->u.u.type & 0x7f;
	result = display->event_vec[type] != NULL ?
	    display->event_vec[type](display, &event, wire) :
	    _XWireToEvent(display, &event, wire);
	if (result) {
		(void)pthread_mutex_lock(&((x4_display_t *)display)->state);
		(void)x4QueueEvent((x4_display_t *)display, &event);
		(void)pthread_mutex_unlock(&((x4_display_t *)display)->state);
	}
}

void
_XDeq(Display *display, _XQEvent *previous, _XQEvent *entry)
{
	if (previous != NULL) {
		previous->next = entry->next;
	} else {
		display->head = entry->next;
	}
	if (display->tail == entry) {
		display->tail = previous;
	}
	display->qlen--;
	free(entry);
}

int
_XEventsQueued(Display *display, int mode)
{
	return (XEventsQueued(display, mode));
}

void
_XReadEvents(Display *display)
{
	XEvent event;

	(void)XPeekEvent(display, &event);
}

void
x4WireClose(x4_display_t *display)
{
	x4_wire_reply_t *reply;
	_XExtension *extension;

	while (display->public.ext_procs != NULL) {
		extension = display->public.ext_procs;
		if (extension->close_display != NULL) {
			(void)extension->close_display(&display->public,
			    &extension->codes);
		}
		display->public.ext_procs = extension->next;
		free(extension->name);
		free(extension);
	}
	while (display->wire_head != NULL) {
		reply = display->wire_head;
		display->wire_head = reply->next;
		free(reply->bytes);
		free(reply);
	}
	if (display->wire_read != NULL) {
		free(display->wire_read->bytes);
		free(display->wire_read);
	}
	free(display->public.buffer);
	free(display->public.scratch_buffer);
	free(display->public.error_vec);
}
