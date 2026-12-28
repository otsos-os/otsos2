/* !DEFINES!

$define %type kernel_gui_state as caller owned kernel presentation state
$define %type rapi_event_t as normalized GUI input
$define %type rapi_action_t as widget action and identity

$define %func gui_cursor_glyph as function with args void *cookie, u32
	codepoint, rapi_glyph_t *view
$define %func gui_request_begin as function with args io_request_t *request, int
	*owned
$define %func gui_request_end as procedure with args io_request_t *request, int
	owned
$define %func gui_operation_check as function with args io_request_t *request
$define %func gui_request_check as function with args void
$define %func gui_wait as function with args void
$define %func gui_copy_label as procedure with args char *dst, u32 size, const
	char *src
$define %func gui_node as procedure with args u32 index, u32 kind, u32 parent,
	const char *text
$define %func gui_init as procedure with args void
$define %func gui_build as procedure with args void
$define %func gui_layout as function with args void
$define %func gui_open as function with args void
$define %func gui_collect_log as procedure with args void
$define %func gui_pointer as procedure with args const struct api_input_event
	*event
$define %func gui_key as function with args u32 key
$define %func gui_dispatch as procedure with args const struct api_input_event
	*native, rapi_action_t *action
$define %func gui_events as procedure with args rapi_action_t *action
$define %func gui_draw_cursor as procedure with args void
$define %func gui_render as function with args void
$define %func gui_read_field as function with args char *buf, u32 size, const
	char *label, u32 mode, int required
$define %func kernel_gui_status as function with args const char *title, const
	char *message
$define %func kernel_gui_read_password as function with args char *buf, u32
	size, const char *label
$define %func kernel_gui_read_password_required as function with args char *buf,
	u32 size, const char *label
$define %func kernel_gui_read_command as function with args char *buf, u32 size,
	const char *label
$define %func kernel_gui_read_text as function with args char *buf, u32 size,
	const char *label
$define %func kernel_gui_debug_begin as function with args const char *title
$define %func kernel_gui_debug_append as procedure with args const char *bytes,
	u32 length
$define %func kernel_gui_debug_clear as procedure with args void
$define %func kernel_gui_poll as function with args void
$define %func kernel_gui_release as function with args void
$define %func kernel_gui_retry as function with args const char *title, const
	char *message
$define %func gui_runtime_worker as procedure with args void
$define %func kernel_gui_request_debug as procedure with args void
$define %func kernel_gui_runtime_start as procedure with args void

*/

