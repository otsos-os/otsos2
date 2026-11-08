/* !DEFINES!

$define %type x4_property as shared typed window property bytes
$define %type x4_selection as selection owner and last change time
$define %type x4_interest as per-client window event subscription
$define %type x4_wire_event as pending 32-byte protocol event
$define %type x4_x11 as request assembly, reply storage and event queue
$define %func server_time as function with args void
$define %func window_owner as function with args x4_peer_t *peer, uint32_t id
$define %func atom_valid as function with args uint32_t atom
$define %func queue_event as function with args x4_peer_t *peer, const xEvent
	*event
$define %func property_notify as function with args x4_peer_t *peer, uint32_t
	window, uint32_t atom, int state
$define %func property_find as function with args uint32_t window, uint32_t
	atom
$define %func property_change as function with args x4_peer_t *peer, const
	xChangePropertyReq *request
$define %func property_get as function with args x4_peer_t *peer, const
	xGetPropertyReq *request
$define %func wire_result as function with args x4_peer_t *peer, size_t length
$define %func wire_error as function with args x4_peer_t *peer, int code,
	uint32_t resource
$define %func selection_find as function with args uint32_t atom
$define %func selection_set as function with args x4_peer_t *peer, const
	xSetSelectionOwnerReq *request
$define %func wire_dispatch as function with args x4_peer_t *peer
$define %func x4X11Dispatch as function with args x4_peer_t *peer, const
	x4_packet_t *request, x4_packet_t *reply
$define %func x4X11NextEvent as function with args x4_peer_t *peer,
	x4_packet_t *packet
$define %func x4X11HasEvents as function with args const x4_peer_t *peer
$define %func x4X11Close as procedure with args x4_peer_t *peer
$define %func x4X11GlobalClose as procedure with args void
$define %func x4X11DropWindow as procedure with args uint32_t window

*/

