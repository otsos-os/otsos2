/* !DEFINES!

$define %func x4Rpc as function with args x4_display_t *, uint32_t, uint32_t,
	const void *, size_t, x4_packet_t *
$define %func x4FindWindow as function with args x4_display_t *, Window
$define %func x4FindDrawable as function with args x4_display_t *, Drawable
$define %func x4QueueEvent as function with args x4_display_t *, const XEvent *
$define %func x4XError as function with args x4_display_t *, XID, int
$define %func x4XRequestError as function with args x4_display_t *, XID,
	int, int
$define %func process_event as function with args x4_display_t *,
	const x4_packet_t *
$define %func x4PumpEvents as function with args x4_display_t *
$define %func x4WakeDisplay as procedure with args x4_display_t *
$define %func translate_event as procedure with args x4_display_t *, const
	sprot_event_t *
$define %func io_error as function with args Display *
$define %func event_read as function with args Display *, XEvent *, int
$define %func modifiers as function with args uint32_t
$define %func XOpenDisplay as function with args const char *
$define %func XCloseDisplay as function with args Display *
$define %func XInitThreads as function with args void
$define %func XLockDisplay as procedure with args Display *
$define %func XUnlockDisplay as procedure with args Display *
$define %func XSetErrorHandler as function with args XErrorHandler
$define %func XSetIOErrorHandler as function with args XIOErrorHandler
$define %func XConnectionNumber as function with args Display *
$define %func XPending as function with args Display *
$define %func XEventsQueued as function with args Display *, int
$define %func XNextEvent as function with args Display *, XEvent *
$define %func XPeekEvent as function with args Display *, XEvent *
$define %func XPutBackEvent as function with args Display *, XEvent *
$define %func XFree as function with args void *
$define %func XQueryExtension as function with args Display *, const char *, int
	*, int *, int *
$define %func XInternAtom as function with args Display *, const char *, Bool
$define %func XGetAtomName as function with args Display *, Atom

*/

