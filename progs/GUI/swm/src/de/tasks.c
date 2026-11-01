/* !DEFINES!
$define %type struct task_window as window snapshot, root identity and stable
	number
$define %type struct task_group as authenticated process identity and task
	button state
$define %type struct task_row as root window and active owned dialog identities
$define %type struct de_tasks as process groups, snapshot transactions and
	window selector
$define %func tasks_reserve as function with args void *, size_t *, size_t,
	size_t
$define %func tasks_window as function with args de_tasks_t *, uint32_t
$define %func tasks_group as function with args de_tasks_t *, uint32_t
$define %func tasks_root as function with args de_tasks_t *, struct task_window
	*
$define %func tasks_program as function with args de_tasks_t *, const struct
	task_group *
$define %func tasks_name as function with args de_tasks_t *, const struct
	task_group *
$define %func tasks_label as procedure with args libg_context_t *, char *,
	size_t, const char *, int32_t
$define %func tasks_present as function with args void *, const struct
	srapi_region *
$define %func de_tasks_close_popup as procedure with args de_tasks_t *
$define %func tasks_bar_layout as procedure with args de_tasks_t *
$define %func tasks_group_rect as function with args de_tasks_t *, uint32_t,
	libg_rect_t *
$define %func tasks_bar_hit as function with args de_tasks_t *, int32_t,
	int32_t, int *
$define %func tasks_bar_scroll as procedure with args de_tasks_t *, int
$define %func tasks_rows as function with args de_tasks_t *, uint32_t
$define %func tasks_popup_layout as function with args de_tasks_t *
$define %func tasks_open_popup as procedure with args de_tasks_t *, uint32_t,
	int
$define %func tasks_reconcile as procedure with args de_tasks_t *
$define %func tasks_update as function with args de_tasks_t *, const
	sprot_body_shell_window_t *, uint64_t
$define %func tasks_remove as procedure with args de_tasks_t *, uint32_t
$define %func tasks_snapshot as procedure with args de_tasks_t *, const
	sprot_body_shell_sync_t *
$define %func tasks_popup_hit as function with args de_tasks_t *, int32_t,
	int32_t
$define %func tasks_popup_select as procedure with args de_tasks_t *, size_t
$define %func tasks_popup_key as procedure with args de_tasks_t *, const
	sprot_body_key_t *
$define %func tasks_popup_event as procedure with args de_tasks_t *, const
	sprot_event_t *
$define %func de_tasks_event as function with args de_tasks_t *, const
	sprot_event_t *
$define %func de_tasks_panel_event as procedure with args de_tasks_t *, const
	sprot_event_t *
$define %func tasks_chevron as procedure with args libg_context_t *,
	libg_rect_t, int, uint32_t
$define %func de_tasks_draw_bar as procedure with args de_tasks_t *,
	libg_context_t *, libg_rect_t
$define %func tasks_draw_popup as procedure with args de_tasks_t *
$define %func de_tasks_poll as procedure with args de_tasks_t *, uint64_t
$define %func de_tasks_render as procedure with args de_tasks_t *
$define %func de_tasks_take_bar_dirty as function with args de_tasks_t *
$define %func de_tasks_dirty as function with args const de_tasks_t *
$define %func de_tasks_resize as procedure with args de_tasks_t *, uint32_t,
	uint32_t
$define %func de_tasks_create as function with args sprot_connection_t *,
	sprot_surface_t *, de_desktop_t *, uint32_t, uint32_t
$define %func de_tasks_destroy as procedure with args de_tasks_t *
*/
/* !SPACE!
$space %internal tasks_reserve
$space %internal tasks_window
$space %internal tasks_group
$space %internal tasks_root
$space %internal tasks_program
$space %internal tasks_name
$space %internal tasks_label
$space %internal tasks_present
$space %export de_tasks_close_popup
$space %internal tasks_bar_layout
$space %internal tasks_group_rect
$space %internal tasks_bar_hit
$space %internal tasks_bar_scroll
$space %internal tasks_rows
$space %internal tasks_popup_layout
$space %internal tasks_open_popup
$space %internal tasks_reconcile
$space %internal tasks_update
$space %internal tasks_remove
$space %internal tasks_snapshot
$space %internal tasks_popup_hit
$space %internal tasks_popup_select
$space %internal tasks_popup_key
$space %internal tasks_popup_event
$space %export de_tasks_event
$space %export de_tasks_panel_event
$space %internal tasks_chevron
$space %export de_tasks_draw_bar
$space %internal tasks_draw_popup
$space %export de_tasks_poll
$space %export de_tasks_render
$space %export de_tasks_take_bar_dirty
$space %export de_tasks_dirty
$space %export de_tasks_resize
$space %export de_tasks_create
$space %export de_tasks_destroy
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

#include "tasks.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TASK_CHUNK 16
#define TASK_TREE_DEPTH 64
#define TASK_BUTTON_MIN 84
#define TASK_BUTTON_MAX 140
#define TASK_GAP 4
#define TASK_PAGER 24
#define TASK_POPUP_WIDTH 360
#define TASK_ROW_HEIGHT 46
#define TASK_HEADER_HEIGHT 40
#define TASK_FOOTER_HEIGHT 24
#define TASK_PADDING 6
#define TASK_HOVER_MS 250
#define TASK_HIDE_MS 350
#define TASK_KEY_UP 0x52
#define TASK_KEY_DOWN 0x51
#define TASK_KEY_HOME 0x4a
#define TASK_KEY_END 0x4d
#define TASK_KEY_PAGE_UP 0x4b
#define TASK_KEY_PAGE_DOWN 0x4e
#define TASK_KEY_DELETE 0x4c
#define TASK_KEY_F4 0x3d
#define TASK_COLOR_BACKGROUND 0xff292929u
#define TASK_COLOR_BORDER 0xff464646u
#define TASK_COLOR_IDLE 0xff2e2e2eu
#define TASK_COLOR_HOT 0xff424242u
#define TASK_COLOR_ACTIVE 0xff244c68u
#define TASK_COLOR_ACCENT 0xff60cdffu
#define TASK_COLOR_TEXT 0xfff4f4f4u
#define TASK_COLOR_MUTED 0xffb8b8b8u

struct task_window {
	sprot_body_shell_window_t body;
	uint64_t seen;
	uint32_t root_id, number;
};

struct task_group {
	char app_id[SPROT_MAX_APP_ID + 1];
	uint32_t pid, widget, next_number, representative;
	size_t roots;
	int focused, minimized;
};

struct task_row {
	uint32_t root_id, target_id;
};

struct de_tasks {
	sprot_connection_t *connection;
	sprot_surface_t *panel, *popup;
	libg_context_t *popup_ui;
	de_desktop_t *desk;
	struct task_window *windows;
	struct task_group *groups;
	struct task_row *rows;
	sprot_body_shell_window_t *snapshot;
	uint32_t *removed;
	libg_rect_t area;
	size_t window_count, window_capacity;
	size_t group_count, group_capacity;
	size_t row_count, row_capacity, popup_scroll, popup_rows;
	size_t snapshot_count, snapshot_capacity, removed_count,
	    removed_capacity;
	size_t bar_scroll, bar_slots;
	uint64_t generation, snapshot_generation;
	uint64_t now, hover_deadline, hide_deadline, resync_deadline;
	uint32_t next_widget, width, height;
	uint32_t hover_pid, pressed_pid, pressed_widget, popup_pid;
	uint32_t selected_id, pressed_id;
	int32_t popup_x, popup_y, popup_mouse_x, popup_mouse_y;
	int32_t panel_mouse_x, panel_mouse_y;
	int32_t button_width;
	int bar_dirty, popup_dirty, popup_open, popup_sticky;
	int popup_pointer, popup_had_focus, pressed_close, pressed_pager;
	int snapshot_active, snapshot_failed, needs_resync;
};

static int
tasks_reserve(void *storage, size_t *capacity, size_t count, size_t element)
{
	void *grown, *old;
	size_t next;

	if (count <= *capacity) {
		return (0);
	}
	if (count > SIZE_MAX / element) {
		errno = EOVERFLOW;
		return (-1);
	}
	next = *capacity != 0 ? *capacity : TASK_CHUNK;
	while (next < count) {
		if (next > SIZE_MAX / 2) {
			next = count;
			break;
		}
		next *= 2;
	}
	if (next > SIZE_MAX / element) {
		next = count;
	}
	memcpy(&old, storage, sizeof(old));
	grown = realloc(old, next * element);
	if (grown == NULL) {
		return (-1);
	}
	memcpy(storage, &grown, sizeof(grown));
	*capacity = next;
	return (0);
}

static struct task_window *
tasks_window(de_tasks_t *tasks, uint32_t id)
{
	size_t i;

	for (i = 0; i < tasks->window_count; i++) {
		if (tasks->windows[i].body.id == id) {
			return (&tasks->windows[i]);
		}
	}
	return (NULL);
}

static struct task_group *
tasks_group(de_tasks_t *tasks, uint32_t pid)
{
	size_t i;

	for (i = 0; i < tasks->group_count; i++) {
		if (tasks->groups[i].pid == pid) {
			return (&tasks->groups[i]);
		}
	}
	return (NULL);
}

static uint32_t
tasks_root(de_tasks_t *tasks, struct task_window *window)
{
	uint32_t pid;
	int depth;

	pid = window->body.pid;
	for (depth = 0; depth < TASK_TREE_DEPTH; depth++) {
		if (window->body.owner_id == 0) {
			return (window->body.id);
		}
		window = tasks_window(tasks, window->body.owner_id);
		if (window == NULL || window->body.pid != pid) {
			break;
		}
	}
	return (0);
}

static int
tasks_program(de_tasks_t *tasks, const struct task_group *group)
{
	const desktop_record_t *record;
	const char *name;
	int i, count;

	count = de_desktop_programs(tasks->desk);
	for (i = 0; i < count; i++) {
		record = de_desktop_program(tasks->desk, i);
		if (record == NULL) {
			continue;
		}
		name = strrchr(record->path, '/');
		name = name != NULL ? name + 1 : record->path;
		if (strcmp(record->id, group->app_id) == 0 ||
		    strcmp(name, group->app_id) == 0) {
			return (i);
		}
	}
	return (-1);
}

static const char *
tasks_name(de_tasks_t *tasks, const struct task_group *group)
{
	struct task_window *window;
	int program;

	program = tasks_program(tasks, group);
	if (program >= 0) {
		return (de_desktop_program_name(tasks->desk, program));
	}
	if (group->app_id[0] != '\0') {
		return (group->app_id);
	}
	window = tasks_window(tasks, group->representative);
	return (window != NULL && window->body.title[0] != '\0'
		? window->body.title
		: "Application");
}

static void
tasks_label(libg_context_t *context, char *out, size_t capacity,
    const char *text, int32_t max_width)
{
	size_t length;
	int32_t width, height;

	if (capacity == 0) {
		return;
	}
	length = strlen(text);
	if (length >= capacity) {
		length = capacity - 1;
		while (length > 0 && ((uint8_t)text[length] & 0xc0u) == 0x80u) {
			length--;
		}
	}
	memcpy(out, text, length);
	out[length] = '\0';
	for (;;) {
		libgMeasureText(
		    context, out, libgFontSize(context), &width, &height);
		if (width <= max_width || length == 0) {
			break;
		}
		length--;
		while (length > 0 && ((uint8_t)out[length] & 0xc0u) == 0x80u) {
			length--;
		}
		out[length] = '\0';
	}
}

static int
tasks_present(void *userdata, const struct srapi_region *region)
{
	sprot_surface_t *surface;

	surface = userdata;
	if (region == NULL) {
		return (0);
	}
	if (sprot_damage(surface, region->x, region->y, region->width,
		region->height) != 0) {
		return (-1);
	}
	return (sprot_commit(surface));
}

void
de_tasks_close_popup(de_tasks_t *tasks)
{
	if (tasks == NULL) {
		return;
	}
	if (tasks->popup_open) {
		(void)sprot_set_visible(tasks->popup, 0);
	}
	tasks->popup_open = tasks->popup_sticky = tasks->popup_pointer = 0;
	tasks->popup_had_focus = 0;
	tasks->popup_pid = tasks->selected_id = tasks->pressed_id = 0;
	tasks->hover_deadline = tasks->hide_deadline = 0;
	libgResetInput(tasks->popup_ui);
	tasks->bar_dirty = 1;
}

static void
tasks_bar_layout(de_tasks_t *tasks)
{
	size_t slots, limit;
	int32_t width;

	width = tasks->area.width;
	if (width < 1 || tasks->group_count == 0) {
		tasks->bar_slots = 0;
		tasks->bar_scroll = 0;
		return;
	}
	slots = (size_t)(width + TASK_GAP) / (TASK_BUTTON_MIN + TASK_GAP);
	if (slots < tasks->group_count) {
		width -= 2 * (TASK_PAGER + TASK_GAP);
		slots = width > 0
		    ? (size_t)(width + TASK_GAP) / (TASK_BUTTON_MIN + TASK_GAP)
		    : 0;
		if (slots == 0 && width > 0) {
			slots = 1;
		}
	} else {
		slots = tasks->group_count;
	}
	tasks->bar_slots = slots;
	limit = tasks->group_count > slots ? tasks->group_count - slots : 0;
	if (tasks->bar_scroll > limit) {
		tasks->bar_scroll = limit;
	}
	tasks->button_width = slots > 0
	    ? (width - ((int32_t)slots - 1) * TASK_GAP) / (int32_t)slots
	    : 0;
	if (tasks->button_width > TASK_BUTTON_MAX) {
		tasks->button_width = TASK_BUTTON_MAX;
	}
}

static int
tasks_group_rect(de_tasks_t *tasks, uint32_t pid, libg_rect_t *rect)
{
	size_t i;
	int32_t left;

	left = tasks->area.x;
	if (tasks->group_count > tasks->bar_slots) {
		left += TASK_PAGER + TASK_GAP;
	}
	for (i = tasks->bar_scroll;
	    i < tasks->group_count && i < tasks->bar_scroll + tasks->bar_slots;
	    i++) {
		if (tasks->groups[i].pid == pid) {
			*rect = tasks->area;
			rect->x = left +
			    (int32_t)(i - tasks->bar_scroll) *
				(tasks->button_width + TASK_GAP);
			rect->width = tasks->button_width;
			return (1);
		}
	}
	return (0);
}

static uint32_t
tasks_bar_hit(de_tasks_t *tasks, int32_t x, int32_t y, int *pager)
{
	libg_rect_t rect;
	size_t i;

	*pager = 0;
	if (!libgRectContains(tasks->area, x, y)) {
		return (0);
	}
	if (tasks->group_count > tasks->bar_slots && tasks->bar_slots != 0) {
		if (x < tasks->area.x + TASK_PAGER) {
			*pager = -1;
			return (0);
		}
		if (x >= tasks->area.x + tasks->area.width - TASK_PAGER) {
			*pager = 1;
			return (0);
		}
	}
	for (i = tasks->bar_scroll;
	    i < tasks->group_count && i < tasks->bar_scroll + tasks->bar_slots;
	    i++) {
		if (tasks_group_rect(tasks, tasks->groups[i].pid, &rect) &&
		    libgRectContains(rect, x, y)) {
			return (tasks->groups[i].pid);
		}
	}
	return (0);
}

static void
tasks_bar_scroll(de_tasks_t *tasks, int direction)
{
	size_t limit, step;

	limit = tasks->group_count > tasks->bar_slots
	    ? tasks->group_count - tasks->bar_slots
	    : 0;
	step = tasks->bar_slots > 1 ? tasks->bar_slots - 1 : 1;
	if (direction < 0) {
		tasks->bar_scroll =
		    tasks->bar_scroll > step ? tasks->bar_scroll - step : 0;
	} else if (direction > 0) {
		tasks->bar_scroll = limit - tasks->bar_scroll > step
		    ? tasks->bar_scroll + step
		    : limit;
	}
	de_tasks_close_popup(tasks);
	tasks->hover_pid = tasks->pressed_pid = 0;
	tasks->bar_dirty = 1;
}

static int
tasks_rows(de_tasks_t *tasks, uint32_t pid)
{
	struct task_window *window, *other;
	struct task_row *row;
	size_t i, j, count;

	count = 0;
	for (i = 0; i < tasks->window_count; i++) {
		if (tasks->windows[i].body.pid == pid &&
		    tasks->windows[i].body.owner_id == 0) {
			count++;
		}
	}
	if (tasks_reserve(&tasks->rows, &tasks->row_capacity, count,
		sizeof(*tasks->rows)) != 0) {
		return (-1);
	}
	tasks->row_count = 0;
	for (i = 0; i < tasks->window_count; i++) {
		window = &tasks->windows[i];
		if (window->body.pid != pid || window->body.owner_id != 0) {
			continue;
		}
		row = &tasks->rows[tasks->row_count++];
		row->root_id = row->target_id = window->body.id;
		for (j = 0; j < tasks->window_count; j++) {
			other = &tasks->windows[j];
			if (other->root_id != window->body.id ||
			    other == window) {
				continue;
			}
			if ((other->body.state & SPROT_SURFACE_STATE_FOCUSED) ||
			    ((other->body.flags & SPROT_WINDOW_MODAL) &&
				!(other->body.state &
				    SPROT_SURFACE_STATE_BLOCKED))) {
				row->target_id = other->body.id;
			}
		}
	}
	return (0);
}

static int
tasks_popup_layout(de_tasks_t *tasks)
{
	libg_rect_t button;
	uint32_t width, height;
	int32_t x, available;

	if (!tasks_group_rect(tasks, tasks->popup_pid, &button)) {
		return (-1);
	}
	width = tasks->width > TASK_POPUP_WIDTH + 16
	    ? TASK_POPUP_WIDTH
	    : (tasks->width > 16 ? tasks->width - 16 : tasks->width);
	available = (int32_t)tasks->height -
	    (int32_t)sprot_surface_height(tasks->panel) - 16 -
	    TASK_HEADER_HEIGHT - TASK_FOOTER_HEIGHT - 2 * TASK_PADDING;
	if (available < TASK_ROW_HEIGHT || width == 0) {
		return (-1);
	}
	tasks->popup_rows = (size_t)available / TASK_ROW_HEIGHT;
	if (tasks->popup_rows > tasks->row_count) {
		tasks->popup_rows = tasks->row_count;
	}
	height = TASK_HEADER_HEIGHT + TASK_FOOTER_HEIGHT + 2 * TASK_PADDING +
	    (uint32_t)tasks->popup_rows * TASK_ROW_HEIGHT;
	if (width != libgWidth(tasks->popup_ui) ||
	    height != libgHeight(tasks->popup_ui)) {
		if (sprot_resize_surface(tasks->popup, width, height) != 0 ||
		    libgResizeTarget(tasks->popup_ui,
			sprot_surface_pixels(tasks->popup), width, height,
			sprot_surface_stride(tasks->popup)) != LIBG_OK) {
			return (-1);
		}
	}
	x = button.x + button.width / 2 - (int32_t)width / 2;
	if (x > (int32_t)tasks->width - (int32_t)width - 8) {
		x = (int32_t)tasks->width - (int32_t)width - 8;
	}
	if (x < 8) {
		x = 8;
	}
	tasks->popup_x = x;
	tasks->popup_y = -(int32_t)height - 4;
	if (sprot_set_role(tasks->popup, SPROT_SURFACE_ROLE_POPUP,
		sprot_surface_id(tasks->panel), x, tasks->popup_y) != 0) {
		return (-1);
	}
	if (tasks->popup_scroll > tasks->row_count - tasks->popup_rows) {
		tasks->popup_scroll = tasks->row_count - tasks->popup_rows;
	}
	tasks->popup_dirty = 1;
	return (0);
}

static void
tasks_open_popup(de_tasks_t *tasks, uint32_t pid, int sticky)
{
	struct task_group *group;
	size_t i;

	group = tasks_group(tasks, pid);
	if (group == NULL || group->roots == 0) {
		return;
	}
	if (tasks->popup_pid != pid) {
		tasks->popup_scroll = 0;
		tasks->selected_id = group->representative;
	}
	tasks->popup_pid = pid;
	if (tasks_rows(tasks, pid) != 0 || tasks->row_count == 0 ||
	    tasks_popup_layout(tasks) != 0) {
		de_tasks_close_popup(tasks);
		return;
	}
	for (i = 0; i < tasks->row_count; i++) {
		if (tasks->rows[i].root_id == tasks->selected_id) {
			if (i >= tasks->popup_rows) {
				tasks->popup_scroll = i - tasks->popup_rows + 1;
			}
			break;
		}
	}
	tasks->popup_open = 1;
	tasks->popup_sticky = sticky != 0;
	tasks->popup_had_focus = 0;
	tasks->hover_deadline = tasks->hide_deadline = 0;
	(void)sprot_set_visible(tasks->popup, 1);
	tasks->bar_dirty = tasks->popup_dirty = 1;
}

static void
tasks_reconcile(de_tasks_t *tasks)
{
	struct task_group *group;
	struct task_window *window;
	size_t i, j;

	for (i = 0; i < tasks->group_count; i++) {
		group = &tasks->groups[i];
		group->roots = 0;
		group->focused = 0;
		group->minimized = 1;
		group->representative = 0;
	}
	for (i = 0; i < tasks->window_count; i++) {
		window = &tasks->windows[i];
		window->root_id = tasks_root(tasks, window);
		group = tasks_group(tasks, window->body.pid);
		if (group == NULL) {
			if (tasks_reserve(&tasks->groups,
				&tasks->group_capacity, tasks->group_count + 1,
				sizeof(*group)) != 0) {
				tasks->needs_resync = 1;
				continue;
			}
			group = &tasks->groups[tasks->group_count++];
			memset(group, 0, sizeof(*group));
			group->pid = window->body.pid;
			group->widget = ++tasks->next_widget;
			group->minimized = 1;
		}
		if (window->body.owner_id == 0) {
			group->roots++;
			if (window->number == 0) {
				window->number = ++group->next_number;
			}
			if (group->representative == 0) {
				group->representative = window->body.id;
			}
			if (window->body.app_id[0] != '\0') {
				memcpy(group->app_id, window->body.app_id,
				    sizeof(group->app_id));
			}
		}
		if (!(window->body.state & SPROT_SURFACE_STATE_MINIMIZED)) {
			group->minimized = 0;
		}
		if ((window->body.state & SPROT_SURFACE_STATE_FOCUSED) &&
		    window->root_id != 0) {
			group->focused = 1;
			group->representative = window->root_id;
		}
	}
	for (i = 0; i < tasks->group_count;) {
		if (tasks->groups[i].roots != 0) {
			i++;
			continue;
		}
		memmove(&tasks->groups[i], &tasks->groups[i + 1],
		    (tasks->group_count - i - 1) * sizeof(*tasks->groups));
		tasks->group_count--;
	}
	tasks_bar_layout(tasks);
	if (tasks->popup_open) {
		if (tasks_group(tasks, tasks->popup_pid) == NULL ||
		    tasks_rows(tasks, tasks->popup_pid) != 0 ||
		    tasks->row_count == 0 || tasks_popup_layout(tasks) != 0) {
			de_tasks_close_popup(tasks);
		} else {
			for (j = 0; j < tasks->row_count; j++) {
				if (tasks->rows[j].root_id ==
				    tasks->selected_id) {
					break;
				}
			}
			if (j == tasks->row_count) {
				tasks->selected_id = tasks->rows[0].root_id;
			}
			tasks->popup_dirty = 1;
		}
	}
	tasks->bar_dirty = 1;
}

static int
tasks_update(de_tasks_t *tasks, const sprot_body_shell_window_t *body,
    uint64_t generation)
{
	struct task_window *window;
	int changed;

	window = tasks_window(tasks, body->id);
	changed = window == NULL || window->body.state != body->state ||
	    window->body.owner_id != body->owner_id ||
	    window->body.pid != body->pid ||
	    window->body.flags != body->flags ||
	    strncmp(window->body.title, body->title, sizeof(body->title)) !=
		0 ||
	    strncmp(window->body.app_id, body->app_id, sizeof(body->app_id)) !=
		0;
	if (window == NULL) {
		if (tasks_reserve(&tasks->windows, &tasks->window_capacity,
			tasks->window_count + 1, sizeof(*window)) != 0) {
			return (-1);
		}
		window = &tasks->windows[tasks->window_count++];
		memset(window, 0, sizeof(*window));
	}
	window->body = *body;
	window->body.title[sizeof(window->body.title) - 1] = '\0';
	window->body.app_id[sizeof(window->body.app_id) - 1] = '\0';
	window->seen = generation;
	return (changed);
}

static void
tasks_remove(de_tasks_t *tasks, uint32_t id)
{
	size_t i;

	for (i = 0; i < tasks->window_count; i++) {
		if (tasks->windows[i].body.id == id) {
			memmove(&tasks->windows[i], &tasks->windows[i + 1],
			    (tasks->window_count - i - 1) *
				sizeof(*tasks->windows));
			tasks->window_count--;
			break;
		}
	}
	if (tasks->snapshot_active) {
		if (tasks_reserve(&tasks->removed, &tasks->removed_capacity,
			tasks->removed_count + 1,
			sizeof(*tasks->removed)) != 0) {
			tasks->snapshot_failed = 1;
		} else {
			tasks->removed[tasks->removed_count++] = id;
		}
	}
	tasks_reconcile(tasks);
}

static void
tasks_snapshot(de_tasks_t *tasks, const sprot_body_shell_sync_t *sync)
{
	size_t i, j;
	int removed, changed;

	changed = 0;
	if (!sync->complete) {
		tasks->snapshot_active = 1;
		tasks->snapshot_failed = 0;
		tasks->snapshot_count = tasks->removed_count = 0;
		tasks->snapshot_generation = sync->generation;
		return;
	}
	if (!tasks->snapshot_active ||
	    sync->generation != tasks->snapshot_generation) {
		return;
	}
	if (!tasks->snapshot_failed &&
	    tasks->snapshot_count <= SIZE_MAX - tasks->window_count &&
	    tasks->snapshot_count <= SIZE_MAX - tasks->group_count &&
	    tasks_reserve(&tasks->windows, &tasks->window_capacity,
		tasks->window_count + tasks->snapshot_count,
		sizeof(*tasks->windows)) == 0 &&
	    tasks_reserve(&tasks->groups, &tasks->group_capacity,
		tasks->group_count + tasks->snapshot_count,
		sizeof(*tasks->groups)) == 0) {
		for (i = 0; i < tasks->snapshot_count; i++) {
			removed = 0;
			for (j = 0; j < tasks->removed_count; j++) {
				if (tasks->snapshot[i].id ==
				    tasks->removed[j]) {
					removed = 1;
					break;
				}
			}
			if (!removed) {
				changed |=
				    tasks_update(tasks, &tasks->snapshot[i],
					sync->generation) > 0;
			}
		}
		for (i = 0; i < tasks->window_count;) {
			if (tasks->windows[i].seen == sync->generation) {
				i++;
				continue;
			}
			memmove(&tasks->windows[i], &tasks->windows[i + 1],
			    (tasks->window_count - i - 1) *
				sizeof(*tasks->windows));
			tasks->window_count--;
			changed = 1;
		}
		tasks->generation = sync->generation;
		tasks->needs_resync = 0;
		if (changed) {
			tasks_reconcile(tasks);
		}
	} else {
		tasks->needs_resync = 1;
	}
	tasks->snapshot_active = 0;
}

static size_t
tasks_popup_hit(de_tasks_t *tasks, int32_t x, int32_t y)
{
	size_t index;

	if (x < TASK_PADDING ||
	    x >= (int32_t)sprot_surface_width(tasks->popup) - TASK_PADDING ||
	    y < TASK_HEADER_HEIGHT + TASK_PADDING) {
		return (SIZE_MAX);
	}
	index =
	    (size_t)(y - TASK_HEADER_HEIGHT - TASK_PADDING) / TASK_ROW_HEIGHT;
	if (index >= tasks->popup_rows ||
	    tasks->popup_scroll + index >= tasks->row_count) {
		return (SIZE_MAX);
	}
	return (tasks->popup_scroll + index);
}

static void
tasks_popup_select(de_tasks_t *tasks, size_t index)
{
	if (tasks->row_count == 0) {
		return;
	}
	if (index >= tasks->row_count) {
		index = tasks->row_count - 1;
	}
	tasks->selected_id = tasks->rows[index].root_id;
	if (index < tasks->popup_scroll) {
		tasks->popup_scroll = index;
	} else if (index >= tasks->popup_scroll + tasks->popup_rows) {
		tasks->popup_scroll = index - tasks->popup_rows + 1;
	}
	tasks->popup_dirty = 1;
}

static void
tasks_popup_key(de_tasks_t *tasks, const sprot_body_key_t *key)
{
	size_t index;

	if (key->state != SPROT_KEY_STATE_PRESSED) {
		return;
	}
	for (index = 0; index < tasks->row_count; index++) {
		if (tasks->rows[index].root_id == tasks->selected_id) {
			break;
		}
	}
	if (index == tasks->row_count) {
		index = 0;
	}
	switch (key->scancode) {
	case TASK_KEY_UP:
		tasks_popup_select(tasks, index > 0 ? index - 1 : 0);
		break;
	case TASK_KEY_DOWN:
		tasks_popup_select(tasks, index + 1);
		break;
	case TASK_KEY_HOME:
		tasks_popup_select(tasks, 0);
		break;
	case TASK_KEY_END:
		tasks_popup_select(tasks, tasks->row_count - 1);
		break;
	case TASK_KEY_PAGE_UP:
		tasks_popup_select(tasks,
		    index > tasks->popup_rows ? index - tasks->popup_rows : 0);
		break;
	case TASK_KEY_PAGE_DOWN:
		tasks_popup_select(tasks, index + tasks->popup_rows);
		break;
	case TASK_KEY_DELETE:
		(void)sprot_shell_action(tasks->connection,
		    SPROT_SHELL_ACTION_CLOSE, tasks->selected_id);
		break;
	case TASK_KEY_F4:
		if (key->modifiers & SRAPI_MOD_CTRL) {
			(void)sprot_shell_action(tasks->connection,
			    SPROT_SHELL_ACTION_CLOSE, tasks->selected_id);
		}
		break;
	case SRAPI_KEY_ENTER:
		(void)sprot_shell_action(tasks->connection,
		    SPROT_SHELL_ACTION_FOCUS, tasks->selected_id);
		de_tasks_close_popup(tasks);
		break;
	case SRAPI_KEY_ESCAPE:
		de_tasks_close_popup(tasks);
		break;
	default:
		break;
	}
}

static void
tasks_popup_event(de_tasks_t *tasks, const sprot_event_t *event)
{
	size_t index, limit;
	int close;

	if (event->kind == SPROT_EVENT_SURFACE_CLOSE ||
	    event->kind == SPROT_EVENT_SURFACE_DESTROYED) {
		de_tasks_close_popup(tasks);
		return;
	}
	if (!tasks->popup_open) {
		return;
	}
	switch (event->kind) {
	case SPROT_EVENT_SURFACE_FOCUS:
		if (event->u.focus.state & SPROT_SURFACE_STATE_FOCUSED) {
			tasks->popup_had_focus = 1;
		} else if (tasks->popup_sticky && tasks->popup_had_focus) {
			de_tasks_close_popup(tasks);
		}
		break;
	case SPROT_EVENT_POINTER_MOTION:
	case SPROT_EVENT_POINTER_ENTER:
		tasks->popup_pointer = 1;
		tasks->hide_deadline = 0;
		tasks->popup_mouse_x = event->u.pointer_motion.x;
		tasks->popup_mouse_y = event->u.pointer_motion.y;
		index = tasks_popup_hit(
		    tasks, tasks->popup_mouse_x, tasks->popup_mouse_y);
		if (index != SIZE_MAX &&
		    tasks->selected_id != tasks->rows[index].root_id) {
			tasks->selected_id = tasks->rows[index].root_id;
			tasks->popup_dirty = 1;
		}
		break;
	case SPROT_EVENT_POINTER_LEAVE:
		tasks->popup_pointer = 0;
		tasks->popup_mouse_x = tasks->popup_mouse_y = -1;
		if (!tasks->popup_sticky) {
			tasks->hide_deadline = tasks->now + TASK_HIDE_MS;
		}
		break;
	case SPROT_EVENT_POINTER_BUTTON:
		if (!(event->u.pointer_button.button & SRAPI_MOUSE_LEFT)) {
			break;
		}
		index = tasks_popup_hit(
		    tasks, tasks->popup_mouse_x, tasks->popup_mouse_y);
		close = tasks->popup_mouse_x >=
		    (int32_t)sprot_surface_width(tasks->popup) - TASK_PADDING -
			28;
		if (event->u.pointer_button.state ==
		    SPROT_BUTTON_STATE_PRESSED) {
			tasks->pressed_id =
			    index != SIZE_MAX ? tasks->rows[index].root_id : 0;
			tasks->pressed_close = close;
		} else {
			if (index != SIZE_MAX && tasks->pressed_id != 0 &&
			    tasks->pressed_id == tasks->rows[index].root_id) {
				if (close && tasks->pressed_close) {
					(void)sprot_shell_action(
					    tasks->connection,
					    SPROT_SHELL_ACTION_CLOSE,
					    tasks->pressed_id);
				} else if (!close && !tasks->pressed_close) {
					(void)sprot_shell_action(
					    tasks->connection,
					    SPROT_SHELL_ACTION_FOCUS,
					    tasks->pressed_id);
					de_tasks_close_popup(tasks);
				}
			}
			tasks->pressed_id = 0;
			tasks->pressed_close = 0;
		}
		break;
	case SPROT_EVENT_POINTER_AXIS:
		limit = tasks->row_count - tasks->popup_rows;
		if (event->u.pointer_axis.dy > 0) {
			tasks->popup_scroll = tasks->popup_scroll > 3
			    ? tasks->popup_scroll - 3
			    : 0;
		} else if (event->u.pointer_axis.dy < 0) {
			tasks->popup_scroll = limit - tasks->popup_scroll > 3
			    ? tasks->popup_scroll + 3
			    : limit;
		}
		tasks->popup_dirty = 1;
		break;
	case SPROT_EVENT_KEY:
		tasks_popup_key(tasks, &event->u.key);
		break;
	default:
		break;
	}
}

int
de_tasks_event(de_tasks_t *tasks, const sprot_event_t *event)
{
	if (tasks == NULL || event == NULL) {
		return (0);
	}
	if (event->kind == SPROT_EVENT_SHELL_SYNC) {
		tasks_snapshot(tasks, &event->u.shell_sync);
		return (1);
	}
	if (event->kind == SPROT_EVENT_SHELL_WINDOW) {
		if (event->u.shell_window.id == 0 ||
		    event->u.shell_window.pid == 0) {
			return (1);
		}
		if (tasks->snapshot_active) {
			if (tasks_reserve(&tasks->snapshot,
				&tasks->snapshot_capacity,
				tasks->snapshot_count + 1,
				sizeof(*tasks->snapshot)) != 0) {
				tasks->snapshot_failed = 1;
			} else {
				tasks->snapshot[tasks->snapshot_count++] =
				    event->u.shell_window;
			}
		} else if (tasks_update(tasks, &event->u.shell_window,
			       tasks->generation) >= 0) {
			tasks_reconcile(tasks);
		} else {
			tasks->needs_resync = 1;
		}
		return (1);
	}
	if (event->kind == SPROT_EVENT_SHELL_REMOVE) {
		tasks_remove(tasks, event->object_id);
		return (1);
	}
	if (event->object_id == sprot_surface_id(tasks->popup)) {
		tasks_popup_event(tasks, event);
		return (1);
	}
	return (0);
}

void
de_tasks_panel_event(de_tasks_t *tasks, const sprot_event_t *event)
{
	struct task_group *group;
	uint32_t pid;
	int pager;

	if (tasks == NULL ||
	    event->object_id != sprot_surface_id(tasks->panel)) {
		return;
	}
	if (event->kind == SPROT_EVENT_POINTER_MOTION ||
	    event->kind == SPROT_EVENT_POINTER_ENTER) {
		tasks->panel_mouse_x = event->u.pointer_motion.x;
		tasks->panel_mouse_y = event->u.pointer_motion.y;
	}
	switch (event->kind) {
	case SPROT_EVENT_POINTER_MOTION:
	case SPROT_EVENT_POINTER_ENTER:
		pid = tasks_bar_hit(tasks, event->u.pointer_motion.x,
		    event->u.pointer_motion.y, &pager);
		if (pid != tasks->hover_pid) {
			tasks->hover_pid = pid;
			tasks->hover_deadline =
			    pid != 0 ? tasks->now + TASK_HOVER_MS : 0;
			tasks->bar_dirty = 1;
		}
		if (tasks->popup_open && pid == tasks->popup_pid) {
			tasks->hide_deadline = 0;
		} else if (tasks->popup_open && !tasks->popup_sticky &&
		    !tasks->popup_pointer && tasks->hide_deadline == 0) {
			tasks->hide_deadline = tasks->now + TASK_HIDE_MS;
		}
		break;
	case SPROT_EVENT_POINTER_LEAVE:
		tasks->hover_pid = 0;
		tasks->panel_mouse_x = tasks->panel_mouse_y = -1;
		tasks->hover_deadline = 0;
		tasks->bar_dirty = 1;
		if (tasks->popup_open && !tasks->popup_sticky) {
			tasks->hide_deadline = tasks->now + TASK_HIDE_MS;
		}
		break;
	case SPROT_EVENT_POINTER_BUTTON:
		if (!(event->u.pointer_button.button & SRAPI_MOUSE_LEFT)) {
			break;
		}
		if (event->u.pointer_button.state ==
		    SPROT_BUTTON_STATE_PRESSED) {
			tasks->pressed_pid = tasks->hover_pid;
			group = tasks_group(tasks, tasks->pressed_pid);
			tasks->pressed_widget =
			    group != NULL ? group->widget : 0;
			tasks->pressed_pager = 0;
			if (tasks->hover_pid == 0) {
				(void)tasks_bar_hit(tasks, tasks->panel_mouse_x,
				    tasks->panel_mouse_y,
				    &tasks->pressed_pager);
			}
		} else {
			pid = tasks->pressed_pid;
			group = tasks_group(tasks, pid);
			(void)tasks_bar_hit(tasks, tasks->panel_mouse_x,
			    tasks->panel_mouse_y, &pager);
			if (pid != 0 && pid == tasks->hover_pid &&
			    group != NULL &&
			    group->widget == tasks->pressed_widget) {
				if (group->roots > 1) {
					tasks_open_popup(tasks, pid, 1);
				} else {
					(void)sprot_shell_action(
					    tasks->connection,
					    group->focused && !group->minimized
						? SPROT_SHELL_ACTION_MINIMIZE
						: SPROT_SHELL_ACTION_FOCUS,
					    group->representative);
					de_tasks_close_popup(tasks);
				}
			} else if (tasks->pressed_pager != 0 &&
			    pager == tasks->pressed_pager) {
				tasks_bar_scroll(tasks, tasks->pressed_pager);
			}
			tasks->pressed_pid = 0;
			tasks->pressed_pager = 0;
			tasks->pressed_widget = 0;
		}
		tasks->bar_dirty = 1;
		break;
	case SPROT_EVENT_POINTER_AXIS:
		if (event->u.pointer_axis.dy != 0 &&
		    libgRectContains(tasks->area, tasks->panel_mouse_x,
			tasks->panel_mouse_y) &&
		    tasks->group_count > tasks->bar_slots) {
			tasks_bar_scroll(
			    tasks, event->u.pointer_axis.dy > 0 ? -1 : 1);
		}
		break;
	default:
		break;
	}
}

static void
tasks_chevron(
    libg_context_t *context, libg_rect_t rect, int direction, uint32_t color)
{
	int32_t x, y;

	x = rect.x + rect.width / 2;
	y = rect.y + rect.height / 2;
	libgLine(
	    context, x - direction * 3, y - 4, x + direction * 2, y, color);
	libgLine(
	    context, x + direction * 2, y, x - direction * 3, y + 4, color);
}

void
de_tasks_draw_bar(de_tasks_t *tasks, libg_context_t *context, libg_rect_t area)
{
	struct task_group *group;
	libg_rect_t rect, icon, label_rect;
	char label[80], count_text[16];
	size_t i;
	uint32_t color;
	int program;

	tasks->area = area;
	tasks_bar_layout(tasks);
	for (i = tasks->bar_scroll;
	    i < tasks->group_count && i < tasks->bar_scroll + tasks->bar_slots;
	    i++) {
		group = &tasks->groups[i];
		if (!tasks_group_rect(tasks, group->pid, &rect)) {
			continue;
		}
		color = group->focused ? TASK_COLOR_ACTIVE : TASK_COLOR_IDLE;
		if (tasks->hover_pid == group->pid ||
		    tasks->popup_pid == group->pid) {
			color = TASK_COLOR_HOT;
		}
		libgFillRoundRect(context, rect, 4, color);
		icon = (libg_rect_t){ rect.x + 6,
			rect.y + (rect.height - 18) / 2, 18, 18 };
		program = tasks_program(tasks, group);
		if (program >= 0) {
			de_desktop_program_icon(
			    tasks->desk, program, context, icon);
		} else {
			libgStrokeRoundRect(context, icon, 3, TASK_COLOR_MUTED);
			libgLine(context, icon.x + 3, icon.y + 5,
			    icon.x + icon.width - 4, icon.y + 5,
			    TASK_COLOR_MUTED);
		}
		label_rect = (libg_rect_t){ icon.x + icon.width + 5, rect.y,
			rect.width - icon.width - 18, rect.height };
		if (group->roots > 1) {
			snprintf(count_text, sizeof(count_text), "%zu",
			    group->roots);
			label_rect.width -= 18;
			libgTextInRect(context,
			    (libg_rect_t){ rect.x + rect.width - 18, rect.y, 16,
				rect.height },
			    count_text, TASK_COLOR_MUTED, 1);
		}
		tasks_label(context, label, sizeof(label),
		    tasks_name(tasks, group), label_rect.width);
		libgTextInRect(context, label_rect, label, TASK_COLOR_TEXT, 0);
		if (group->focused) {
			libgFillRect(context,
			    (libg_rect_t){ rect.x + 5, rect.y + rect.height - 2,
				rect.width - 10, 2 },
			    TASK_COLOR_ACCENT);
		} else if (group->roots > 1) {
			libgFillRect(context,
			    (libg_rect_t){ rect.x + 8, rect.y + rect.height - 2,
				rect.width - 16, 1 },
			    TASK_COLOR_MUTED);
		}
	}
	if (tasks->group_count > tasks->bar_slots && tasks->bar_slots != 0) {
		rect = area;
		rect.width = TASK_PAGER;
		tasks_chevron(context, rect, -1,
		    tasks->bar_scroll > 0 ? TASK_COLOR_TEXT
					  : TASK_COLOR_BORDER);
		rect.x = area.x + area.width - TASK_PAGER;
		tasks_chevron(context, rect, 1,
		    tasks->bar_scroll + tasks->bar_slots < tasks->group_count
			? TASK_COLOR_TEXT
			: TASK_COLOR_BORDER);
	}
}

static void
tasks_draw_popup(de_tasks_t *tasks)
{
	struct task_group *group;
	struct task_window *window, *target;
	libg_rect_t rect, text_rect, close_rect;
	char title[160], label[160], count[48];
	size_t i, row;
	uint32_t color;
	int32_t width, height, y;

	group = tasks_group(tasks, tasks->popup_pid);
	if (group == NULL) {
		de_tasks_close_popup(tasks);
		return;
	}
	width = (int32_t)sprot_surface_width(tasks->popup);
	height = (int32_t)sprot_surface_height(tasks->popup);
	(void)libgBegin(tasks->popup_ui, TASK_COLOR_BACKGROUND);
	libgFillRoundRect(tasks->popup_ui, (libg_rect_t){ 0, 0, width, height },
	    8, TASK_COLOR_BACKGROUND);
	libgStrokeRoundRect(tasks->popup_ui,
	    (libg_rect_t){ 0, 0, width, height }, 8, TASK_COLOR_BORDER);
	tasks_label(tasks->popup_ui, label, sizeof(label),
	    tasks_name(tasks, group), width - 100);
	libgTextInRect(tasks->popup_ui, (libg_rect_t){ 12, 4, width - 100, 32 },
	    label, TASK_COLOR_TEXT, 0);
	snprintf(count, sizeof(count), "%zu window%s", tasks->row_count,
	    tasks->row_count == 1 ? "" : "s");
	libgTextInRect(tasks->popup_ui, (libg_rect_t){ width - 96, 4, 84, 32 },
	    count, TASK_COLOR_MUTED, 1);
	for (i = 0; i < tasks->popup_rows; i++) {
		row = tasks->popup_scroll + i;
		window = tasks_window(tasks, tasks->rows[row].root_id);
		target = tasks_window(tasks, tasks->rows[row].target_id);
		if (window == NULL) {
			continue;
		}
		y = TASK_HEADER_HEIGHT + TASK_PADDING +
		    (int32_t)i * TASK_ROW_HEIGHT;
		rect = (libg_rect_t){ TASK_PADDING, y, width - 2 * TASK_PADDING,
			TASK_ROW_HEIGHT - 3 };
		color = tasks->selected_id == window->body.id
		    ? TASK_COLOR_ACTIVE
		    : TASK_COLOR_IDLE;
		libgFillRoundRect(tasks->popup_ui, rect, 4, color);
		snprintf(title, sizeof(title), "#%u  %s", window->number,
		    window->body.title[0] != '\0' ? window->body.title
						  : "Untitled");
		text_rect = (libg_rect_t){ rect.x + 8, rect.y + 3,
			rect.width - 46, 20 };
		tasks_label(tasks->popup_ui, label, sizeof(label), title,
		    text_rect.width);
		libgTextInRect(
		    tasks->popup_ui, text_rect, label, TASK_COLOR_TEXT, 0);
		text_rect.y += 19;
		text_rect.height = 18;
		if (target != NULL && target != window) {
			tasks_label(tasks->popup_ui, label, sizeof(label),
			    target->body.title, text_rect.width);
		} else {
			snprintf(label, sizeof(label), "%s",
			    (window->body.state & SPROT_SURFACE_STATE_MINIMIZED)
				? "Minimized"
				: (group->focused &&
					      group->representative ==
						  window->body.id
					  ? "Active"
					  : ""));
		}
		libgTextInRect(
		    tasks->popup_ui, text_rect, label, TASK_COLOR_MUTED, 0);
		close_rect = (libg_rect_t){ rect.x + rect.width - 28,
			rect.y + 9, 22, 24 };
		libgLine(tasks->popup_ui, close_rect.x + 7, close_rect.y + 8,
		    close_rect.x + 15, close_rect.y + 16, TASK_COLOR_MUTED);
		libgLine(tasks->popup_ui, close_rect.x + 15, close_rect.y + 8,
		    close_rect.x + 7, close_rect.y + 16, TASK_COLOR_MUTED);
	}
	if (tasks->row_count > tasks->popup_rows) {
		snprintf(count, sizeof(count), "%zu-%zu of %zu",
		    tasks->popup_scroll + 1,
		    tasks->popup_scroll + tasks->popup_rows, tasks->row_count);
		libgTextInRect(tasks->popup_ui,
		    (libg_rect_t){ 12, height - TASK_FOOTER_HEIGHT, width - 24,
			TASK_FOOTER_HEIGHT - 2 },
		    count, TASK_COLOR_MUTED, 1);
	}
	if (libgPresent(tasks->popup_ui) != LIBG_OK) {
		tasks->popup_dirty = 1;
		return;
	}
	if (tasks->popup_sticky && !tasks->popup_had_focus) {
		(void)sprot_activate_surface(tasks->popup);
	}
}

void
de_tasks_poll(de_tasks_t *tasks, uint64_t now)
{
	if (tasks == NULL) {
		return;
	}
	tasks->now = now;
	if (tasks->needs_resync && now >= tasks->resync_deadline) {
		(void)sprot_shell_subscribe(tasks->connection);
		tasks->resync_deadline = now + 1000;
	}
	if (tasks->hover_pid != 0 && tasks->hover_deadline != 0 &&
	    now >= tasks->hover_deadline && !tasks->popup_sticky) {
		tasks_open_popup(tasks, tasks->hover_pid, 0);
	}
	if (tasks->popup_open && !tasks->popup_sticky &&
	    !tasks->popup_pointer && tasks->hide_deadline != 0 &&
	    now >= tasks->hide_deadline) {
		de_tasks_close_popup(tasks);
	}
}

void
de_tasks_render(de_tasks_t *tasks)
{
	if (tasks != NULL && tasks->popup_open && tasks->popup_dirty) {
		tasks->popup_dirty = 0;
		tasks_draw_popup(tasks);
	}
}

int
de_tasks_take_bar_dirty(de_tasks_t *tasks)
{
	int dirty;

	dirty = tasks != NULL && tasks->bar_dirty;
	if (tasks != NULL) {
		tasks->bar_dirty = 0;
	}
	return (dirty);
}

int
de_tasks_dirty(const de_tasks_t *tasks)
{
	return (tasks != NULL &&
	    (tasks->bar_dirty || (tasks->popup_open && tasks->popup_dirty)));
}

void
de_tasks_resize(de_tasks_t *tasks, uint32_t width, uint32_t height)
{
	if (tasks == NULL) {
		return;
	}
	tasks->width = width;
	tasks->height = height;
	de_tasks_close_popup(tasks);
	tasks->bar_dirty = 1;
}

de_tasks_t *
de_tasks_create(sprot_connection_t *connection, sprot_surface_t *panel,
    de_desktop_t *desk, uint32_t width, uint32_t height)
{
	libg_style_t style;
	de_tasks_t *tasks;

	tasks = calloc(1, sizeof(*tasks));
	if (tasks == NULL) {
		return (NULL);
	}
	tasks->connection = connection;
	tasks->panel = panel;
	tasks->desk = desk;
	tasks->width = width;
	tasks->height = height;
	tasks->next_widget = 1000;
	tasks->popup = sprot_create_surface(connection, TASK_POPUP_WIDTH, 120);
	if (tasks->popup == NULL ||
	    sprot_set_role(tasks->popup, SPROT_SURFACE_ROLE_POPUP,
		sprot_surface_id(panel), 0, -124) != 0 ||
	    sprot_set_visible(tasks->popup, 0) != 0) {
		de_tasks_destroy(tasks);
		return (NULL);
	}
	libgDefaultStyle(&style);
	style.background = TASK_COLOR_BACKGROUND;
	style.text = TASK_COLOR_TEXT;
	style.text_muted = TASK_COLOR_MUTED;
	if (libgCreateForTarget(sprot_surface_pixels(tasks->popup),
		sprot_surface_width(tasks->popup),
		sprot_surface_height(tasks->popup),
		sprot_surface_stride(tasks->popup), tasks_present, tasks->popup,
		&style, &tasks->popup_ui) != LIBG_OK) {
		de_tasks_destroy(tasks);
		return (NULL);
	}
	tasks->bar_dirty = 1;
	return (tasks);
}

void
de_tasks_destroy(de_tasks_t *tasks)
{
	if (tasks != NULL) {
		libgDestroy(tasks->popup_ui);
		sprot_destroy_surface(tasks->popup);
		free(tasks->windows);
		free(tasks->groups);
		free(tasks->rows);
		free(tasks->snapshot);
		free(tasks->removed);
		free(tasks);
	}
}