/* !SPACE!

$space %internal gui_cursor_glyph
$space %internal gui_request_begin
$space %internal gui_request_end
$space %internal gui_operation_check
$space %internal gui_request_check
$space %internal gui_wait
$space %internal gui_copy_label
$space %internal gui_node
$space %internal gui_init
$space %internal gui_build
$space %internal gui_layout
$space %internal gui_open
$space %internal gui_collect_log
$space %internal gui_pointer
$space %internal gui_key
$space %internal gui_dispatch
$space %internal gui_events
$space %internal gui_draw_cursor
$space %internal gui_render
$space %internal gui_read_field
$space %export kernel_gui_status
$space %export kernel_gui_read_password
$space %export kernel_gui_read_password_required
$space %export kernel_gui_read_command
$space %export kernel_gui_read_text
$space %export kernel_gui_debug_begin
$space %export kernel_gui_debug_append
$space %export kernel_gui_debug_clear
$space %export kernel_gui_poll
$space %export kernel_gui_release
$space %export kernel_gui_retry
$space %internal gui_runtime_worker
$space %export kernel_gui_request_debug
$space %export kernel_gui_runtime_start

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

#include <kernel/api/errno.h>
#include <kernel/apc.h>
#include <kernel/crypto/crypto.h>
#include <kernel/drivers/input/input.h>
#include <kernel/drivers/keyboard/keyboard.h>
#include <kernel/workers/taskqueue.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/drivers/timer.h>
#include <kernel/event/event.h>
#include <drm/rapi/kernel_ui.h>
#include <kernel/io/io.h>
#include <kernel/kshell/kshell.h>
#include <kernel/process.h>
#include <kernel/scheduler/scheduler.h>
#include <drm/rapi/rapi.h>
#include <kernel/sync/sync.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

#define GUI_LOG_SIZE 32768U
#define GUI_FIELD_SIZE 1024U
#define GUI_MAX_NODES 32U
#define GUI_MODE_STATUS 0U
#define GUI_MODE_PASSWORD 1U
#define GUI_MODE_TEXT 2U
#define GUI_MODE_COMMAND 3U
#define GUI_MODE_RETRY 4U
#define GUI_SUBMIT_ID 1U
#define GUI_CANCEL_ID 2U

static const u8 gui_cursor_bitmap[32] = {0x80, 0x00, 0xC0, 0x00, 0xE0, 0x00,
	0xF0, 0x00, 0xF8, 0x00, 0xFC, 0x00, 0xFE, 0x00, 0xFF, 0x00, 0xFF, 0x80,
	0xFF, 0xC0, 0xFE, 0x00, 0xCC, 0x00, 0x86, 0x00, 0x06, 0x00, 0x03, 0x00,
	0x03, 0x00};

static int
gui_cursor_glyph(void *cookie, u32 codepoint, rapi_glyph_t *view)
{
	(void)cookie;
	(void)codepoint;
	view->bitmap = gui_cursor_bitmap;
	view->size = sizeof(gui_cursor_bitmap);
	view->width = 12;
	view->height = 16;
	view->stride = 2;
	return (RAPI_OK);
}

static const rapi_font_t gui_cursor_font = {
	.glyph = gui_cursor_glyph, .width = 12, .height = 16};

struct kernel_gui_state {
	rapi_node_t nodes[GUI_MAX_NODES];
	rapi_display_t display;
	rapi_canvas_t canvas;
	rapi_ui_t ui;
	rapi_edit_t edit;
	rapi_log_view_t log, history;
	io_request_t *request;
	char log_bytes[GUI_LOG_SIZE];
	char history_bytes[GUI_LOG_SIZE];
	char field_bytes[GUI_FIELD_SIZE];
	char title[96], message[256], label[96];
	u64 input_cursor, log_cursor;
	u32 mode, count, required;
	u32 edit_node, buttons, modifiers;
	s32 x, y;
	int initialized, opened, capture;
};

static struct kernel_gui_state gui;
#ifdef CONFIG_KSHELL
static spin_t gui_work_lock = SPIN_INITIALIZER("gui_work", LO_BIO);
static u32 gui_work_requested, gui_runtime_started;
#endif

static int
gui_operation_check(io_request_t *request)
{
	registers_t frame;
	thread_t *thread;
	int result;

	if (request == NULL) {
		return (0);
	}
	thread = request->thread;
	for (;;) {
		result = io_request_check(request);
		if (result != -API_ERR_INTR || thread == NULL ||
			thread != thread_current() || !apc_pending(thread, 0)) {
			return (result);
		}
		memset(&frame, 0, sizeof(frame));
		(void)apc_deliver(thread, &frame, 0);
	}
}

static int
gui_request_begin(io_request_t *request, int *owned)
{
	io_request_t *previous;
	int result;

	*owned = 0;
	previous = __atomic_load_n(&gui.request, __ATOMIC_ACQUIRE);
	if (previous != NULL) {
		if (previous->thread != thread_current()) {
			return (-API_ERR_RETRY);
		}
		return (gui_operation_check(previous));
	}
	result = io_request_init(request, IO_OP_READ, NULL, 0, 0, -1);
	if (result != 0 || request->thread == NULL) {
		return (result);
	}
	result = io_request_begin(request);
	if (result != 0) {
		return (result);
	}
	previous = NULL;
	if (!__atomic_compare_exchange_n(&gui.request, &previous, request, 0,
		    __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
		io_request_end(request);
		return (-API_ERR_RETRY);
	}
	*owned = 1;
	return (0);
}

static void
gui_request_end(io_request_t *request, int owned)
{
	if (!owned) {
		return;
	}
	kernel_gui_release();
	__atomic_store_n(&gui.request, NULL, __ATOMIC_RELEASE);
	io_request_end(request);
	io_thread_finish_retirement();
}

static int
gui_request_check(void)
{
	io_request_t *request;

	request = __atomic_load_n(&gui.request, __ATOMIC_ACQUIRE);
	return (gui_operation_check(request));
}

static int
gui_wait(void)
{
	io_request_t *request;
	u64 original, deadline, ticks;
	int result;

	request = __atomic_load_n(&gui.request, __ATOMIC_ACQUIRE);
	if (request == NULL || request->thread == NULL) {
		scheduler_cpu_idle();
		return (0);
	}
	if (!timer_is_initialized() || timer_get_frequency() == 0) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	ticks = ((u64)timer_get_frequency() * 16 + 999) / 1000;
	if (ticks == 0) {
		ticks = 1;
	}
	deadline = timer_get_ticks();
	deadline = deadline > ~0ULL - ticks ? ~0ULL : deadline + ticks;
	original = request->deadline;
	request->deadline =
		original != 0 && original < deadline ? original : deadline;
	result = input_event_wait_after(gui.input_cursor, gui.capture, request);
	request->deadline = original;
	if (result == -API_ERR_INTR) {
		return (gui_operation_check(request));
	}
	if (result == -API_ERR_TIMED_OUT &&
		(original == 0 || timer_get_ticks() < original)) {
		return (0);
	}
	return (result);
}

static void
gui_copy_label(char *dst, u32 size, const char *src)
{
	u32 length;

	if (size == 0) {
		return;
	}
	length = 0;
	if (src != NULL) {
		while (length + 1 < size && src[length] != '\0') {
			dst[length] = src[length];
			length++;
		}
	}
	dst[length] = '\0';
}

static void
gui_node(u32 index, u32 kind, u32 parent, const char *text)
{
	gui.count = index + 1;
	rapi_node_init(&gui.nodes[index], kind, index, parent);
	gui.nodes[index].text = text;
	gui.nodes[index].text_length = text != NULL ? (u32)strlen(text) : 0;
}

static void
gui_init(void)
{
	if (gui.initialized) {
		return;
	}
	(void)rapi_log_init(&gui.log, gui.log_bytes, sizeof(gui.log_bytes));
	(void)rapi_log_init(&gui.history, gui.history_bytes,
		sizeof(gui.history_bytes));
	gui_copy_label(gui.title, sizeof(gui.title), "OTSOS");
	gui.input_cursor = input_event_next_seq();
	gui.edit_node = RAPI_NONE;
	gui.initialized = 1;
}

static void
gui_build(void)
{
	memset(gui.nodes, 0, sizeof(gui.nodes));
	gui.count = 0;
	gui.edit_node = RAPI_NONE;
	gui_node(0, RAPI_NODE_PANEL, RAPI_NONE, NULL);
	gui.nodes[0].layout.axis = RAPI_LAYOUT_COLUMN;
	gui.nodes[0].layout.align = RAPI_ALIGN_STRETCH;
	gui.nodes[0].layout.padding = 20;
	gui.nodes[0].layout.gap = 12;
	gui_node(1, RAPI_NODE_LABEL, 0, gui.title);
	gui.nodes[1].layout.height = 24;
	gui_node(2, RAPI_NODE_LABEL, 0, gui.message);
	gui.nodes[2].flags |= RAPI_NODE_WRAP;
	gui.nodes[2].layout.height = 48;
	if (gui.mode == GUI_MODE_PASSWORD || gui.mode == GUI_MODE_TEXT) {
		gui.nodes[0].kind = RAPI_NODE_DIALOG;
		gui.nodes[0].layout.padding = 12;
		gui.nodes[0].layout.gap = 8;
		gui_node(3, RAPI_NODE_LABEL, 0, gui.label);
		gui_node(4,
			gui.mode == GUI_MODE_PASSWORD ? RAPI_NODE_PASSWORD
						      : RAPI_NODE_EDIT,
			0, NULL);
		gui.nodes[4].edit = &gui.edit;
		gui.nodes[4].layout.height = 40;
		gui.edit_node = 4;
		gui_node(5, RAPI_NODE_PANEL, 0, NULL);
		gui.nodes[5].layout.axis = RAPI_LAYOUT_ROW;
		gui.nodes[5].layout.padding = 0;
		gui.nodes[5].layout.height = 38;
		gui.nodes[5].layout.gap = 12;
		gui_node(6, RAPI_NODE_BUTTON, 5, "Continue");
		gui.nodes[6].flags |= RAPI_NODE_DEFAULT;
		gui.nodes[6].id = GUI_SUBMIT_ID;
		gui.nodes[6].layout.flex = 1;
		if (!gui.required) {
			gui_node(7, RAPI_NODE_BUTTON, 5, "Cancel");
			gui.nodes[7].flags |= RAPI_NODE_CANCEL;
			gui.nodes[7].id = GUI_CANCEL_ID;
			gui.nodes[7].layout.flex = 1;
		}
	} else if (gui.mode == GUI_MODE_COMMAND) {
		gui_node(3, RAPI_NODE_PANEL, 0, NULL);
		gui.nodes[3].layout.axis = RAPI_LAYOUT_COLUMN;
		gui.nodes[3].layout.padding = 0;
		gui.nodes[3].layout.flex = 1;
		gui.nodes[3].layout.gap = 8;
		gui_node(4, RAPI_NODE_LABEL, 3, "Command output");
		gui_node(5, RAPI_NODE_LOG, 3, NULL);
		gui.nodes[5].log = &gui.history;
		gui.nodes[5].layout.flex = 1;
		gui_node(6, RAPI_NODE_LABEL, 3, "System log");
		gui_node(7, RAPI_NODE_LOG, 3, NULL);
		gui.nodes[7].log = &gui.log;
		gui.nodes[7].layout.flex = 1;
		gui_node(8, RAPI_NODE_LABEL, 0, gui.label);
		gui.nodes[8].layout.height = 16;
		gui_node(9, RAPI_NODE_PANEL, 0, NULL);
		gui.nodes[9].layout.axis = RAPI_LAYOUT_ROW;
		gui.nodes[9].layout.padding = 0;
		gui.nodes[9].layout.height = 40;
		gui.nodes[9].layout.gap = 12;
		gui_node(10, RAPI_NODE_EDIT, 9, NULL);
		gui.nodes[10].edit = &gui.edit;
		gui.edit_node = 10;
		gui_node(11, RAPI_NODE_BUTTON, 9, "Run");
		gui.nodes[11].layout.width = 80;
		gui.nodes[11].flags |= RAPI_NODE_DEFAULT;
		gui.nodes[11].id = GUI_SUBMIT_ID;
		gui_node(12, RAPI_NODE_BUTTON, 9, "Close");
		gui.nodes[12].layout.width = 80;
		gui.nodes[12].flags |= RAPI_NODE_CANCEL;
		gui.nodes[12].id = GUI_CANCEL_ID;
	} else {
		gui_node(3, RAPI_NODE_LABEL, 0, "System log");
		gui_node(4, RAPI_NODE_LOG, 0, NULL);
		gui.nodes[4].log = &gui.log;
		gui.nodes[4].layout.flex = 1;
		if (gui.mode == GUI_MODE_RETRY) {
			gui_node(5, RAPI_NODE_PANEL, 0, NULL);
			gui.nodes[5].layout.axis = RAPI_LAYOUT_ROW;
			gui.nodes[5].layout.padding = 0;
			gui.nodes[5].layout.height = 40;
			gui.nodes[5].layout.gap = 12;
			gui_node(6, RAPI_NODE_BUTTON, 5, "Retry setup");
			gui.nodes[6].flags |= RAPI_NODE_DEFAULT;
			gui.nodes[6].layout.flex = 1;
			gui.nodes[6].id = GUI_SUBMIT_ID;
			gui_node(7, RAPI_NODE_BUTTON, 5, "Diagnostics");
			gui.nodes[7].flags |= RAPI_NODE_CANCEL;
			gui.nodes[7].layout.flex = 1;
			gui.nodes[7].id = GUI_CANCEL_ID;
		}
	}
	(void)rapi_ui_init(&gui.ui, gui.nodes, gui.count, 0, NULL);
	if (gui.edit_node != RAPI_NONE) {
		(void)rapi_ui_focus(&gui.ui, gui.edit_node);
	}
	if (gui.mode == GUI_MODE_PASSWORD || gui.mode == GUI_MODE_TEXT) {
		(void)rapi_ui_modal(&gui.ui, 0);
	}
}

static int
gui_layout(void)
{
	rapi_box_t bounds;
	u32 width, height;

	width = gui.display.surface.width;
	height = gui.display.surface.height;
	bounds.x = 0;
	bounds.y = 0;
	bounds.width = width;
	bounds.height = height;
	if (gui.mode == GUI_MODE_COMMAND) {
		/* Keep the editor and both buttons visible. */
		gui.nodes[3].layout.height = height > 216 ? height - 216 : 1;
		gui.nodes[3].layout.flex = 0;
		gui.nodes[13].layout.width = width > 224 ? width - 224 : 1;
	}
	if (gui.mode == GUI_MODE_PASSWORD || gui.mode == GUI_MODE_TEXT) {
		bounds.width = width < 520 ? width : 520;
		bounds.height = height < 300 ? height : 300;
		bounds.x = (s32)((width - bounds.width) / 2);
		bounds.y = (s32)((height - bounds.height) / 2);
	}
	return (rapi_ui_layout(&gui.ui, bounds));
}

