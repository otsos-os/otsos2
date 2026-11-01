/* !DEFINES!
$define %type desktop_file_dialog as owned modal surface and LibFM context
$define %func desktopFileOptionsInit as procedure with args options, mode
$define %func desktopFileDialogOpen as function with args owner, options, out
$define %func desktopFileDialogEvent as function with args dialog, event
$define %func desktopFileDialogDraw as function with args dialog
$define %func desktopFileDialogNeedsPaint as function with args dialog
$define %func desktopFileDialogPoll as function with args dialog, path, capacity
$define %func desktopFileDialogClose as procedure with args dialog
$define %func dialog_present as function with args dialog, region
$define %func dialog_resize as function with args dialog, width, height
$define %func dialog_input as function with args event
*/
/* !SPACE!
$space %internal desktop_file_dialog
$space %internal dialog_present, dialog_resize, dialog_input
$space %export desktopFileOptionsInit, desktopFileDialogOpen
$space %export desktopFileDialogEvent, desktopFileDialogDraw
$space %export desktopFileDialogNeedsPaint, desktopFileDialogPoll
$space %export desktopFileDialogClose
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

#include <desktop_dialog.h>
#include <fm.h>
#include <native.h>
#include <srapi.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

struct desktop_file_dialog {
	fm_view_t *view;
	sprot_surface_t *surface;
	uint8_t *pixels;
	char path[DESKTOP_FILE_PATH_MAX];
	uint32_t owner_id, frame_serial;
	uint32_t width, height, stride;
	int result, error, frame_pending, frame_needed, deferred;
};

static int
dialog_present(void *userdata, const struct srapi_region *region)
{
	struct desktop_file_dialog *dialog;

	dialog = userdata;
	if (region == NULL || region->width == 0 || region->height == 0) {
		return (0);
	}
	if (dialog->frame_pending || dialog->frame_needed) {
		dialog->deferred = 1;
		return (0);
	}
	if (sprot_surface_pixels(dialog->surface) == NULL ||
	    !sprot_surface_alive(dialog->surface) ||
	    region->x < 0 || region->y < 0 ||
	    (uint32_t)region->x > dialog->width ||
	    region->width > dialog->width - (uint32_t)region->x ||
	    (uint32_t)region->y > dialog->height ||
	    region->height > dialog->height - (uint32_t)region->y) {
		errno = EINVAL;
		return (-1);
	}
	/* SWM snapshots the shared target before COMMIT replies. */
	if (sprot_damage(dialog->surface, region->x, region->y, region->width,
		region->height) != 0 ||
	    sprot_commit(dialog->surface) != 0) {
		if (errno == EAGAIN || errno == EBUSY) {
			dialog->deferred = 1;
			return (0);
		}
		dialog->error = errno != 0 ? errno : EIO;
		return (-1);
	}
	dialog->deferred = 0;
	if (sprot_request_frame_serial(
		dialog->surface, &dialog->frame_serial) != 0) {
		if (errno == EAGAIN || errno == EBUSY) {
			dialog->frame_needed = 1;
			return (0);
		}
		dialog->error = errno != 0 ? errno : EIO;
		return (-1);
	}
	dialog->frame_needed = 0;
	dialog->frame_pending = 1;
	return (0);
}

void
desktopFileOptionsInit(desktop_file_options_t *options, int mode)
{
	if (options == NULL) {
		return;
	}
	memset(options, 0, sizeof(*options));
	options->initial_path = "/";
	options->mode = mode;
	options->flags = DESKTOP_FILE_CONFIRM_REPLACE;
	options->width = 720;
	options->height = 480;
}