/* !SPACE!

$space %internal x4Rpc, x4FindWindow, x4QueueEvent, x4XError, process_event,
	translate_event, io_error, event_read, modifiers
$space %internal x4FindDrawable, x4PumpEvents, x4WakeDisplay
$space %internal x4XRequestError
$space %export XOpenDisplay, XCloseDisplay, XInitThreads, XLockDisplay,
	XUnlockDisplay, XSetErrorHandler, XSetIOErrorHandler, XConnectionNumber,
	XPending, XEventsQueued, XNextEvent, XPeekEvent, XPutBackEvent, XFree,
	XQueryExtension, XInternAtom, XGetAtomName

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
#include <sprot/client.h>
#include <srapi.h>

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

XErrorHandler _XErrorFunction;
XIOErrorHandler _XIOErrorFunction;

int
x4XError(x4_display_t *display, XID object, int code)
{
	XErrorEvent event;
	XErrorHandler handler;

	memset(&event, 0, sizeof(event));
	event.type = 0;
	event.display = &display->public;
	event.resourceid = object;
	event.serial = display->public.request;
	event.error_code = (unsigned char)code;
	handler = __atomic_load_n(&_XErrorFunction, __ATOMIC_ACQUIRE);
	if (handler != NULL) {
		return (handler(&display->public, &event));
	}
	fprintf(stderr, "LibX4Sprot: X error %d on resource %lu\n",
	    code, object);
	return (0);
}

int
x4XRequestError(x4_display_t *display, XID value, int code, int request)
{
	xError error;
	int result;

	XLockDisplay(&display->public);
	_XFlush(&display->public);
	memset(&error, 0, sizeof(error));
	error.sequenceNumber = (CARD16)++display->public.request;
	error.errorCode = (CARD8)code;
	error.majorCode = (CARD8)request;
	error.resourceID = (CARD32)value;
	result = _XError(&display->public, &error);
	XUnlockDisplay(&display->public);
	return (result);
}

static int
io_error(Display *display)
{
	XIOErrorHandler handler;

	handler = __atomic_load_n(&_XIOErrorFunction, __ATOMIC_ACQUIRE);
	if (handler != NULL) {
		return (handler(display));
	}
	fprintf(stderr, "LibX4Sprot: connection to x4sprotd lost\n");
	exit(1);
}

static int
process_event(x4_display_t *display, const x4_packet_t *packet);

int
x4Rpc(x4_display_t *display, uint32_t opcode, uint32_t object,
    const void *body, size_t length, x4_packet_t *reply)
{
	x4_packet_t request, response;
	int result;

	if (display->creator_pid != (uint32_t)getpid() ||
	    length > X4_PACKET_BYTES || (length != 0 && body == NULL)) {
		errno = EINVAL;
		return (-1);
	}
	memset(&request, 0, sizeof(request));
	request.length = X4_PACKET_HEADER + (uint32_t)length;
	request.opcode = opcode;
	request.kind = X4_PACKET_REQUEST;
	request.object = object;
	if (length != 0) {
		memcpy(request.data, body, length);
	}
	XLockDisplay(&display->public);
	if (!display->wire_flushing) {
		_XFlush(&display->public);
		display->public.request++;
	}
	(void)pthread_mutex_lock(&display->state);
	request.serial = ++display->rpc_serial;
	result = display->dead ? -1 : 0;
	(void)pthread_mutex_unlock(&display->state);
	if (result == 0) {
		result = x4Send(display->connection, &request);
	}
	while (result == 0) {
		if (x4Receive(display->connection, &response, 1) < 0) {
			break;
		}
		if (response.kind == X4_PACKET_REPLY &&
		    response.serial == request.serial && response.opcode == opcode) {
			(void)pthread_mutex_lock(&display->state);
			if (!display->wire_flushing) {
				display->public.last_request_read =
				    display->public.request;
			}
			(void)pthread_mutex_unlock(&display->state);
			if (reply != NULL) {
				*reply = response;
			}
			result = response.status == 0 ? 0 : -1;
			if (result != 0) {
				errno = response.status;
			}
			x4AfterRequest(&display->public);
			XUnlockDisplay(&display->public);
			return (result);
		}
		result = process_event(display, &response);
	}
	(void)pthread_mutex_lock(&display->state);
	display->dead = 1;
	(void)pthread_mutex_unlock(&display->state);
	XUnlockDisplay(&display->public);
	return (-1);
}

x4_xdrawable_t *
x4FindDrawable(x4_display_t *display, Drawable id)
{
	x4_xdrawable_t *window;

	for (window = display->drawables; window != NULL; window = window->next) {
		if (window->id == id) {
			return (window);
		}
	}
	return (NULL);
}

x4_xdrawable_t *
x4FindWindow(x4_display_t *display, Window id)
{
	x4_xdrawable_t *drawable;

	drawable = x4FindDrawable(display, id);
	return (drawable != NULL && !drawable->pixmap && !drawable->destroyed ?
	    drawable : NULL);
}

void
x4WakeDisplay(x4_display_t *display)
{
	uint64_t notification;
	ssize_t result;

	notification = 1;
	do {
		result = write(x4ConnectionNumber(display->connection),
		    &notification, sizeof(notification));
	} while (result < 0 && errno == EINTR);
	if (result != sizeof(notification)) {
		display->dead = 1;
	}
}

int
x4QueueEvent(x4_display_t *display, const XEvent *event)
{
	x4_xevent_t *entry;

	if (x4XcbNativeEvent(display, event)) {
		return (display->dead ? -1 : 0);
	}
	entry = malloc(sizeof(*entry));
	if (entry == NULL) {
		display->dead = 1;
		x4WakeDisplay(display);
			return (-1);
	}
	entry->event = *event;
	entry->next = NULL;
	entry->qserial_num = display->public.next_event_serial_num++;
	if (display->public.head == NULL) {
		display->public.head = entry;
		x4WakeDisplay(display);
	} else {
		display->public.tail->next = entry;
	}
	display->public.tail = entry;
	display->public.qlen++;
	x4SignalInput(display->connection);
	return (0);
}

static unsigned int
modifiers(uint32_t value)
{
	unsigned int result;

	result = 0;
	if (value & (SRAPI_MOD_LSHIFT | SRAPI_MOD_RSHIFT)) {
		result |= ShiftMask;
	}
	if (value & SRAPI_MOD_CTRL) {
		result |= ControlMask;
	}
	if (value & SRAPI_MOD_LALT) {
		result |= Mod1Mask;
	}
	if (value & SRAPI_MOD_RALT) {
		result |= Mod5Mask;
	}
	if (value & KEYMAP_MOD_CAPS) {
		result |= LockMask;
	}
	if (value & KEYMAP_MOD_NUM) {
		result |= Mod2Mask;
	}
	if (value & SRAPI_MOD_SUPER) {
		result |= Mod4Mask;
	}
	return (result);
}

static void
translate_event(x4_display_t *display, const sprot_event_t *input)
{
	XEvent event;
	x4_xdrawable_t *window;
	long mask;

	window = x4FindWindow(display, input->object_id);
	if (window == NULL) {
		return;
	}
	memset(&event, 0, sizeof(event));
	event.xany.display = &display->public;
	event.xany.window = window->id;
	event.xany.serial = display->public.last_request_read;
	mask = 0;
	switch (input->kind) {
	case SPROT_EVENT_SURFACE_CONFIGURE:
		window->width = input->u.configure.width;
		window->height = input->u.configure.height;
		event.type = ConfigureNotify;
		event.xconfigure.event = window->id;
		event.xconfigure.window = window->id;
		event.xconfigure.x = window->x;
		event.xconfigure.y = window->y;
		event.xconfigure.width = (int)window->width;
		event.xconfigure.height = (int)window->height;
		x4StructureEvent(display, window, &event);
		if (window->mapped && (window->mask & ExposureMask)) {
			memset(&event, 0, sizeof(event));
			event.type = Expose;
			event.xexpose.display = &display->public;
			event.xexpose.window = window->id;
			event.xexpose.serial = display->public.last_request_read;
			event.xexpose.width = (int)window->width;
			event.xexpose.height = (int)window->height;
			(void)x4QueueEvent(display, &event);
		}
		return;
	case SPROT_EVENT_SURFACE_FOCUS:
		display->focus_window = input->u.focus.state & SPROT_SURFACE_STATE_FOCUSED ?
		    window->id : display->focus_window == window->id ? None :
		    display->focus_window;
		event.type = input->u.focus.state & SPROT_SURFACE_STATE_FOCUSED ?
		    FocusIn : FocusOut;
		event.xfocus.mode = NotifyNormal;
		event.xfocus.detail = NotifyNonlinear;
		mask = FocusChangeMask;
		break;
	case SPROT_EVENT_POINTER_MOTION:
		display->pointer_window = window->id;
		display->pointer_x = input->u.pointer_motion.x - (int)window->border;
		display->pointer_y = input->u.pointer_motion.y - (int)window->border;
		event.type = MotionNotify;
		event.xmotion.root = display->screen.root;
		event.xmotion.x = display->pointer_x;
		event.xmotion.y = display->pointer_y;
		event.xmotion.state = display->pointer_buttons;
		event.xmotion.x_root = window->x + event.xmotion.x;
		event.xmotion.y_root = window->y + event.xmotion.y;
		event.xmotion.same_screen = True;
		mask = PointerMotionMask;
		break;
	case SPROT_EVENT_POINTER_BUTTON:
		event.type = input->u.pointer_button.state ?
		    ButtonPress : ButtonRelease;
		event.xbutton.root = display->screen.root;
		event.xbutton.button = input->u.pointer_button.button ==
		    SRAPI_MOUSE_LEFT ? 1 : input->u.pointer_button.button ==
		    SRAPI_MOUSE_MIDDLE ? 2 : input->u.pointer_button.button ==
		    SRAPI_MOUSE_RIGHT ? 3 : input->u.pointer_button.button ==
		    SRAPI_MOUSE_X1 ? 8 : 9;
		event.xbutton.same_screen = True;
		event.xbutton.x = display->pointer_x;
		event.xbutton.y = display->pointer_y;
		event.xbutton.state = display->pointer_buttons;
		if (event.xbutton.button <= 5) {
			if (event.type == ButtonPress) {
				display->pointer_buttons |= Button1Mask <<
				    (event.xbutton.button - 1);
			} else {
				display->pointer_buttons &= ~(Button1Mask <<
				    (event.xbutton.button - 1));
			}
		}
		mask = event.type == ButtonPress ?
		    ButtonPressMask : ButtonReleaseMask;
		break;
	case SPROT_EVENT_KEY:
		event.type = input->u.key.state ? KeyPress : KeyRelease;
		event.xkey.root = display->screen.root;
		event.xkey.keycode = input->u.key.scancode + 8;
		event.xkey.state = modifiers(input->u.key.modifiers);
		event.xkey.same_screen = True;
		mask = event.type == KeyPress ? KeyPressMask : KeyReleaseMask;
		break;
	case SPROT_EVENT_POINTER_ENTER:
		display->pointer_window = window->id;
		display->pointer_x = input->u.pointer_motion.x - (int)window->border;
		display->pointer_y = input->u.pointer_motion.y - (int)window->border;
		event.type = EnterNotify;
		event.xcrossing.root = display->screen.root;
		event.xcrossing.mode = NotifyNormal;
		event.xcrossing.detail = NotifyNonlinear;
		event.xcrossing.same_screen = True;
		event.xcrossing.x = display->pointer_x;
		event.xcrossing.y = display->pointer_y;
		event.xcrossing.state = display->pointer_buttons;
		mask = EnterWindowMask;
		break;
	case SPROT_EVENT_POINTER_LEAVE:
		display->pointer_window = None;
		event.type = LeaveNotify;
		event.xcrossing.root = display->screen.root;
		event.xcrossing.mode = NotifyNormal;
		event.xcrossing.detail = NotifyNonlinear;
		event.xcrossing.same_screen = True;
		mask = LeaveWindowMask;
		break;
	case SPROT_EVENT_POINTER_AXIS: {
		int32_t axes[2];
		int axis, index, count;
		unsigned int button;

		axes[0] = input->u.pointer_axis.dy;
		axes[1] = input->u.pointer_axis.dx;
		for (axis = 0; axis < 2; axis++) {
			button = axis == 0 ? (axes[axis] > 0 ? 4u : 5u) :
			    (axes[axis] > 0 ? 7u : 6u);
			count = axes[axis] < 0 ? (int)-(int64_t)axes[axis] : axes[axis];
			for (index = 0; index < count; index++) {
				event.xbutton.type = ButtonPress;
				event.xbutton.root = display->screen.root;
				event.xbutton.button = button;
				event.xbutton.x = display->pointer_x;
				event.xbutton.y = display->pointer_y;
				event.xbutton.state = display->pointer_buttons;
				event.xbutton.same_screen = True;
				if (window->mask & ButtonPressMask) {
					(void)x4QueueEvent(display, &event);
				}
				event.xbutton.type = ButtonRelease;
				if (window->mask & ButtonReleaseMask) {
					(void)x4QueueEvent(display, &event);
				}
			}
		}
		return;
	}
	case SPROT_EVENT_SURFACE_CLOSE:
		if (!window->delete_protocol) {
			display->dead = 1;
					return;
		}
		event.type = ClientMessage;
		event.xclient.message_type = display->wm_protocols;
		event.xclient.format = 32;
		event.xclient.data.l[0] = (long)display->wm_delete;
		break;
	case SPROT_EVENT_SURFACE_DESTROYED:
		event.type = DestroyNotify;
		event.xdestroywindow.event = window->id;
		event.xdestroywindow.window = window->id;
		window->destroyed = 1;
		window->mapped = 0;
		x4StructureEvent(display, window, &event);
		return;
	default:
		return;
	}
	if (mask == 0 || (window->mask & mask) != 0) {
		(void)x4QueueEvent(display, &event);
	}
}

static int
process_event(x4_display_t *display, const x4_packet_t *packet)
{
	sprot_event_t event;
	xEvent wire;

	if (packet->kind == X4_PACKET_EVENT &&
	    packet->opcode == X4_OP_X11_EVENT &&
	    packet->length == X4_PACKET_HEADER + sizeof(wire)) {
		memcpy(&wire, packet->data, sizeof(wire));
		if (!x4XcbWireEvent(display, &wire, sizeof(wire))) {
			_XEnq(&display->public, &wire);
		}
		return (0);
	}

	if (packet->kind != X4_PACKET_EVENT || packet->opcode != X4_OP_EVENT ||
	    packet->length != X4_PACKET_HEADER + sizeof(event)) {
		errno = EPROTO;
		return (-1);
	}
	memcpy(&event, packet->data, sizeof(event));
	if (event.object_id != packet->object) {
		errno = EPROTO;
		return (-1);
	}
	(void)pthread_mutex_lock(&display->state);
	translate_event(display, &event);
	(void)pthread_mutex_unlock(&display->state);
	return (0);
}

int
x4PumpEvents(x4_display_t *display)
{
	x4_packet_t packet;
	int result;

	for (;;) {
		result = x4Receive(display->connection, &packet, 0);
		if (result == 0) {
			(void)pthread_mutex_lock(&display->state);
			if (display->public.head != NULL || x4XcbHasEvents(display) ||
			    display->dead) {
				x4WakeDisplay(display);
			}
			(void)pthread_mutex_unlock(&display->state);
			return (0);
		}
		if (result < 0 || process_event(display, &packet) != 0) {
			(void)pthread_mutex_lock(&display->state);
			display->dead = 1;
			x4WakeDisplay(display);
			(void)pthread_mutex_unlock(&display->state);
			return (-1);
		}
	}
}

Display *
XOpenDisplay(const char *name)
{
	x4_packet_t reply;
	x4_display_info_t information;
	pthread_mutexattr_t attributes;
	x4_display_t *display;
	int stage, error;

	if (name == NULL) {
		name = getenv("DISPLAY");
	}
	if (name == NULL) {
		name = ":0";
	}
	if (strcmp(name, ":0") != 0 && strcmp(name, ":0.0") != 0) {
		errno = EINVAL;
		return (NULL);
	}
	display = calloc(1, sizeof(*display));
	if (display == NULL) {
		return (NULL);
	}
	stage = 0;
	display->creator_pid = (uint32_t)getpid();
	display->connection = x4Connect();
	if (display->connection == NULL) {
		goto failed;
	}
	error = pthread_mutexattr_init(&attributes);
	if (error != 0) {
		goto failed;
	}
	error = pthread_mutexattr_settype(&attributes, PTHREAD_MUTEX_RECURSIVE);
	if (error == 0) {
		error = pthread_mutex_init(&display->requests, &attributes);
	}
	(void)pthread_mutexattr_destroy(&attributes);
	if (error != 0) {
		goto failed;
	}
	stage = 1;
	if (pthread_mutex_init(&display->state, NULL) != 0) {
		goto failed;
	}
	stage = 2;
	if (x4WireInit(display) != 0) {
		goto failed;
	}
	if (x4Rpc(display, X4_OP_INFO, 0, NULL, 0, &reply) != 0 ||
	    reply.length != X4_PACKET_HEADER + sizeof(information)) {
		goto failed;
	}
	memcpy(&information, reply.data, sizeof(information));
	if (information.width > INT32_MAX || information.height > INT32_MAX) {
		goto failed;
	}
	display->visual.visualid = 0x21;
	display->visual.class = TrueColor;
	display->visual.red_mask = 0xff0000;
	display->visual.green_mask = 0xff00;
	display->visual.blue_mask = 0xff;
	display->visual.bits_per_rgb = 8;
	display->visual.map_entries = 256;
	display->depths[1].depth = 24;
	display->depths[1].nvisuals = 1;
	display->depths[1].visuals = &display->visual;
	display->screen.display = &display->public;
	display->screen.root = 0xfffffffe;
	display->screen.width = (int)information.width;
	display->screen.height = (int)information.height;
	display->screen.mwidth = (int)((int64_t)display->screen.width * 254 / 960);
	display->screen.mheight = (int)((int64_t)display->screen.height * 254 / 960);
	display->depths[0].depth = 1;
	display->screen.ndepths = 2;
	display->screen.depths = display->depths;
	display->screen.root_depth = 24;
	display->screen.root_visual = &display->visual;
	display->screen.cmap = 0x20;
	display->screen.white_pixel = 0xffffff;
	display->screen.black_pixel = 0;
	display->screen.max_maps = display->screen.min_maps = 1;
	display->formats[1].depth = 24;
	display->formats[1].bits_per_pixel = 32;
	display->formats[1].scanline_pad = 32;
	display->public.fd = x4ConnectionNumber(display->connection);
	display->public.proto_major_version = 11;
	display->public.proto_minor_version = 0;
	display->public.vendor = "OTSOS LibX4Sprot";
	display->public.release = 1;
	display->public.byte_order = LSBFirst;
	display->public.bitmap_unit = display->public.bitmap_pad = 32;
	display->public.bitmap_bit_order = LSBFirst;
	display->formats[0].depth = 1;
	display->formats[0].bits_per_pixel = 1;
	display->formats[0].scanline_pad = 32;
	display->public.nformats = 2;
	display->public.pixmap_format = display->formats;
	display->public.nscreens = 1;
	display->public.screens = &display->screen;
	display->public.max_request_size = 65535;
	display->public.min_keycode = 8;
	display->public.max_keycode = 255;
	display->public.display_name = strdup(name);
	display->screen.default_gc = XCreateGC(&display->public,
	    display->screen.root, 0, NULL);
	display->wm_protocols = XInternAtom(&display->public, "WM_PROTOCOLS", False);
	display->wm_delete = XInternAtom(&display->public, "WM_DELETE_WINDOW", False);
	if (display->public.display_name == NULL ||
	    display->screen.default_gc == NULL ||
	    display->wm_protocols == None || display->wm_delete == None) {
		(void)XCloseDisplay(&display->public);
		return (NULL);
	}
	if (x4XcbInit(display) != 0) {
		(void)XCloseDisplay(&display->public);
		return (NULL);
	}
	return (&display->public);

failed:
	x4WireClose(display);
	if (stage >= 2) {
		(void)pthread_mutex_destroy(&display->state);
	}
	if (stage >= 1) {
		(void)pthread_mutex_destroy(&display->requests);
	}
	x4Disconnect(display->connection);
	free(display);
	return (NULL);
}

int
XCloseDisplay(Display *public)
{
	x4_display_t *display;
	x4_xdrawable_t *window;
	x4_xevent_t *event;

	display = (x4_display_t *)public;
	if (!display->dead) {
		(void)XSync(public, False);
	}
	while (display->gcs != NULL) {
		(void)XFreeGC(public, (GC)display->gcs);
	}
	x4WireClose(display);
	x4XcbClose(display);
	x4Shutdown(display->connection);
	x4Disconnect(display->connection);
	while (public->head != NULL) {
		event = public->head;
		public->head = event->next;
		free(event);
	}
	while (display->drawables != NULL) {
		window = display->drawables;
		display->drawables = window->next;
		free(window);
	}
	_XFreeContextDB(public);
	XrmDestroyDatabase(public->db);
	(void)_XFreeExtData(public->ext_data);
	(void)pthread_mutex_destroy(&display->state);
	(void)pthread_mutex_destroy(&display->requests);
	free(display->public.display_name);
	free(public->xdefaults);
	free(public->keysyms);
	free(display);
	return (0);
}

Status
XInitThreads(void)
{
	return (1);
}

void
XLockDisplay(Display *display)
{
	(void)pthread_mutex_lock(&((x4_display_t *)display)->requests);
}

void
XUnlockDisplay(Display *display)
{
	(void)pthread_mutex_unlock(&((x4_display_t *)display)->requests);
}

XErrorHandler
XSetErrorHandler(XErrorHandler handler)
{
	return (__atomic_exchange_n(&_XErrorFunction, handler, __ATOMIC_ACQ_REL));
}

XIOErrorHandler
XSetIOErrorHandler(XIOErrorHandler handler)
{
	return (__atomic_exchange_n(&_XIOErrorFunction, handler,
	    __ATOMIC_ACQ_REL));
}

int
XConnectionNumber(Display *display)
{
	return (display->fd);
}

int
XPending(Display *public)
{
	x4_display_t *display;
	int count, dead;

	display = (x4_display_t *)public;
	XLockDisplay(public);
	(void)XFlush(public);
	(void)x4PumpEvents(display);
	(void)pthread_mutex_lock(&display->state);
	count = public->qlen;
	dead = display->dead;
	(void)pthread_mutex_unlock(&display->state);
	XUnlockDisplay(public);
	return (dead && count == 0 ? io_error(public) : count);
}

int
XEventsQueued(Display *public, int mode)
{
	x4_display_t *display;
	int count, dead;

	display = (x4_display_t *)public;
	XLockDisplay(public);
	if (mode == QueuedAfterFlush) {
		(void)XFlush(public);
	}
	if (mode != QueuedAlready) {
		(void)x4PumpEvents(display);
	}
	(void)pthread_mutex_lock(&display->state);
	count = public->qlen;
	dead = display->dead;
	(void)pthread_mutex_unlock(&display->state);
	XUnlockDisplay(public);
	return (dead && count == 0 ? io_error(public) : count);
}

static int
event_read(Display *public, XEvent *result, int remove)
{
	struct pollfd ready;
	x4_display_t *display;
	x4_xevent_t *event;
	int dead, status, found;

	display = (x4_display_t *)public;
	memset(&ready, 0, sizeof(ready));
	ready.fd = public->fd;
	ready.events = POLLIN;
	for (;;) {
		XLockDisplay(public);
		(void)XFlush(public);
		(void)x4PumpEvents(display);
		(void)pthread_mutex_lock(&display->state);
		event = public->head;
		found = event != NULL;
		dead = display->dead;
		if (found) {
			*result = event->event;
			if (remove) {
				public->head = event->next;
				public->qlen--;
				if (public->head == NULL) {
					public->tail = NULL;
				}
				free(event);
			}
		}
		(void)pthread_mutex_unlock(&display->state);
		XUnlockDisplay(public);
		if (found) {
			return (0);
		}
		if (dead) {
			return (io_error(public));
		}
		/* Waiting for readiness never holds the Display lock. */
		status = poll(&ready, 1, 1000);
		if (status < 0 && errno != EINTR) {
			return (io_error(public));
		}
	}
}