static int
gui_open(void)
{
	int result;

	result = gui_request_check();
	if (result != 0) {
		return (result);
	}
	gui_init();
	if (!gui.opened) {
		result = rapi_display_open(&gui.display);
		if (result < 0) {
			return (-API_ERR_NOT_FOUND);
		}
		gui.opened = 1;
		gui.x = (s32)(gui.display.surface.width / 2);
		gui.y = (s32)(gui.display.surface.height / 2);
	} else {
		result = rapi_display_refresh(&gui.display);
		if (result < 0) {
			if (gui.display.backend == RAPI_BACKEND_NONE) {
				gui.opened = 0;
				memset(&gui.canvas, 0, sizeof(gui.canvas));
			}
			return (-API_ERR_IO);
		}
		if (result == RAPI_OK) {
			return (0);
		}
	}
	if (rapi_canvas_init(&gui.canvas, &gui.display.surface,
		    &gui.display.damage) != RAPI_OK) {
		return (-API_ERR_IO);
	}
	if (gui.ui.count != 0 && gui_layout() < 0) {
		return (-API_ERR_IO);
	}
	if (result == RAPI_CHANGED) {
		gui.ui.dirty = 1;
	}
	return (0);
}

static void
gui_collect_log(void)
{
	char bytes[512];
	io_request_t request;
	entity_id_t id;
	u64 first, size, offset;
	s64 result;
	u32 count, chunk;

	if (entity_ns_lookup("/Entity/Interface/klog", &id) != 0) {
		return;
	}
	for (chunk = 0; chunk < 8; chunk++) {
		if (newbus_interface_stat_entity(id, &size) != 0 ||
		    entity_get_data(id, 3, &first) != 0) {
			break;
		}
		if (gui.log_cursor < first) {
			gui.log_cursor = first;
		}
		offset = gui.log_cursor - first;
		if (offset >= size) {
			break;
		}
		count = size - offset < sizeof(bytes) ?
		    (u32)(size - offset) : sizeof(bytes);
		result = io_request_init(&request, IO_OP_READ, bytes, count,
		    IO_F_OFFSET, -1);
		if (result != 0) {
			break;
		}
		request.offset = offset;
		request.access = ENTITY_ACCESS_READ;
		result = io_entity_request(id, &request);
		if (result <= 0) {
			break;
		}
		count = (u32)result;
		gui.log_cursor += count;
		(void)rapi_log_append(&gui.log, bytes, count);
		gui.ui.dirty = 1;
	}
}

