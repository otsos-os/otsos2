/* !DEFINES!

$define %type FILE as buffered diagnostics over an entity I/O handle

$define %func de_child_collect as procedure with args void
$define %func de_child_close_all as procedure with args void
$define %func de_menu_scroll as procedure with args struct de *desktop, int
	delta
$define %func de_menu_hit as function with args struct de *desktop, int32_t x,
	int32_t y
$define %func de_panel_hit as function with args struct de *desktop, int32_t x,
	int32_t y
$define %func de_panel_touch as procedure with args struct de *desktop, int
	which
$define %func de_set_menu as procedure with args struct de *desktop, int visible
$define %func de_cleanup as procedure with args struct de *desktop
$define %func de_present as function with args void *userdata, const struct
	srapi_region *region
$define %func de_panel_control_rect as function with args struct de *desktop,
	int which, libg_rect_t *out
$define %func de_child_upcall as procedure with args uint64_t entity_id,
	uint64_t pid, int code
$define %func de_child_watch as function with args int pid
$define %func de_launch_program as procedure with args const desktop_record_t
	*record
$define %func de_launch_path as procedure with args const char *path, const char
	*name
$define %func de_launch_terminal as procedure with args void
$define %func de_style as procedure with args libg_style_t *style
$define %func de_menu_label as procedure with args libg_context_t *ctx, char
	*out, size_t cap, const char *text, int32_t max_w
$define %func de_menu_metrics as procedure with args struct de *desktop, int
	*height, int *rows
$define %func de_menu_layout as function with args struct de *desktop
$define %func de_format_clock as procedure with args struct de *desktop, const
	struct api_timeinfo *timeinfo
$define %func de_format_stats as procedure with args struct de *desktop,
	uint64_t now_ms
$define %func de_send_input as function with args struct de *desktop, const
	sprot_event_t *event
$define %func de_resize as procedure with args struct de *desktop, uint32_t
	width, uint32_t height
$define %func de_handle_event as function with args struct de *desktop, const
	sprot_event_t *event
$define %func de_draw_panel as procedure with args struct de *desktop
$define %func de_draw_menu as procedure with args struct de *desktop
$define %func de_poll as procedure with args struct de *desktop, const struct
	api_timeinfo *timeinfo, uint64_t now
$define %func de_render as procedure with args struct de *desktop
$define %func main as start with args void

*/

