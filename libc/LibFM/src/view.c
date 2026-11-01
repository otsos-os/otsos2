/* !DEFINES!
$define %func fmViewOptionsInit as procedure with args options, mode
$define %func fmViewCreate as function with args context, options, out view
$define %func fmViewEvent as function with args view, event
$define %func fmViewDraw as function with args view
$define %func fmViewNeedsPaint as function with args view
$define %func fmViewPoll as function with args view, path, capacity
$define %func fmViewDestroy as procedure with args view
$define %func fmViewCreateForTarget as function with args pixels, width,
    height, stride, present, userdata, options, out view
$define %func fmViewResizeTarget as function with args view, pixels, width,
    height, stride
$define %func view_copy as function with args out, capacity, text
$define %func view_now as function with args void
$define %func view_reset_input as procedure with args view
$define %func view_geometry as procedure with args view
*/
/* !SPACE!
$space %internal view_copy, view_now, view_reset_input
$space %internal view_geometry
$space %export fmViewOptionsInit, fmViewCreate, fmViewEvent, fmViewDraw
$space %export fmViewNeedsPaint, fmViewPoll, fmViewDestroy
$space %export fmViewCreateForTarget, fmViewResizeTarget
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

#include "fm_internal.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void
view_geometry(fm_view_t *view);

static int
view_copy(char *out, size_t capacity, const char *text)
{
	size_t length;

	if (out == NULL || capacity == 0) {
		errno = EINVAL;
		return (-1);
	}
	length = text != NULL ? strlen(text) : 0;
	if (length >= capacity) {
		errno = ENAMETOOLONG;
		return (-1);
	}
	if (length != 0) {
		memcpy(out, text, length);
	}
	out[length] = '\0';
	return (0);
}

static uint64_t
view_now(void)
{
	struct api_timeinfo time;

	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) != 0) {
		return (0);
	}
	return (time.uptime_sec * 1000u + time.uptime_nsec / 1000000u);
}

static void
view_reset_input(fm_view_t *view)
{
	struct srapi_input_event input;

	memset(&input, 0, sizeof(input));
	input.type = SRAPI_INPUT_MOUSE;
	input.flags =
	    SRAPI_MOUSE_ABSOLUTE | SRAPI_MOUSE_MOVE | SRAPI_MOUSE_BUTTON;
	input.x = view->mouse_x;
	input.y = view->mouse_y;
	(void)libgHandleInput(view->ui, &input);
	libgResetInput(view->ui);
}

void
fmViewOptionsInit(fm_view_options_t *options, int mode)
{
	if (options == NULL) {
		return;
	}
	memset(options, 0, sizeof(*options));
	options->mode = mode;
	options->initial_path = "/";
	options->flags = FM_VIEW_CONFIRM_REPLACE;
}

int
fmViewCreate(
    libg_context_t *context, const fm_view_options_t *options, fm_view_t **out)
{
	struct api_timeinfo time;
	struct api_fs_stat stat;
	fm_app_t *app;
	const char *initial;
	char directory[FM_PATH_MAX];
	int ret;

	if (context == NULL || options == NULL || out == NULL ||
	    options->mode < FM_VIEW_BROWSE ||
	    options->mode > FM_VIEW_DIRECTORY) {
		errno = EINVAL;
		return (-1);
	}
	*out = NULL;
	app = calloc(1, sizeof(*app));
	if (app == NULL) {
		return (-1);
	}
	app->ui = context;
	app->previous_root = libgHostRoot(context);
	app->previous_focus = libgHostFocus(context);
	libgMousePosition(context, &app->mouse_x, &app->mouse_y, NULL);
	app->associations.handle = -1;
	app->dirty = 1;
	app->history_pos = -1;
	app->selected = app->hovered = app->last_click_index = -1;
	app->menu_target = app->prompt_target = -1;
	app->picker_mode = options->mode;
	app->picker_flags = (int)options->flags;
	app->width = libgWidth(context);
	app->height = libgHeight(context);
	app->row_h =
	    libgLineBoxHeight(context, libgFontSize(context), 2 * FM_ROW_PAD);
	if (app->row_h < FM_ROW_MIN_H) {
		app->row_h = FM_ROW_MIN_H;
	}
	initial = options->initial_path;
	if (initial == NULL || initial[0] == '\0') {
		initial = "/";
	}
	ret = view_copy(directory, sizeof(directory), initial) ||
	    view_copy(
		app->picker_title, sizeof(app->picker_title), options->title) ||
	    view_copy(app->picker_name, sizeof(app->picker_name),
		options->default_name) ||
	    view_copy(app->picker_patterns, sizeof(app->picker_patterns),
		options->patterns) ||
	    view_copy(app->picker_filter, sizeof(app->picker_filter),
		options->filter_name) ||
	    view_copy(app->picker_extension, sizeof(app->picker_extension),
		options->default_extension);
	if (ret != 0) {
		free(app);
		return (-1);
	}
	if (fm_path_normalize(directory, sizeof(directory)) != 0) {
		free(app);
		return (-1);
	}
	if (app->picker_title[0] == '\0') {
		view_copy(app->picker_title, sizeof(app->picker_title),
		    options->mode == FM_VIEW_BROWSE
			? "Files"
			: (options->mode == FM_VIEW_SAVE
				  ? "Save file"
				  : (options->mode == FM_VIEW_DIRECTORY
					    ? "Choose folder"
					    : "Open file")));
	}
	if (fsStat(directory, &stat, 0) != 0 || stat.type != API_FS_TYPE_DIR) {
		if (app->picker_name[0] == '\0') {
			view_copy(app->picker_name, sizeof(app->picker_name),
			    fm_path_base(directory));
		}
		if (fm_path_parent(directory, sizeof(directory), directory) !=
		    0) {
			free(app);
			return (-1);
		}
	}
	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) == 0) {
		app->tz_offset = time.timezone_offset;
	}
	if (fm_nav_open(app, directory, 1) != 0 &&
	    fm_nav_open(app, "/", 1) != 0) {
		fmViewDestroy(app);
		return (-1);
	}
	if (options->mode == FM_VIEW_BROWSE) {
		(void)fm_assoc_load(app);
	}
	libgHostSetRoot(context, NULL);
	view_reset_input(app);
	*out = app;
	return (0);
}

int
fmViewCreateForTarget(void *pixels, uint32_t width, uint32_t height,
    uint32_t stride, fm_present_fn present, void *userdata,
    const fm_view_options_t *options, fm_view_t **out)
{
	libg_context_t *context;
	int ret;

	if (out == NULL || options == NULL) {
		errno = EINVAL;
		return (-1);
	}
	*out = NULL;
	ret = libgCreateForTarget(
	    pixels, width, height, stride, present, userdata, NULL, &context);
	if (ret != LIBG_OK) {
		errno = ret == LIBG_ERR_NOMEM ? ENOMEM : EINVAL;
		return (-1);
	}
	ret = fmViewCreate(context, options, out);
	if (ret != 0) {
		libgDestroy(context);
		return (-1);
	}
	(*out)->owns_context = 1;
	return (0);
}

int
fmViewResizeTarget(fm_view_t *view, void *pixels, uint32_t width,
    uint32_t height, uint32_t stride)
{
	int ret;

	if (view == NULL || !view->owns_context) {
		errno = EINVAL;
		return (-1);
	}
	ret = libgResizeTarget(view->ui, pixels, width, height, stride);
	if (ret != LIBG_OK) {
		errno = ret == LIBG_ERR_NOMEM ? ENOMEM : EINVAL;
		return (-1);
	}
	view_geometry(view);
	view->dirty = 1;
	return (0);
}

static void
view_geometry(fm_view_t *view)
{
	uint32_t width, height;

	width = libgWidth(view->ui);
	height = libgHeight(view->ui);
	if (width == view->width && height == view->height) {
		return;
	}
	view->width = width;
	view->height = height;
	view->hovered = view->last_click_index = -1;
	view->hot_id = view->scroll_drag = view->menu_open = 0;
	view->mouse_x = view->mouse_y = -1;
	view->mouse_buttons = 0;
	fm_model_clamp_scroll(view);
	view->dirty = 1;
}

int
fmViewEvent(fm_view_t *view, const sprot_event_t *event)
{
	if (view == NULL || event == NULL) {
		return (0);
	}
	view->now_ms = view_now();
	view_geometry(view);
	switch (event->kind) {
	case SPROT_EVENT_SURFACE_FOCUS:
		libgSetWindowState(view->ui,
		    (event->u.focus.state & SPROT_SURFACE_STATE_FOCUSED) != 0,
		    (event->u.focus.state & SPROT_SURFACE_STATE_BLOCKED) == 0);
		if ((event->u.focus.state & SPROT_SURFACE_STATE_FOCUSED) == 0) {
			view->mouse_buttons = 0;
		}
		view->dirty = 1;
		return (1);
	case SPROT_EVENT_POINTER_MOTION:
	case SPROT_EVENT_POINTER_ENTER:
	case SPROT_EVENT_POINTER_LEAVE:
	case SPROT_EVENT_POINTER_BUTTON:
	case SPROT_EVENT_POINTER_AXIS:
	case SPROT_EVENT_KEY:
	case SPROT_EVENT_TEXT:
		if (view->picker_result == FM_VIEW_PENDING) {
			fm_input_event(view, event);
		}
		return (1);
	default:
		return (0);
	}
}

int
fmViewDraw(fm_view_t *view)
{
	int row_h;

	if (view == NULL) {
		errno = EINVAL;
		return (-1);
	}
	view->now_ms = view_now();
	view_geometry(view);
	row_h =
	    libgLineBoxHeight(view->ui, libgFontSize(view->ui), 2 * FM_ROW_PAD);
	view->row_h = row_h < FM_ROW_MIN_H ? FM_ROW_MIN_H : row_h;
	if (view->picker_mode == FM_VIEW_BROWSE) {
		fm_child_collect(view);
	}
	fm_model_clamp_scroll(view);
	return (fm_ui_draw(view));
}

int
fmViewNeedsPaint(const fm_view_t *view)
{
	return (view != NULL &&
	    (view->dirty || view->width != (uint32_t)libgWidth(view->ui) ||
		view->height != (uint32_t)libgHeight(view->ui)));
}

int
fmViewPoll(fm_view_t *view, char *path, size_t capacity)
{
	if (view == NULL) {
		errno = EINVAL;
		return (-1);
	}
	if (view->picker_mode == FM_VIEW_BROWSE) {
		fm_child_collect(view);
	}
	if (path == NULL && capacity != 0) {
		errno = EINVAL;
		return (-1);
	}
	if (view->picker_result == FM_VIEW_ACCEPTED && path != NULL &&
	    view_copy(path, capacity, view->picker_path) != 0) {
		return (-1);
	}
	return (view->picker_result);
}

void
fmViewDestroy(fm_view_t *view)
{
	if (view == NULL) {
		return;
	}
	view_reset_input(view);
	libgHostSetRoot(view->ui, view->previous_root);
	if (view->previous_focus != NULL) {
		(void)libgElemFocus(view->previous_focus);
	}
	fm_model_free(view);
	fm_assoc_free(view);
	fm_child_close_all(view);
	if (view->owns_context) {
		libgDestroy(view->ui);
	}
	free(view);
}