static void
gui_pointer(const struct api_input_event *event)
{
	s64 x, y;
	u32 width, height;

	width = gui.display.surface.width;
	height = gui.display.surface.height;
	if (width == 0 || height == 0) {
		return;
	}
	if (event->flags & API_INPUT_MOUSE_ABSOLUTE) {
		x = (s64)event->x * (width - 1) / API_INPUT_ABSOLUTE_MAX;
		y = (s64)event->y * (height - 1) / API_INPUT_ABSOLUTE_MAX;
	} else {
		x = (s64)gui.x + event->dx;
		y = (s64)gui.y + event->dy;
	}
	if (x < 0) {
		x = 0;
	} else if ((u64)x >= width) {
		x = width - 1;
	}
	if (y < 0) {
		y = 0;
	} else if ((u64)y >= height) {
		y = height - 1;
	}
	gui.x = (s32)x;
	gui.y = (s32)y;
	gui.buttons = event->buttons;
	gui.ui.dirty = 1;
}

static u32
gui_key(u32 key)
{
	switch (key) {
	case KEY_ENTER:
	case KEY_KP_ENTER:
		return (RAPI_KEY_ENTER);
	case KEY_ESC:
		return (RAPI_KEY_ESCAPE);
	case KEY_TAB:
		return (RAPI_KEY_TAB);
	case KEY_BACKSPACE:
		return (RAPI_KEY_BACKSPACE);
	case KEY_DELETE:
		return (RAPI_KEY_DELETE);
	case KEY_LEFT:
		return (RAPI_KEY_LEFT);
	case KEY_RIGHT:
		return (RAPI_KEY_RIGHT);
	case KEY_UP:
		return (RAPI_KEY_UP);
	case KEY_DOWN:
		return (RAPI_KEY_DOWN);
	case KEY_HOME:
		return (RAPI_KEY_HOME);
	case KEY_END:
		return (RAPI_KEY_END);
	case KEY_PAGEUP:
		return (RAPI_KEY_PAGE_UP);
	case KEY_PAGEDOWN:
		return (RAPI_KEY_PAGE_DOWN);
	case KEY_SPACE:
		return (RAPI_KEY_SPACE);
	default:
		return (0);
	}
}

