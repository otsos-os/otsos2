/* !DEFINES!
$define %type libg_window_group as connection and registered window lifecycle
$define %type libg_window as owned surface, render target and event callbacks
$define %func libg_window_present as function with args userdata, region
$define %func libg_window_now as function with args void
$define %func libg_window_root as function with args window
$define %func libg_window_contains as function with args owner, window
$define %func libg_window_local_state as procedure with args group
$define %func libg_window_stop as procedure with args window
$define %func libg_window_sweep as procedure with args group
$define %func libg_window_resize as function with args window, width, height
$define %func libg_window_open as function with args group, owner, title, xml,
    width, height, flags, out
$define %func libg_window_input as function with args window, event
$define %func libg_window_is_input as function with args event
$define %func libg_window_event as function with args group, event
$define %func libg_window_draw as function with args window
$define %func libg_window_ready as function with args group
$define %func libgWindowOpen as function with args title, xml, width, height,
	out
$define %func libgWindowOpenPeer as function with args peer, title, xml,
    width, height, out
$define %func libgWindowOpenOwned as function with args owner, title, xml,
    width, height, flags, out
$define %func libgWindowContext as function with args window
$define %func libgWindowRoot as function with args window
$define %func libgWindowSurface as function with args window
$define %func libgWindowConnection as function with args window
$define %func libgWindowSetHandlers as procedure with args window, event,
    draw, userdata
$define %func libgWindowSetTick as procedure with args window, tick, userdata
$define %func libgWindowRun as function with args window, tick, userdata
$define %func libgWindowStop as procedure with args window
$define %func libgWindowClose as procedure with args window
$define %func libg_window_timeout as function with args group
*/
/* !SPACE!
$space %internal libg_window_present, libg_window_now, libg_window_root
$space %internal libg_window_contains, libg_window_local_state
$space %internal libg_window_stop, libg_window_sweep, libg_window_open
$space %internal libg_window_resize, libg_window_is_input
$space %internal libg_window_input, libg_window_event, libg_window_draw
$space %internal libg_window_ready, libg_window_timeout
$space %export libgWindowOpen, libgWindowOpenPeer, libgWindowOpenOwned
$space %export libgWindowContext, libgWindowRoot, libgWindowSurface
$space %export libgWindowConnection, libgWindowSetHandlers, libgWindowSetTick
$space %export libgWindowRun, libgWindowStop, libgWindowClose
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

#include <libg.h>
#include <libg_window_sprot.h>
#include <native.h>
#include <sprot/client.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "libg_int.h"

struct libg_window_group {
	sprot_connection_t *connection;
	libg_window_t *windows;
	uint64_t next_registration;
	unsigned dispatch_depth;
	int run_active, disconnected;
};

struct libg_window {
	struct libg_window_group *group;
	libg_window_t *next, *owner;
	sprot_surface_t *surface;
	libg_context_t *context;
	libg_elem_t *root;
	libg_window_event_fn event;
	libg_window_draw_fn draw;
	libg_window_tick_fn tick;
	void *handler_data, *tick_data;
	uint64_t registration;
	int32_t mouse_x, mouse_y;
	uint32_t buttons, flags, frame_serial;
	int frame_pending, frame_needed, deferred;
	int running, released, run_reference, local_blocked;
};

static int
libg_window_present(void *userdata, const struct srapi_region *region)
{
	libg_window_t *window;

	window = userdata;
	if (region == NULL || region->width == 0 || region->height == 0) {
		return (LIBG_OK);
	}
	if (window->frame_pending || window->frame_needed) {
		window->deferred = 1;
		return (LIBG_OK);
	}
	if (!window->running || !sprot_surface_alive(window->surface) ||
	    region->x < 0 || region->y < 0 ||
	    (uint32_t)region->x > libgWidth(window->context) ||
	    region->width > libgWidth(window->context) - (uint32_t)region->x ||
	    (uint32_t)region->y > libgHeight(window->context) ||
	    region->height >
		libgHeight(window->context) - (uint32_t)region->y) {
		return (LIBG_ERR_DRIVER);
	}
	/* COMMIT snapshots SHM in SWM before replying. */
	if (sprot_damage(window->surface, region->x, region->y, region->width,
		region->height) != 0 ||
	    sprot_commit(window->surface) != 0) {
		if (errno == EAGAIN || errno == EBUSY) {
			window->deferred = 1;
			return (LIBG_OK);
		}
		return (LIBG_ERR_DRIVER);
	}
	window->deferred = 0;
	if (sprot_request_frame_serial(
		window->surface, &window->frame_serial) != 0) {
		if (errno == EAGAIN || errno == EBUSY) {
			window->frame_needed = 1;
			return (LIBG_OK);
		}
		return (LIBG_ERR_DRIVER);
	}
	window->frame_pending = 1;
	return (LIBG_OK);
}

