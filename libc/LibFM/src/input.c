/* !DEFINES!

$define %func fm_input_event as procedure with args fm_app *, const
    sprot_event_t *
$define %func fm_input_hot_id as function with args const fm_app *
$define %func fm_input_handle_tool as procedure with args fm_app *, int
$define %func fm_input_handle_pointer as procedure with args fm_app *, const
    sprot_event_t *
$define %func fm_input_handle_key as procedure with args fm_app *, const
    sprot_event_t *
$define %func fm_input_scrollbar_press as procedure with args fm_app *, int32_t,
    int32_t
$define %func fm_input_scrollbar_drag as procedure with args fm_app *

*/

/* !SPACE!

$space %export fm_input_event
$space %internal fm_input_hot_id, fm_input_handle_tool
$space %internal fm_input_handle_pointer, fm_input_handle_key
$space %internal fm_input_scrollbar_press, fm_input_scrollbar_drag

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
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "fm_internal.h"

#include <stdio.h>
#include <string.h>

static int
fm_input_hot_id(const fm_app_t *app)
{
	int index;

	if (app->prompt != FM_PROMPT_NONE) {
		index = fm_ui_dialog_button_at(app, app->mouse_x, app->mouse_y);
		return (index < 0 ? 0 : 100 + index);
	}
	if (app->menu_open) {
		index = fm_ui_menu_item_at(app, app->mouse_x, app->mouse_y);
		return (index < 0 ? 0 : 200 + index);
	}
	index = fm_picker_hit(app, app->mouse_x, app->mouse_y);
	if (index != 0) {
		return (600 + index);
	}
	index = fm_ui_tool_at(app, app->mouse_x, app->mouse_y);
	if (index != FM_TOOL_NONE) {
		return (300 + index);
	}
	index = fm_ui_dir_at(app, app->mouse_x, app->mouse_y);
	if (index >= 0) {
		return (400 + index);
	}
	index = fm_model_row_at(app, app->mouse_x, app->mouse_y);
	if (index >= 0) {
		return (500 + index);
	}
	return (0);
}

static void
fm_input_handle_tool(fm_app_t *app, int tool)
{
	switch (tool) {
	case FM_TOOL_BACK:
		(void)fm_nav_back(app);
		break;
	case FM_TOOL_FORWARD:
		(void)fm_nav_forward(app);
		break;
	case FM_TOOL_UP:
		(void)fm_nav_up(app);
		break;
	case FM_TOOL_NEW_DIR:
		fm_action_prompt_new_dir(app);
		break;
	default:
		break;
	}
}

static void
fm_input_scrollbar_press(fm_app_t *app, int32_t x, int32_t y)
{
	libg_rect_t rect;
	int32_t thumb, thumb_y, visible;

	(void)x;
	fm_ui_scrollbar_rect(app, &rect);
	thumb = fm_ui_scrollbar_thumb(app, &thumb_y);
	if (thumb <= 0 || y < rect.y || y >= rect.y + rect.height) {
		return;
	}
	if (y >= thumb_y && y < thumb_y + thumb) {
		app->scroll_drag = 1;
		app->scroll_grab_y = y;
		app->scroll_grab_value = app->scroll_y;
		app->dirty = 1;
		return;
	}
	visible = fm_ui_list_height(app);
	fm_model_scroll_rows(
	    app, y < thumb_y ? -visible / app->row_h : visible / app->row_h);
}

static void
fm_input_scrollbar_drag(fm_app_t *app)
{
	int32_t visible, thumb, content, maximum, track, delta;

	visible = fm_ui_list_height(app);
	thumb = fm_ui_scrollbar_thumb(app, NULL);
	content = (int32_t)app->entry_count * app->row_h;
	maximum = content - visible;
	track = visible - thumb;
	if (thumb <= 0 || maximum <= 0 || track <= 0) {
		return;
	}
	delta = app->mouse_y - app->scroll_grab_y;
	app->scroll_y = app->scroll_grab_value +
	    (int32_t)((int64_t)delta * maximum / track);
	fm_model_clamp_scroll(app);
	app->dirty = 1;
}

static void
fm_input_handle_pointer(fm_app_t *app, const sprot_event_t *event)
{
	int pressed, index, tool, sort;

	if (event->kind == SPROT_EVENT_POINTER_MOTION ||
	    event->kind == SPROT_EVENT_POINTER_ENTER) {
		app->mouse_x = event->u.pointer_motion.x;
		app->mouse_y = event->u.pointer_motion.y;
		if (app->scroll_drag != 0) {
			fm_input_scrollbar_drag(app);
			return;
		}
		if (fm_input_hot_id(app) != app->hot_id) {
			app->hot_id = fm_input_hot_id(app);
			app->dirty = 1;
		}
		if (app->prompt == FM_PROMPT_NONE && !app->menu_open) {
			index =
			    fm_model_row_at(app, app->mouse_x, app->mouse_y);
			if (index != app->hovered) {
				app->hovered = index;
				app->dirty = 1;
			}
		}
		return;
	}
	if (event->kind == SPROT_EVENT_POINTER_LEAVE) {
		app->hovered = -1;
		app->hot_id = 0;
		app->dirty = 1;
		return;
	}
	if (event->kind == SPROT_EVENT_POINTER_AXIS) {
		if (event->u.pointer_axis.dy != 0) {
			fm_model_scroll_rows(app,
			    event->u.pointer_axis.dy > 0 ? -FM_WHEEL_ROWS
							 : FM_WHEEL_ROWS);
		}
		return;
	}
	if (event->kind != SPROT_EVENT_POINTER_BUTTON) {
		return;
	}
	pressed = event->u.pointer_button.state == SPROT_BUTTON_STATE_PRESSED;
	if (event->u.pointer_button.button == SRAPI_MOUSE_LEFT) {
		app->mouse_buttons = pressed ? SRAPI_MOUSE_LEFT : 0;
	} else if (event->u.pointer_button.button == SRAPI_MOUSE_RIGHT) {
		app->mouse_buttons = pressed ? SRAPI_MOUSE_RIGHT : 0;
	}
	if (!pressed) {
		app->scroll_drag = 0;
		return;
	}
	if (app->prompt != FM_PROMPT_NONE) {
		index = fm_ui_dialog_button_at(app, app->mouse_x, app->mouse_y);
		if (index == 1) {
			fm_action_prompt_accept(app);
		} else if (index == 0) {
			fm_action_prompt_cancel(app);
		}
		return;
	}
	if (app->menu_open) {
		index = fm_ui_menu_item_at(app, app->mouse_x, app->mouse_y);
		if (index >= 0) {
			fm_action_menu_choose(app, index);
		} else {
			fm_action_menu_close(app);
		}
		return;
	}
	if (event->u.pointer_button.button == SRAPI_MOUSE_RIGHT) {
		index = fm_model_row_at(app, app->mouse_x, app->mouse_y);
		fm_action_menu_open(app, index, app->mouse_x, app->mouse_y);
		return;
	}
	index = fm_picker_hit(app, app->mouse_x, app->mouse_y);
	if (index != 0) {
		if (index == FM_PICKER_NAME &&
		    app->picker_mode != FM_VIEW_DIRECTORY) {
			app->picker_focus = 1;
			app->picker_select_all = 1;
		} else if (index == FM_PICKER_ACCEPT) {
			fm_picker_accept(app);
		} else if (index == FM_PICKER_CANCEL) {
			fm_picker_cancel(app);
		} else if (index == FM_PICKER_FILTER) {
			app->picker_all = !app->picker_all;
			(void)fm_nav_open(app, app->cwd, 0);
		}
		app->dirty = 1;
		return;
	}
	if (app->mouse_y >= FM_TOOLBAR_H &&
	    app->mouse_y < FM_TOOLBAR_H + FM_PATHBAR_H) {
		app->picker_focus = 2;
		app->picker_select_all = 1;
		app->dirty = 1;
		return;
	}
	app->picker_focus = 0;
	app->picker_select_all = 0;
	tool = fm_ui_tool_at(app, app->mouse_x, app->mouse_y);
	if (tool != FM_TOOL_NONE) {
		fm_input_handle_tool(app, tool);
		return;
	}
	index = fm_ui_dir_at(app, app->mouse_x, app->mouse_y);
	if (index >= 0) {
		(void)fm_nav_open(app, app->dirs[index].path, 1);
		return;
	}
	sort = fm_ui_header_at(app, app->mouse_x, app->mouse_y);
	if (sort >= 0) {
		if ((int)app->sort_key == sort) {
			app->sort_desc = !app->sort_desc;
		} else {
			app->sort_key = (fm_sort_key_t)sort;
			app->sort_desc = 0;
		}
		fm_model_sort(app);
		fm_model_clamp_scroll(app);
		app->dirty = 1;
		return;
	}
	if (app->mouse_x >= (int32_t)app->width - FM_SCROLLBAR_W &&
	    app->mouse_y >= fm_ui_list_top()) {
		fm_input_scrollbar_press(app, app->mouse_x, app->mouse_y);
		return;
	}
	index = fm_model_row_at(app, app->mouse_x, app->mouse_y);
	if (index >= 0) {
		if (app->last_click_index == index &&
		    app->now_ms - app->last_click_ms <= FM_DOUBLE_CLICK_MS) {
			app->last_click_index = -1;
			fm_action_open(app, index);
			return;
		}
		fm_model_select(app, index);
		app->last_click_index = index;
		app->last_click_ms = app->now_ms;
		app->dirty = 1;
		return;
	}
	if (app->selected >= 0) {
		app->selected = -1;
		app->dirty = 1;
	}
}

static void
fm_input_handle_key(fm_app_t *app, const sprot_event_t *event)
{
	uint32_t scancode;
	int index, rows;

	scancode = event->u.key.scancode;
	if (app->prompt == FM_PROMPT_NAME) {
		if (scancode == FM_KEY_ESCAPE) {
			fm_action_prompt_cancel(app);
			return;
		}
		if (scancode == FM_KEY_ENTER || scancode == FM_KEY_KP_ENTER) {
			fm_action_prompt_accept(app);
			return;
		}
		if (scancode == FM_KEY_BACKSPACE) {
			fm_action_prompt_backspace(app);
			return;
		}
		return;
	}
	if (app->prompt == FM_PROMPT_DELETE ||
	    app->prompt == FM_PROMPT_REPLACE) {
		if (scancode == FM_KEY_ESCAPE) {
			fm_action_prompt_cancel(app);
		} else if (scancode == FM_KEY_ENTER ||
		    scancode == FM_KEY_KP_ENTER) {
			fm_action_prompt_accept(app);
		}
		return;
	}
	if (app->menu_open && scancode == FM_KEY_ESCAPE) {
		fm_action_menu_close(app);
		return;
	}
	if (fm_picker_key(app, event)) {
		return;
	}
	index = app->selected;
	rows = fm_model_visible_rows(app);
	switch (scancode) {
	case FM_KEY_ENTER:
	case FM_KEY_KP_ENTER:
		if (app->picker_mode != FM_VIEW_BROWSE) {
			fm_picker_accept(app);
		} else {
			fm_action_activate(app);
		}
		break;
	case FM_KEY_BACKSPACE:
	case FM_KEY_LEFT:
		(void)fm_nav_up(app);
		break;
	case FM_KEY_DELETE:
		fm_action_prompt_delete(app);
		break;
	case FM_KEY_F5:
		(void)fm_nav_open(app, app->cwd, 0);
		break;
	case FM_KEY_UP:
		if (app->entry_count == 0) {
			break;
		}
		index = index <= 0 ? 0 : index - 1;
		fm_model_select(app, index);
		fm_model_ensure_visible(app, index);
		app->dirty = 1;
		break;
	case FM_KEY_DOWN:
		if (app->entry_count == 0) {
			break;
		}
		index = index < 0 ? 0 : index + 1;
		if (index >= app->entry_count) {
			index = app->entry_count - 1;
		}
		fm_model_select(app, index);
		fm_model_ensure_visible(app, index);
		app->dirty = 1;
		break;
	case FM_KEY_HOME:
		if (app->entry_count == 0) {
			break;
		}
		fm_model_select(app, 0);
		fm_model_ensure_visible(app, 0);
		app->dirty = 1;
		break;
	case FM_KEY_END:
		if (app->entry_count == 0) {
			break;
		}
		fm_model_select(app, app->entry_count - 1);
		fm_model_ensure_visible(app, app->entry_count - 1);
		app->dirty = 1;
		break;
	case FM_KEY_PAGEUP:
		fm_model_scroll_rows(app, rows > 0 ? -rows : -1);
		break;
	case FM_KEY_PAGEDOWN:
		fm_model_scroll_rows(app, rows > 0 ? rows : 1);
		break;
	default:
		break;
	}
}

void
fm_input_event(fm_app_t *app, const sprot_event_t *event)
{
	if (app == NULL || event == NULL) {
		return;
	}
	switch (event->kind) {
	case SPROT_EVENT_POINTER_MOTION:
	case SPROT_EVENT_POINTER_ENTER:
	case SPROT_EVENT_POINTER_LEAVE:
	case SPROT_EVENT_POINTER_BUTTON:
	case SPROT_EVENT_POINTER_AXIS:
		fm_input_handle_pointer(app, event);
		break;
	case SPROT_EVENT_KEY:
		if (event->u.key.state == SPROT_KEY_STATE_PRESSED) {
			fm_input_handle_key(app, event);
		}
		break;
	case SPROT_EVENT_TEXT:
		if (app->prompt == FM_PROMPT_NAME) {
			fm_action_prompt_text(app, event->u.text.utf8,
			    event->u.text.length);
		} else if (app->prompt == FM_PROMPT_NONE && !app->menu_open) {
			fm_picker_text(app, event->u.text.utf8,
			    event->u.text.length);
		}
		break;
	default:
		break;
	}
}
