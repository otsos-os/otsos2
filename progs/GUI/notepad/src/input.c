/* !DEFINES!

$define %func np_input_focus as procedure with args np_app_t *, int
$define %func np_input_inside as function with args const libg_rect_t *,
	int32_t, int32_t
$define %func np_input_forward_mouse as procedure with args np_app_t *,
	uint32_t, int32_t, int32_t
$define %func np_input_forward_key as procedure with args np_app_t *, const
	sprot_event_t *
$define %func np_input_focus_at as procedure with args np_app_t *, int32_t,
	int32_t
$define %func np_input_place_caret as procedure with args np_app_t *, int
$define %func np_input_after_edit as procedure with args np_app_t *
$define %func np_input_after_move as procedure with args np_app_t *
$define %func np_input_edit_char as procedure with args np_app_t *, const char
	*, size_t
$define %func np_input_vertical as procedure with args np_app_t *, int32_t, int
$define %func np_input_page_rows as function with args const np_app_t *
$define %func np_input_shortcut as function with args np_app_t *, uint32_t,
	uint32_t
$define %func np_input_editor_key as procedure with args np_app_t *, const
	sprot_event_t *
$define %func np_input_textbox_key as procedure with args np_app_t *, const
	sprot_event_t *
$define %func np_input_scroll as procedure with args np_app_t *, int32_t,
	int32_t
$define %func np_input_pointer as procedure with args np_app_t *, const
	sprot_event_t *
$define %func np_input_key as procedure with args np_app_t *, const
	sprot_event_t *
$define %func np_input_event as procedure with args np_app_t *, const
	sprot_event_t *

*/

/* !SPACE!

$space %export np_input_focus
$space %internal np_input_inside
$space %internal np_input_forward_mouse
$space %internal np_input_forward_key
$space %internal np_input_focus_at
$space %internal np_input_place_caret
$space %internal np_input_after_edit
$space %internal np_input_after_move
$space %internal np_input_edit_char
$space %internal np_input_vertical
$space %internal np_input_page_rows
$space %internal np_input_shortcut
$space %internal np_input_editor_key
$space %internal np_input_textbox_key
$space %internal np_input_scroll
$space %internal np_input_pointer
$space %internal np_input_key
$space %export np_input_event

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

/*
 * Input routing.
 *
 * Two consumers want the same keystroke and only one may have it: the editor,
 * which owns the document, and LibG's text boxes, which own the file and find
 * fields.  Which one is live is decided by where the last click landed, and
 * that decision is the app's, not LibG's, because the editor is not a widget -
 * the tree knows nothing about it.
 *
 * Pointer events always go to LibG, so buttons keep their hot and active
 * states; key events go to LibG only while a field has focus.
 */

#include "notepad.h"

#include <string.h>

#define NP_KEY_A 0x04
#define NP_KEY_F 0x09
#define NP_KEY_G 0x0a
#define NP_KEY_N 0x11
#define NP_KEY_O 0x12
#define NP_KEY_S 0x16
#define NP_KEY_Y 0x1c
#define NP_KEY_Z 0x1d
#define NP_KEY_ENTER 0x28
#define NP_KEY_ESCAPE 0x29
#define NP_KEY_BACKSPACE 0x2a
#define NP_KEY_TAB 0x2b
#define NP_KEY_MINUS 0x2d
#define NP_KEY_EQUALS 0x2e
#define NP_KEY_HOME 0x4a
#define NP_KEY_PAGEUP 0x4b
#define NP_KEY_DELETE 0x4c
#define NP_KEY_END 0x4d
#define NP_KEY_PAGEDOWN 0x4e
#define NP_KEY_RIGHT 0x4f
#define NP_KEY_LEFT 0x50
#define NP_KEY_DOWN 0x51
#define NP_KEY_UP 0x52
#define NP_KEY_KP_MINUS 0x56
#define NP_KEY_KP_PLUS 0x57
#define NP_KEY_KP_ENTER 0x58