int
desktopFileDialogOpen(sprot_surface_t *owner,
    const desktop_file_options_t *options, desktop_file_dialog_t **out)
{
	fm_view_options_t view_options;
	sprot_window_options_t window_options;
	desktop_file_dialog_t *dialog;
	sprot_connection_t *connection;
	const char *title;
	uint32_t width, height, available_width, available_height;
	int error;

	if (owner == NULL || !sprot_surface_alive(owner) ||
	    sprot_surface_id(owner) == 0 || options == NULL || out == NULL ||
	    options->mode < DESKTOP_FILE_OPEN ||
	    options->mode > DESKTOP_FILE_DIRECTORY) {
		errno = EINVAL;
		return (-1);
	}
	*out = NULL;
	connection = sprot_surface_connection(owner);
	available_width = sprot_display_width(connection);
	available_height = sprot_display_height(connection);
	if (available_width <= 40 || available_height <= 100) {
		errno = EINVAL;
		return (-1);
	}
	available_width -= 40;
	available_height -= 100;
	width = options->width != 0 ? options->width : 720;
	height = options->height != 0 ? options->height : 480;
	if (width > available_width) {
		width = available_width;
	}
	if (height > available_height) {
		height = available_height;
	}
	dialog = calloc(1, sizeof(*dialog));
	if (dialog == NULL) {
		return (-1);
	}
	dialog->owner_id = sprot_surface_id(owner);
	dialog->width = width;
	dialog->height = height;
	dialog->surface = sprot_create_surface(connection, width, height);
	if (dialog->surface == NULL) {
		goto fail;
	}
	dialog->stride = sprot_surface_stride(dialog->surface);
	dialog->pixels = (uint8_t *)sprot_surface_pixels(dialog->surface);
	sprot_window_options_init(&window_options);
	window_options.owner_id = dialog->owner_id;
	window_options.flags = SPROT_WINDOW_MODAL | SPROT_WINDOW_DIALOG |
	    SPROT_WINDOW_CENTER_OWNER;
	window_options.min_width = width < 360 ? width : 360;
	window_options.min_height = height < 280 ? height : 280;
	title = options->title;
	if (title == NULL || title[0] == '\0') {
		title = options->mode == DESKTOP_FILE_SAVE
		    ? "Save file"
		    : (options->mode == DESKTOP_FILE_DIRECTORY ? "Select folder"
							       : "Open file");
	}
	if (sprot_set_window_options(dialog->surface, &window_options) != 0 ||
	    sprot_set_title(dialog->surface, title) != 0) {
		goto fail;
	}
	fmViewOptionsInit(&view_options, options->mode);
	view_options.title = title;
	view_options.initial_path = options->initial_path;
	view_options.default_name = options->default_name;
	view_options.patterns = options->patterns;
	view_options.filter_name = options->filter_name;
	view_options.default_extension = options->default_extension;
	view_options.flags = options->flags;
	if (fmViewCreateForTarget(dialog->pixels, width, height, dialog->stride,
		dialog_present, dialog, &view_options, &dialog->view) != 0 ||
	    fmViewDraw(dialog->view) != 0 || dialog->error != 0) {
		goto fail;
	}
	*out = dialog;
	return (0);
fail:
	error = dialog->error != 0 ? dialog->error : errno;
	desktopFileDialogClose(dialog);
	errno = error != 0 ? error : EIO;
	return (-1);
}

static int
dialog_input(const sprot_event_t *event)
{
	return (event->kind == SPROT_EVENT_POINTER_MOTION ||
	    event->kind == SPROT_EVENT_POINTER_ENTER ||
	    event->kind == SPROT_EVENT_POINTER_LEAVE ||
	    event->kind == SPROT_EVENT_POINTER_BUTTON ||
	    event->kind == SPROT_EVENT_POINTER_AXIS ||
	    event->kind == SPROT_EVENT_KEY || event->kind == SPROT_EVENT_TEXT);
}

static int
dialog_resize(desktop_file_dialog_t *dialog, uint32_t width, uint32_t height)
{
	uint8_t *pixels;
	uint32_t stride;

	if (width == 0 || height == 0) {
		return (0);
	}
	if (sprot_resize_surface(dialog->surface, width, height) != 0) {
		return (-1);
	}
	pixels = (uint8_t *)sprot_surface_pixels(dialog->surface);
	if (width == dialog->width && height == dialog->height &&
	    pixels == dialog->pixels) {
		return (0);
	}
	stride = sprot_surface_stride(dialog->surface);
	if (fmViewResizeTarget(dialog->view, pixels, width, height, stride) !=
	    0) {
		return (-1);
	}
	dialog->pixels = pixels;
	dialog->width = width;
	dialog->height = height;
	dialog->stride = stride;
	dialog->frame_pending = dialog->frame_needed = dialog->deferred = 0;
	dialog->frame_serial = 0;
	return (0);
}