/* !SPACE!

$space %internal server_time, window_owner, atom_valid, queue_event
$space %internal property_notify, property_find, property_change, property_get
$space %internal wire_result, wire_error, selection_find, selection_set
$space %internal wire_dispatch
$space %export x4X11Dispatch, x4X11NextEvent, x4X11Close
$space %export x4X11HasEvents
$space %export x4X11GlobalClose, x4X11DropWindow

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

#include "daemon.h"

#include <X11/X.h>
#include <X11/Xatom.h>
#include <X11/Xproto.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#define X4_ROOT 0xfffffffeu

typedef struct x4_property {
	struct x4_property *next;
	unsigned char *data;
	size_t length;
	uint32_t window, atom, type;
	unsigned int format;
} x4_property_t;

typedef struct x4_selection {
	struct x4_selection *next;
	x4_peer_t *peer;
	uint32_t atom, window, time;
} x4_selection_t;

typedef struct x4_interest {
	struct x4_interest *next;
	uint32_t window, mask;
} x4_interest_t;

typedef struct x4_wire_event {
	struct x4_wire_event *next;
	xEvent event;
} x4_wire_event_t;

struct x4_x11 {
	unsigned char *request, *reply;
	size_t length, received, reply_length;
	uint64_t serial;
	int failed;
	x4_interest_t *interests;
	x4_wire_event_t *head, *tail;
};

static x4_property_t *properties;
static x4_selection_t *selections;

static uint32_t
server_time(void)
{
	struct api_timeinfo information;

	memset(&information, 0, sizeof(information));
	if (sysTimeInfo(&information) != 0) {
		return (0);
	}
	return ((uint32_t)(information.uptime_sec * 1000 +
	    information.uptime_nsec / 1000000));
}

static x4_peer_t *
window_owner(x4_peer_t *peer, uint32_t id)
{
	x4_drawable_t *drawable;
	unsigned int index;

	for (index = 0; index < X4_CLIENT_SLOTS; index++) {
		drawable = x4DrawableFind(&peer->daemon->peers[index], id);
		if (drawable != NULL && drawable->window_class != 0) {
			return (&peer->daemon->peers[index]);
		}
	}
	return (NULL);
}

static int
atom_valid(uint32_t atom)
{
	x4_packet_t request, reply;

	memset(&request, 0, sizeof(request));
	memset(&reply, 0, sizeof(reply));
	request.opcode = X4_OP_ATOM_NAME;
	request.length = X4_PACKET_HEADER + sizeof(atom);
	memcpy(request.data, &atom, sizeof(atom));
	(void)x4AtomsDispatch(&request, &reply);
	return (reply.status == 0);
}

static void
queue_event(x4_peer_t *peer, const xEvent *event)
{
	x4_wire_event_t *entry;
	x4_directory_t *directory;
	uint32_t index;

	if (peer->x11 == NULL) {
		peer->x11 = calloc(1, sizeof(*peer->x11));
	}
	entry = peer->x11 != NULL ? calloc(1, sizeof(*entry)) : NULL;
	if (entry == NULL) {
		directory = peer->daemon->directory;
		index = (uint32_t)(peer - peer->daemon->peers);
		directory->offers[index].error = ENOMEM;
		__atomic_store_n(&directory->offers[index].state,
		    X4_SLOT_FAILED, __ATOMIC_RELEASE);
		__atomic_fetch_add(&peer->channel->responses.changed, 1,
		    __ATOMIC_RELEASE);
		(void)futexWake((uint64_t)(uintptr_t)
		    &peer->channel->responses.changed, UINT32_MAX);
		return;
	}
	entry->event = *event;
	entry->event.u.u.sequenceNumber = (CARD16)peer->x11->serial;
	if (peer->x11->tail != NULL) {
		peer->x11->tail->next = entry;
	} else {
		peer->x11->head = entry;
	}
	peer->x11->tail = entry;
	directory = peer->daemon->directory;
	__atomic_fetch_add(&directory->changed, 1, __ATOMIC_RELEASE);
	(void)futexWake((uint64_t)(uintptr_t)&directory->changed, UINT32_MAX);
}

static void
property_notify(x4_peer_t *peer, uint32_t window, uint32_t atom, int state)
{
	xEvent event;
	x4_interest_t *interest;
	x4_peer_t *recipient;
	unsigned int index;

	memset(&event, 0, sizeof(event));
	event.u.u.type = PropertyNotify;
	event.u.property.window = window;
	event.u.property.atom = atom;
	event.u.property.state = (CARD8)state;
	event.u.property.time = server_time();
	for (index = 0; index < X4_CLIENT_SLOTS; index++) {
		recipient = &peer->daemon->peers[index];
		if (recipient->x11 == NULL) {
			continue;
		}
		for (interest = recipient->x11->interests; interest != NULL;
		    interest = interest->next) {
			if (interest->window == window &&
			    (interest->mask & PropertyChangeMask) != 0) {
				queue_event(recipient, &event);
				break;
			}
		}
	}
}

static x4_property_t **
property_find(uint32_t window, uint32_t atom)
{
	x4_property_t **link;

	for (link = &properties; *link != NULL; link = &(*link)->next) {
		if ((*link)->window == window && (*link)->atom == atom) {
			break;
		}
	}
	return (link);
}

static int
property_change(x4_peer_t *peer, const xChangePropertyReq *request)
{
	x4_property_t *property, **link;
	unsigned char *bytes;
	size_t added, total;
	int created;

	if (request->window != X4_ROOT &&
	    window_owner(peer, request->window) == NULL) {
		return (BadWindow);
	}
	if (!atom_valid(request->property) || !atom_valid(request->type)) {
		return (BadAtom);
	}
	if ((request->format != 8 && request->format != 16 &&
	    request->format != 32) || request->mode > PropModeAppend) {
		return (BadValue);
	}
	added = (size_t)request->nUnits * (request->format / 8);
	if (added > peer->x11->length - sizeof(*request) ||
	    ((added + 3) & ~(size_t)3) !=
	    peer->x11->length - sizeof(*request)) {
		return (BadLength);
	}
	link = property_find(request->window, request->property);
	property = *link;
	created = property == NULL;
	if (!created && request->mode != PropModeReplace &&
	    (property->format != request->format ||
	    property->type != request->type)) {
		return (BadMatch);
	}
	total = added;
	if (!created && request->mode != PropModeReplace) {
		if (property->length > UINT32_MAX - added) {
			return (BadAlloc);
		}
		total += property->length;
	}
	bytes = malloc(total != 0 ? total : 1);
	if (bytes == NULL) {
		return (BadAlloc);
	}
	if (created) {
		property = calloc(1, sizeof(*property));
		if (property == NULL) {
			free(bytes);
			return (BadAlloc);
		}
		property->window = request->window;
		property->atom = request->property;
	}
	if (request->mode == PropModeAppend && !created) {
		memcpy(bytes, property->data, property->length);
		memcpy(bytes + property->length, request + 1, added);
	} else {
		memcpy(bytes, request + 1, added);
		if (request->mode == PropModePrepend && !created) {
			memcpy(bytes + added, property->data, property->length);
		}
	}
	free(property->data);
	property->data = bytes;
	property->length = total;
	property->type = request->type;
	property->format = request->format;
	if (created) {
		property->next = properties;
		properties = property;
	}
	property_notify(peer, property->window, property->atom,
	    PropertyNewValue);
	return (0);
}

static int
wire_result(x4_peer_t *peer, size_t length)
{
	xGenericReply *reply;

	if (length < 32 || length > UINT32_MAX) {
		return (-1);
	}
	peer->x11->reply = calloc(1, length);
	if (peer->x11->reply == NULL) {
		return (-1);
	}
	peer->x11->reply_length = length;
	reply = (xGenericReply *)peer->x11->reply;
	reply->type = X_Reply;
	reply->sequenceNumber = (CARD16)peer->x11->serial;
	reply->length = (CARD32)((length - 32) / 4);
	return (0);
}

static void
wire_error(x4_peer_t *peer, int code, uint32_t resource)
{
	xError *error;

	free(peer->x11->reply);
	peer->x11->reply = NULL;
	peer->x11->reply_length = 0;
	if (wire_result(peer, 32) != 0) {
		peer->x11->failed = 1;
		return;
	}
	error = (xError *)peer->x11->reply;
	error->type = 0;
	error->errorCode = (CARD8)code;
	error->resourceID = resource;
	error->majorCode = peer->x11->request[0];
	error->minorCode = error->majorCode >= 128 ?
	    peer->x11->request[1] : 0;
}

static int
property_get(x4_peer_t *peer, const xGetPropertyReq *request)
{
	x4_property_t *property, **link;
	xGetPropertyReply *reply;
	uint64_t start, maximum;
	size_t count, padded;

	if (request->window != X4_ROOT &&
	    window_owner(peer, request->window) == NULL) {
		return (BadWindow);
	}
	if (!atom_valid(request->property) ||
	    (request->type != AnyPropertyType && !atom_valid(request->type))) {
		return (BadAtom);
	}
	if (request->delete > 1) {
		return (BadValue);
	}
	link = property_find(request->window, request->property);
	property = *link;
	start = (uint64_t)request->longOffset * 4;
	maximum = (uint64_t)request->longLength * 4;
	count = 0;
	if (property != NULL && (request->type == AnyPropertyType ||
	    request->type == property->type)) {
		if (start > property->length) {
			return (BadValue);
		}
		count = property->length - (size_t)start;
		if (count > maximum) {
			count = (size_t)maximum;
		}
	}
	padded = (count + 3) & ~(size_t)3;
	if (wire_result(peer, 32 + padded) != 0) {
		return (BadAlloc);
	}
	reply = (xGetPropertyReply *)peer->x11->reply;
	if (property == NULL) {
		return (0);
	}
	reply->propertyType = property->type;
	reply->format = (CARD8)property->format;
	if (request->type != AnyPropertyType && request->type != property->type) {
		reply->bytesAfter = (CARD32)property->length;
		return (0);
	}
	reply->nItems = (CARD32)(count / (property->format / 8));
	reply->bytesAfter = (CARD32)(property->length - (size_t)start - count);
	memcpy(peer->x11->reply + 32, property->data + (size_t)start, count);
	if (request->delete && reply->bytesAfter == 0) {
		*link = property->next;
		property_notify(peer, property->window, property->atom,
		    PropertyDelete);
		free(property->data);
		free(property);
	}
	return (0);
}

static x4_selection_t *
selection_find(uint32_t atom)
{
	x4_selection_t *selection;

	for (selection = selections; selection != NULL;
	    selection = selection->next) {
		if (selection->atom == atom) {
			break;
		}
	}
	return (selection);
}

static int
selection_set(x4_peer_t *peer, const xSetSelectionOwnerReq *request)
{
	xEvent event;
	x4_selection_t *selection;
	x4_peer_t *owner;
	uint32_t time, now;

	if (!atom_valid(request->selection)) {
		return (BadAtom);
	}
	owner = request->window != None ?
	    window_owner(peer, request->window) : NULL;
	if (request->window != None && owner == NULL) {
		return (BadWindow);
	}
	now = server_time();
	time = request->time != CurrentTime ? request->time : now;
	selection = selection_find(request->selection);
	if ((int32_t)(time - now) > 0 ||
	    (selection != NULL && (int32_t)(time - selection->time) < 0)) {
		return (0);
	}
	if (selection == NULL) {
		selection = calloc(1, sizeof(*selection));
		if (selection == NULL) {
			return (BadAlloc);
		}
		selection->atom = request->selection;
		selection->next = selections;
		selections = selection;
	}
	if (selection->peer != NULL &&
	    (selection->window != request->window || selection->peer != owner)) {
		memset(&event, 0, sizeof(event));
		event.u.u.type = SelectionClear;
		event.u.selectionClear.window = selection->window;
		event.u.selectionClear.atom = selection->atom;
		event.u.selectionClear.time = time;
		queue_event(selection->peer, &event);
	}
	selection->peer = owner;
	selection->window = request->window;
	selection->time = time;
	return (0);
}

static void
wire_dispatch(x4_peer_t *peer)
{
	xEvent event;
	x4_property_t *property, **link;
	x4_selection_t *selection;
	x4_interest_t *interest;
	x4_peer_t *owner, *recipient;
	x4_drawable_t *drawable, *child;
	x4_daemon_t *daemon;
	x4_packet_t atom_request, atom_reply;
	unsigned char *bytes;
	uint32_t atom, count, index, mask;
	int error;

	bytes = peer->x11->request;
	daemon = peer->daemon;
	atom = 0;
	if (daemon == NULL) {
		wire_error(peer, BadImplementation, 0);
		return;
	}
	error = x4GraphicsDispatch(peer, bytes, peer->x11->length, &atom);
	if (error >= 0) {
		if (error != 0) {
			wire_error(peer, error, atom);
		}
		return;
	}
	error = 0;
#define FIXED_REQUEST(type) \
	if (peer->x11->length != sizeof(type)) { \
		error = BadLength; \
		break; \
	}
	switch (bytes[0]) {
	case X_GetGeometry: {
		xGetGeometryReply *geometry;

		FIXED_REQUEST(xResourceReq);
		atom = ((const xResourceReq *)bytes)->id;
		drawable = NULL;
		for (index = 0; index < X4_CLIENT_SLOTS && drawable == NULL; index++) {
			drawable = x4DrawableFind(&daemon->peers[index], atom);
		}
		if (atom != X4_ROOT && drawable == NULL) {
			error = BadDrawable;
			break;
		}
		if (wire_result(peer, 32) != 0) {
			error = BadAlloc;
			break;
		}
		geometry = (xGetGeometryReply *)peer->x11->reply;
		geometry->root = X4_ROOT;
		geometry->depth = (CARD8)(drawable != NULL ? drawable->depth : 24);
		geometry->width = (CARD16)(drawable != NULL ? drawable->width :
		    sprot_display_width(peer->sprot));
		geometry->height = (CARD16)(drawable != NULL ? drawable->height :
		    sprot_display_height(peer->sprot));
		geometry->x = (INT16)(drawable != NULL ? drawable->x : 0);
		geometry->y = (INT16)(drawable != NULL ? drawable->y : 0);
		geometry->borderWidth = (CARD16)(drawable != NULL ? drawable->border : 0);
		break;
	}
	case X_QueryTree: {
		xQueryTreeReply *tree;

		FIXED_REQUEST(xResourceReq);
		atom = ((const xResourceReq *)bytes)->id;
		owner = atom != X4_ROOT ? window_owner(peer, atom) : NULL;
		if (atom != X4_ROOT && owner == NULL) {
			error = BadWindow;
			break;
		}
		count = 0;
		for (index = 0; index < X4_CLIENT_SLOTS; index++) {
			for (child = daemon->peers[index].drawables; child != NULL;
			    child = child->next) {
				count += child->window_class != 0 && child->parent == atom;
			}
		}
		if (count > UINT16_MAX || wire_result(peer, 32 + (size_t)count * 4) != 0) {
			error = BadAlloc;
			break;
		}
		tree = (xQueryTreeReply *)peer->x11->reply;
		tree->root = X4_ROOT;
		tree->parent = owner != NULL ? x4DrawableFind(owner, atom)->parent : None;
		tree->nChildren = (CARD16)count;
		count = 0;
		for (index = 0; index < X4_CLIENT_SLOTS; index++) {
			for (child = daemon->peers[index].drawables; child != NULL;
			    child = child->next) {
				if (child->window_class != 0 && child->parent == atom) {
					memcpy(peer->x11->reply + 32 + (size_t)count++ * 4,
					    &child->id, 4);
				}
			}
		}
		break;
	}
	case X_NoOperation:
		break;
	case X_QueryExtension:
		if (peer->x11->length < sizeof(xQueryExtensionReq) ||
		    peer->x11->length != sizeof(xQueryExtensionReq) +
		    ((((xQueryExtensionReq *)bytes)->nbytes + 3u) & ~3u)) {
			error = BadLength;
			break;
		}
		/* No extension is advertised before its protocol is implemented. */
		if (wire_result(peer, 32) != 0) {
			error = BadAlloc;
		}
		break;
	case X_ListExtensions:
		FIXED_REQUEST(xReq);
		if (wire_result(peer, 32) != 0) {
			error = BadAlloc;
		}
		break;
	case X_ChangeProperty:
		if (peer->x11->length < sizeof(xChangePropertyReq)) {
			error = BadLength;
			break;
		}
		error = property_change(peer, (const xChangePropertyReq *)bytes);
		break;
	case X_GetProperty:
		FIXED_REQUEST(xGetPropertyReq);
		error = property_get(peer, (const xGetPropertyReq *)bytes);
		break;
	case X_DeleteProperty:
		FIXED_REQUEST(xDeletePropertyReq);
		if (((xDeletePropertyReq *)bytes)->window != X4_ROOT &&
		    window_owner(peer, ((xDeletePropertyReq *)bytes)->window) ==
		    NULL) {
			error = BadWindow;
			break;
		}
		atom = ((xDeletePropertyReq *)bytes)->property;
		if (!atom_valid(atom)) {
			error = BadAtom;
			break;
		}
		link = property_find(((xDeletePropertyReq *)bytes)->window, atom);
		property = *link;
		if (property != NULL) {
			*link = property->next;
			property_notify(peer, property->window, atom, PropertyDelete);
			free(property->data);
			free(property);
		}
		break;
	case X_ListProperties:
		FIXED_REQUEST(xResourceReq);
		atom = ((xResourceReq *)bytes)->id;
		if (atom != X4_ROOT && window_owner(peer, atom) == NULL) {
			error = BadWindow;
			break;
		}
		count = 0;
		for (property = properties; property != NULL;
		    property = property->next) {
			if (property->window == atom) {
				count++;
			}
		}
		if (count > UINT16_MAX || wire_result(peer, 32 + 4u * count) != 0) {
			error = BadAlloc;
			break;
		}
		((xListPropertiesReply *)peer->x11->reply)->nProperties =
		    (CARD16)count;
		count = 0;
		for (property = properties; property != NULL;
		    property = property->next) {
			if (property->window == atom) {
				memcpy(peer->x11->reply + 32 + 4u * count++,
				    &property->atom, sizeof(property->atom));
			}
		}
		break;
	case X_SetSelectionOwner:
		FIXED_REQUEST(xSetSelectionOwnerReq);
		error = selection_set(peer, (const xSetSelectionOwnerReq *)bytes);
		break;
	case X_GetSelectionOwner:
		FIXED_REQUEST(xResourceReq);
		atom = ((xResourceReq *)bytes)->id;
		if (!atom_valid(atom)) {
			error = BadAtom;
			break;
		}
		selection = selection_find(atom);
		if (wire_result(peer, 32) != 0) {
			error = BadAlloc;
			break;
		}
		((xGetSelectionOwnerReply *)peer->x11->reply)->owner =
		    selection != NULL ? selection->window : None;
		break;
	case X_ConvertSelection: {
		const xConvertSelectionReq *request;

		FIXED_REQUEST(xConvertSelectionReq);
		request = (const xConvertSelectionReq *)bytes;
		if (window_owner(peer, request->requestor) == NULL) {
			error = BadWindow;
			break;
		}
		if (!atom_valid(request->selection) || !atom_valid(request->target) ||
		    (request->property != None && !atom_valid(request->property))) {
			error = BadAtom;
			break;
		}
		selection = selection_find(request->selection);
		memset(&event, 0, sizeof(event));
		if (selection != NULL && selection->peer != NULL) {
			event.u.u.type = SelectionRequest;
			event.u.selectionRequest.owner = selection->window;
			event.u.selectionRequest.requestor = request->requestor;
			event.u.selectionRequest.selection = request->selection;
			event.u.selectionRequest.target = request->target;
			event.u.selectionRequest.property = request->property;
			event.u.selectionRequest.time = request->time;
			queue_event(selection->peer, &event);
		} else {
			event.u.u.type = SelectionNotify;
			event.u.selectionNotify.requestor = request->requestor;
			event.u.selectionNotify.selection = request->selection;
			event.u.selectionNotify.target = request->target;
			event.u.selectionNotify.property = None;
			event.u.selectionNotify.time = request->time;
			queue_event(window_owner(peer, request->requestor), &event);
		}
		break;
	}
	case X_SendEvent: {
		const xSendEventReq *request;

		FIXED_REQUEST(xSendEventReq);
		request = (const xSendEventReq *)bytes;
		owner = window_owner(peer, request->destination);
		if (owner == NULL && request->destination != X4_ROOT) {
			error = BadWindow;
			break;
		}
		event = request->event;
		event.u.u.type |= 0x80;
		if (request->eventMask == 0 && owner != NULL) {
			queue_event(owner, &event);
			break;
		}
		if (request->propagate != 0) {
			error = BadImplementation;
			break;
		}
		for (index = 0; index < X4_CLIENT_SLOTS; index++) {
			recipient = &daemon->peers[index];
			if (recipient->x11 == NULL) {
				continue;
			}
			for (interest = recipient->x11->interests; interest != NULL;
			    interest = interest->next) {
				if (interest->window == request->destination &&
				    (interest->mask & request->eventMask) != 0) {
					queue_event(recipient, &event);
					break;
				}
			}
		}
		break;
	}
	case X_ChangeWindowAttributes: {
		const xChangeWindowAttributesReq *request;

		request = (const xChangeWindowAttributesReq *)bytes;
		if (peer->x11->length < sizeof(*request)) {
			error = BadLength;
			break;
		}
		if (request->window != X4_ROOT &&
		    window_owner(peer, request->window) == NULL) {
			error = BadWindow;
			break;
		}
		if (request->valueMask != CWEventMask ||
		    peer->x11->length != sizeof(*request) + sizeof(mask)) {
			error = request->valueMask != CWEventMask ?
			    BadImplementation : BadLength;
			break;
		}
		memcpy(&mask, request + 1, sizeof(mask));
		if (mask & ~0x01ffffffu) {
			error = BadValue;
			break;
		}
		for (interest = peer->x11->interests; interest != NULL;
		    interest = interest->next) {
			if (interest->window == request->window) {
				break;
			}
		}
		if (interest == NULL) {
			interest = calloc(1, sizeof(*interest));
			if (interest == NULL) {
				error = BadAlloc;
				break;
			}
			interest->window = request->window;
			interest->next = peer->x11->interests;
			peer->x11->interests = interest;
		}
		interest->mask = mask;
		break;
	}
	case X_InternAtom: {
		const xInternAtomReq *request;

		request = (const xInternAtomReq *)bytes;
		if (peer->x11->length < sizeof(*request) ||
		    request->nbytes > X4_PACKET_BYTES - 4 ||
		    peer->x11->length != sizeof(*request) +
		    ((request->nbytes + 3u) & ~3u)) {
			error = BadLength;
			break;
		}
		memset(&atom_request, 0, sizeof(atom_request));
		memset(&atom_reply, 0, sizeof(atom_reply));
		atom_request.opcode = X4_OP_ATOM_INTERN;
		atom_request.length = X4_PACKET_HEADER + 4 + request->nbytes;
		atom = request->onlyIfExists;
		memcpy(atom_request.data, &atom, 4);
		memcpy(atom_request.data + 4, request + 1, request->nbytes);
		(void)x4AtomsDispatch(&atom_request, &atom_reply);
		if (atom_reply.status != 0 || wire_result(peer, 32) != 0) {
			error = BadAlloc;
			break;
		}
		memcpy(&((xInternAtomReply *)peer->x11->reply)->atom,
		    atom_reply.data, 4);
		break;
	}
	default:
		error = BadRequest;
		break;
	}