int
XNextEvent(Display *display, XEvent *event)
{
	return (event_read(display, event, 1));
}

int
XPeekEvent(Display *display, XEvent *event)
{
	return (event_read(display, event, 0));
}

int
XPutBackEvent(Display *public, XEvent *event)
{
	x4_display_t *display;
	x4_xevent_t *entry;

	display = (x4_display_t *)public;
	entry = malloc(sizeof(*entry));
	if (entry == NULL) {
		return (0);
	}
	entry->event = *event;
	XLockDisplay(public);
	(void)pthread_mutex_lock(&display->state);
	entry->qserial_num = public->next_event_serial_num++;
	entry->next = public->head;
	if (public->head == NULL) {
		public->tail = entry;
		x4WakeDisplay(display);
	}
	public->head = entry;
	display->public.qlen++;
	x4SignalInput(display->connection);
	(void)pthread_mutex_unlock(&display->state);
	XUnlockDisplay(public);
	return (0);
}

int
XFree(void *memory)
{
	free(memory);
	return (1);
}

Bool
XQueryExtension(Display *display, const char *name, int *opcode,
    int *event, int *error)
{
	xQueryExtensionReply reply;
	xQueryExtensionReq *request;
	size_t length;
	int present;

	present = 0;
	if (opcode != NULL) {
		*opcode = 0;
	}
	if (event != NULL) {
		*event = 0;
	}
	if (error != NULL) {
		*error = 0;
	}
	if (name == NULL || (length = strlen(name)) > UINT16_MAX) {
		return (False);
	}
	XLockDisplay(display);
	request = _XGetRequest(display, X_QueryExtension, sizeof(*request));
	if (request != NULL) {
		request->nbytes = (CARD16)length;
		request->length += (CARD16)((length + 3) / 4);
		if (x4WireData(display, name, length) == 0 &&
		    _XReply(display, (xReply *)&reply, 0, True)) {
			present = reply.present;
			if (opcode != NULL) {
				*opcode = reply.major_opcode;
			}
			if (event != NULL) {
				*event = reply.first_event;
			}
			if (error != NULL) {
				*error = reply.first_error;
			}
		}
	}
	XUnlockDisplay(display);
	return (present);
}