static void
gui_dispatch(const struct api_input_event *native, rapi_action_t *action)
{
	rapi_event_t event;
	u32 key;

	memset(&event, 0, sizeof(event));
	if (native->type == API_INPUT_TYPE_MOUSE) {
		gui_pointer(native);
		event.kind = RAPI_EVENT_POINTER;
		event.modifiers = gui.modifiers;
		event.x = gui.x;
		event.y = gui.y;
		event.buttons = gui.buttons;
		(void)rapi_ui_dispatch(&gui.ui, &event, action);
		if (native->dz != 0 && action->kind == RAPI_ACTION_NONE) {
			event.kind = RAPI_EVENT_WHEEL;
			event.wheel = native->dz;
			(void)rapi_ui_dispatch(&gui.ui, &event, action);
		}
		return;
	}
	if (native->type != API_INPUT_TYPE_KEYBOARD) {
		return;
	}
	event.down =
		(native->flags & (KEY_EVENT_PRESS | KEY_EVENT_REPEAT)) != 0;
	if (native->mods & MOD_SHIFT) {
		event.modifiers |= RAPI_MOD_SHIFT;
	}
	if (native->mods & MOD_CTRL) {
		event.modifiers |= RAPI_MOD_CTRL;
	}
	if (native->mods & MOD_ALT) {
		event.modifiers |= RAPI_MOD_ALT;
	}
	gui.modifiers = event.modifiers;
	if (gui.mode == GUI_MODE_COMMAND && event.down &&
		native->key == KEY_BACKSPACE && (native->mods & MOD_CTRL) &&
		(native->mods & MOD_SHIFT)) {
		event.kind = RAPI_EVENT_CANCEL;
		(void)rapi_ui_dispatch(&gui.ui, &event, action);
		return;
	}
	key = gui_key(native->key);
	if ((native->flags & KEY_EVENT_REPEAT) &&
		(key == RAPI_KEY_ENTER || key == RAPI_KEY_ESCAPE ||
			(key == RAPI_KEY_SPACE &&
				gui.ui.focus != gui.edit_node))) {
		return;
	}
	if (key == 0 && (native->mods & MOD_CTRL) && native->key >= KEY_A &&
		native->key <= KEY_Z) {
		key = 'a' + native->key - KEY_A;
	}
	if (key != 0) {
		event.kind = RAPI_EVENT_KEY;
		event.key = key;
		(void)rapi_ui_dispatch(&gui.ui, &event, action);
	}
	if (event.down && native->ch >= 32 &&
		native->ch <
			(gui.mode == GUI_MODE_PASSWORD ? 127U : 0x110000U) &&
		!(native->mods & (MOD_CTRL | MOD_ALT)) &&
		action->kind == RAPI_ACTION_NONE &&
		(key == 0 || (key == RAPI_KEY_SPACE &&
				     gui.ui.focus == gui.edit_node))) {
		event.kind = RAPI_EVENT_TEXT;
		event.text = native->ch;
		(void)rapi_ui_dispatch(&gui.ui, &event, action);
	}
	crypto_secure_wipe(&event, sizeof(event));
}

