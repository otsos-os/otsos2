/* !DEFINES!
$define %type fm_sort_key_t as file list sort column
$define %type fm_tool_t as navigation toolbar action
$define %type fm_menu_item_t as file action menu item
$define %type fm_prompt_t as name, delete or replacement confirmation
$define %type fm_icon_kind_t as file type icon category
$define %type fm_entry_t as file name, metadata and kind
$define %type fm_dirref_t as sidebar folder name and path
$define %type fm_child_t as spawned program handle and process id
$define %type fm_app_t as one view, navigation, selection and action state
$define %func fm_picker_matches as function with args const fm_app_t *app, const
    char *name, int type
$define %func fm_picker_accept as procedure with args fm_app_t *app
$define %func fm_picker_cancel as procedure with args fm_app_t *app
$define %func fm_picker_selected as procedure with args fm_app_t *app
$define %func fm_picker_key as function with args fm_app_t *app, const
    sprot_event_t *event
$define %func fm_picker_text as procedure with args fm_app_t *, const char *,
	size_t
$define %func fm_picker_hit as function with args const fm_app_t *app, int32_t
    x, int32_t y
$define %func fm_picker_rect as procedure with args const fm_app_t *app, int
    part, libg_rect_t *out
$define %func fm_path_normalize as function with args char *path, size_t
    capacity
$define %func fm_path_join as function with args char *out, size_t cap, const
    char *dir, const char *name
$define %func fm_path_parent as function with args char *out, size_t cap, const
    char *path
$define %func fm_path_base as function with args const char *path
$define %func fm_path_ext_eq as function with args const char *name, const char
    *ext
$define %func fm_format_size as procedure with args char *out, size_t cap,
    uint64_t bytes
$define %func fm_format_time as procedure with args char *out, size_t cap,
    int64_t when, int64_t tz
$define %func fm_type_label as function with args const fm_entry_t *entry
$define %func fm_icon_kind as function with args const fm_entry_t *entry
$define %func fm_model_free as procedure with args fm_app_t *app
$define %func fm_model_load as function with args fm_app_t *app, const char
    *path
$define %func fm_model_sort as procedure with args fm_app_t *app
$define %func fm_model_select as procedure with args fm_app_t *app, int index
$define %func fm_model_visible_rows as function with args const fm_app_t *app
$define %func fm_model_clamp_scroll as procedure with args fm_app_t *app
$define %func fm_model_scroll_rows as procedure with args fm_app_t *app, int32_t
    rows
$define %func fm_model_ensure_visible as procedure with args fm_app_t *app, int
    index
$define %func fm_model_row_at as function with args const fm_app_t *app, int32_t
    x, int32_t y
$define %func fm_model_dirs_reload as function with args fm_app_t *app
$define %func fm_nav_open as function with args fm_app_t *app, const char *path,
    int push_history
$define %func fm_nav_back as function with args fm_app_t *app
$define %func fm_nav_forward as function with args fm_app_t *app
$define %func fm_nav_up as function with args fm_app_t *app
$define %func fm_status_set as procedure with args fm_app_t *app, const char
    *fmt, ...
$define %func fm_action_activate as procedure with args fm_app_t *app
$define %func fm_action_open as procedure with args fm_app_t *app, int index
$define %func fm_action_prompt_cancel as procedure with args fm_app_t *app
$define %func fm_action_prompt_accept as procedure with args fm_app_t *app
$define %func fm_action_prompt_new_dir as procedure with args fm_app_t *app
$define %func fm_action_prompt_rename as procedure with args fm_app_t *app
$define %func fm_action_prompt_delete as procedure with args fm_app_t *app
$define %func fm_action_prompt_text as procedure with args fm_app_t *, const
	char *, size_t
$define %func fm_action_prompt_backspace as procedure with args fm_app_t *app
$define %func fm_action_menu_open as procedure with args fm_app_t *app, int
    index, int32_t x, int32_t y
$define %func fm_action_menu_close as procedure with args fm_app_t *app
$define %func fm_action_menu_choose as procedure with args fm_app_t *app, int
    item
$define %func fm_assoc_load as function with args fm_app_t *app
$define %func fm_assoc_free as procedure with args fm_app_t *app
$define %func fm_assoc_launch as function with args fm_app_t *app, const char
    *path, const char *name
$define %func fm_child_watch as function with args fm_app_t *app, int pid
$define %func fm_child_collect as procedure with args fm_app_t *app
$define %func fm_child_close_all as procedure with args fm_app_t *app
$define %func fm_ui_draw as function with args fm_app_t *app
$define %func fm_ui_list_top as function with args void
$define %func fm_ui_list_height as function with args const fm_app_t *app
$define %func fm_ui_sidebar_top as function with args void
$define %func fm_ui_sidebar_width as function with args const fm_app_t *
$define %func fm_ui_tool_at as function with args const fm_app_t *app, int32_t
    x, int32_t y
$define %func fm_ui_dir_at as function with args const fm_app_t *app, int32_t x,
    int32_t y
$define %func fm_ui_header_at as function with args const fm_app_t *app, int32_t
    x, int32_t y
$define %func fm_ui_menu_item_at as function with args const fm_app_t *app,
    int32_t x, int32_t y
$define %func fm_ui_dialog_button_at as function with args const fm_app_t *app,
    int32_t x, int32_t y
$define %func fm_ui_scrollbar_rect as procedure with args const fm_app_t *app,
    libg_rect_t *out
$define %func fm_ui_scrollbar_thumb as function with args const fm_app_t *app,
    int32_t *out_y
$define %func fm_input_event as procedure with args fm_app_t *app, const
    sprot_event_t *event
*/
/* !SPACE!
$space %export fm_picker_matches, fm_picker_accept, fm_picker_cancel
$space %export fm_picker_selected, fm_picker_key, fm_picker_hit
$space %export fm_picker_text
$space %export fm_picker_rect, fm_path_normalize, fm_path_join
$space %export fm_path_parent, fm_path_base, fm_path_ext_eq
$space %export fm_format_size, fm_format_time, fm_type_label
$space %export fm_icon_kind, fm_model_free, fm_model_load
$space %export fm_model_sort, fm_model_select, fm_model_visible_rows
$space %export fm_model_clamp_scroll, fm_model_scroll_rows,
    fm_model_ensure_visible
$space %export fm_model_row_at, fm_model_dirs_reload, fm_nav_open
$space %export fm_nav_back, fm_nav_forward, fm_nav_up
$space %export fm_status_set, fm_action_activate, fm_action_open
$space %export fm_action_prompt_cancel, fm_action_prompt_accept,
    fm_action_prompt_new_dir
$space %export fm_action_prompt_rename, fm_action_prompt_delete,
    fm_action_prompt_text
$space %export fm_action_prompt_backspace, fm_action_menu_open,
    fm_action_menu_close
$space %export fm_action_menu_choose, fm_assoc_load, fm_assoc_free
$space %export fm_assoc_launch, fm_child_watch, fm_child_collect
$space %export fm_child_close_all, fm_ui_draw, fm_ui_list_top
$space %export fm_ui_list_height, fm_ui_sidebar_top, fm_ui_tool_at
$space %export fm_ui_sidebar_width
$space %export fm_ui_dir_at, fm_ui_header_at, fm_ui_menu_item_at
$space %export fm_ui_dialog_button_at, fm_ui_scrollbar_rect,
    fm_ui_scrollbar_thumb
$space %export fm_input_event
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

#ifndef LIBFM_INTERNAL_H
#define LIBFM_INTERNAL_H

#include <libg.h>
#include <fm.h>
#include <desktop_config.h>
#include <native.h>
#include <sprot/client.h>
#include <sprot/sprot.h>

#include <stddef.h>
#include <stdint.h>

#define FM_PATH_MAX 512
#define FM_NAME_MAX 40
#define FM_STATUS_MAX 192
#define FM_MAX_ENTRIES 512
#define FM_HISTORY_MAX 32
#define FM_MAX_DIRS 64
#define FM_DIRENT_BATCH 64
#define FM_ASSOC_CHUNK 8
#define FM_ASSOC_EXT_MAX 16
#define FM_ASSOC_PATH_MAX 128
#define FM_CHILD_CHUNK 8
#define FM_DOUBLE_CLICK_MS 450
#define FM_WHEEL_ROWS 3

#define FM_TOOLBAR_H 38
#define FM_PATHBAR_H 26
#define FM_HEADER_H 24
#define FM_SIDEBAR_W 160
#define FM_SIDEBAR_ROW_H 24
#define FM_SIDEBAR_PAD 6
#define FM_STATUS_H 26
#define FM_PICKER_H 88
#define FM_PICKER_NAME 1
#define FM_PICKER_ACCEPT 2
#define FM_PICKER_CANCEL 3
#define FM_PICKER_FILTER 4
#define FM_ROW_PAD 5
#define FM_ROW_MIN_H 22
#define FM_ICON_W 16
#define FM_ICON_H 16
#define FM_ICON_GAP 8
#define FM_SCROLLBAR_W 12
#define FM_SCROLL_THUMB_MIN 28
#define FM_MENU_W 184
#define FM_MENU_ITEM_H 26
#define FM_MENU_ITEMS 4
#define FM_DIALOG_W 420
#define FM_DIALOG_H 158
#define FM_DIALOG_BTN_W 104
#define FM_DIALOG_BTN_H 30
#define FM_FIELD_H 30

#define FM_COLOR_BG 0xff1b1d23U
#define FM_COLOR_PANEL 0xff22252cU
#define FM_COLOR_TOOLBAR 0xff2a2d35U
#define FM_COLOR_BORDER 0xff3f4450U
#define FM_COLOR_TEXT 0xffe6e8eeU
#define FM_COLOR_MUTED 0xff9aa0aeU
#define FM_COLOR_ROW_ALT 0xff1f2228U
#define FM_COLOR_HOVER 0xff2f3440U
#define FM_COLOR_SELECT 0xff2b5d8aU
#define FM_COLOR_ACCENT 0xff60cdffU
#define FM_COLOR_FOLDER 0xffe5c07bU
#define FM_COLOR_FOLDER_EDGE 0xffc9a45cU
#define FM_COLOR_FILE 0xff8f98a8U
#define FM_COLOR_FILE_EDGE 0xff5d6675U
#define FM_COLOR_EXEC 0xff98c379U
#define FM_COLOR_IMAGE 0xff61afefU
#define FM_COLOR_AUDIO 0xffc678ddU
#define FM_COLOR_ARCHIVE 0xffd19a66U
#define FM_COLOR_DANGER 0xffe06c75U
#define FM_COLOR_SHADE 0xff14161aU

/* Keyboard modifier bits as published by the kernel keyboard drivers. */
#define FM_MOD_SHIFT 0x00000003U
#define FM_MOD_CAPS 0x00000100U

