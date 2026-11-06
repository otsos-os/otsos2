/* !DEFINES!

$define %type enum np_focus as enumerated state values
$define %type np_focus_t as enum np_focus
$define %type enum np_ask as enumerated state values
$define %type np_ask_t as enum np_ask
$define %type enum np_pending as enumerated state values
$define %type np_pending_t as enum np_pending
$define %type struct np_edit as fields off, removed, removed_len, added,
	added_len
$define %type np_edit_t as struct np_edit
$define %type struct np_doc as fields text, len, cap, caret, anchor, selected,
	modified, undo, undo_top, redo, redo_top, typing
$define %type np_doc_t as struct np_doc
$define %type struct np_row as fields off, len, width, line
$define %type np_row_t as struct np_row
$define %type struct np_layout as fields rows, nrows, nlines, cap, line_h,
	line_top, font_px, cell_w, gutter, content_w, width, canvas_w, wrap
$define %type np_layout_t as struct np_layout
$define %type struct np_app as fields conn, surface, ui, root, canvas, status,
	find_box, find_row, wrap, file_dialog, confirm,
	confirm_text, doc, lay, focus, ask_focus, pending, ask_kind, font_px, wrap_on,
	caret_on, drag_sel, drag_scroll, goal_active, drag_grab_y, scroll_x,
	scroll_y, goal_x, cap_h, width, height, mouse_x, mouse_y, mouse_buttons,
	caret_next_ms, note_until_ms, running, dirty, status_dirty, path, title, msg
$define %type np_app_t as struct np_app
$define %func np_window_open as function with args np_app_t *
$define %func np_window_close as procedure with args np_app_t *
$define %func np_window_resize as procedure with args np_app_t *, uint32_t,
	uint32_t
$define %func np_doc_init as function with args np_doc_t *, size_t
$define %func np_doc_free as procedure with args np_doc_t *
$define %func np_doc_set as procedure with args np_doc_t *, const char *, size_t
$define %func np_doc_insert as procedure with args np_doc_t *, const char *,
	size_t
$define %func np_doc_erase as procedure with args np_doc_t *, size_t, size_t
$define %func np_doc_replace_sel as procedure with args np_doc_t *, const char
	*, size_t
$define %func np_doc_undo as function with args np_doc_t *
$define %func np_doc_redo as function with args np_doc_t *
$define %func np_doc_can_undo as function with args const np_doc_t *
$define %func np_doc_can_redo as function with args const np_doc_t *
$define %func np_doc_select_all as procedure with args np_doc_t *
$define %func np_doc_selected as function with args const np_doc_t *, size_t *,
	size_t *
$define %func np_doc_sel_drop as procedure with args np_doc_t *
$define %func np_doc_move as procedure with args np_doc_t *, size_t, int
$define %func np_doc_move_word as procedure with args np_doc_t *, int
$define %func np_doc_move_line as procedure with args np_doc_t *, int, int
$define %func np_doc_move_doc as procedure with args np_doc_t *, int
$define %func np_doc_line_col as procedure with args const np_doc_t *, size_t,
	int32_t *, int32_t *
$define %func np_doc_lines as function with args const np_doc_t *
$define %func np_layout_build as procedure with args np_app_t *
$define %func np_layout_free as procedure with args np_layout_t *
$define %func np_layout_row_of as function with args const np_layout_t *, size_t
$define %func np_layout_line_col as procedure with args const np_app_t *,
	size_t, int32_t *, int32_t *
$define %func np_layout_row_x as function with args const np_app_t *, int32_t,
	size_t
$define %func np_layout_x_of as function with args const np_app_t *, size_t
$define %func np_layout_offset_at as function with args const np_app_t *,
	int32_t, int32_t
$define %func np_layout_goal_x as function with args const np_app_t *, int32_t,
	int32_t
$define %func np_view_draw as procedure with args np_app_t *
$define %func np_view_clamp as procedure with args np_app_t *
$define %func np_view_caret_visible as procedure with args np_app_t *
$define %func np_view_scrollbar_rect as procedure with args const np_app_t *,
	libg_rect_t *
$define %func np_view_thumb_rect as procedure with args const np_app_t *,
	libg_rect_t *
$define %func np_input_event as procedure with args np_app_t *, const
	sprot_event_t *
$define %func np_input_focus as procedure with args np_app_t *, int
$define %func np_file_new as procedure with args np_app_t *
$define %func np_file_open as procedure with args np_app_t *, const char *
$define %func np_file_save as function with args np_app_t *, const char *
$define %func np_file_refresh as procedure with args np_app_t *
$define %func np_file_sync as procedure with args np_app_t *
$define %func np_ui_create as function with args np_app_t *
$define %func np_ui_init as function with args np_app_t *
$define %func np_ui_free as procedure with args np_app_t *
$define %func np_ui_draw as procedure with args np_app_t *
$define %func np_ui_tick as procedure with args np_app_t *
$define %func np_ui_note as procedure with args np_app_t *, const char *
$define %func np_ui_ask as procedure with args np_app_t *, int
$define %func np_ui_pending_run as procedure with args np_app_t *
$define %func np_ui_font_step as procedure with args np_app_t *, int
$define %func np_ui_find_next as procedure with args np_app_t *
$define %func np_ui_find_show as procedure with args np_app_t *
$define %func np_ui_find_hide as procedure with args np_app_t *
$define %func np_ui_ask_path as procedure with args np_app_t *, int
$define %func np_ui_ask_run as procedure with args np_app_t *
$define %func np_ui_ask_cancel as procedure with args np_app_t *
$define %func np_ui_refresh as procedure with args np_app_t *
$define %func np_ui_request as procedure with args np_app_t *, int
$define %func np_now_ms as function with args void

*/