#undef FIXED_REQUEST
	if (error != 0) {
		wire_error(peer, error, atom);
	}
}

int
x4X11Dispatch(x4_peer_t *peer, const x4_packet_t *request, x4_packet_t *reply)
{
	xReq header;
	uint32_t args[4], total;
	size_t length, count;

	if (request->opcode != X4_OP_X11_CHUNK &&
	    request->opcode != X4_OP_X11_READ) {
		return (0);
	}
	if (peer->x11 == NULL) {
		peer->x11 = calloc(1, sizeof(*peer->x11));
		if (peer->x11 == NULL) {
			reply->status = ENOMEM;
			return (1);
		}
	}
	length = request->length - X4_PACKET_HEADER;
	if (request->opcode == X4_OP_X11_READ) {
		if (length != 2 * sizeof(uint32_t)) {
			reply->status = EINVAL;
			return (1);
		}
		memcpy(args, request->data, length);
		if (args[1] == 0 || peer->x11->reply == NULL ||
		    args[0] > peer->x11->reply_length ||
		    args[1] > peer->x11->reply_length - args[0] ||
		    args[1] > X4_PACKET_BYTES) {
			reply->status = EINVAL;
			return (1);
		}
		memcpy(reply->data, peer->x11->reply + args[0], args[1]);
		reply->length += args[1];
		if (args[0] + args[1] == peer->x11->reply_length) {
			free(peer->x11->reply);
			peer->x11->reply = NULL;
			peer->x11->reply_length = 0;
		}
		return (1);
	}
	if (length <= sizeof(args)) {
		reply->status = EINVAL;
		return (1);
	}
	memcpy(args, request->data, sizeof(args));
	count = length - sizeof(args);
	if (args[0] < sizeof(header) || args[0] > 65535u * 4u ||
	    args[1] > args[0] || count > args[0] - args[1]) {
		reply->status = EINVAL;
		return (1);
	}
	if (args[1] == 0) {
		if (peer->x11->request != NULL || peer->x11->reply != NULL) {
			reply->status = EBUSY;
			return (1);
		}
		peer->x11->request = malloc(args[0]);
		if (peer->x11->request == NULL) {
			reply->status = ENOMEM;
			return (1);
		}
		peer->x11->length = args[0];
		peer->x11->received = 0;
		peer->x11->failed = 0;
		peer->x11->serial = ((uint64_t)args[3] << 32) | args[2];
	}
	if (peer->x11->request == NULL ||
	    peer->x11->length != args[0] || peer->x11->received != args[1] ||
	    peer->x11->serial != (((uint64_t)args[3] << 32) | args[2])) {
		reply->status = EPROTO;
		return (1);
	}
	memcpy(peer->x11->request + args[1],
	    request->data + sizeof(args), count);
	peer->x11->received += count;
	total = 0;
	if (peer->x11->received == peer->x11->length) {
		memcpy(&header, peer->x11->request, sizeof(header));
		if ((size_t)header.length * 4 != peer->x11->length) {
			wire_error(peer, BadLength, 0);
		} else {
			wire_dispatch(peer);
		}
		total = (uint32_t)peer->x11->reply_length;
		free(peer->x11->request);
		peer->x11->request = NULL;
		peer->x11->received = peer->x11->length = 0;
		if (peer->x11->failed) {
			reply->status = ENOMEM;
		}
	}
	memcpy(reply->data, &total, sizeof(total));
	reply->length += sizeof(total);
	return (1);
}