/* USB HID usages, which are the scancodes on the native ABI. */
#define FM_KEY_ENTER 0x0028U
#define FM_KEY_KP_ENTER 0x0058U
#define FM_KEY_ESCAPE 0x0029U
#define FM_KEY_BACKSPACE 0x002aU
#define FM_KEY_F5 0x003eU
#define FM_KEY_HOME 0x004aU
#define FM_KEY_PAGEUP 0x004bU
#define FM_KEY_DELETE 0x004cU
#define FM_KEY_END 0x004dU
#define FM_KEY_PAGEDOWN 0x004eU
#define FM_KEY_RIGHT 0x004fU
#define FM_KEY_LEFT 0x0050U
#define FM_KEY_DOWN 0x0051U
#define FM_KEY_UP 0x0052U

typedef enum fm_sort_key {
	FM_SORT_NAME = 0,
	FM_SORT_SIZE,
	FM_SORT_TYPE,
	FM_SORT_TIME
} fm_sort_key_t;

typedef enum fm_tool {
	FM_TOOL_NONE = 0,
	FM_TOOL_BACK,
	FM_TOOL_FORWARD,
	FM_TOOL_UP,
	FM_TOOL_NEW_DIR
} fm_tool_t;

typedef enum fm_menu_item {
	FM_MENU_OPEN = 0,
	FM_MENU_RENAME,
	FM_MENU_DELETE,
	FM_MENU_NEW_DIR
} fm_menu_item_t;