/* !SPACE!

$space %internal de_child_collect
$space %internal de_child_close_all
$space %internal de_menu_scroll
$space %internal de_menu_hit
$space %internal de_panel_hit
$space %internal de_panel_touch
$space %internal de_set_menu
$space %internal de_cleanup
$space %internal de_present
$space %internal de_panel_control_rect
$space %internal de_child_upcall
$space %internal de_child_watch
$space %internal de_launch_program
$space %internal de_launch_path
$space %internal de_launch_terminal
$space %internal de_style
$space %internal de_menu_label
$space %internal de_menu_metrics
$space %internal de_menu_layout
$space %internal de_format_clock
$space %internal de_format_stats
$space %internal de_send_input
$space %internal de_resize
$space %internal de_handle_event
$space %internal de_draw_panel
$space %internal de_draw_menu
$space %internal de_poll
$space %internal de_render
$space %export main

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

#include "desktop.h"
#include <desktop_view.h>
#include "tasks.h"

#include <libg.h>
#include <native.h>
#include <sprot/client.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DE_TASKBAR_H DESKTOP_PANEL_H
#define DE_MENU_W 240
#define DE_MENU_ITEM_H 24
#define DE_MENU_PAD 6
#define DE_MENU_ICON_H 18
#define DE_MENU_SEP 9
#define DE_MENU_COMMANDS 4
#define DE_MENU_MIN_ROWS 1
#define DE_MENU_START_H 120
#define DE_MENU_WHEEL_ROWS 3
#define DE_FRAME_MS 16
#define DE_CHILD_CHUNK 8
#define DE_EVENT_BATCH 64
#define DE_COLOR_BORDER 0xff3f3f3fU
#define DE_COLOR_TEXT 0xffffffffU
#define DE_COLOR_MENU 0xff2c2c2cU

struct de_child {
	int handle, pid;
};

static struct de_child *de_children;
static size_t de_child_count, de_child_capacity;
static volatile int de_child_events;

struct de {
	sprot_connection_t *connection;
	sprot_surface_t *panel, *menu;
	libg_context_t *panel_ui, *menu_ui;
	de_desktop_t *desk;
	de_tasks_t *tasks;
	uint64_t last_clock_minute, last_stats_ms, last_frame_ms,
		next_config_ms;
	uint32_t width, height, panel_buttons, menu_buttons;
	int32_t panel_mouse_x, panel_mouse_y, menu_mouse_x, menu_mouse_y;
	int menu_open, panel_dirty, menu_dirty, menu_activate;
	int menu_height, menu_rows, menu_scroll, menu_hover;
	int panel_hover, panel_full;
	char clock_text[8], stats_text[40];
};

enum de_panel_control {
	DE_PANEL_NONE = -1,
	DE_PANEL_MENU = 0,
	DE_PANEL_STATS = 1,
	DE_PANEL_CLOCK = 2,
	DE_PANEL_TASKS = 3
};

static void
de_child_collect(void);
static void
de_child_close_all(void);
static void
de_menu_scroll(struct de *desktop, int delta);
static int
de_menu_hit(struct de *desktop, int32_t x, int32_t y);
static int
de_panel_hit(struct de *desktop, int32_t x, int32_t y);
static void
de_panel_touch(struct de *desktop, int which);

static void
de_set_menu(struct de *desktop, int visible)
{
	if (visible) {
		de_tasks_close_popup(desktop->tasks);
	}
	desktop->menu_open = visible != 0;
	desktop->menu_activate = desktop->menu_open;
	if (!desktop->menu_open) {
		desktop->menu_scroll = 0;
		desktop->menu_hover = -1;
		desktop->menu_buttons = 0;
		libgResetInput(desktop->menu_ui);
	}
	if (desktop->menu != NULL) {
		(void)sprot_set_visible(desktop->menu, desktop->menu_open);
	}
	desktop->menu_dirty = 1;
}

static void
de_cleanup(struct de *desktop)
{
	de_child_close_all();
	if (desktop == NULL) {
		return;
	}
	de_tasks_destroy(desktop->tasks);
	de_desktop_destroy(desktop->desk);
	libgDestroy(desktop->menu_ui);
	libgDestroy(desktop->panel_ui);
	sprot_destroy_surface(desktop->menu);
	sprot_destroy_surface(desktop->panel);
	if (desktop->connection != NULL) {
		sprot_disconnect(desktop->connection);
	}
}

static int
de_present(void *userdata, const struct srapi_region *region)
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

static int
de_panel_control_rect(struct de *desktop, int which, libg_rect_t *out)
{
	return (desktopPanelRect(desktop->width, which, out));
}

static void
de_panel_touch(struct de *desktop, int which)
{
	libg_rect_t rect;

	if (desktop->panel_ui == NULL || which == DE_PANEL_NONE) {
		return;
	}
	if (de_panel_control_rect(desktop, which, &rect)) {
		libgInvalidateRect(desktop->panel_ui, rect);
	} else {
		desktop->panel_full = 1;
	}
	desktop->panel_dirty = 1;
}

static int
de_panel_hit(struct de *desktop, int32_t x, int32_t y)
{
	libg_rect_t rect;

	if (de_panel_control_rect(desktop, DE_PANEL_MENU, &rect) &&
		libgRectContains(rect, x, y)) {
		return (DE_PANEL_MENU);
	}
	if (de_panel_control_rect(desktop, DE_PANEL_TASKS, &rect) &&
		libgRectContains(rect, x, y)) {
		return (DE_PANEL_TASKS);
	}
	return (DE_PANEL_NONE);
}

static void
de_child_upcall(uint64_t entity_id, uint64_t pid, int code)
{
	(void)entity_id;
	(void)pid;
	(void)code;
	de_child_events = 1;
	apcReturn();
}

static int
de_child_watch(int pid)
{
	struct de_child *grown, *child;
	size_t capacity;
	int handle;

	handle = procOpen((uint32_t)pid);
	if (handle < 0) {
		return (-1);
	}
	if (procNotify(handle, PROC_NOTIFY_APC) < 0) {
		(void)procClose(handle);
		return (-1);
	}
	if (de_child_count == de_child_capacity) {
		capacity = de_child_capacity == 0 ? DE_CHILD_CHUNK
						  : de_child_capacity * 2;
		grown = realloc(de_children, capacity * sizeof(*grown));
		if (grown == NULL) {
			(void)procClose(handle);
			return (-1);
		}
		de_children = grown;
		de_child_capacity = capacity;
	}
	child = &de_children[de_child_count++];
	child->handle = handle;
	child->pid = pid;

	de_child_events = 1;
	de_child_collect();
	return (0);
}

static void
de_child_collect(void)
{
	struct de_child *child;
	int code, pid, i;

	if (!de_child_events) {
		return;
	}
	de_child_events = 0;

	for (i = (int)de_child_count - 1; i >= 0; i--) {
		child = &de_children[i];
		code = 0;
		if (procExitCode(child->handle, &code) != 1) {
			continue;
		}
		pid = child->pid;
		(void)procClose(child->handle);
		de_children[i] = de_children[de_child_count - 1];
		de_child_count--;
		fprintf(stderr, "de: terminal pid %d exited with %d\n", pid,
			code);
	}
}

static void
de_child_close_all(void)
{
	int i, count;

	count = (int)de_child_count;
	for (i = 0; i < count; i++) {
		(void)procClose(de_children[i].handle);
	}
	free(de_children);
	de_children = NULL;
	de_child_count = 0;
	de_child_capacity = 0;
	de_child_events = 0;
}

static void
de_launch_program(const desktop_record_t *record)
{
	int pid;

	if (record == NULL || record->path[0] == '\0') {
		return;
	}
	pid = desktopRecordLaunch(record, NULL);
	if (pid < 0) {
		fprintf(stderr, "de: cannot launch %s: %s\n", record->path,
			strerror(errno));
		return;
	}
	if (de_child_watch(pid) != 0) {
		fprintf(stderr, "de: pid %d (%s) is not watched: %s\n", pid,
			record->path, strerror(errno));
	}
}

static void
de_launch_path(const char *path, const char *name)
{
	desktop_record_t record;

	memset(&record, 0, sizeof(record));
	snprintf(record.path, sizeof(record.path), "%s", path);
	snprintf(record.name, sizeof(record.name), "%s", name);
	record.enabled = 1;
	record.abi = API_PROC_SPAWN_ABI_NATIVE;
	de_launch_program(&record);
}

static void
de_launch_terminal(void)
{
	de_launch_path("/usr/bin/term", "term");
}

static void
de_style(libg_style_t *style)
{
	desktopPanelStyle(style);
}

static void
de_menu_label(libg_context_t *ctx, char *out, size_t cap, const char *text,
	int32_t max_w)
{
	size_t n;
	int32_t w, h;

	if (out == NULL || cap == 0) {
		return;
	}
	out[0] = '\0';
	if (ctx == NULL || text == NULL) {
		return;
	}
	n = strlen(text);
	if (n > cap - 1) {
		n = cap - 1;
	}
	memcpy(out, text, n);
	out[n] = '\0';
	while (n > 1) {
		libgMeasureText(ctx, out, libgFontSize(ctx), &w, &h);
		if (w <= max_w) {
			break;
		}
		n--;
		out[n] = '\0';
	}
}

static void
de_menu_metrics(struct de *desktop, int *height, int *rows)
{
	int programs, visible, fixed, avail, max_rows;

	programs = de_desktop_programs(desktop->desk);
	if (programs <= 0) {
		programs = 1; /* the pinned Terminal fallback */
	}
	fixed = DE_MENU_COMMANDS;
	if ((int)desktop->height > DE_TASKBAR_H + 24) {
		avail = (int)desktop->height - DE_TASKBAR_H - 24;
	} else {
		avail = DE_MENU_ITEM_H;
	}
	max_rows = (avail - 2 * DE_MENU_PAD - fixed * DE_MENU_ITEM_H -
			   DE_MENU_SEP) /
		   DE_MENU_ITEM_H;
	if (max_rows < DE_MENU_MIN_ROWS) {
		max_rows = DE_MENU_MIN_ROWS;
	}
	visible = programs < max_rows ? programs : max_rows;
	*rows = visible;
	*height = 2 * DE_MENU_PAD + visible * DE_MENU_ITEM_H + DE_MENU_SEP +
		  fixed * DE_MENU_ITEM_H;
}