static uint64_t
libg_window_now(void)
{
	struct api_timeinfo time;

	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) != 0) {
		return (0);
	}
	return (time.uptime_sec * 1000 + time.uptime_nsec / 1000000);
}

static libg_window_t *
libg_window_root(libg_window_t *window)
{
	while (window->owner != NULL) {
		window = window->owner;
	}
	return (window);
}

static int
libg_window_contains(libg_window_t *owner, libg_window_t *window)
{
	while (window != NULL) {
		if (window == owner) {
			return (1);
		}
		window = window->owner;
	}
	return (0);
}

static void
libg_window_local_state(struct libg_window_group *group)
{
	libg_window_t *window, *modal, *other;
	int blocked;

	for (window = group->windows; window != NULL; window = window->next) {
		if (!window->running || window->context == NULL) {
			continue;
		}
		modal = NULL;
		for (other = group->windows; other != NULL;
		    other = other->next) {
			if (other->running &&
			    sprot_surface_visible(other->surface) &&
			    (other->flags & SPROT_WINDOW_MODAL) &&
			    libg_window_root(other) ==
				libg_window_root(window) &&
			    (modal == NULL ||
				other->registration > modal->registration)) {
				modal = other;
			}
		}
		blocked = !sprot_surface_visible(window->surface) ||
		    (sprot_surface_state(window->surface) &
			SPROT_SURFACE_STATE_BLOCKED) != 0 ||
		    (modal != NULL && !libg_window_contains(modal, window));
		if (blocked || window->local_blocked) {
			libgSetWindowState(window->context,
			    !blocked && window->context->window_active,
			    !blocked);
		}
		window->local_blocked = blocked;
		if (blocked) {
			window->buttons = 0;
		}
	}
}

static void
libg_window_stop(libg_window_t *window)
{
	libg_window_t *child;

	window->running = 0;
	for (child = window->group->windows; child != NULL;
	    child = child->next) {
		if (child->running && libg_window_contains(window, child)) {
			child->running = 0;
		}
	}
}

static void
libg_window_sweep(struct libg_window_group *group)
{
	libg_window_t *window, **link, *other;

	if (group->dispatch_depth != 0) {
		return;
	}
	for (link = &group->windows; *link != NULL;) {
		window = *link;
		if (!window->running && window->surface != NULL) {
			libgDestroy(window->context);
			window->context = NULL;
			window->root = NULL;
			sprot_destroy_surface(window->surface);
			window->surface = NULL;
		}
		if (!window->released || window->run_reference) {
			link = &window->next;
			continue;
		}
		/* All owned windows have already been stopped. */
		for (other = group->windows; other != NULL;
		    other = other->next) {
			if (other->owner == window) {
				other->owner = NULL;
			}
		}
		*link = window->next;
		free(window);
	}
	libg_window_local_state(group);
	if (group->windows == NULL && !group->run_active) {
		sprot_disconnect(group->connection);
		free(group);
	}
}