typedef enum fm_prompt {
	FM_PROMPT_NONE = 0,
	FM_PROMPT_NAME,
	FM_PROMPT_DELETE,
	FM_PROMPT_REPLACE
} fm_prompt_t;

typedef enum fm_icon_kind {
	FM_ICON_FOLDER = 0,
	FM_ICON_FILE,
	FM_ICON_EXEC,
	FM_ICON_IMAGE,
	FM_ICON_AUDIO,
	FM_ICON_ARCHIVE,
	FM_ICON_TEXT
} fm_icon_kind_t;

typedef struct fm_entry {
	char name[FM_NAME_MAX];
	uint64_t size;
	int64_t mtime;
	uint32_t mode;
	uint8_t type;
	uint8_t pad[3];
} fm_entry_t;

typedef struct fm_dirref {
	char name[FM_NAME_MAX];
	char path[FM_PATH_MAX];
} fm_dirref_t;

/* One program this file manager started and is waiting to reap. */
typedef struct fm_child {
	int handle;
	int pid;
} fm_child_t;

typedef struct fm_app {
	libg_context_t *ui;
	libg_elem_t *previous_root, *previous_focus;
	int owns_context;
	char picker_path[FM_PATH_MAX];
	char picker_location[FM_PATH_MAX];
	char picker_patterns[256];
	char picker_filter[128], picker_title[128];
	char picker_name[FM_PATH_MAX], picker_extension[32];
	int picker_mode, picker_flags, picker_result;
	int picker_focus, picker_all, picker_select_all;
	int dirty;
	uint32_t width;
	uint32_t height;
	int32_t row_h;
	int64_t tz_offset;
	uint64_t now_ms;

	char cwd[FM_PATH_MAX];
	char status[FM_STATUS_MAX];
	char history[FM_HISTORY_MAX][FM_PATH_MAX];
	int history_pos;
	int history_count;

	fm_entry_t *entries;
	int entry_count;
	int entry_cap;
	int32_t scroll_y;
	int selected;
	int hovered;
	fm_sort_key_t sort_key;
	int sort_desc;

	fm_dirref_t dirs[FM_MAX_DIRS];
	int dir_count;

	desktop_store_t associations;
	fm_child_t *children;
	int child_count, child_capacity;

	int32_t mouse_x;
	int32_t mouse_y;
	uint32_t mouse_buttons;
	uint64_t last_click_ms;
	int last_click_index;
	int hot_id;
	int scroll_drag;
	int32_t scroll_grab_y;
	int32_t scroll_grab_value;

	int menu_open;
	int32_t menu_x;
	int32_t menu_y;
	int menu_target;

	fm_prompt_t prompt;
	int prompt_rename;
	int prompt_target;
	char prompt_title[48];
	char prompt_hint[128];
	char prompt_buf[FM_NAME_MAX];
	int prompt_len;
} fm_app_t;