/* !SPACE!

$space %export np_window_open
$space %export np_window_close
$space %export np_window_resize
$space %export np_doc_init
$space %export np_doc_free
$space %export np_doc_set
$space %export np_doc_insert
$space %export np_doc_erase
$space %export np_doc_replace_sel
$space %export np_doc_undo
$space %export np_doc_redo
$space %export np_doc_can_undo
$space %export np_doc_can_redo
$space %export np_doc_select_all
$space %export np_doc_selected
$space %export np_doc_sel_drop
$space %export np_doc_move
$space %export np_doc_move_word
$space %export np_doc_move_line
$space %export np_doc_move_doc
$space %export np_doc_line_col
$space %export np_doc_lines
$space %export np_layout_build
$space %export np_layout_free
$space %export np_layout_row_of
$space %export np_layout_line_col
$space %export np_layout_row_x
$space %export np_layout_x_of
$space %export np_layout_offset_at
$space %export np_layout_goal_x
$space %export np_view_draw
$space %export np_view_clamp
$space %export np_view_caret_visible
$space %export np_view_scrollbar_rect
$space %export np_view_thumb_rect
$space %export np_input_event
$space %export np_input_focus
$space %export np_file_new
$space %export np_file_open
$space %export np_file_save
$space %export np_file_refresh
$space %export np_file_sync
$space %export np_ui_create
$space %export np_ui_init
$space %export np_ui_free
$space %export np_ui_draw
$space %export np_ui_tick
$space %export np_ui_note
$space %export np_ui_ask
$space %export np_ui_pending_run
$space %export np_ui_font_step
$space %export np_ui_find_next
$space %export np_ui_find_show
$space %export np_ui_find_hide
$space %export np_ui_ask_path
$space %export np_ui_ask_run
$space %export np_ui_ask_cancel
$space %export np_ui_refresh
$space %export np_ui_request
$space %export np_now_ms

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

#ifndef OTSOS_GUI_NOTEPAD_NOTEPAD_H
#define OTSOS_GUI_NOTEPAD_NOTEPAD_H

#include <libg.h>
#include <desktop_dialog.h>
#include <native.h>
#include <sprot/client.h>
#include <sprot/sprot.h>
#include <stddef.h>
#include <stdint.h>

#define NP_TITLE "Notepad"
#define NP_UI_XML "/usr/share/notepad/notepad.xml"
#define NP_DEF_W 880
#define NP_DEF_H 620
#define NP_POS_X 96
#define NP_POS_Y 56
#define NP_SURFACE_TRIES 100
#define NP_SURFACE_WAIT_MS 20
#define NP_POLL_MS 20
/* Bound queued input work so drawing and timers cannot be starved. */
#define NP_EVENT_BURST 32
#define NP_CARET_MS 500

/*
 * Document cap.  A notepad is not an IDE: the buffer is one fixed allocation
 * so that an edit can never fail halfway through for want of memory, and the
 * wrap index below is sized against it.  A file past this is refused with a
 * message rather than silently truncated.
 */
#define NP_TEXT_MAX (256u * 1024u)
#define NP_PATH_MAX 512
#define NP_MSG_MAX 160
#define NP_UNDO_MAX 128
/*
 * Every byte can occupy its own row; a final newline adds an empty row.
 * The limit covers the entire document even at the narrowest wrap width.
 * It is written out as a plain number because the row counters are signed.
 */