static int
de_menu_layout(struct de *desktop)
{
	int height, rows;

	if (desktop->menu == NULL || desktop->menu_ui == NULL) {
		return (-1);
	}
	de_menu_metrics(desktop, &height, &rows);
	if (desktop->menu_height == height && desktop->menu_ui != NULL) {
		desktop->menu_rows = rows;
		return (0);
	}
	if (sprot_resize_surface(desktop->menu, DE_MENU_W, (uint32_t)height) !=
		0) {
		return (-1);
	}
	if (libgResizeTarget(desktop->menu_ui,
		    sprot_surface_pixels(desktop->menu),
		    sprot_surface_width(desktop->menu),
		    sprot_surface_height(desktop->menu),
		    sprot_surface_stride(desktop->menu)) != LIBG_OK) {
		return (-1);
	}
	desktop->menu_rows = rows;
	desktop->menu_height = (int)sprot_surface_height(desktop->menu);
	desktop->menu_hover = -1;
	libgMousePosition(desktop->menu_ui, &desktop->menu_mouse_x,
		&desktop->menu_mouse_y, &desktop->menu_buttons);
	(void)sprot_set_role(desktop->menu, SPROT_SURFACE_ROLE_POPUP,
		sprot_surface_id(desktop->panel), 4,
		-(int32_t)(desktop->menu_height + 12));
	return (0);
}