int
fm_picker_matches(const fm_app_t *app, const char *name, int type);
void
fm_picker_accept(fm_app_t *app);
void
fm_picker_cancel(fm_app_t *app);
void
fm_picker_selected(fm_app_t *app);
int
fm_picker_key(fm_app_t *app, const sprot_event_t *event);
void
fm_picker_text(fm_app_t *app, const char *text, size_t length);
int
fm_picker_hit(const fm_app_t *app, int32_t x, int32_t y);
void
fm_picker_rect(const fm_app_t *app, int part, libg_rect_t *out);

int
fm_path_normalize(char *path, size_t capacity);
int
fm_path_join(char *out, size_t cap, const char *dir, const char *name);
int
fm_path_parent(char *out, size_t cap, const char *path);
const char *
fm_path_base(const char *path);
int
fm_path_ext_eq(const char *name, const char *ext);

void
fm_format_size(char *out, size_t cap, uint64_t bytes);
void
fm_format_time(char *out, size_t cap, int64_t when, int64_t tz);
const char *
fm_type_label(const fm_entry_t *entry);
fm_icon_kind_t
fm_icon_kind(const fm_entry_t *entry);

void
fm_model_free(fm_app_t *app);
int
fm_model_load(fm_app_t *app, const char *path);
void
fm_model_sort(fm_app_t *app);
void
fm_model_select(fm_app_t *app, int index);
int
fm_model_visible_rows(const fm_app_t *app);
void
fm_model_clamp_scroll(fm_app_t *app);
void
fm_model_scroll_rows(fm_app_t *app, int32_t rows);
void
fm_model_ensure_visible(fm_app_t *app, int index);
int
fm_model_row_at(const fm_app_t *app, int32_t x, int32_t y);
int
fm_model_dirs_reload(fm_app_t *app);