int
x4X11HasEvents(const x4_peer_t *peer)
{
	return (peer->x11 != NULL && peer->x11->head != NULL);
}

int
x4X11NextEvent(x4_peer_t *peer, x4_packet_t *packet)
{
	x4_wire_event_t *entry;

	if (peer->x11 == NULL || peer->x11->head == NULL) {
		return (0);
	}
	entry = peer->x11->head;
	peer->x11->head = entry->next;
	if (peer->x11->head == NULL) {
		peer->x11->tail = NULL;
	}
	memset(packet, 0, sizeof(*packet));
	packet->length = X4_PACKET_HEADER + sizeof(entry->event);
	packet->kind = X4_PACKET_EVENT;
	packet->opcode = X4_OP_X11_EVENT;
	memcpy(packet->data, &entry->event, sizeof(entry->event));
	free(entry);
	return (1);
}

void
x4X11DropWindow(uint32_t window)
{
	x4_property_t **link, *property;
	x4_selection_t *selection;

	for (link = &properties; *link != NULL;) {
		property = *link;
		if (property->window == window) {
			*link = property->next;
			free(property->data);
			free(property);
		} else {
			link = &property->next;
		}
	}
	for (selection = selections; selection != NULL;
	    selection = selection->next) {
		if (selection->window == window) {
			selection->peer = NULL;
			selection->window = None;
		}
	}
}

void
x4X11Close(x4_peer_t *peer)
{
	x4_selection_t *selection;
	x4_interest_t *interest;
	x4_wire_event_t *event;

	x4GraphicsClose(peer);

	for (selection = selections; selection != NULL;
	    selection = selection->next) {
		if (selection->peer == peer) {
			selection->peer = NULL;
			selection->window = None;
		}
	}
	if (peer->x11 == NULL) {
		return;
	}
	while (peer->x11->interests != NULL) {
		interest = peer->x11->interests;
		peer->x11->interests = interest->next;
		free(interest);
	}
	while (peer->x11->head != NULL) {
		event = peer->x11->head;
		peer->x11->head = event->next;
		free(event);
	}
	free(peer->x11->request);
	free(peer->x11->reply);
	free(peer->x11);
	peer->x11 = NULL;
}

void
x4X11GlobalClose(void)
{
	x4_property_t *property;
	x4_selection_t *selection;

	while (properties != NULL) {
		property = properties;
		properties = property->next;
		free(property->data);
		free(property);
	}
	while (selections != NULL) {
		selection = selections;
		selections = selection->next;
		free(selection);
	}
}