static void
de_menu_scroll(struct de *desktop, int delta)
{
	int programs, limit;

	programs = de_desktop_programs(desktop->desk);
	limit = programs - desktop->menu_rows;
	if (limit < 0) {
		limit = 0;
	}
	desktop->menu_scroll += delta;
	if (desktop->menu_scroll > limit) {
		desktop->menu_scroll = limit;
	}
	if (desktop->menu_scroll < 0) {
		desktop->menu_scroll = 0;
	}
	desktop->menu_dirty = 1;
}

static int
de_menu_hit(struct de *desktop, int32_t x, int32_t y)
{
	int32_t row_y;
	int row;

	if (desktop->menu_rows <= 0 || x < DE_MENU_PAD ||
		x >= DE_MENU_W - DE_MENU_PAD) {
		return (-1);
	}
	row_y = y - DE_MENU_PAD;
	if (row_y >= 0 && row_y < desktop->menu_rows * DE_MENU_ITEM_H) {
		row = row_y / DE_MENU_ITEM_H;
		if (row_y - row * DE_MENU_ITEM_H < DE_MENU_ITEM_H - 2) {
			return (row);
		}
		return (-1);
	}
	row_y -= desktop->menu_rows * DE_MENU_ITEM_H;
	row_y -= DE_MENU_SEP;
	if (row_y >= 0 && row_y < DE_MENU_COMMANDS * DE_MENU_ITEM_H) {
		row = row_y / DE_MENU_ITEM_H;
		if (row_y - row * DE_MENU_ITEM_H < DE_MENU_ITEM_H - 2) {
			return (desktop->menu_rows + row);
		}
		return (-1);
	}
	return (-1);
}

static void
de_format_clock(struct de *desktop, const struct api_timeinfo *timeinfo)
{
	uint64_t minute, seconds;

	minute = timeinfo->local_sec / 60;
	if (minute == desktop->last_clock_minute &&
		desktop->clock_text[0] != '\0') {
		return;
	}
	desktop->last_clock_minute = minute;
	seconds = timeinfo->local_sec % 86400;
	(void)snprintf(desktop->clock_text, sizeof(desktop->clock_text),
		"%02llu:%02llu", (unsigned long long)(seconds / 3600),
		(unsigned long long)((seconds / 60) % 60));
	de_panel_touch(desktop, DE_PANEL_CLOCK);
}

static void
de_format_stats(struct de *desktop, uint64_t now_ms)
{
	struct api_cpuinfo cpu;
	struct api_meminfo memory;
	char text[40];
	uint64_t used, percent;

	if (desktop->last_stats_ms != 0 &&
		now_ms - desktop->last_stats_ms < 500) {
		return;
	}
	desktop->last_stats_ms = now_ms;
	memset(&cpu, 0, sizeof(cpu));
	memset(&memory, 0, sizeof(memory));
	if (sysCpuInfo(&cpu) != 0 || sysMemInfo(&memory) != 0 ||
		memory.ram_total_kb == 0) {
		(void)snprintf(text, sizeof(text), "CPU -- RAM --");
	} else {
		used = memory.ram_total_kb -
		       (memory.ram_free_kb > memory.ram_total_kb
				       ? memory.ram_total_kb
				       : memory.ram_free_kb);
		percent = (used * 100 + memory.ram_total_kb / 2) /
			  memory.ram_total_kb;
		(void)snprintf(text, sizeof(text), "CPU %u RAM %llu%%",
			cpu.cpu_count, (unsigned long long)percent);
	}
	if (strcmp(text, desktop->stats_text) == 0) {
		return;
	}
	memcpy(desktop->stats_text, text, sizeof(text));
	de_panel_touch(desktop, DE_PANEL_STATS);
}