static int
libg_window_resize(libg_window_t *window, uint32_t width, uint32_t height)
{
	void *pixels;
	int result;

	if (sprot_resize_surface(window->surface, width, height) != 0) {
		return (LIBG_ERR_DRIVER);
	}
	pixels = sprot_surface_pixels(window->surface);
	if (pixels == window->context->pixels &&
	    width == libgWidth(window->context) &&
	    height == libgHeight(window->context)) {
		return (LIBG_OK);
	}
	result = libgResizeTarget(window->context, pixels, width, height,
	    sprot_surface_stride(window->surface));
	if (result != LIBG_OK) {
		return (result);
	}
	window->frame_pending = window->frame_needed = window->deferred = 0;
	window->frame_serial = 0;
	libgMousePosition(window->context, &window->mouse_x, &window->mouse_y,
	    &window->buttons);
	return (LIBG_OK);
}

static int
libg_window_open(struct libg_window_group *group, libg_window_t *owner,
    const char *title, const char *xml_path, uint32_t width, uint32_t height,
    uint32_t flags, libg_window_t **out)
{
	sprot_window_options_t options;
	libg_window_t *window;
	libg_elem_t *root;
	uint32_t display_width, display_height;
	int result;

	*out = NULL;
	window = calloc(1, sizeof(*window));
	if (window == NULL) {
		return (LIBG_ERR_NOMEM);
	}
	window->group = group;
	window->owner = owner;
	window->flags = flags;
	window->registration = ++group->next_registration;
	window->mouse_x = window->mouse_y = -1;
	display_width = sprot_display_width(group->connection);
	display_height = sprot_display_height(group->connection);
	if (display_width > 40 && width > display_width - 40) {
		width = display_width - 40;
	}
	if (display_height > 100 && height > display_height - 100) {
		height = display_height - 100;
	}
	result = LIBG_ERR_DRIVER;
	window->surface =
	    sprot_create_surface(group->connection, width, height);
	if (window->surface == NULL) {
		goto fail;
	}
	sprot_window_options_init(&options);
	options.owner_id = owner != NULL ? sprot_surface_id(owner->surface) : 0;
	options.flags = flags;
	if (sprot_set_role(
		window->surface, SPROT_SURFACE_ROLE_TOPLEVEL, 0, 20, 36) != 0 ||
	    sprot_set_title(window->surface, title) != 0) {
		goto fail;
	}
	result = libgCreateForTarget(sprot_surface_pixels(window->surface),
	    width, height, sprot_surface_stride(window->surface),
	    libg_window_present, window, NULL, &window->context);
	if (result != LIBG_OK) {
		goto fail;
	}
	if (xml_path != NULL) {
		result = libgLoadXmlFile(window->context, xml_path, &root);
		if (result != LIBG_OK) {
			goto fail;
		}
		window->root = root;
		libgHostSetRoot(window->context, root);
		if (root->min_w > (int32_t)options.min_width) {
			options.min_width = (uint32_t)root->min_w;
		}
		if (root->min_h > (int32_t)options.min_height) {
			options.min_height = (uint32_t)root->min_h;
		}
	}
	if (sprot_set_window_options(window->surface, &options) != 0 ||
	    sprot_set_visible(window->surface, 1) != 0) {
		result = LIBG_ERR_DRIVER;
		goto fail;
	}
	window->running = 1;
	window->next = group->windows;
	group->windows = window;
	libg_window_local_state(group);
	*out = window;
	return (LIBG_OK);
fail:
	libgDestroy(window->context);
	sprot_destroy_surface(window->surface);
	free(window);
	return (result);
}

int
libgWindowOpen(const char *title, const char *xml_path, uint32_t width,
    uint32_t height, libg_window_t **out)
{
	struct libg_window_group *group;
	int result;

	if (title == NULL || out == NULL || width == 0 || height == 0) {
		return (LIBG_ERR_INVAL);
	}
	*out = NULL;
	group = calloc(1, sizeof(*group));
	if (group == NULL) {
		return (LIBG_ERR_NOMEM);
	}
	group->connection = sprot_connect(SPROT_DEFAULT_SERVICE);
	if (group->connection == NULL) {
		free(group);
		return (LIBG_ERR_DRIVER);
	}
	result = libg_window_open(
	    group, NULL, title, xml_path, width, height, 0, out);
	if (result != LIBG_OK) {
		sprot_disconnect(group->connection);
		free(group);
	}
	return (result);
}