void
np_input_focus(np_app_t *app, int which)
{
	libg_elem_t *field;

	app->focus = (np_focus_t)which;
	switch (which) {
	case NP_FOCUS_FIND:
		field = app->find_box;
		break;
	default:
		field = app->canvas;
		break;
	}
	if (field != NULL) {
		(void)libgElemFocus(field);
	}
}

static int
np_input_inside(const libg_rect_t *r, int32_t x, int32_t y)
{
	return (x >= r->x && x < r->x + r->width && y >= r->y &&
		y < r->y + r->height);
}

/* Sends a pointer event on to LibG so widgets keep working. */
static void
np_input_forward_mouse(np_app_t *app, uint32_t flags, int32_t x, int32_t y)
{
	struct srapi_input_event ev;

	memset(&ev, 0, sizeof(ev));
	ev.type = SRAPI_INPUT_MOUSE;
	ev.flags = flags | SRAPI_MOUSE_ABSOLUTE;
	ev.x = x;
	ev.y = y;
	ev.buttons = app->mouse_buttons;
	(void)libgHandleInput(app->ui, &ev);
}

static void
np_input_forward_key(np_app_t *app, const sprot_event_t *event)
{
	struct srapi_input_event ev;

	memset(&ev, 0, sizeof(ev));
	ev.type = SRAPI_INPUT_KEYBOARD;
	ev.flags = event->u.key.state == SPROT_KEY_STATE_PRESSED
		       ? SRAPI_KEY_PRESS
		       : SRAPI_KEY_RELEASE;
	ev.key = event->u.key.scancode;
	ev.mods = event->u.key.modifiers;
	(void)libgHandleInput(app->ui, &ev);
}

/* Which field, if any, owns the keyboard after a click at this point. */
static void
np_input_focus_at(np_app_t *app, int32_t x, int32_t y)
{
	libg_rect_t r;

	if (app->find_box != NULL) {
		r = libgElemBounds(app->find_box);
		if (np_input_inside(&r, x, y)) {
			app->focus = NP_FOCUS_FIND;
			return;
		}
	}
}

/*
 * Puts the caret where the click landed.  The row comes from the vertical
 * position, the byte from the measured prefix inside that row, so the caret
 * ends between the same two characters the glyphs show.
 */
static void
np_input_place_caret(np_app_t *app, int extend)
{
	libg_rect_t box;
	int32_t row, x;

	box = libgElemBounds(app->canvas);
	row = (app->mouse_y - box.y - NP_PAPER_PAD + app->scroll_y) /
	      (app->lay.line_h > 0 ? app->lay.line_h : 1);
	x = app->mouse_x - box.x - app->lay.gutter - NP_TEXT_PAD +
	    app->scroll_x;
	np_doc_move(&app->doc, np_layout_offset_at(app, row, x), extend);
	app->goal_active = 0;
}

static void
np_input_after_move(np_app_t *app)
{
	np_view_caret_visible(app);
	app->caret_on = 1;
	app->caret_next_ms = np_now_ms() + NP_CARET_MS;
	np_file_refresh(app);
	app->dirty = 1;
}

static void
np_input_after_edit(np_app_t *app)
{
	np_layout_build(app);
	np_input_after_move(app);
}

static void
np_input_edit_char(np_app_t *app, const char *bytes, size_t len)
{
	np_doc_replace_sel(&app->doc, bytes, len);
	np_input_after_edit(app);
}

/*
 * Vertical movement by whole rows.  `rows` is signed and counts visual rows,
 * so one line and one page are the same code path, and the column the caret
 * started in is remembered: walking down a wrapped paragraph must not drag
 * the caret to column zero.
 */