static int
de_send_input(struct de *desktop, const sprot_event_t *event)
{
	struct srapi_input_event input;
	libg_context_t *context;
	int32_t *mouse_x, *mouse_y;
	uint32_t *buttons;
	int is_menu, hit;

	if (desktop->desk != NULL &&
		event->object_id ==
			sprot_surface_id(de_desktop_surface(desktop->desk))) {
		if (event->kind == SPROT_EVENT_POINTER_BUTTON &&
			event->u.pointer_button.state ==
				SPROT_BUTTON_STATE_PRESSED) {
			de_set_menu(desktop, 0);
		}
		return (de_desktop_handle_event(desktop->desk, event));
	}
	is_menu = event->object_id == sprot_surface_id(desktop->menu);
	if (!is_menu && event->object_id != sprot_surface_id(desktop->panel)) {
		return (0);
	}
	if (is_menu) {
		context = desktop->menu_ui;
		mouse_x = &desktop->menu_mouse_x;
		mouse_y = &desktop->menu_mouse_y;
		buttons = &desktop->menu_buttons;
	} else {
		context = desktop->panel_ui;
		mouse_x = &desktop->panel_mouse_x;
		mouse_y = &desktop->panel_mouse_y;
		buttons = &desktop->panel_buttons;
		de_tasks_panel_event(desktop->tasks, event);
	}
	memset(&input, 0, sizeof(input));
	input.type = SRAPI_INPUT_MOUSE;
	input.flags = SRAPI_MOUSE_ABSOLUTE;
	switch (event->kind) {
	case SPROT_EVENT_POINTER_MOTION:
	case SPROT_EVENT_POINTER_ENTER:
		*mouse_x = event->u.pointer_motion.x;
		*mouse_y = event->u.pointer_motion.y;
		input.flags |= SRAPI_MOUSE_MOVE;
		hit = is_menu ? de_menu_hit(desktop, *mouse_x, *mouse_y)
			      : de_panel_hit(desktop, *mouse_x, *mouse_y);
		if (is_menu && hit != desktop->menu_hover) {
			desktop->menu_hover = hit;
			desktop->menu_dirty = 1;
		} else if (!is_menu && hit != desktop->panel_hover) {
			de_panel_touch(desktop, desktop->panel_hover);
			de_panel_touch(desktop, hit);
			desktop->panel_hover = hit;
		}
		break;
	case SPROT_EVENT_POINTER_LEAVE:
		libgResetInput(context);
		*buttons = 0;
		*mouse_x = *mouse_y = -1;
		input.flags |= SRAPI_MOUSE_MOVE | SRAPI_MOUSE_BUTTON;
		if (is_menu) {
			desktop->menu_hover = -1;
			desktop->menu_dirty = 1;
		} else {
			de_panel_touch(desktop, desktop->panel_hover);
			desktop->panel_hover = DE_PANEL_NONE;
		}
		break;
	case SPROT_EVENT_POINTER_BUTTON:
		if (event->u.pointer_button.state ==
			SPROT_BUTTON_STATE_PRESSED) {
			*buttons |= event->u.pointer_button.button;
		} else {
			*buttons &= ~event->u.pointer_button.button;
		}
		input.flags |= SRAPI_MOUSE_BUTTON;
		if (is_menu) {
			desktop->menu_dirty = 1;
		} else {
			de_panel_touch(desktop,
				de_panel_hit(desktop, *mouse_x, *mouse_y));
		}
		break;
	case SPROT_EVENT_POINTER_AXIS:
		if (is_menu && event->u.pointer_axis.dy != 0) {
			de_menu_scroll(desktop, event->u.pointer_axis.dy > 0
							? -DE_MENU_WHEEL_ROWS
							: DE_MENU_WHEEL_ROWS);
		}
		return (1);
	case SPROT_EVENT_TEXT:
		(void)libgHandleText(context, event->u.text.utf8,
			event->u.text.length);
		return (1);
	case SPROT_EVENT_KEY:
		input.type = SRAPI_INPUT_KEYBOARD;
		input.flags = event->u.key.state == SPROT_KEY_STATE_PRESSED
				      ? SRAPI_KEY_PRESS
				      : SRAPI_KEY_RELEASE;
		input.key = event->u.key.scancode;
		input.mods = event->u.key.modifiers;
		if (is_menu) {
			desktop->menu_dirty = 1;
		}
		break;
	default:
		return (0);
	}
	input.x = *mouse_x;
	input.y = *mouse_y;
	input.buttons = *buttons;
	(void)libgHandleInput(context, &input);
	return (1);
}

static void
de_resize(struct de *desktop, uint32_t width, uint32_t height)
{
	if (width == 0 || height <= DE_TASKBAR_H ||
		(width == desktop->width && height == desktop->height)) {
		return;
	}
	if (sprot_resize_surface(desktop->panel, width, DE_TASKBAR_H) != 0 ||
		libgResizeTarget(desktop->panel_ui,
			sprot_surface_pixels(desktop->panel), width,
			DE_TASKBAR_H,
			sprot_surface_stride(desktop->panel)) != LIBG_OK) {
		return;
	}
	desktop->width = width;
	desktop->height = height;
	(void)sprot_set_role(desktop->panel, SPROT_SURFACE_ROLE_PANEL, 0, 0,
		(int32_t)height - DE_TASKBAR_H);
	de_set_menu(desktop, 0);
	de_tasks_resize(desktop->tasks, width, height);
	(void)de_desktop_resize(desktop->desk, width, height - DE_TASKBAR_H);
	desktop->menu_height = 0;
	desktop->panel_full = desktop->panel_dirty = 1;
}