int
libgWindowOpenPeer(libg_window_t *peer, const char *title, const char *xml_path,
    uint32_t width, uint32_t height, libg_window_t **out)
{
	if (peer == NULL || peer->released || peer->group->disconnected ||
	    title == NULL || out == NULL || width == 0 || height == 0) {
		return (LIBG_ERR_INVAL);
	}
	return (libg_window_open(
	    peer->group, NULL, title, xml_path, width, height, 0, out));
}

int
libgWindowOpenOwned(libg_window_t *owner, const char *title,
    const char *xml_path, uint32_t width, uint32_t height, uint32_t flags,
    libg_window_t **out)
{
	if (owner == NULL || !owner->running || owner->released ||
	    owner->group->disconnected || title == NULL || out == NULL ||
	    width == 0 || height == 0) {
		return (LIBG_ERR_INVAL);
	}
	return (libg_window_open(
	    owner->group, owner, title, xml_path, width, height, flags, out));
}

static int
libg_window_input(libg_window_t *window, const sprot_event_t *event)
{
	struct srapi_input_event input;

	memset(&input, 0, sizeof(input));
	input.type = SRAPI_INPUT_MOUSE;
	input.flags = SRAPI_MOUSE_ABSOLUTE;
	switch (event->kind) {
	case SPROT_EVENT_POINTER_MOTION:
	case SPROT_EVENT_POINTER_ENTER:
		window->mouse_x = event->u.pointer_motion.x;
		window->mouse_y = event->u.pointer_motion.y;
		input.flags |= SRAPI_MOUSE_MOVE;
		break;
	case SPROT_EVENT_POINTER_LEAVE:
		libgResetInput(window->context);
		window->context->host_hot = NULL;
		window->context->host_active = NULL;
		window->context->mouse_x = -1;
		window->context->mouse_y = -1;
		window->context->mouse_buttons = 0;
		window->context->drag_grab = LIBG_DRAG_NONE;
		window->mouse_x = window->mouse_y = -1;
		window->buttons = 0;
		return (LIBG_OK);
	case SPROT_EVENT_POINTER_BUTTON:
		if (event->u.pointer_button.state ==
		    SPROT_BUTTON_STATE_PRESSED) {
			window->buttons |= event->u.pointer_button.button;
		} else {
			window->buttons &= ~event->u.pointer_button.button;
		}
		input.flags |= SRAPI_MOUSE_BUTTON;
		break;
	case SPROT_EVENT_POINTER_AXIS:
		input.flags |= SRAPI_MOUSE_WHEEL;
		input.dz = event->u.pointer_axis.dy;
		break;
	case SPROT_EVENT_KEY:
		input.type = SRAPI_INPUT_KEYBOARD;
		input.flags = event->u.key.state == SPROT_KEY_STATE_PRESSED
		    ? SRAPI_KEY_PRESS
		    : SRAPI_KEY_RELEASE;
		input.key = event->u.key.scancode;
		input.mods = event->u.key.modifiers;
		break;
	case SPROT_EVENT_TEXT:
		return (libgHandleText(window->context, event->u.text.utf8,
		    event->u.text.length));
	default:
		return (LIBG_OK);
	}
	input.x = window->mouse_x;
	input.y = window->mouse_y;
	input.buttons = window->buttons;
	return (libgHandleInput(window->context, &input));
}

static int
libg_window_is_input(const sprot_event_t *event)
{
	return (event->kind == SPROT_EVENT_POINTER_MOTION ||
	    event->kind == SPROT_EVENT_POINTER_ENTER ||
	    event->kind == SPROT_EVENT_POINTER_LEAVE ||
	    event->kind == SPROT_EVENT_POINTER_BUTTON ||
	    event->kind == SPROT_EVENT_POINTER_AXIS ||
	    event->kind == SPROT_EVENT_KEY || event->kind == SPROT_EVENT_TEXT);
}