int
desktopFileDialogEvent(
    desktop_file_dialog_t *dialog, const sprot_event_t *event)
{
	if (dialog == NULL || event == NULL) {
		return (0);
	}
	if (event->kind == SPROT_EVENT_DISCONNECT) {
		dialog->error = EPIPE;
		return (0);
	}
	if (event->object_id == dialog->owner_id) {
		if (event->kind == SPROT_EVENT_SURFACE_DESTROYED ||
		    event->kind == SPROT_EVENT_SURFACE_CLOSE) {
			dialog->result = DESKTOP_FILE_CANCELLED;
		}
		/* Discard owner input queued before the modal window was mapped. */
		return (dialog_input(event));
	}
	if (event->object_id != sprot_surface_id(dialog->surface)) {
		return (0);
	}
	if (event->kind == SPROT_EVENT_SURFACE_CLOSE ||
	    event->kind == SPROT_EVENT_SURFACE_DESTROYED) {
		dialog->result = DESKTOP_FILE_CANCELLED;
	} else if (event->kind == SPROT_EVENT_ERROR) {
		dialog->error = EIO;
	} else if (event->kind == SPROT_EVENT_SURFACE_FRAME) {
		if (event->serial == dialog->frame_serial) {
			dialog->frame_pending = 0;
		}
	} else if (event->kind == SPROT_EVENT_SURFACE_CONFIGURE) {
		if (dialog_resize(dialog, event->u.configure.width,
		    event->u.configure.height) != 0) {
			dialog->error = errno != 0 ? errno : EIO;
		}
	} else if (dialog->result == DESKTOP_FILE_PENDING &&
	    dialog->error == 0) {
		(void)fmViewEvent(dialog->view, event);
	}
	return (1);
}

int
desktopFileDialogDraw(desktop_file_dialog_t *dialog)
{
	struct srapi_region region;
	int result;

	if (dialog == NULL) {
		return (0);
	}
	if (dialog->error != 0) {
		errno = dialog->error;
		return (-1);
	}
	if (dialog->result != DESKTOP_FILE_PENDING || dialog->frame_pending) {
		return (0);
	}
	if (dialog->frame_needed) {
		if (sprot_request_frame_serial(
			dialog->surface, &dialog->frame_serial) != 0) {
			if (errno != EAGAIN && errno != EBUSY) {
				dialog->error = errno != 0 ? errno : EIO;
				return (-1);
			}
			return (0);
		}
		dialog->frame_needed = 0;
		dialog->frame_pending = 1;
		return (0);
	}
	if (fmViewNeedsPaint(dialog->view)) {
		result = fmViewDraw(dialog->view);
	} else if (dialog->deferred) {
		memset(&region, 0, sizeof(region));
		region.width = dialog->width;
		region.height = dialog->height;
		result = dialog_present(dialog, &region);
	} else {
		return (0);
	}
	if (result != 0) {
		dialog->error = errno != 0 ? errno : EIO;
	}
	return (result);
}

int
desktopFileDialogNeedsPaint(const desktop_file_dialog_t *dialog)
{
	return (dialog != NULL && dialog->error == 0 &&
	    dialog->result == DESKTOP_FILE_PENDING && !dialog->frame_pending &&
	    (dialog->frame_needed || dialog->deferred ||
		fmViewNeedsPaint(dialog->view)));
}

int
desktopFileDialogPoll(
    desktop_file_dialog_t *dialog, char *path, size_t capacity)
{
	size_t length;
	int result;

	if (dialog == NULL) {
		errno = EINVAL;
		return (-1);
	}
	if (dialog->error != 0) {
		errno = dialog->error;
		return (-1);
	}
	if (!sprot_surface_alive(dialog->surface)) {
		dialog->result = DESKTOP_FILE_CANCELLED;
	}
	if (dialog->result == DESKTOP_FILE_PENDING) {
		result = fmViewPoll(
		    dialog->view, dialog->path, sizeof(dialog->path));
		if (result < 0) {
			return (result);
		}
		dialog->result = result;
	}
	if (dialog->result == DESKTOP_FILE_ACCEPTED && path != NULL) {
		length = strlen(dialog->path) + 1;
		if (capacity < length) {
			errno = EOVERFLOW;
			return (-1);
		}
		memcpy(path, dialog->path, length);
	}
	return (dialog->result);
}

void
desktopFileDialogClose(desktop_file_dialog_t *dialog)
{
	if (dialog != NULL) {
		fmViewDestroy(dialog->view);
		sprot_destroy_surface(dialog->surface);
		free(dialog);
	}
}