static int
de_handle_event(struct de *desktop, const sprot_event_t *event)
{
	int pending;

	if (de_tasks_event(desktop->tasks, event)) {
		return (1);
	}
	pending = 0;
	if (event->kind == SPROT_EVENT_SHELL_WORKAREA) {
		de_resize(desktop, event->u.shell_workarea.width,
			event->u.shell_workarea.height + DE_TASKBAR_H);
		return (1);
	}
	if (event->kind == SPROT_EVENT_POINTER_MOTION ||
		event->kind == SPROT_EVENT_POINTER_ENTER ||
		event->kind == SPROT_EVENT_POINTER_LEAVE ||
		event->kind == SPROT_EVENT_POINTER_BUTTON ||
		event->kind == SPROT_EVENT_POINTER_AXIS ||
		event->kind == SPROT_EVENT_KEY ||
		event->kind == SPROT_EVENT_TEXT) {
		pending = de_send_input(desktop, event);
		if (event->kind == SPROT_EVENT_KEY &&
			event->u.key.state == SPROT_KEY_STATE_PRESSED &&
			(event->u.key.scancode == SRAPI_KEY_LSUPER ||
				event->u.key.scancode == SRAPI_KEY_RSUPER)) {
			de_set_menu(desktop, !desktop->menu_open);
		}
	} else if (event->kind == SPROT_EVENT_SURFACE_CLOSE &&
		   event->object_id == sprot_surface_id(desktop->menu)) {
		de_set_menu(desktop, 0);
	}
	return (pending);
}

static void
de_draw_panel(struct de *desktop)
{
	libg_rect_t rect;
	uint32_t state;

	if (desktop->panel_full) {
		desktop->panel_full = 0;
		libgInvalidateAll(desktop->panel_ui);
	}
	libgSetClip(desktop->panel_ui, libgInvalidRect(desktop->panel_ui));
	desktopPanelBackground(desktop->panel_ui,
		(libg_rect_t){0, 0, (int32_t)desktop->width, DE_TASKBAR_H});
	(void)de_panel_control_rect(desktop, DE_PANEL_MENU, &rect);
	state = libgButton(desktop->panel_ui, 1, rect, "MENU");
	if (state & LIBG_WIDGET_CLICKED) {
		de_set_menu(desktop, !desktop->menu_open);
	}
	if (de_panel_control_rect(desktop, DE_PANEL_TASKS, &rect) &&
		libgNeedsPaint(desktop->panel_ui, rect)) {
		libgSetClip(desktop->panel_ui, rect);
		de_tasks_draw_bar(desktop->tasks, desktop->panel_ui, rect);
		libgClearClip(desktop->panel_ui);
	}
	libgSetClip(desktop->panel_ui, libgInvalidRect(desktop->panel_ui));
	desktopPanelLabels(desktop->panel_ui,
		(libg_rect_t){0, 0, (int32_t)desktop->width, DE_TASKBAR_H},
		desktop->width, desktop->clock_text, desktop->stats_text);
	libgClearClip(desktop->panel_ui);
	if (libgPresent(desktop->panel_ui) != LIBG_OK) {
		desktop->panel_full = desktop->panel_dirty = 1;
	}
}