static int
libg_window_event(struct libg_window_group *group, const sprot_event_t *event)
{
	libg_window_t *window, *target;
	uint64_t last_registration;
	uint32_t width, height;
	int result, consumed;

	last_registration = group->next_registration;
	consumed = 0;
	for (window = group->windows; window != NULL; window = window->next) {
		if (!window->running || window->event == NULL ||
		    window->registration > last_registration) {
			continue;
		}
		result = window->event(event, window->handler_data);
		if (result < 0) {
			return (result);
		}
		if (window->running && window->context != NULL) {
			libgMousePosition(window->context, &window->mouse_x,
			    &window->mouse_y, &window->buttons);
		}
		if (result > 0) {
			consumed = 1;
			break;
		}
	}
	if (event->kind == SPROT_EVENT_DISCONNECT) {
		group->disconnected = 1;
		for (window = group->windows; window != NULL;
		    window = window->next) {
			libg_window_stop(window);
		}
		return (LIBG_ERR_DRIVER);
	}
	if (event->kind == SPROT_EVENT_ERROR) {
		return (consumed ? LIBG_OK : LIBG_ERR_DRIVER);
	}
	target = NULL;
	for (window = group->windows; window != NULL; window = window->next) {
		if (window->running &&
		    event->object_id == sprot_surface_id(window->surface)) {
			target = window;
			break;
		}
	}
	if (target == NULL) {
		return (LIBG_OK);
	}
	switch (event->kind) {
	case SPROT_EVENT_SURFACE_CLOSE:
	case SPROT_EVENT_SURFACE_DESTROYED:
		libg_window_stop(target);
		return (LIBG_OK);
	case SPROT_EVENT_SURFACE_FRAME:
		if (event->serial == target->frame_serial) {
			target->frame_pending = 0;
		}
		return (LIBG_OK);
	case SPROT_EVENT_SURFACE_FOCUS:
		libgSetWindowState(target->context,
		    (event->u.focus.state & SPROT_SURFACE_STATE_FOCUSED) != 0,
		    (event->u.focus.state & SPROT_SURFACE_STATE_BLOCKED) == 0);
		if (!target->context->window_active) {
			target->buttons = 0;
		}
		return (LIBG_OK);
	case SPROT_EVENT_SURFACE_CONFIGURE:
		width = event->u.configure.width;
		height = event->u.configure.height;
		if (width == 0 || height == 0) {
			return (LIBG_OK);
		}
		return (libg_window_resize(target, width, height));
	default:
		return (consumed ? LIBG_OK : libg_window_input(target, event));
	}
}

libg_context_t *
libgWindowContext(const libg_window_t *window)
{
	return (window != NULL && !window->released ? window->context : NULL);
}

libg_elem_t *
libgWindowRoot(const libg_window_t *window)
{
	return (window != NULL && !window->released ? window->root : NULL);
}

sprot_surface_t *
libgWindowSurface(const libg_window_t *window)
{
	return (window != NULL && !window->released ? window->surface : NULL);
}

sprot_connection_t *
libgWindowConnection(const libg_window_t *window)
{
	return (window != NULL && !window->released ? window->group->connection
						    : NULL);
}

void
libgWindowSetHandlers(libg_window_t *window, libg_window_event_fn event,
    libg_window_draw_fn draw, void *userdata)
{
	if (window != NULL && !window->released) {
		window->event = event;
		window->draw = draw;
		window->handler_data = userdata;
	}
}

void
libgWindowSetTick(
    libg_window_t *window, libg_window_tick_fn tick, void *userdata)
{
	if (window != NULL && !window->released) {
		window->tick = tick;
		window->tick_data = userdata;
	}
}