static void
gui_events(rapi_action_t *action)
{
	struct api_input_event event;
	u32 count;
	int available;

	memset(action, 0, sizeof(*action));
	(void)kernel_taskqueue_bootstrap();
	keyboard_poll();
	for (count = 0; count < INPUT_EVENT_RING_SIZE; count++) {
		available = gui.capture ? input_event_capture_get_after(
						  &gui.input_cursor, &event)
					: input_event_get_after(
						  &gui.input_cursor, &event);
		if (!available) {
			break;
		}
		gui_dispatch(&event, action);
		crypto_secure_wipe(&event, sizeof(event));
		if (action->kind == RAPI_ACTION_SUBMIT ||
			action->kind == RAPI_ACTION_CANCEL ||
			(action->kind == RAPI_ACTION_ACTIVATE &&
				(action->id == GUI_SUBMIT_ID ||
					action->id == GUI_CANCEL_ID))) {
			break;
		}
		memset(action, 0, sizeof(*action));
	}
}

static void
gui_draw_cursor(void)
{
	rapi_text_style_t style;

	memset(&style, 0, sizeof(style));
	style.font = &gui_cursor_font;
	style.scale = 1;
	style.foreground = RAPI_RGB(0, 0, 0);
	if (gui.x > 0) {
		rapi_draw_glyph(&gui.canvas, gui.x - 1, gui.y, 0, &style);
	}
	if (gui.x < 0x7FFFFFFF) {
		rapi_draw_glyph(&gui.canvas, gui.x + 1, gui.y, 0, &style);
	}
	if (gui.y > 0) {
		rapi_draw_glyph(&gui.canvas, gui.x, gui.y - 1, 0, &style);
	}
	if (gui.y < 0x7FFFFFFF) {
		rapi_draw_glyph(&gui.canvas, gui.x, gui.y + 1, 0, &style);
	}
	style.foreground = RAPI_RGB(240, 240, 240);
	rapi_draw_glyph(&gui.canvas, gui.x, gui.y, 0, &style);
}

static int
gui_render(void)
{
	rapi_box_t bounds;

	if (!gui.ui.dirty) {
		return (0);
	}
	bounds.x = 0;
	bounds.y = 0;
	bounds.width = gui.display.surface.width;
	bounds.height = gui.display.surface.height;
	rapi_draw_fill(&gui.canvas, bounds, rapi_theme_default()->background);
	rapi_ui_draw(&gui.ui, &gui.canvas);
	gui_draw_cursor();
	if (rapi_display_present(&gui.display) < 0) {
		gui.ui.dirty = 1;
		return (-API_ERR_IO);
	}
	gui.ui.dirty = 0;
	return (0);
}