static void
de_draw_menu(struct de *desktop)
{
	char label[48];
	static const uint32_t actions[DE_MENU_COMMANDS] = {0,
		SPROT_SHELL_ACTION_TILE, SPROT_SHELL_ACTION_CASCADE,
		SPROT_SHELL_ACTION_MINIMIZE_ALL};
	static const char *commands[DE_MENU_COMMANDS] = {"Settings",
		"Tile windows", "Cascade", "Minimize all"};
	libg_rect_t rect, icon_rect, text_rect;
	const char *name;
	uint32_t state;
	int32_t y;
	int programs, i, program;

	if (!desktop->menu_open) {
		return;
	}
	if (de_menu_layout(desktop) != 0) {
		return;
	}
	programs = de_desktop_programs(desktop->desk);
	rect.x = 0;
	rect.y = 0;
	rect.width = DE_MENU_W;
	rect.height = desktop->menu_height;
	libgFillRoundRect(desktop->menu_ui, rect, 8, DE_COLOR_MENU);
	libgStrokeRoundRect(desktop->menu_ui, rect, 8, DE_COLOR_BORDER);

	y = DE_MENU_PAD;
	for (i = 0; i < desktop->menu_rows; i++) {
		rect.x = DE_MENU_PAD;
		rect.y = y;
		rect.width = DE_MENU_W - 2 * DE_MENU_PAD;
		rect.height = DE_MENU_ITEM_H - 2;
		state = libgButton(desktop->menu_ui, 200 + (uint32_t)i, rect,
			"");
		program = desktop->menu_scroll + i;
		if (programs <= 0) {
			text_rect.x = rect.x + DE_MENU_PAD;
			text_rect.y = rect.y;
			text_rect.width = rect.width - DE_MENU_PAD;
			text_rect.height = rect.height;
			libgTextInRect(desktop->menu_ui, text_rect, "Terminal",
				DE_COLOR_TEXT, 0);
			if ((state & LIBG_WIDGET_CLICKED) != 0) {
				de_launch_terminal();
				de_set_menu(desktop, 0);
			}
		} else if (program < programs) {
			icon_rect.x = rect.x + DE_MENU_PAD;
			icon_rect.y =
				rect.y + (rect.height - DE_MENU_ICON_H) / 2;
			icon_rect.width = DE_MENU_ICON_H;
			icon_rect.height = DE_MENU_ICON_H;
			de_desktop_program_icon(desktop->desk, program,
				desktop->menu_ui, icon_rect);
			text_rect.x =
				icon_rect.x + DE_MENU_ICON_H + DE_MENU_PAD;
			text_rect.y = rect.y;
			text_rect.width = rect.x + rect.width - text_rect.x;
			text_rect.height = rect.height;
			name = de_desktop_program_name(desktop->desk, program);
			de_menu_label(desktop->menu_ui, label, sizeof(label),
				name, text_rect.width);
			libgTextInRect(desktop->menu_ui, text_rect, label,
				DE_COLOR_TEXT, 0);
			if ((state & LIBG_WIDGET_CLICKED) != 0) {
				de_launch_program(de_desktop_program(
					desktop->desk, program));
				de_set_menu(desktop, 0);
			}
		}
		y += DE_MENU_ITEM_H;
	}

	y += DE_MENU_SEP;
	for (i = 0; i < DE_MENU_COMMANDS; i++) {
		rect.x = DE_MENU_PAD;
		rect.y = y;
		rect.width = DE_MENU_W - 2 * DE_MENU_PAD;
		rect.height = DE_MENU_ITEM_H - 2;
		state = libgButton(desktop->menu_ui, 300 + (uint32_t)i, rect,
			commands[i]);
		if ((state & LIBG_WIDGET_CLICKED) != 0) {
			if (i == 0) {
				de_launch_path("/usr/bin/settings", "Settings");
			} else {
				(void)sprot_shell_action(desktop->connection,
					actions[i], 0);
			}
			de_set_menu(desktop, 0);
		}
		y += DE_MENU_ITEM_H;
	}

	if (libgPresent(desktop->menu_ui) != LIBG_OK) {
		desktop->menu_dirty = 1;
	} else if (desktop->menu_activate) {
		desktop->menu_activate = 0;
		(void)sprot_activate_surface(desktop->menu);
	}
}

static void
de_poll(struct de *desktop, const struct api_timeinfo *timeinfo, uint64_t now)
{
	de_format_clock(desktop, timeinfo);
	de_format_stats(desktop, now);
	de_tasks_poll(desktop->tasks, now);
	if (now >= desktop->next_config_ms) {
		if (de_desktop_refresh(desktop->desk) > 0) {
			desktop->menu_dirty = 1;
			de_menu_scroll(desktop, 0);
			de_panel_touch(desktop, DE_PANEL_TASKS);
		}
		desktop->next_config_ms = now + 500;
	}
}

static void
de_render(struct de *desktop)
{
	libg_rect_t rect;
	int panel, menu;

	if (de_tasks_take_bar_dirty(desktop->tasks) &&
		de_panel_control_rect(desktop, DE_PANEL_TASKS, &rect)) {
		libgInvalidateRect(desktop->panel_ui, rect);
		desktop->panel_dirty = 1;
	}
	panel = desktop->panel_dirty;
	menu = desktop->menu_dirty;
	desktop->panel_dirty = desktop->menu_dirty = 0;
	if (de_desktop_dirty(desktop->desk)) {
		de_desktop_render(desktop->desk);
	}
	if (panel) {
		de_draw_panel(desktop);
	}
	if (menu) {
		de_draw_menu(desktop);
	}
	de_tasks_render(desktop->tasks);
}