int
fm_nav_open(fm_app_t *app, const char *path, int push_history);
int
fm_nav_back(fm_app_t *app);
int
fm_nav_forward(fm_app_t *app);
int
fm_nav_up(fm_app_t *app);
void
fm_status_set(fm_app_t *app, const char *fmt, ...);

void
fm_action_activate(fm_app_t *app);
void
fm_action_open(fm_app_t *app, int index);
void
fm_action_prompt_cancel(fm_app_t *app);
void
fm_action_prompt_accept(fm_app_t *app);
void
fm_action_prompt_new_dir(fm_app_t *app);
void
fm_action_prompt_rename(fm_app_t *app);
void
fm_action_prompt_delete(fm_app_t *app);
void
fm_action_prompt_text(fm_app_t *app, const char *text, size_t length);
void
fm_action_prompt_backspace(fm_app_t *app);
void
fm_action_menu_open(fm_app_t *app, int index, int32_t x, int32_t y);
void
fm_action_menu_close(fm_app_t *app);
void
fm_action_menu_choose(fm_app_t *app, int item);

int
fm_assoc_load(fm_app_t *app);
void
fm_assoc_free(fm_app_t *app);
int
fm_assoc_launch(fm_app_t *app, const char *path, const char *name);

int
fm_child_watch(fm_app_t *app, int pid);
void
fm_child_collect(fm_app_t *app);
void
fm_child_close_all(fm_app_t *app);

int
fm_ui_draw(fm_app_t *app);
int32_t
fm_ui_list_top(void);
int32_t
fm_ui_list_height(const fm_app_t *app);
int32_t
fm_ui_sidebar_top(void);
int32_t
fm_ui_sidebar_width(const fm_app_t *app);
int
fm_ui_tool_at(const fm_app_t *app, int32_t x, int32_t y);
int
fm_ui_dir_at(const fm_app_t *app, int32_t x, int32_t y);
int
fm_ui_header_at(const fm_app_t *app, int32_t x, int32_t y);
int
fm_ui_menu_item_at(const fm_app_t *app, int32_t x, int32_t y);
int
fm_ui_dialog_button_at(const fm_app_t *app, int32_t x, int32_t y);
void
fm_ui_scrollbar_rect(const fm_app_t *app, libg_rect_t *out);
int
fm_ui_scrollbar_thumb(const fm_app_t *app, int32_t *out_y);

void
fm_input_event(fm_app_t *app, const sprot_event_t *event);

#endif
