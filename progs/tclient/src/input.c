/* !DEFINES!
$define %func tclient_event as function with args state, Sprot event
$define %type conversation_input as canvas hit testing and scroll navigation
*/

/* !SPACE!
$space %internal input_scroll, input_drag, input_click, input_shortcut
$space %export tclient_event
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

#include <stdio.h>
#include <string.h>

#include "tclient.h"

static void
input_scroll(tclient_state_t *st, int amount)
{
	libg_rect_t area;
	int maximum;

	if (st->photo_open || st->confirm != 0) {
		return;
	}
	area = libgElemBounds(st->dialogs);
	if (libgElemVisible(libgElemFind(st->root, "sidebar")) &&
	    libgRectContains(area, st->mouse_x, st->mouse_y)) {
		st->dialog_scroll += amount;
		if (st->dialog_scroll < 0) {
			st->dialog_scroll = 0;
		}
	} else if (libgElemVisible(libgElemFind(st->root, "thread"))) {
		area = libgElemBounds(st->messages);
		if (!libgRectContains(area, st->mouse_x, st->mouse_y)) {
			return;
		}
		if (st->topics_open) {
			st->topic_scroll += amount;
			if (st->topic_scroll < 0) {
				st->topic_scroll = 0;
			}
		} else {
			st->history_scroll += amount;
			maximum = st->history_height - area.height;
			if (maximum < 0) {
				maximum = 0;
			}
			if (st->history_scroll > maximum) {
				st->history_scroll = maximum;
			}
			if (st->history_scroll < 0) {
				st->history_scroll = 0;
			}
			st->history_bottom = st->history_scroll == maximum &&
			    amount >= 0;
			st->anchor_id = 0;
			if (st->history_scroll < 100 && amount < 0) {
				tclient_load_more(st);
			}
		}
	}
	tclient_damage(st, area);
}

static void
input_drag(tclient_state_t *st)
{
	libg_rect_t area;
	int total, offset, maximum, thumb, travel;

	area = libgElemBounds(st->drag == 1 ? st->dialogs : st->messages);
	total = st->drag == 1 ? st->dialog_count * TC_ROW :
	    (st->drag == 3 ? mtpForumTopicCount(st->mtp) * TC_ROW :
	    st->history_height);
	if (area.height <= 0 || total <= area.height) {
		return;
	}
	maximum = total - area.height;
	thumb = (int)((int64_t)area.height * area.height / total);
	if (thumb < 24) {
		thumb = 24;
	}
	travel = area.height - thumb;
	if (travel <= 0) {
		return;
	}
	offset = st->drag_start + (int)((int64_t)(st->mouse_y - st->drag_y) *
	    maximum / travel);
	if (offset < 0) {
		offset = 0;
	}
	if (offset > maximum) {
		offset = maximum;
	}
	if (st->drag == 1) {
		st->dialog_scroll = offset;
	} else if (st->drag == 3) {
		st->topic_scroll = offset;
	} else {
		st->history_scroll = offset;
		st->history_bottom = offset == maximum;
		st->anchor_id = 0;
		if (offset < 100) {
			tclient_load_more(st);
		}
	}
	tclient_damage(st, area);
}

static void
input_click(tclient_state_t *st)
{
	const mtp_dialog_t *dialog;
	const mtp_forum_topic_t *topic;
	const mtp_message_t *message;
	tclient_hit_t *hit;
	libg_rect_t area;
	int i, row, index;

	if (st->confirm != 0 || st->photo_open || !mtpIsAuthorized(st->mtp)) {
		return;
	}
	area = libgElemBounds(st->dialogs);
	if (libgElemVisible(libgElemFind(st->root, "sidebar")) &&
	    libgRectContains(area, st->mouse_x, st->mouse_y)) {
		row = (st->mouse_y - area.y + st->dialog_scroll) / TC_ROW;
		if (row >= 0 && row < st->dialog_count) {
			dialog = st->dialog_rows[row];
			tclient_choose(st, &dialog->peer, 0);
		}
		return;
	}
	area = libgElemBounds(st->messages);
	if (!libgElemVisible(libgElemFind(st->root, "thread")) ||
	    !libgRectContains(area, st->mouse_x, st->mouse_y)) {
		return;
	}
	if (st->topics_open) {
		row = (st->mouse_y - area.y - 8 + st->topic_scroll) / TC_ROW;
		topic = mtpForumTopicAt(st->mtp, row);
		if (topic != NULL) {
			tclient_choose(st, &st->selected, topic->id);
		}
		return;
	}
	if (!tclient_history_matches(st)) {
		return;
	}
	if (libgRectContains(st->bottom_hit, st->mouse_x, st->mouse_y)) {
		tclient_action(st, "bottom");
		return;
	}
	for (i = 0; i < st->hit_count; i++) {
		hit = &st->hits[i];
		if (hit->sender.id != 0 &&
		    libgRectContains(hit->author, st->mouse_x, st->mouse_y)) {
			tclient_open_profile(st, &hit->sender);
			return;
		}
		if (libgRectContains(hit->reply, st->mouse_x, st->mouse_y)) {
			for (index = 0; index < mtpHistoryCount(st->mtp); index++) {
				message = mtpHistoryAt(st->mtp, index);
				if (message->id == hit->reply_id) {
					st->history_scroll = st->layout_y[index];
					st->history_bottom = 0;
					st->anchor_id = 0;
					st->dirty = 1;
					return;
				}
			}
			snprintf(st->status, sizeof(st->status),
			    "Load older messages to see this reply");
			st->dirty = 1;
			return;
		}
		if (libgRectContains(hit->rect, st->mouse_x, st->mouse_y)) {
			tclient_select_message(st, hit->id,
			    libgRectContains(hit->photo, st->mouse_x, st->mouse_y));
			return;
		}
	}
	st->selected_message.id = 0;
	tclient_damage(st, area);
}

static int
input_shortcut(tclient_state_t *st, uint32_t key, uint32_t mods)
{
	libg_elem_t *field;
	libg_rect_t area;

	if (key == 0x29) {
		if (st->confirm != 0) {
			tclient_action(st, "cancel_confirm");
		} else if (st->photo_open) {
			tclient_action(st, "close_photo");
		} else if (st->profile_open) {
			tclient_action(st, "close_profile");
		} else if (st->selected_message.id != 0) {
			tclient_action(st, "dismiss");
		} else {
			tclient_action(st, "cancel_context");
		}
		return (1);
	}
	if (st->confirm != 0 || st->photo_open || !mtpIsAuthorized(st->mtp)) {
		return (0);
	}
	if ((mods & SRAPI_MOD_CTRL) != 0 && key == 0x09) {
		field = libgElemFind(st->root, "find_row");
		if (libgElemVisible(field)) {
			/* Find the TextBox through its explicit XML name. */
			(void)libgElemFocus(libgElemFind(st->root, "query"));
		}
		return (1);
	}
	if ((mods & SRAPI_MOD_CTRL) != 0 && key == 0x12) {
		tclient_attachment_open(st);
		return (1);
	}
	if ((mods & SRAPI_MOD_CTRL) != 0 && key == 0x15) {
		tclient_action(st, "refresh");
		return (1);
	}
	if ((mods & SRAPI_MOD_CTRL) != 0 && key == 0x4d) {
		tclient_action(st, "bottom");
		return (1);
	}
	if (key == 0x4b || key == 0x4e) {
		area = libgElemBounds(st->messages);
		st->mouse_x = area.x + area.width / 2;
		st->mouse_y = area.y + area.height / 2;
		input_scroll(st, key == 0x4b ? -area.height * 3 / 4 :
		    area.height * 3 / 4);
		return (1);
	}
	return (0);
}