int
main(void)
{
	desktop_record_t launch;
	struct de desktop;
	struct api_timeinfo timeinfo;
	libg_style_t style;
	sprot_event_t event;
	uint64_t now;
	int ret, i, input_pending, disconnected;

	memset(&desktop, 0, sizeof(desktop));
	desktop.menu_hover = desktop.panel_hover = -1;
	desktop.panel_mouse_x = desktop.panel_mouse_y = -1;
	desktop.menu_mouse_x = desktop.menu_mouse_y = -1;
	if (procUpcall(de_child_upcall, 1) < 0) {
		fprintf(stderr, "de: cannot register exit upcall: %s\n",
			strerror(errno));
		return (1);
	}
	desktop.connection = sprot_connect(SPROT_DEFAULT_SERVICE);
	if (desktop.connection == NULL) {
		fputs("de: cannot connect to swm\n", stderr);
		return (1);
	}
	desktop.width = sprot_display_width(desktop.connection);
	desktop.height = sprot_display_height(desktop.connection);
	if (desktop.height <= DE_TASKBAR_H) {
		de_cleanup(&desktop);
		return (1);
	}
	desktop.panel = sprot_create_surface(desktop.connection, desktop.width,
		DE_TASKBAR_H);
	desktop.menu = sprot_create_surface(desktop.connection, DE_MENU_W,
		DE_MENU_START_H);
	if (desktop.panel == NULL || desktop.menu == NULL ||
		sprot_set_role(desktop.panel, SPROT_SURFACE_ROLE_PANEL, 0, 0,
			(int32_t)desktop.height - DE_TASKBAR_H) != 0 ||
		sprot_set_role(desktop.menu, SPROT_SURFACE_ROLE_POPUP,
			sprot_surface_id(desktop.panel), 4,
			-(DE_MENU_START_H + 12)) != 0 ||
		sprot_set_visible(desktop.menu, 0) != 0 ||
		sprot_shell_subscribe(desktop.connection) != 0) {
		fputs("de: shell registration failed\n", stderr);
		de_cleanup(&desktop);
		return (1);
	}
	de_style(&style);
	if (libgCreateForTarget(sprot_surface_pixels(desktop.panel),
		    desktop.width, DE_TASKBAR_H,
		    sprot_surface_stride(desktop.panel), de_present,
		    desktop.panel, &style, &desktop.panel_ui) != LIBG_OK ||
		libgCreateForTarget(sprot_surface_pixels(desktop.menu),
			DE_MENU_W, DE_MENU_START_H,
			sprot_surface_stride(desktop.menu), de_present,
			desktop.menu, &style, &desktop.menu_ui) != LIBG_OK) {
		fputs("de: LibG initialization failed\n", stderr);
		de_cleanup(&desktop);
		return (1);
	}
	desktop.desk = de_desktop_create(desktop.connection, desktop.width,
		desktop.height - DE_TASKBAR_H);
	if (desktop.desk != NULL) {
		desktop.tasks =
			de_tasks_create(desktop.connection, desktop.panel,
				desktop.desk, desktop.width, desktop.height);
	}
	if (desktop.desk == NULL || desktop.tasks == NULL) {
		fputs("de: desktop initialization failed\n", stderr);
		de_cleanup(&desktop);
		return (1);
	}
	desktop.panel_dirty = desktop.panel_full = 1;
	disconnected = 0;
	while (!disconnected) {
		input_pending = 0;
		de_child_collect();
		ret = 0;
		for (i = 0; i < DE_EVENT_BATCH; i++) {
			ret = sprot_poll_event(desktop.connection, &event,
				i == 0 ? DE_FRAME_MS : 0);
			if (ret <= 0) {
				break;
			}
			if (event.kind == SPROT_EVENT_DISCONNECT) {
				disconnected = 1;
				break;
			}
			input_pending |= de_handle_event(&desktop, &event);
		}
		if (ret < 0 && errno != EAGAIN && errno != EINTR) {
			break;
		}
		if (disconnected) {
			break;
		}
		if (de_desktop_take_launch(desktop.desk, &launch)) {
			de_launch_program(&launch);
		}
		memset(&timeinfo, 0, sizeof(timeinfo));
		if (sysTimeInfo(&timeinfo) == 0) {
			now = timeinfo.uptime_sec * 1000 +
			      timeinfo.uptime_nsec / 1000000;
			de_poll(&desktop, &timeinfo, now);
		} else {
			now = desktop.last_frame_ms;
		}
		if (!input_pending && !desktop.panel_dirty &&
			!desktop.menu_dirty && !de_tasks_dirty(desktop.tasks) &&
			!de_desktop_dirty(desktop.desk)) {
			continue;
		}
		desktop.last_frame_ms = now;
		de_render(&desktop);
	}
	de_cleanup(&desktop);
	return (0);
}