static int
gui_read_field(char *buf, u32 size, const char *label, u32 mode, int required)
{
	io_request_t operation;
	rapi_action_t action;
	u64 flags;
	u32 capacity, length;
	int result, owned;

	if (buf == NULL || size < 2) {
		return (-API_ERR_BAD_VALUE);
	}
	buf[0] = '\0';
	result = gui_request_begin(&operation, &owned);
	if (result != 0) {
		return (result);
	}
	result = gui_open();
	if (result != 0) {
		gui_request_end(&operation, owned);
		return (result);
	}
	__asm__ volatile("pushfq; popq %0" : "=r"(flags));
	if (!(flags & 0x200) || (mode != GUI_MODE_COMMAND &&
					keyboard_get_driver_name() == NULL)) {
		gui_request_end(&operation, owned);
		return (-API_ERR_NOT_FOUND);
	}
	if (gui.display.surface.width < 320 ||
		gui.display.surface.height < 240) {
		gui_request_end(&operation, owned);
		return (-API_ERR_NOT_SUPPORTED);
	}
	capacity = size < GUI_FIELD_SIZE ? size : GUI_FIELD_SIZE;
	crypto_secure_wipe(gui.field_bytes, sizeof(gui.field_bytes));
	if (rapi_edit_init(&gui.edit, gui.field_bytes, capacity) < 0) {
		gui_request_end(&operation, owned);
		return (-API_ERR_BAD_VALUE);
	}
	gui.mode = mode;
	gui.required = required != 0;
	gui_copy_label(gui.label, sizeof(gui.label), label);
	gui_build();
	if (gui_layout() < 0 ||
		input_event_capture_begin(&gui.input_cursor) != 0) {
		rapi_edit_clear(&gui.edit);
		gui_request_end(&operation, owned);
		crypto_secure_wipe(gui.field_bytes, sizeof(gui.field_bytes));
		return (-API_ERR_RETRY);
	}
	gui.capture = 1;
	gui.modifiers = 0;
	length = 0;
	for (;;) {
		result = gui_open();
		if (result != 0) {
			break;
		}
		gui_collect_log();
		gui_events(&action);
		result = gui_render();
		if (result != 0) {
			break;
		}
		if (action.kind == RAPI_ACTION_CANCEL ||
			(action.kind == RAPI_ACTION_ACTIVATE &&
				action.id == GUI_CANCEL_ID)) {
			if (required) {
				continue;
			}
			result = -API_ERR_INTR;
			break;
		}
		if (action.kind == RAPI_ACTION_SUBMIT ||
			(action.kind == RAPI_ACTION_ACTIVATE &&
				action.id == GUI_SUBMIT_ID)) {
			length = gui.edit.length;
			memcpy(buf, gui.edit.bytes, length);
			buf[length] = '\0';
			break;
		}
		result = gui_wait();
		if (result != 0) {
			break;
		}
	}
	input_event_capture_end();
	gui.capture = 0;
	rapi_edit_clear(&gui.edit);
	crypto_secure_wipe(&action, sizeof(action));
	if (mode != GUI_MODE_COMMAND) {
		gui.mode = GUI_MODE_STATUS;
		gui_build();
		(void)gui_layout();
		(void)gui_render();
	}
	if (result != 0) {
		crypto_secure_wipe(buf, size);
		gui_request_end(&operation, owned);
		return (result);
	}
	gui_request_end(&operation, owned);
	return ((int)length);
}

int
kernel_gui_status(const char *title, const char *message)
{
	int result;

	gui_init();
	gui_copy_label(gui.title, sizeof(gui.title), title);
	gui_copy_label(gui.message, sizeof(gui.message), message);
	gui.mode = GUI_MODE_STATUS;
	gui_build();
	result = gui_open();
	if (result != 0) {
		return (result);
	}
	if (gui_layout() < 0) {
		return (-API_ERR_IO);
	}
	gui_collect_log();
	return (gui_render());
}

int
kernel_gui_read_password(char *buf, u32 size, const char *label)
{
	return (gui_read_field(buf, size, label, GUI_MODE_PASSWORD, 0));
}

int
kernel_gui_read_password_required(char *buf, u32 size, const char *label)
{
	return (gui_read_field(buf, size, label, GUI_MODE_PASSWORD, 1));
}

int
kernel_gui_read_command(char *buf, u32 size, const char *label)
{
	return (gui_read_field(buf, size, label, GUI_MODE_COMMAND, 0));
}

int
kernel_gui_read_text(char *buf, u32 size, const char *label)
{
	return (gui_read_field(buf, size, label, GUI_MODE_TEXT, 0));
}

int
kernel_gui_debug_begin(const char *title)
{
	int result;

	gui_init();
	gui_copy_label(gui.title, sizeof(gui.title), title);
	gui_copy_label(gui.message, sizeof(gui.message),
		"Enter a command below. Escape closes this window.");
	gui.mode = GUI_MODE_COMMAND;
	(void)rapi_edit_init(&gui.edit, gui.field_bytes,
		sizeof(gui.field_bytes));
	gui_build();
	result = gui_open();
	if (result != 0) {
		return (result);
	}
	if (gui_layout() < 0) {
		return (-API_ERR_IO);
	}
	gui_collect_log();
	return (gui_render());
}

void
kernel_gui_debug_append(const char *bytes, u32 length)
{
	gui_init();
	if (rapi_log_append(&gui.history, bytes, length) >= 0) {
		gui.ui.dirty = 1;
	}
}

void
kernel_gui_debug_clear(void)
{
	gui_init();
	rapi_log_clear(&gui.history);
	gui.ui.dirty = 1;
}