int
tclient_event(tclient_state_t *st, const sprot_event_t *event)
{
	struct srapi_input_event input;
	libg_rect_t area;
	void *pixels;
	uint32_t width, height;
	int pressed, was_pressed, old_x, old_y, i;

	if (desktopFileDialogEvent(st->file_dialog, event)) {
		return (1);
	}
	if (event->kind == SPROT_EVENT_DISCONNECT) {
		st->running = 0;
		return (1);
	}
	if (event->object_id != sprot_surface_id(st->surface)) {
		return (0);
	}
	if (event->kind == SPROT_EVENT_SURFACE_CLOSE ||
	    event->kind == SPROT_EVENT_SURFACE_DESTROYED ||
	    event->kind == SPROT_EVENT_ERROR) {
		st->running = 0;
		return (1);
	}
	if (event->kind == SPROT_EVENT_SURFACE_FOCUS) {
		libgSetWindowState(st->ui,
		    (event->u.focus.state & SPROT_SURFACE_STATE_FOCUSED) != 0,
		    (event->u.focus.state & SPROT_SURFACE_STATE_BLOCKED) == 0);
		st->buttons = st->drag = 0;
		st->dirty = 1;
		return (1);
	}
	if (event->kind == SPROT_EVENT_SURFACE_CONFIGURE) {
		width = event->u.configure.width;
		height = event->u.configure.height;
		if (width > 0 && height > 0) {
			pixels = sprot_surface_pixels(st->surface);
			if (sprot_resize_surface(st->surface, width, height) !=
			    0) {
				st->running = 0;
				return (1);
			}
			if (width == (uint32_t)st->width &&
			    height == (uint32_t)st->height &&
			    pixels == sprot_surface_pixels(st->surface)) {
				return (1);
			}
			if (libgResizeTarget(st->ui,
				sprot_surface_pixels(st->surface),
				width, height,
				sprot_surface_stride(st->surface)) != LIBG_OK) {
				st->running = 0;
				return (1);
			}
			st->width = width;
			st->height = height;
			libgMousePosition(st->ui, &st->mouse_x, &st->mouse_y,
			    &st->buttons);
			st->drag = st->hit_count = 0;
			memset(&st->bottom_hit, 0, sizeof(st->bottom_hit));
			st->dirty = 1;
		}
		return (1);
	}
	if ((sprot_surface_state(st->surface) & SPROT_SURFACE_STATE_BLOCKED) !=
	    0) {
		return (1);
	}
	old_x = st->mouse_x;
	old_y = st->mouse_y;
	memset(&input, 0, sizeof(input));
	input.type = SRAPI_INPUT_MOUSE;
	input.flags = SRAPI_MOUSE_ABSOLUTE;
	switch (event->kind) {
	case SPROT_EVENT_POINTER_MOTION:
	case SPROT_EVENT_POINTER_ENTER:
		st->mouse_x = event->u.pointer_motion.x;
		st->mouse_y = event->u.pointer_motion.y;
		input.flags |= SRAPI_MOUSE_MOVE;
		if (st->drag != 0) {
			input_drag(st);
		}
		area = libgElemBounds(st->dialogs);
		if (libgElemVisible(libgElemFind(st->root, "sidebar")) &&
		    (libgRectContains(area, old_x, old_y) ||
		    libgRectContains(area, st->mouse_x, st->mouse_y)) &&
		    (libgRectContains(area, old_x, old_y) !=
		    libgRectContains(area, st->mouse_x, st->mouse_y) ||
		    (old_y - area.y + st->dialog_scroll) / TC_ROW !=
		    (st->mouse_y - area.y + st->dialog_scroll) / TC_ROW)) {
			tclient_damage(st, area);
		}
		if (libgRectContains(st->bottom_hit, old_x, old_y) !=
		    libgRectContains(st->bottom_hit, st->mouse_x,
		    st->mouse_y)) {
			tclient_damage(st, st->bottom_hit);
		}
		for (i = 0; i < st->hit_count; i++) {
			area = st->hits[i].author;
			if (libgRectContains(area, old_x, old_y) !=
			    libgRectContains(area, st->mouse_x, st->mouse_y)) {
				tclient_damage(st, area);
			}
		}
		break;
	case SPROT_EVENT_POINTER_LEAVE:
		libgResetInput(st->ui);
		st->buttons = st->drag = 0;
		st->mouse_x = st->mouse_y = -1;
		tclient_damage(st, libgElemBounds(st->dialogs));
		break;
	case SPROT_EVENT_POINTER_BUTTON:
		was_pressed = (st->buttons & SRAPI_MOUSE_LEFT) != 0;
		pressed = event->u.pointer_button.state ==
		    SPROT_BUTTON_STATE_PRESSED;
		if (pressed) {
			st->buttons |= event->u.pointer_button.button;
		} else {
			st->buttons &= ~event->u.pointer_button.button;
		}
		if ((event->u.pointer_button.button & SRAPI_MOUSE_LEFT) != 0) {
			if (pressed && st->confirm == 0 && !st->photo_open) {
				area = libgElemBounds(st->dialogs);
				if (libgElemVisible(libgElemFind(st->root, "sidebar")) &&
				    libgRectContains(area, st->mouse_x, st->mouse_y) &&
				    st->mouse_x >= area.x + area.width - 12) {
					st->drag = 1;
					st->drag_start = st->dialog_scroll;
				}
				area = libgElemBounds(st->messages);
				if (libgElemVisible(libgElemFind(st->root, "thread")) &&
				    libgRectContains(area, st->mouse_x, st->mouse_y) &&
				    st->mouse_x >= area.x + area.width - 12) {
					st->drag = st->topics_open ? 3 : 2;
					st->drag_start = st->topics_open ? st->topic_scroll :
					    st->history_scroll;
				}
				st->drag_y = st->mouse_y;
			}
			if (!pressed && was_pressed) {
				if (st->drag == 0) {
					input_click(st);
				}
				st->drag = 0;
			}
		}
		input.flags |= SRAPI_MOUSE_BUTTON;
		break;
	case SPROT_EVENT_POINTER_AXIS:
		/* Sprot forwards positive deltas for up. */
		input_scroll(st, -event->u.pointer_axis.dy * 48);
		input.flags |= SRAPI_MOUSE_WHEEL;
		input.dz = event->u.pointer_axis.dy;
		break;
	case SPROT_EVENT_KEY:
		input.type = SRAPI_INPUT_KEYBOARD;
		input.flags = event->u.key.state == SPROT_KEY_STATE_PRESSED ?
		    SRAPI_KEY_PRESS : SRAPI_KEY_RELEASE;
		input.key = event->u.key.scancode;
		input.mods = event->u.key.modifiers;
		if (input.flags == SRAPI_KEY_PRESS &&
		    input_shortcut(st, input.key, input.mods)) {
			return (1);
		}
		break;
	case SPROT_EVENT_TEXT:
		(void)libgHandleText(st->ui, event->u.text.utf8,
		    event->u.text.length);
		break;
	default:
		return (0);
	}
	input.x = st->mouse_x;
	input.y = st->mouse_y;
	input.buttons = st->buttons;
	(void)libgHandleInput(st->ui, &input);
	libgHostProcessInput(st->ui);
	area = libgInvalidRect(st->ui);
	if (area.width > 0 && area.height > 0 && st->dirty == 0) {
		st->dirty = 2;
	}
	return (1);
}
