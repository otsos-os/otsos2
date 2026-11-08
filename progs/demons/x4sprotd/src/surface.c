/* !DEFINES!

$define %func x4DrawableFind as function with args x4_peer_t *peer, uint32_t
	id
$define %func x4SurfaceObject as function with args x4_peer_t *peer, uint32_t
	native_id
$define %func window_present as function with args void *context, const struct
	srapi_region *region
$define %func drawable_create as function with args x4_peer_t *peer, uint32_t
	width, uint32_t height, uint32_t depth, const x4_window_info_t *info,
	uint32_t *id
$define %func frame_paint as procedure with args x4_drawable_t *window
$define %func window_bind as function with args x4_drawable_t *window
$define %func window_close as procedure with args x4_drawable_t *window
$define %func x4DrawablesClose as procedure with args x4_peer_t *peer
$define %func x4WindowConfigure as function with args x4_peer_t *peer,
	uint32_t id, uint32_t width, uint32_t height
$define %func x4DrawableRetire as procedure with args x4_peer_t *peer,
	uint32_t id
$define %func x4Dispatch as procedure with args x4_peer_t *peer, const
	x4_packet_t *request, x4_packet_t *reply

*/

/* !SPACE!

$space %internal window_present, drawable_create, window_close
$space %internal frame_paint, window_bind
$space %export x4DrawableFind, x4SurfaceObject
$space %export x4DrawablesClose, x4Dispatch
$space %export x4WindowConfigure
$space %export x4DrawableRetire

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

#include <errno.h>
#include <stdlib.h>
#include <string.h>

static uint32_t next_drawable = 0x100;

x4_drawable_t *
x4DrawableFind(x4_peer_t *peer, uint32_t id)
{
	x4_drawable_t *window;

	for (window = peer->drawables; window != NULL; window = window->next) {
		if (window->id == id) {
			return (window);
		}
	}
	return (NULL);
}

uint32_t
x4SurfaceObject(x4_peer_t *peer, uint32_t native_id)
{
	x4_drawable_t *drawable;

	for (drawable = peer->drawables; drawable != NULL;
	    drawable = drawable->next) {
		if (drawable->surface != NULL &&
		    sprot_surface_id(drawable->surface) == native_id) {
			return (drawable->id);
		}
	}
	return (0);
}

static int
window_present(void *context, const struct srapi_region *region)
{
	x4_drawable_t *window;

	window = context;
	if (window->surface == NULL) {
		return (0);
	}
	if (region != NULL &&
	    sprot_damage(window->surface, (int32_t)region->x + (int32_t)window->border,
	    (int32_t)region->y + (int32_t)window->border,
	    region->width, region->height) != 0) {
		return (-1);
	}
	return (sprot_commit(window->surface));
}
static void
frame_paint(x4_drawable_t *window)
{
	libg_rect_t rectangle;
	uint32_t width, height, border;

	border = window->border;
	if (window->frame == NULL || border == 0) {
		return;
	}
	width = window->width + 2 * border;
	height = window->height + 2 * border;
	rectangle.x = rectangle.y = 0;
	rectangle.width = (int32_t)width;
	rectangle.height = (int32_t)border;
	libgFillRect(window->frame, rectangle, 0xff000000u | window->border_color);
	rectangle.y = (int32_t)(height - border);
	libgFillRect(window->frame, rectangle, 0xff000000u | window->border_color);
	rectangle.y = (int32_t)border;
	rectangle.width = (int32_t)border;
	rectangle.height = (int32_t)window->height;
	libgFillRect(window->frame, rectangle, 0xff000000u | window->border_color);
	rectangle.x = (int32_t)(width - border);
	libgFillRect(window->frame, rectangle, 0xff000000u | window->border_color);
}

static int
window_bind(x4_drawable_t *window)
{
	void *base;
	uint32_t width, height;
	int result;

	base = sprot_surface_pixels(window->surface);
	window->stride = sprot_surface_stride(window->surface);
	window->pixels = (unsigned char *)base +
	    (size_t)window->border * window->stride + window->border * 4u;
	width = window->width + 2 * window->border;
	height = window->height + 2 * window->border;
	result = window->graphics == NULL ?
	    libgCreateForTarget(window->pixels, window->width, window->height,
	    window->stride, window_present, window, NULL, &window->graphics) :
	    libgResizeTarget(window->graphics, window->pixels, window->width,
	    window->height, window->stride);
	if (result != LIBG_OK) {
		return (-1);
	}
	if (window->border != 0 && window->frame == NULL) {
		result = libgCreateForTarget(base, width, height, window->stride,
		    NULL, NULL, NULL, &window->frame);
		if (result != LIBG_OK) {
			return (-1);
		}
	} else if (window->frame != NULL) {
		if (libgResizeTarget(window->frame, base, width, height,
		    window->stride) != LIBG_OK) {
			return (-1);
		}
	}
	frame_paint(window);
	return (sprot_damage(window->surface, 0, 0, width, height));
}

static int
drawable_create(x4_peer_t *peer, uint32_t width, uint32_t height,
    uint32_t depth, const x4_window_info_t *info, uint32_t *id)
{
	libg_rect_t background;
	sprot_window_options_t options;
	x4_drawable_t *window;
	int result;

	if (width == 0 || height == 0 || width > 65535 || height > 65535 ||
	    (depth != 1 && depth != 24) || next_drawable >= 0xfffffffeu ||
	    (info != NULL && (info->border_width > 65535 ||
	    (info->window_class != 1 && info->window_class != 2)))) {
		return (EINVAL);
	}
	window = calloc(1, sizeof(*window));
	if (window == NULL) {
		return (ENOMEM);
	}
	window->width = width;
	window->height = height;
	window->depth = depth;
	if (info != NULL) {
		window->window_class = info->window_class;
		window->border = info->border_width;
		window->border_color = info->border_color;
		window->background = info->background;
	}
	if (window->window_class == 2) {
		/* Logical input-only windows provide properties and selections.
		 * Native global input capture is unavailable. */
		window->depth = 0;
	} else if (info != NULL) {
		window->surface = sprot_create_surface(peer->sprot,
		    width + 2 * window->border, height + 2 * window->border);
		if (window->surface == NULL || window_bind(window) != 0) {
			libgDestroy(window->graphics);
			libgDestroy(window->frame);
			if (window->surface != NULL) {
				sprot_destroy_surface(window->surface);
			}
			free(window);
			return (ENOMEM);
		}
		sprot_window_options_init(&options);
		options.min_width = options.min_height = 2 * window->border + 1;
		if (sprot_set_window_options(window->surface, &options) != 0 ||
		    sprot_set_visible(window->surface, 0) != 0) {
			libgDestroy(window->graphics);
			libgDestroy(window->frame);
			sprot_destroy_surface(window->surface);
			free(window);
			return (EIO);
		}
		memset(&background, 0, sizeof(background));
		background.width = (int32_t)width;
		background.height = (int32_t)height;
		libgFillRect(window->graphics, background,
		    0xff000000u | window->background);
	} else {
		window->stride = width * sizeof(uint32_t);
		window->pixels = calloc(height, window->stride);
		if (window->pixels == NULL) {
			free(window);
			return (ENOMEM);
		}
		result = libgCreateForTarget(window->pixels, width, height, window->stride,
		    NULL, NULL, NULL, &window->graphics);
		if (result != LIBG_OK) {
			free(window->pixels);
			free(window);
			return (ENOMEM);
		}
	}
	window->next = peer->drawables;
	peer->drawables = window;
	window->id = next_drawable++;
	*id = window->id;
	return (0);
}