static void
np_input_vertical(np_app_t *app, int32_t rows, int extend)
{
	int32_t row, x;

	row = np_layout_row_of(&app->lay, app->doc.caret);
	x = np_layout_row_x(app, row, app->doc.caret);
	if (!app->goal_active) {
		app->goal_x = x;
		app->goal_active = 1;
	}
	row += rows;
	if (row < 0) {
		row = 0;
	}
	if (row > app->lay.nrows - 1) {
		row = app->lay.nrows - 1;
	}
	np_doc_move(&app->doc, np_layout_goal_x(app, row, app->goal_x), extend);
	np_view_caret_visible(app);
	app->caret_on = 1;
	app->caret_next_ms = np_now_ms() + NP_CARET_MS;
	np_file_refresh(app);
	app->dirty = 1;
}

static int32_t
np_input_page_rows(const np_app_t *app)
{
	int32_t rows;

	rows = (int32_t)(libgElemBounds(app->canvas).height /
			 (app->lay.line_h > 0 ? app->lay.line_h : 1));
	if (rows < 1) {
		rows = 1;
	}
	return (rows - 1 > 0 ? rows - 1 : 1);
}

/*
 * Control shortcuts.  Returns non-zero when the key was consumed, so the
 * caller does not also treat it as text.
 */
static int
np_input_shortcut(np_app_t *app, uint32_t scancode, uint32_t mods)
{
	int shift;

	shift = (mods & 0x03U) != 0;
	switch (scancode) {
	case NP_KEY_N:
		np_ui_request(app, NP_PENDING_NEW);
		return (1);
	case NP_KEY_O:
		np_ui_request(app, NP_PENDING_OPEN);
		return (1);
	case NP_KEY_S:
		/* Plain Save writes to the known name; Save as asks for one. */
		if (shift || app->path[0] == '\0') {
			np_ui_ask_path(app, NP_ASK_SAVE);
			return (1);
		}
		(void)np_file_save(app, app->path);
		return (1);
	case NP_KEY_Z:
		if (shift) {
			(void)np_doc_redo(&app->doc);
		} else {
			(void)np_doc_undo(&app->doc);
		}
		np_input_after_edit(app);
		return (1);
	case NP_KEY_Y:
		(void)np_doc_redo(&app->doc);
		np_input_after_edit(app);
		return (1);
	case NP_KEY_A:
		np_doc_select_all(&app->doc);
		app->dirty = 1;
		return (1);
	case NP_KEY_F:
		np_input_focus(app, NP_FOCUS_FIND);
		np_ui_note(app, "Type what to look for, then Enter");
		return (1);
	case NP_KEY_HOME:
		np_doc_move_doc(&app->doc, -1);
		app->goal_active = 0;
		np_view_caret_visible(app);
		app->dirty = 1;
		return (1);
	case NP_KEY_END:
		np_doc_move_doc(&app->doc, 1);
		app->goal_active = 0;
		np_view_caret_visible(app);
		app->dirty = 1;
		return (1);
	case NP_KEY_MINUS:
	case NP_KEY_KP_MINUS:
		np_ui_font_step(app, -1);
		return (1);
	case NP_KEY_EQUALS:
	case NP_KEY_KP_PLUS:
		np_ui_font_step(app, 1);
		return (1);
	default:
		return (0);
	}
}