#define NP_ROW_MAX 262145

/*
 * Editor font sizes.  Nine is the smallest that still reads, thirty two the
 * largest a notepad window needs; the zoom buttons walk between them.
 */
#define NP_FONT_MIN 9
#define NP_FONT_MAX 32

#define NP_TAB_SPACES 4
#define NP_SCRATCH 512

/* Paper margins: the gutter holds line numbers, the pad keeps glyphs off it. */
#define NP_GUTTER_MIN 34
#define NP_GUTTER_PAD 8
#define NP_TEXT_PAD 6
#define NP_PAPER_PAD 6

#define NP_COLOR_BG 0xff1e1e1eU
#define NP_COLOR_PANEL 0xff2b2b2bU
#define NP_COLOR_PANEL_EDGE 0xff3f3f3fU
#define NP_COLOR_PAPER 0xfffbfbf8U
#define NP_COLOR_GUTTER 0xfff0efe9U
#define NP_COLOR_GUTTER_EDGE 0xffdedcd4U
#define NP_COLOR_GUTTER_TEXT 0xff9c9a92U
#define NP_COLOR_TEXT 0xff1b1b1bU
#define NP_COLOR_TEXT_MUTED 0xff5a5a5aU
#define NP_COLOR_SEL 0xffbcd7f5U
#define NP_COLOR_CARET 0xff202020U
#define NP_COLOR_SCROLL 0x40808080U
#define NP_COLOR_SCROLL_THUMB 0xff9a9a9aU
#define NP_COLOR_ACCENT 0xff60cdffU
#define NP_COLOR_WARN 0xffffb0b0U

#define NP_SCROLLBAR_W 12

typedef enum np_focus { NP_FOCUS_EDITOR = 0, NP_FOCUS_FIND } np_focus_t;

typedef enum np_ask { NP_ASK_NONE = 0, NP_ASK_OPEN, NP_ASK_SAVE } np_ask_t;

typedef enum np_pending {
	NP_PENDING_NONE = 0,
	NP_PENDING_NEW,
	NP_PENDING_OPEN,
	NP_PENDING_QUIT
} np_pending_t;

/*
 * One undoable edit.  An insert keeps the bytes it added, an erase keeps the
 * bytes it removed, and a replace keeps both, which is what typing over a
 * selection and pasting into one are.  Undo applies the inverse, redo the
 * original, so neither direction needs a second kind of record.
 */
typedef struct np_edit {
	size_t off;
	char *removed;
	size_t removed_len;
	char *added;
	size_t added_len;
} np_edit_t;

typedef struct np_doc {
	char *text; /* NP_TEXT_MAX + 1 bytes, NUL kept */
	size_t len;
	size_t cap;
	size_t caret;
	size_t anchor;
	int selected;
	int modified;
	np_edit_t *undo;
	int undo_top;
	np_edit_t *redo;
	int redo_top;
	/*
	 * Set while a run of plain typing is in progress, so a whole word lands
	 * in one undo step instead of one per letter.  Any other edit or any
	 * caret movement clears it.
	 */
	int typing;
} np_doc_t;

typedef struct np_row {
	size_t off;
	int32_t len;
	int32_t width;
	int32_t line;	/* 1-based logical line, shared by wrapped rows */
} np_row_t;

typedef struct np_layout {
	np_row_t *rows;
	int32_t nrows;
	int32_t nlines;
	int32_t cap;
	int32_t line_h;	  /* row advance, from the font's metrics */
	int32_t line_top; /* ascent used to place a row's glyphs */
	int32_t font_px;
	int32_t cell_w;	   /* width of one digit, for the gutter */
	int32_t gutter;	   /* line-number column, in pixels */
	int32_t content_w; /* width the wrap was computed for */
	int32_t width;	   /* widest row, for horizontal scroll */
	int32_t canvas_w;  /* canvas width the build saw */
	int wrap;
} np_layout_t;