int
kernel_gui_poll(void)
{
	rapi_action_t action;
	int result;

	if (!gui.initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	result = gui_open();
	if (result != 0) {
		return (result);
	}
	gui_collect_log();
	gui_events(&action);
	return (gui_render());
}

int
kernel_gui_release(void)
{
	int result;

	if (!gui.initialized) {
		return (0);
	}
	if (gui.capture) {
		input_event_capture_end();
		gui.capture = 0;
	}
	rapi_edit_clear(&gui.edit);
	crypto_secure_wipe(gui.field_bytes, sizeof(gui.field_bytes));
	if (gui.opened) {
		result = rapi_display_release(&gui.display);
		if (result < 0) {
			klog("[GUI] scanout release failed: %d\n", result);
			return (-API_ERR_IO);
		}
		gui.opened = 0;
		memset(&gui.canvas, 0, sizeof(gui.canvas));
	}
	return (0);
}

int
kernel_gui_retry(const char *title, const char *message)
{
	io_request_t operation;
	rapi_action_t action;
	int result, owned;

	result = gui_request_begin(&operation, &owned);
	if (result != 0) {
		return (result);
	}
	gui_init();
	gui_copy_label(gui.title, sizeof(gui.title), title);
	gui_copy_label(gui.message, sizeof(gui.message), message);
	gui.mode = GUI_MODE_RETRY;
	gui.required = 0;
	gui_build();
	result = gui_open();
	if (result != 0 || gui_layout() < 0 ||
		input_event_capture_begin(&gui.input_cursor) != 0) {
		gui_request_end(&operation, owned);
		return (result != 0 ? result : -API_ERR_RETRY);
	}
	gui.capture = 1;
	for (;;) {
		result = gui_open();
		if (result != 0) {
			break;
		}
		gui_collect_log();
		gui_events(&action);
		result = gui_render();
		if (result != 0 || action.kind == RAPI_ACTION_SUBMIT ||
			(action.kind == RAPI_ACTION_ACTIVATE &&
				action.id == GUI_SUBMIT_ID)) {
			break;
		}
		if (action.kind == RAPI_ACTION_CANCEL ||
			(action.kind == RAPI_ACTION_ACTIVATE &&
				action.id == GUI_CANCEL_ID)) {
			result = -API_ERR_INTR;
			break;
		}
		result = gui_wait();
		if (result != 0) {
			break;
		}
	}
	input_event_capture_end();
	gui.capture = 0;
	gui.mode = GUI_MODE_STATUS;
	gui_build();
	gui_request_end(&operation, owned);
	return (result);
}

#ifdef CONFIG_KSHELL
static void
gui_runtime_worker(void)
{
	io_request_t operation;
	int result;

	for (;;) {
		result =
			io_request_init(&operation, IO_OP_READ, NULL, 0, 0, -1);
		if (result == 0) {
			result = io_request_begin(&operation);
		}
		if (result != 0) {
			io_thread_finish_retirement();
			process_exit(result);
		}
		for (;;) {
			result = gui_operation_check(&operation);
			if (result != 0) {
				break;
			}
			spin_lock(&gui_work_lock);
			if (gui_work_requested != 0) {
				gui_work_requested = 0;
				spin_unlock(&gui_work_lock);
				break;
			}
			result = io_request_sleep(&operation,
				&gui_work_requested, &gui_work_lock);
			if (result == -API_ERR_INTR) {
				result = gui_operation_check(&operation);
			}
			if (result != 0) {
				break;
			}
		}
		if (result == 0) {
			__atomic_store_n(&gui.request, &operation,
				__ATOMIC_RELEASE);
			(void)kshell_try_open_if_requested();
			result = gui_operation_check(&operation);
			kernel_gui_release();
			__atomic_store_n(&gui.request, NULL, __ATOMIC_RELEASE);
		}
		io_request_end(&operation);
		io_thread_finish_retirement();
		if (result != 0) {
			process_exit(result);
		}
	}
}
#endif

void
kernel_gui_request_debug(void)
{
#ifdef CONFIG_KSHELL
	spin_lock(&gui_work_lock);
	gui_work_requested = 1;
	spin_unlock(&gui_work_lock);
	proc_wakeup(&gui_work_requested);
#endif
}

void
kernel_gui_runtime_start(void)
{
#ifdef CONFIG_KSHELL
	process_t *process;

	if (__atomic_exchange_n(&gui_runtime_started, 1, __ATOMIC_ACQ_REL) !=
		0) {
		return;
	}
	__atomic_store_n(&gui.request, NULL, __ATOMIC_RELEASE);
	process = process_create_kernel("kernel_gui", gui_runtime_worker);
	if (process == NULL) {
		__atomic_store_n(&gui_runtime_started, 0, __ATOMIC_RELEASE);
		klog("[GUI] diagnostic worker could not be created\n");
	}
#endif
}