static void
window_close(x4_drawable_t *window)
{
	x4X11DropWindow(window->id);
	x4CursorWindowClose(window);
	libgDestroy(window->graphics);
	libgDestroy(window->frame);
	if (window->surface != NULL) {
		sprot_destroy_surface(window->surface);
	} else {
		free(window->pixels);
	}
	free(window);
}

void
x4DrawablesClose(x4_peer_t *peer)
{
	x4_drawable_t *window;

	while (peer->drawables != NULL) {
		window = peer->drawables;
		peer->drawables = window->next;
		window_close(window);
	}
}

void
x4DrawableRetire(x4_peer_t *peer, uint32_t id)
{
	x4_drawable_t *drawable, **link;

	for (link = &peer->drawables; *link != NULL; link = &(*link)->next) {
		drawable = *link;
		if (drawable->id == id && drawable->surface != NULL) {
			*link = drawable->next;
			window_close(drawable);
			return;
		}
	}
}

void
x4Dispatch(x4_peer_t *peer, const x4_packet_t *request, x4_packet_t *reply)
{
	char text[X4_PACKET_BYTES + 1];
	x4_display_info_t information;
	x4_window_info_t creation;
	x4_line_t line;
	x4_rect_t rectangle;
	x4_drawable_t *window, *parent, *ancestor, **link;
	libg_rect_t bounds;
	libg_text_metrics_t metrics;
	uint32_t *pixels;
	uint32_t values[4];
	uint32_t length, width, height, stride, column;
	int error;

	memset(reply, 0, sizeof(*reply));
	reply->length = X4_PACKET_HEADER;
	reply->kind = X4_PACKET_REPLY;
	reply->opcode = request->opcode;
	reply->object = request->object;
	reply->serial = request->serial;
	length = request->length - X4_PACKET_HEADER;
	error = 0;
	if (x4AtomsDispatch(request, reply) ||
	    x4CopyDispatch(peer, request, reply) ||
	    x4InputDispatch(peer, request, reply) ||
	    x4FontsDispatch(peer, request, reply) ||
	    x4CursorsDispatch(peer, request, reply) ||
	    x4X11Dispatch(peer, request, reply)) {
		return;
	}
	window = x4DrawableFind(peer, request->object);
	if (request->opcode != X4_OP_CREATE &&
	    request->opcode != X4_OP_PIXMAP_CREATE && request->opcode != X4_OP_INFO &&
	    window == NULL) {
		reply->status = ENOENT;
		return;
	}
	if (window != NULL && window->depth == 0 &&
	    (request->opcode == X4_OP_FILL_RECT || request->opcode == X4_OP_LINE ||
	    request->opcode == X4_OP_TEXT || request->opcode == X4_OP_IMAGE_ROW ||
	    request->opcode == X4_OP_IMAGE_READ_ROW)) {
		reply->status = EINVAL;
		return;
	}
	if (window != NULL && window->window_class == 0 &&
	    window->surface == NULL &&
	    (request->opcode == X4_OP_VISIBLE || request->opcode == X4_OP_TITLE ||
	    request->opcode == X4_OP_ROLE || request->opcode == X4_OP_RESIZE)) {
		reply->status = EINVAL;
		return;
	}
	switch (request->opcode) {
	case X4_OP_INFO:
		if (length != 0) {
			error = EINVAL;
			break;
		}
		memset(&information, 0, sizeof(information));
		information.width = sprot_display_width(peer->sprot);
		information.height = sprot_display_height(peer->sprot);
		information.format = SPROT_PIXEL_FORMAT_BGRA8888;
		memcpy(reply->data, &information, sizeof(information));
		reply->length += sizeof(information);
		break;
	case X4_OP_CREATE:
		if (length != 2 * sizeof(uint32_t) && length != sizeof(creation)) {
			error = EINVAL;
			break;
		}
		memset(&creation, 0, sizeof(creation));
		creation.window_class = 1;
		memcpy(&creation, request->data, length);
		error = drawable_create(peer, creation.width, creation.height, 24,
		    &creation,
		    &reply->object);
		break;
	case X4_OP_PIXMAP_CREATE:
		if (length != 3 * sizeof(uint32_t)) {
			error = EINVAL;
			break;
		}
		memcpy(values, request->data, length);
		error = drawable_create(peer, values[0], values[1], values[2], NULL,
		    &reply->object);
		break;
	case X4_OP_DESTROY:
		if (length != 0) {
			error = EINVAL;
			break;
		}
		for (link = &peer->drawables; *link != window;
		    link = &(*link)->next) {
		}
		*link = window->next;
		window_close(window);
		break;
	case X4_OP_VISIBLE:
		if (length != sizeof(uint32_t)) {
			error = EINVAL;
			break;
		}
		memcpy(values, request->data, length);
		error = window->surface == NULL ? 0 :
		    sprot_set_visible(window->surface, values[0] != 0) == 0 ?
		    0 : EIO;
		break;
	case X4_OP_TITLE:
		if (length > SPROT_MAX_TITLE ||
		    memchr(request->data, 0, length) != NULL) {
			error = EINVAL;
			break;
		}
		memcpy(text, request->data, length);
		text[length] = 0;
		error = window->surface == NULL ? 0 :
		    sprot_set_title(window->surface, text) == 0 ? 0 : EIO;
		break;
	case X4_OP_RESIZE:
		if (length != 2 * sizeof(uint32_t)) {
			error = EINVAL;
			break;
		}
		memcpy(values, request->data, length);
		error = x4WindowConfigure(peer, request->object,
		    values[0], values[1]) == 0 ? 0 : EIO;
		break;
	case X4_OP_FILL_RECT:
		if (length != sizeof(rectangle)) {
			error = EINVAL;
			break;
		}
		memcpy(&rectangle, request->data, length);
		if (rectangle.width > INT32_MAX || rectangle.height > INT32_MAX) {
			error = EINVAL;
			break;
		}
		bounds.x = rectangle.x;
		bounds.y = rectangle.y;
		bounds.width = (int32_t)rectangle.width;
		bounds.height = (int32_t)rectangle.height;
		rectangle.color = 0xff000000u | (rectangle.color &
		    (window->depth == 1 ? 1u : 0xffffffu));
		libgFillRect(window->graphics, bounds, rectangle.color);
		break;
	case X4_OP_LINE:
		if (length != sizeof(line)) {
			error = EINVAL;
			break;
		}
		memcpy(&line, request->data, length);
		line.color = 0xff000000u | (line.color &
		    (window->depth == 1 ? 1u : 0xffffffu));
		libgLine(window->graphics, line.x1, line.y1, line.x2, line.y2,
		    line.color);
		break;
	case X4_OP_TEXT:
		if (window->depth == 1) {
			error = ENOSYS;
			break;
		}
		if (length < 3 * sizeof(uint32_t)) {
			error = EINVAL;
			break;
		}
		memcpy(values, request->data, 3 * sizeof(uint32_t));
		length -= 3 * sizeof(uint32_t);
		memcpy(text, request->data + 3 * sizeof(uint32_t), length);
		text[length] = 0;
		libgTextMetrics(window->graphics, 0, &metrics);
		libgText(window->graphics, (int32_t)values[0],
		    (int32_t)values[1] - metrics.ascent, text, values[2]);
		break;
	case X4_OP_PRESENT:
		if (length != 0) {
			error = EINVAL;
			break;
		}
		error = window->window_class == 2 ? 0 :
		    libgPresent(window->graphics) == LIBG_OK ? 0 : EIO;
		break;
	case X4_OP_ACTIVATE:
		if (length != 0 || window->surface == NULL) {
			error = EINVAL;
			break;
		}
		error = sprot_activate_surface(window->surface) == 0 ? 0 : EIO;
		break;
	case X4_OP_CURSOR_SET:
		if (length != sizeof(uint32_t)) {
			error = EINVAL;
			break;
		}
		memcpy(values, request->data, length);
		error = window->surface == NULL ? 0 :
		    sprot_set_cursor(window->surface, values[0]) == 0 ? 0 : EIO;
		break;
	case X4_OP_WINDOW_STYLE:
		if (length != sizeof(values) || window->window_class == 0) {
			error = EINVAL;
			break;
		}
		memcpy(values, request->data, sizeof(values));
		if (values[0] & 1) {
			window->background = values[1];
		}
		if (values[0] & 2) {
			window->border_color = values[2];
			frame_paint(window);
			if (window->surface != NULL) {
				(void)sprot_damage(window->surface, 0, 0,
				    window->width + 2 * window->border,
				    window->height + 2 * window->border);
				error = sprot_commit(window->surface) == 0 ? 0 : EIO;
			}
		}
		if (values[0] & 4) {
			window->gravity = values[3];
		}
		break;
	case X4_OP_ROLE: {
		uint32_t parent_id;
		int32_t position_x, position_y;

		if (length != 4 * sizeof(uint32_t)) {
			error = EINVAL;
			break;
		}
		memcpy(values, request->data, length);
		parent = values[0] != SPROT_SURFACE_ROLE_TOPLEVEL ?
		    x4DrawableFind(peer, values[1]) : NULL;
		/* Privileged desktop/panel roles are outside client authority. */
		if (values[0] > SPROT_SURFACE_ROLE_SUBSURFACE ||
		    (values[0] != SPROT_SURFACE_ROLE_TOPLEVEL &&
		    (parent == NULL || parent->window_class == 0 ||
		    (window->window_class != 2 && parent->surface == NULL)))) {
			error = EINVAL;
			break;
		}
		for (ancestor = parent; ancestor != NULL;
		    ancestor = x4DrawableFind(peer, ancestor->parent)) {
			if (ancestor == window) {
				error = EINVAL;
				break;
			}
		}
		if (error != 0) {
			break;
		}
		parent_id = values[1];
		position_x = (int32_t)values[2];
		position_y = (int32_t)values[3];
		if (values[0] != SPROT_SURFACE_ROLE_TOPLEVEL) {
			values[2] += parent->border;
			values[3] += parent->border;
			values[1] = parent->surface != NULL ? sprot_surface_id(parent->surface) : 0;
		}
		error = window->window_class == 2 ? 0 :
		    sprot_set_role(window->surface, values[0], values[1],
		    (int32_t)values[2], (int32_t)values[3]) == 0 ? 0 : EIO;
		if (error == 0) {
			window->parent = parent_id != 0 ? parent_id : 0xfffffffeu;
			window->x = position_x;
			window->y = position_y;
		}
		break;
	}
	case X4_OP_IMAGE_ROW:
	case X4_OP_IMAGE_READ_ROW:
		if (length < 3 * sizeof(uint32_t)) {
			error = EINVAL;
			break;
		}
		memcpy(values, request->data, 3 * sizeof(uint32_t));
		width = window->width;
		height = window->height;
		stride = window->stride;
		if (values[0] > width || values[1] >= height ||
		    values[2] > width - values[0] ||
		    (request->opcode == X4_OP_IMAGE_ROW &&
		    length - 3 * sizeof(uint32_t) !=
		    (uint64_t)values[2] * sizeof(uint32_t)) ||
		    (request->opcode == X4_OP_IMAGE_READ_ROW &&
		    (length != 3 * sizeof(uint32_t) ||
		    values[2] > X4_PACKET_BYTES / sizeof(uint32_t)))) {
			error = EINVAL;
			break;
		}
		if (request->opcode == X4_OP_IMAGE_READ_ROW) {
			memcpy(reply->data,
			    (unsigned char *)window->pixels +
			    (size_t)values[1] * stride +
			    values[0] * sizeof(uint32_t),
			    (size_t)values[2] * sizeof(uint32_t));
			reply->length += values[2] * sizeof(uint32_t);
			break;
		}
		memcpy((unsigned char *)window->pixels +
		    (size_t)values[1] * stride + values[0] * sizeof(uint32_t),
		    request->data + 3 * sizeof(uint32_t),
		    (size_t)values[2] * sizeof(uint32_t));
		pixels = (uint32_t *)((unsigned char *)window->pixels +
		    (size_t)values[1] * stride) + values[0];
		for (column = 0; column < values[2]; column++) {
			pixels[column] = 0xff000000u | (pixels[column] &
			    (window->depth == 1 ? 1u : 0xffffffu));
		}
		if (window->surface != NULL) {
			error = sprot_damage(window->surface,
			    (int32_t)(values[0] + window->border),
			    (int32_t)(values[1] + window->border), values[2], 1) == 0 ? 0 : EIO;
		}
		break;
	default:
		error = ENOSYS;
		break;
	}
	reply->status = error;
}