Atom
XInternAtom(Display *public, const char *name, Bool only_if_exists)
{
	x4_packet_t reply;
	unsigned char body[X4_PACKET_BYTES];
	x4_display_t *display;
	size_t length;
	uint32_t flag, atom;

	display = (x4_display_t *)public;
	length = strlen(name);
	if (length > sizeof(body) - sizeof(flag)) {
		return (None);
	}
	flag = only_if_exists != 0;
	memcpy(body, &flag, sizeof(flag));
	memcpy(body + sizeof(flag), name, length);
	if (x4Rpc(display, X4_OP_ATOM_INTERN, 0, body,
	    length + sizeof(flag), &reply) != 0 ||
	    reply.length != X4_PACKET_HEADER + sizeof(atom)) {
		return (None);
	}
	memcpy(&atom, reply.data, sizeof(atom));
	return ((Atom)atom);
}

char *
XGetAtomName(Display *public, Atom value)
{
	x4_packet_t reply;
	x4_display_t *display;
	char *name;
	size_t length;
	uint32_t atom;

	display = (x4_display_t *)public;
	if (value > UINT32_MAX) {
		return (NULL);
	}
	atom = (uint32_t)value;
	if (x4Rpc(display, X4_OP_ATOM_NAME, 0, &atom, sizeof(atom), &reply) != 0) {
		return (NULL);
	}
	length = reply.length - X4_PACKET_HEADER;
	name = malloc(length + 1);
	if (name != NULL) {
		memcpy(name, reply.data, length);
		name[length] = 0;
	}
	return (name);
}