/* Keys the editor itself owns while it has focus. */
static void
np_input_editor_key(np_app_t *app, const sprot_event_t *event)
{
	size_t a, b;
	uint32_t scancode, mods;
	int ctrl, shift, extend;

	scancode = event->u.key.scancode;
	mods = event->u.key.modifiers;
	ctrl = (mods & SRAPI_MOD_CTRL) != 0;
	shift = (mods & 0x03U) != 0;
	extend = shift;

	if (ctrl && np_input_shortcut(app, scancode, mods)) {
		return;
	}
	switch (scancode) {
	case NP_KEY_ENTER:
	case NP_KEY_KP_ENTER:
		np_input_edit_char(app, "\n", 1);
		return;
	case NP_KEY_TAB:
		np_input_edit_char(app, "    ", NP_TAB_SPACES);
		return;
	case NP_KEY_BACKSPACE:
		if (np_doc_selected(&app->doc, &a, &b)) {
			np_doc_replace_sel(&app->doc, NULL, 0);
		} else if (app->doc.caret > 0) {
			a = libgUtf8Prev(app->doc.text, app->doc.caret);
			np_doc_erase(&app->doc, a, app->doc.caret - a);
		} else {
			return;
		}
		np_input_after_edit(app);
		return;
	case NP_KEY_DELETE:
		if (np_doc_selected(&app->doc, &a, &b)) {
			np_doc_replace_sel(&app->doc, NULL, 0);
		} else if (app->doc.caret < app->doc.len) {
			b = app->doc.caret +
			    libgUtf8Decode(app->doc.text + app->doc.caret,
					   NULL);
			if (b <= app->doc.caret) {
				b = app->doc.caret + 1;
			}
			np_doc_erase(&app->doc, app->doc.caret,
				     b - app->doc.caret);
		} else {
			return;
		}
		np_input_after_edit(app);
		return;
	case NP_KEY_LEFT:
		if (ctrl) {
			np_doc_move_word(&app->doc, -1);
		} else if (app->doc.caret > 0) {
			np_doc_move(&app->doc,
				    libgUtf8Prev(app->doc.text, app->doc.caret),
				    extend);
		}
		app->goal_active = 0;
		np_view_caret_visible(app);
		app->dirty = 1;
		return;
	case NP_KEY_RIGHT:
		if (ctrl) {
			np_doc_move_word(&app->doc, 1);
		} else if (app->doc.caret < app->doc.len) {
			size_t step;

			step = libgUtf8Decode(app->doc.text + app->doc.caret,
					      NULL);
			if (step == 0) {
				step = 1;
			}
			np_doc_move(&app->doc, app->doc.caret + step, extend);
		}
		app->goal_active = 0;
		np_view_caret_visible(app);
		app->dirty = 1;
		return;
	case NP_KEY_UP:
		np_input_vertical(app, -1, extend);
		return;
	case NP_KEY_DOWN:
		np_input_vertical(app, 1, extend);
		return;
	case NP_KEY_PAGEUP:
		np_input_vertical(app, -np_input_page_rows(app), extend);
		return;
	case NP_KEY_PAGEDOWN:
		np_input_vertical(app, np_input_page_rows(app), extend);
		return;
	case NP_KEY_HOME:
		np_doc_move_line(&app->doc, -1, extend);
		app->goal_active = 0;
		np_view_caret_visible(app);
		app->dirty = 1;
		return;
	case NP_KEY_END:
		np_doc_move_line(&app->doc, 1, extend);
		app->goal_active = 0;
		np_view_caret_visible(app);
		app->dirty = 1;
		return;
	case NP_KEY_ESCAPE:
		np_doc_sel_drop(&app->doc);
		app->dirty = 1;
		return;
	default:
		break;
	}
}

/* Keys a focused LibG text box owns; Enter in the find field searches. */
static void
np_input_textbox_key(np_app_t *app, const sprot_event_t *event)
{
	if (event->u.key.scancode == NP_KEY_ENTER ||
	    event->u.key.scancode == NP_KEY_KP_ENTER) {
		if (app->focus == NP_FOCUS_FIND) {
			np_ui_find_next(app);
			return;
		}
		return;
	}
	if (event->u.key.scancode == NP_KEY_ESCAPE) {
		np_input_focus(app, NP_FOCUS_EDITOR);
		app->dirty = 1;
		return;
	}
	np_input_forward_key(app, event);
	app->dirty = 1;
}

/*
 * The wheel scrolls three rows a notch, which is what a wheel notch means on
 * every other system; a tilt wheel scrolls sideways through the same event.
 */