static int
libg_window_draw(libg_window_t *window)
{
	struct srapi_region region;
	int result;

	libgHostProcessInput(window->context);
	if (!window->running) {
		return (LIBG_OK);
	}
	result = 0;
	if (window->draw != NULL) {
		result = window->draw(window->handler_data);
		if (result < 0 || !window->running) {
			return (result < 0 ? result : LIBG_OK);
		}
	}
	if (result == 0) {
		(void)libgBeginOverlay(window->context);
		result = libgPresent(window->context);
		if (result != LIBG_OK) {
			return (result);
		}
		window->context->invalid_valid = 0;
	}
	if (window->frame_needed) {
		if (sprot_request_frame_serial(
			window->surface, &window->frame_serial) != 0) {
			return (errno == EAGAIN || errno == EBUSY
				? LIBG_OK
				: LIBG_ERR_DRIVER);
		}
		window->frame_needed = 0;
		window->frame_pending = 1;
	} else if (window->deferred && !window->frame_pending) {
		memset(&region, 0, sizeof(region));
		region.width = libgWidth(window->context);
		region.height = libgHeight(window->context);
		return (libg_window_present(window, &region));
	}
	return (LIBG_OK);
}

static int
libg_window_ready(struct libg_window_group *group)
{
	libg_window_t *window;

	for (window = group->windows; window != NULL; window = window->next) {
		if (window->running && !window->frame_pending &&
		    !window->frame_needed &&
		    (window->deferred || window->context->invalid_valid)) {
			return (1);
		}
	}
	return (0);
}

static int
libg_window_timeout(struct libg_window_group *group)
{
	libg_window_t *window;

	if (libg_window_ready(group)) {
		return (0);
	}
	for (window = group->windows; window != NULL; window = window->next) {
		if (window->running && window->context->animation_pending) {
			return (16);
		}
	}
	return (100);
}

int
libgWindowRun(libg_window_t *window, libg_window_tick_fn tick, void *userdata)
{
	sprot_event_t event;
	struct libg_window_group *group;
	libg_window_t *current;
	uint64_t now, last_registration;
	int result, alive, burst;

	if (window == NULL || window->released || !window->running ||
	    window->group->run_active) {
		return (LIBG_ERR_INVAL);
	}
	group = window->group;
	group->run_active = window->run_reference = 1;
	result = LIBG_OK;
	for (;;) {
		alive = 0;
		for (current = group->windows; current != NULL;
		    current = current->next) {
			if (current->running) {
				alive = 1;
				libgResetInput(current->context);
			}
		}
		if (!alive || group->disconnected) {
			break;
		}
		group->dispatch_depth++;
		for (burst = 0; burst < 32; burst++) {
			result = sprot_poll_event(group->connection, &event,
			    burst == 0 ? libg_window_timeout(group) : 0);
			if (result < 0) {
				group->disconnected = 1;
				result = LIBG_ERR_DRIVER;
				break;
			}
			if (result == 0) {
				break;
			}
			result = libg_window_event(group, &event);
			/* Apply input before later geometry changes. */
			if (result != LIBG_OK || libg_window_is_input(&event)) {
				break;
			}
		}
		if (result == LIBG_OK) {
			now = libg_window_now();
			last_registration = group->next_registration;
			for (current = group->windows; current != NULL;
			    current = current->next) {
				if (!current->running ||
				    current->registration > last_registration) {
					continue;
				}
				if (current == window && tick != NULL) {
					tick(current, now, userdata);
				} else if (current->tick != NULL) {
					current->tick(
					    current, now, current->tick_data);
				}
				if (current->running) {
					result = libg_window_draw(current);
					if (result != LIBG_OK) {
						break;
					}
				}
			}
		}
		group->dispatch_depth--;
		libg_window_sweep(group);
		if (result != LIBG_OK) {
			break;
		}
	}
	if (result != LIBG_OK || group->disconnected) {
		for (current = group->windows; current != NULL;
		    current = current->next) {
			libg_window_stop(current);
		}
	}
	window->run_reference = group->run_active = 0;
	libg_window_sweep(group);
	return (result);
}

void
libgWindowStop(libg_window_t *window)
{
	if (window != NULL && !window->released) {
		libg_window_stop(window);
		libg_window_sweep(window->group);
	}
}

void
libgWindowClose(libg_window_t *window)
{
	if (window != NULL && !window->released) {
		libg_window_stop(window);
		window->released = 1;
		libg_window_sweep(window->group);
	}
}