typedef struct np_app {
	sprot_connection_t *conn;
	sprot_surface_t *surface;
	libg_context_t *ui;
	libg_elem_t *root;
	libg_elem_t *canvas;
	libg_elem_t *status;
	libg_elem_t *find_box;
	libg_elem_t *find_row;
	libg_elem_t *wrap;
	desktop_file_dialog_t *file_dialog;
	libg_elem_t *confirm;
	libg_elem_t *confirm_text;
	np_doc_t doc;
	np_layout_t lay;
	np_focus_t focus, ask_focus;
	np_pending_t pending;
	np_ask_t ask_kind;
	int font_px;
	int wrap_on;
	int caret_on;
	int drag_sel;
	int drag_scroll;
	int goal_active;
	int32_t drag_grab_y;
	int32_t scroll_x;
	int32_t scroll_y;
	int32_t goal_x;
	int32_t cap_h;
	uint32_t width;
	uint32_t height;
	int32_t mouse_x;
	int32_t mouse_y;
	uint32_t mouse_buttons;
	uint64_t caret_next_ms;
	uint64_t note_until_ms;
	int running;
	int dirty;
	int status_dirty;
	char path[NP_PATH_MAX];
	char title[NP_PATH_MAX + 32];
	char msg[NP_MSG_MAX];
} np_app_t;

int
np_window_open(np_app_t *app);
void
np_window_close(np_app_t *app);
void
np_window_resize(np_app_t *app, uint32_t width, uint32_t height);

int
np_doc_init(np_doc_t *doc, size_t cap);
void
np_doc_free(np_doc_t *doc);
void
np_doc_set(np_doc_t *doc, const char *text, size_t len);
void
np_doc_insert(np_doc_t *doc, const char *bytes, size_t len);
void
np_doc_erase(np_doc_t *doc, size_t off, size_t len);
void
np_doc_replace_sel(np_doc_t *doc, const char *bytes, size_t len);
int
np_doc_undo(np_doc_t *doc);
int
np_doc_redo(np_doc_t *doc);
int
np_doc_can_undo(const np_doc_t *doc);
int
np_doc_can_redo(const np_doc_t *doc);
void
np_doc_select_all(np_doc_t *doc);
int
np_doc_selected(const np_doc_t *doc, size_t *start, size_t *end);
void
np_doc_sel_drop(np_doc_t *doc);
void
np_doc_move(np_doc_t *doc, size_t off, int extend);
void
np_doc_move_word(np_doc_t *doc, int dir);
void
np_doc_move_line(np_doc_t *doc, int dir, int extend);
void
np_doc_move_doc(np_doc_t *doc, int dir);
void
np_doc_line_col(const np_doc_t *doc, size_t off, int32_t *line, int32_t *col);
int32_t
np_doc_lines(const np_doc_t *doc);

void
np_layout_build(np_app_t *app);
void
np_layout_free(np_layout_t *lay);
int32_t
np_layout_row_of(const np_layout_t *lay, size_t off);
void
np_layout_line_col(const np_app_t *app, size_t off, int32_t *line,
    int32_t *col);
int32_t
np_layout_row_x(const np_app_t *app, int32_t row, size_t off);
int32_t
np_layout_x_of(const np_app_t *app, size_t off);
size_t
np_layout_offset_at(const np_app_t *app, int32_t row, int32_t x);
size_t
np_layout_goal_x(const np_app_t *app, int32_t row, int32_t goal_x);

void
np_view_draw(np_app_t *app);
void
np_view_clamp(np_app_t *app);
void
np_view_caret_visible(np_app_t *app);
void
np_view_scrollbar_rect(const np_app_t *app, libg_rect_t *out);
void
np_view_thumb_rect(const np_app_t *app, libg_rect_t *out);

void
np_input_event(np_app_t *app, const sprot_event_t *event);
void
np_input_focus(np_app_t *app, int which);

void
np_file_new(np_app_t *app);
void
np_file_open(np_app_t *app, const char *path);
int
np_file_save(np_app_t *app, const char *path);
void
np_file_refresh(np_app_t *app);
void
np_file_sync(np_app_t *app);

int
np_ui_create(np_app_t *app);
int
np_ui_init(np_app_t *app);
void
np_ui_free(np_app_t *app);
void
np_ui_draw(np_app_t *app);
void
np_ui_tick(np_app_t *app);
void
np_ui_note(np_app_t *app, const char *text);
void
np_ui_ask(np_app_t *app, int pending);
void
np_ui_pending_run(np_app_t *app);
void
np_ui_font_step(np_app_t *app, int dir);
void
np_ui_find_next(np_app_t *app);
void
np_ui_find_show(np_app_t *app);
void
np_ui_find_hide(np_app_t *app);
void
np_ui_ask_path(np_app_t *app, int kind);
void
np_ui_ask_run(np_app_t *app);
void
np_ui_ask_cancel(np_app_t *app);
void
np_ui_refresh(np_app_t *app);
void
np_ui_request(np_app_t *app, int pending);
uint64_t
np_now_ms(void);

#endif