static void
np_input_scroll(np_app_t *app, int32_t dx, int32_t dy)
{
	int64_t y, x;

	/* Sprot preserves wheel deltas: positive dy means wheel up. */
	y = (int64_t)app->scroll_y - (int64_t)dy * app->lay.line_h * 3;
	x = (int64_t)app->scroll_x + (int64_t)dx * app->lay.cell_w * 4;
	app->scroll_y = y < 0 ? 0 : y > INT32_MAX ? INT32_MAX : (int32_t)y;
	app->scroll_x = x < 0 ? 0 : x > INT32_MAX ? INT32_MAX : (int32_t)x;
	app->goal_active = 0;
	np_view_clamp(app);
	app->dirty = 1;
}

static void
np_input_pointer(np_app_t *app, const sprot_event_t *event)
{
	int pressed;

	if (event->kind == SPROT_EVENT_POINTER_MOTION ||
	    event->kind == SPROT_EVENT_POINTER_ENTER) {
		app->mouse_x = event->u.pointer_motion.x;
		app->mouse_y = event->u.pointer_motion.y;
		np_input_forward_mouse(app, SRAPI_MOUSE_MOVE, app->mouse_x,
				       app->mouse_y);
		if (app->drag_sel) {
			np_input_place_caret(app, 1);
			np_input_after_move(app);
		} else if (app->drag_scroll) {
			libg_rect_t bar, thumb;
			int32_t content_h, travel, span;

			np_view_scrollbar_rect(app, &bar);
			np_view_thumb_rect(app, &thumb);
			span = bar.height;
			content_h =
			    app->lay.nrows * app->lay.line_h + 2 * NP_PAPER_PAD;
			travel = span - thumb.height;
			if (travel > 0 && content_h > span) {
				app->scroll_y =
				    (int32_t)(((int64_t)(app->mouse_y -
							 app->drag_grab_y -
							 bar.y) *
					       (content_h - span)) /
					      travel);
				np_view_clamp(app);
				app->dirty = 1;
			}
		}
		return;
	}
	if (event->kind == SPROT_EVENT_POINTER_BUTTON) {
		pressed =
		    event->u.pointer_button.state == SPROT_BUTTON_STATE_PRESSED;
		if (event->u.pointer_button.button == SRAPI_MOUSE_LEFT) {
			if (pressed) {
				app->mouse_buttons |= SRAPI_MOUSE_LEFT;
			} else {
				app->mouse_buttons &= ~SRAPI_MOUSE_LEFT;
			}
		}
		np_input_forward_mouse(app, SRAPI_MOUSE_BUTTON, app->mouse_x,
				       app->mouse_y);
		if (app->pending != NP_PENDING_NONE) {
			app->dirty = 1;
			return;
		}
		if (pressed &&
		    event->u.pointer_button.button == SRAPI_MOUSE_LEFT) {
			libg_rect_t box, bar, thumb;

			box = libgElemBounds(app->canvas);
			np_view_scrollbar_rect(app, &bar);
			np_view_thumb_rect(app, &thumb);
			if (np_input_inside(&box, app->mouse_x, app->mouse_y)) {
				if (np_input_inside(&bar, app->mouse_x,
						    app->mouse_y)) {
					app->drag_scroll = 1;
					app->drag_grab_y =
					    np_input_inside(&thumb,
							    app->mouse_x,
							    app->mouse_y)
						? app->mouse_y - thumb.y
						: 0;
				} else {
					app->focus = NP_FOCUS_EDITOR;
					np_input_place_caret(app, 0);
					app->drag_sel = 1;
					np_input_after_move(app);
				}
			} else {
				np_input_focus_at(app, app->mouse_x,
						  app->mouse_y);
			}
		}
		if (!pressed) {
			app->drag_sel = 0;
			app->drag_scroll = 0;
		}
		app->dirty = 1;
		return;
	}
	if (event->kind == SPROT_EVENT_POINTER_LEAVE) {
		app->mouse_buttons = 0;
		app->drag_sel = 0;
		app->drag_scroll = 0;
		np_input_forward_mouse(app, SRAPI_MOUSE_BUTTON, app->mouse_x,
				       app->mouse_y);
		app->dirty = 1;
		return;
	}
	if (event->kind == SPROT_EVENT_POINTER_AXIS) {
		np_input_scroll(app, event->u.pointer_axis.dx,
				event->u.pointer_axis.dy);
		return;
	}
}

