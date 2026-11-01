/* !DEFINES!

$define %func pv_input_event as procedure with args pv_app *, const sprot_event_t *

*/

/* !SPACE!

$space %export pv_input_event
$space %internal pv_input_pointer, pv_input_key, pv_input_outside
$space %internal pv_input_handle_key, pv_input_inside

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
 * 3. Neither the name of the otsos team nor the names of its contributors may
 *    be used to endorse or promote products derived from this software without
 *    specific prior written permission.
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

#include "pv.h"

#include <string.h>


static int
pv_input_inside(const libg_rect_t *rect, int32_t x, int32_t y)
{
	return (x >= rect->x && x < rect->x + rect->width &&
	    y >= rect->y && y < rect->y + rect->height);
}


static void
pv_input_outside(pv_app_t *app)
{
	libg_rect_t	file, item;

	if (!app->menu_open) {
		return;
	}
	pv_ui_file_rect(app, &file);
	pv_ui_open_rect(app, &item);
	if (pv_input_inside(&file, app->mouse_x, app->mouse_y) ||
	    pv_input_inside(&item, app->mouse_x, app->mouse_y)) {
		return;
	}
	app->menu_open = 0;
	pv_ui_invalidate(app);
}


static void
pv_input_hover(pv_app_t *app)
{
	int	hot;

	hot = pv_ui_hot_id(app);
	if (hot == app->hot_id) {
		return;
	}
	app->hot_id = hot;
	app->dirty = 1;
}

static void
pv_input_pointer(pv_app_t *app, const sprot_event_t *event)
{
	struct srapi_input_event	input;
	int			pressed;

	memset(&input, 0, sizeof(input));
	if (event->kind == SPROT_EVENT_POINTER_MOTION ||
	    event->kind == SPROT_EVENT_POINTER_ENTER) {
		app->mouse_x = event->u.pointer_motion.x;
		app->mouse_y = event->u.pointer_motion.y;
		input.type = SRAPI_INPUT_MOUSE;
		input.flags = SRAPI_MOUSE_MOVE | SRAPI_MOUSE_ABSOLUTE;
		input.x = app->mouse_x;
		input.y = app->mouse_y;
		input.buttons = app->mouse_buttons;
		(void)libgHandleInput(app->ui, &input);
		pv_input_hover(app);
		return;
	}
	if (event->kind == SPROT_EVENT_POINTER_BUTTON) {
		pressed = event->u.pointer_button.state ==
		    SPROT_BUTTON_STATE_PRESSED;
		if (event->u.pointer_button.button == SRAPI_MOUSE_LEFT) {
			if (pressed) {
				app->mouse_buttons |= SRAPI_MOUSE_LEFT;
				pv_input_outside(app);
			} else {
				app->mouse_buttons &= ~SRAPI_MOUSE_LEFT;
			}
		}
		input.type = SRAPI_INPUT_MOUSE;
		input.flags = SRAPI_MOUSE_BUTTON | SRAPI_MOUSE_ABSOLUTE;
		input.buttons = app->mouse_buttons;
		input.x = app->mouse_x;
		input.y = app->mouse_y;
		(void)libgHandleInput(app->ui, &input);
		app->dirty = 1;
		return;
	}
	if (event->kind == SPROT_EVENT_POINTER_LEAVE) {
		app->mouse_buttons = 0;
		input.type = SRAPI_INPUT_MOUSE;
		input.flags = SRAPI_MOUSE_BUTTON | SRAPI_MOUSE_ABSOLUTE;
		input.buttons = 0;
		input.x = app->mouse_x;
		input.y = app->mouse_y;
		(void)libgHandleInput(app->ui, &input);
		app->hot_id = PV_HOT_NONE;
		app->dirty = 1;
	}
}

static void
pv_input_handle_key(pv_app_t *app, const sprot_event_t *event)
{
	struct srapi_input_event	input;

	memset(&input, 0, sizeof(input));
	input.type = SRAPI_INPUT_KEYBOARD;
	input.flags = event->u.key.state == SPROT_KEY_STATE_PRESSED ?
	    SRAPI_KEY_PRESS : SRAPI_KEY_RELEASE;
	input.key = event->u.key.scancode;
	input.mods = event->u.key.modifiers;
	(void)libgHandleInput(app->ui, &input);
	app->dirty = 1;
}

static void
pv_input_key(pv_app_t *app, const sprot_event_t *event)
{
	uint32_t	scancode;

	if (event->u.key.state != SPROT_KEY_STATE_PRESSED) {
		pv_input_handle_key(app, event);
		return;
	}
	scancode = event->u.key.scancode;
	if ((event->u.key.modifiers & SRAPI_MOD_CTRL) && scancode == 0x12) {
		pv_file_dialog_open(app);
		return;
	}
	if (scancode == PV_KEY_ESCAPE && app->menu_open) {
		app->menu_open = 0;
		pv_ui_invalidate(app);
		return;
	}
	pv_input_handle_key(app, event);
}

void
pv_input_event(pv_app_t *app, const sprot_event_t *event)
{
	if (app == NULL || event == NULL) {
		return;
	}
	if (desktopFileDialogEvent(app->file_dialog, event)) {
		return;
	}
	if (event->kind == SPROT_EVENT_DISCONNECT) {
		app->running = 0;
		return;
	}
	if (event->object_id != sprot_surface_id(app->surface)) {
		return;
	}
	switch (event->kind) {
	case SPROT_EVENT_SURFACE_CLOSE:
	case SPROT_EVENT_SURFACE_DESTROYED:
		app->running = 0;
		break;
	case SPROT_EVENT_SURFACE_FOCUS:
		libgSetWindowState(app->ui,
		    (event->u.focus.state & SPROT_SURFACE_STATE_FOCUSED) != 0,
		    (event->u.focus.state & SPROT_SURFACE_STATE_BLOCKED) == 0);
		app->mouse_buttons = 0;
		pv_ui_invalidate(app);
		break;
	case SPROT_EVENT_SURFACE_CONFIGURE:
		pv_window_resize(app, event->u.configure.width,
		    event->u.configure.height);
		break;
	case SPROT_EVENT_POINTER_MOTION:
	case SPROT_EVENT_POINTER_ENTER:
	case SPROT_EVENT_POINTER_LEAVE:
	case SPROT_EVENT_POINTER_BUTTON:
		if ((sprot_surface_state(app->surface) &
			SPROT_SURFACE_STATE_BLOCKED) == 0) {
			pv_input_pointer(app, event);
		}
		break;
	case SPROT_EVENT_TEXT:
		(void)libgHandleText(app->ui, event->u.text.utf8,
		    event->u.text.length);
		app->dirty = 1;
		break;
	case SPROT_EVENT_KEY:
		if ((sprot_surface_state(app->surface) &
			SPROT_SURFACE_STATE_BLOCKED) == 0) {
			pv_input_key(app, event);
		}
		break;
	default:
		break;
	}
}