int
x4WindowConfigure(x4_peer_t *peer, uint32_t id, uint32_t width, uint32_t height)
{
	libg_rect_t background;
	x4_drawable_t *window;
	unsigned char *saved, *destination;
	uint32_t old_width, old_height, copy_width, copy_height, row;
	int32_t dx, dy, sx, sy;
	size_t bytes;
	int changed;

	window = x4DrawableFind(peer, id);
	if (window == NULL || width == 0 || height == 0 ||
	    width > 65535 || height > 65535) {
		return (-1);
	}
	if (window->window_class == 2) {
		window->width = width;
		window->height = height;
		return (0);
	}
	if (window->surface == NULL) {
		return (-1);
	}
	old_width = window->width;
	old_height = window->height;
	changed = old_width != width || old_height != height;
	saved = NULL;
	if (changed && window->gravity != 0) {
		bytes = (size_t)old_width * old_height * sizeof(uint32_t);
		saved = malloc(bytes);
		if (saved == NULL) {
			return (-1);
		}
		for (row = 0; row < old_height; row++) {
			memcpy(saved + (size_t)row * old_width * sizeof(uint32_t),
			    (unsigned char *)window->pixels + (size_t)row * window->stride,
			    (size_t)old_width * sizeof(uint32_t));
		}
	}
	if (sprot_resize_surface(window->surface, width + 2 * window->border,
	    height + 2 * window->border) != 0) {
		free(saved);
		return (-1);
	}
	window->width = width;
	window->height = height;
	if (window_bind(window) != 0) {
		free(saved);
		return (-1);
	}
	if (changed) {
		memset(&background, 0, sizeof(background));
		background.width = (int32_t)width;
		background.height = (int32_t)height;
		libgFillRect(window->graphics, background,
		    0xff000000u | window->background);
	}
	if (saved != NULL) {
		dx = dy = 0;
		if (window->gravity >= 1 && window->gravity <= 9) {
			dx = (int32_t)width - (int32_t)old_width;
			dy = (int32_t)height - (int32_t)old_height;
			switch ((window->gravity - 1) % 3) {
			case 0: dx = 0; break;
			case 1: dx /= 2; break;
			default: break;
			}
			switch ((window->gravity - 1) / 3) {
			case 0: dy = 0; break;
			case 1: dy /= 2; break;
			default: break;
			}
		}
		sx = dx < 0 ? -dx : 0;
		sy = dy < 0 ? -dy : 0;
		dx = dx > 0 ? dx : 0;
		dy = dy > 0 ? dy : 0;
		copy_width = old_width - (uint32_t)sx;
		copy_height = old_height - (uint32_t)sy;
		if (copy_width > width - (uint32_t)dx) {
			copy_width = width - (uint32_t)dx;
		}
		if (copy_height > height - (uint32_t)dy) {
			copy_height = height - (uint32_t)dy;
		}
		for (row = 0; row < copy_height; row++) {
			destination = (unsigned char *)window->pixels +
			    ((size_t)(uint32_t)dy + row) * window->stride +
			    (uint32_t)dx * sizeof(uint32_t);
			memcpy(destination, saved +
			    ((size_t)(uint32_t)sy + row) * old_width * sizeof(uint32_t) +
			    (uint32_t)sx * sizeof(uint32_t), copy_width * sizeof(uint32_t));
		}
		free(saved);
	}
	return (sprot_commit(window->surface));
}