static void
np_input_key(np_app_t *app, const sprot_event_t *event)
{
	uint32_t mods;

	mods = event->u.key.modifiers;
	if ((mods & SRAPI_MOD_CTRL) != 0 && (mods & SRAPI_MOD_ALT) != 0) {
		return; /* the window system owns this combination */
	}
	if (event->u.key.state != SPROT_KEY_STATE_PRESSED) {
		if (app->focus != NP_FOCUS_EDITOR) {
			np_input_forward_key(app, event);
		}
		return;
	}
	if (app->pending != NP_PENDING_NONE) {
		if (event->u.key.scancode == NP_KEY_ESCAPE) {
			np_ui_ask(app, NP_PENDING_NONE);
		} else if (event->u.key.scancode == NP_KEY_ENTER) {
			np_ui_pending_run(app);
		}
		return;
	}
	if (app->focus == NP_FOCUS_EDITOR) {
		np_input_editor_key(app, event);
		return;
	}
	np_input_textbox_key(app, event);
}

void
np_input_event(np_app_t *app, const sprot_event_t *event)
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
		np_ui_ask_cancel(app);
		if (app->doc.modified) {
			np_ui_ask(app, NP_PENDING_QUIT);
		} else {
			app->running = 0;
		}
		break;
	case SPROT_EVENT_SURFACE_DESTROYED:
		app->running = 0;
		break;
	case SPROT_EVENT_SURFACE_FOCUS:
		libgSetWindowState(app->ui,
		    (event->u.focus.state & SPROT_SURFACE_STATE_FOCUSED) != 0,
		    (event->u.focus.state & SPROT_SURFACE_STATE_BLOCKED) == 0);
		app->mouse_buttons = 0;
		app->drag_sel = app->drag_scroll = 0;
		app->caret_on =
		    (event->u.focus.state & SPROT_SURFACE_STATE_FOCUSED) != 0;
		app->caret_next_ms = np_now_ms() + NP_CARET_MS;
		app->dirty = 1;
		break;
	case SPROT_EVENT_SURFACE_CONFIGURE:
		np_window_resize(app, event->u.configure.width,
				 event->u.configure.height);
		break;
	case SPROT_EVENT_POINTER_MOTION:
	case SPROT_EVENT_POINTER_ENTER:
	case SPROT_EVENT_POINTER_LEAVE:
	case SPROT_EVENT_POINTER_BUTTON:
	case SPROT_EVENT_POINTER_AXIS:
		if ((sprot_surface_state(app->surface) &
			SPROT_SURFACE_STATE_BLOCKED) == 0) {
			np_input_pointer(app, event);
		}
		break;
	case SPROT_EVENT_KEY:
		if ((sprot_surface_state(app->surface) &
			SPROT_SURFACE_STATE_BLOCKED) == 0) {
			np_input_key(app, event);
		}
		break;
	case SPROT_EVENT_TEXT:
		if (app->pending != NP_PENDING_NONE) {
			break;
		}
		if ((sprot_surface_state(app->surface) &
			SPROT_SURFACE_STATE_BLOCKED) != 0) {
			break;
		}
		if (app->focus == NP_FOCUS_EDITOR) {
			np_input_edit_char(app, event->u.text.utf8,
			    event->u.text.length);
		} else {
			(void)libgHandleText(app->ui, event->u.text.utf8,
			    event->u.text.length);
			app->dirty = 1;
		}
		break;
	default:
		break;
	}
}
