/* !DEFINES!

$define %func np_ui_create as function with args np_app *
$define %func np_ui_init as function with args np_app *
$define %func np_ui_free as procedure with args np_app *
$define %func np_ui_draw as procedure with args np_app *
$define %func np_ui_tick as procedure with args np_app *
$define %func np_ui_note as procedure with args np_app *, const char *
$define %func np_ui_request as procedure with args np_app *, int
$define %func np_ui_ask as procedure with args np_app *, int
$define %func np_ui_pending_run as procedure with args np_app *
$define %func np_ui_font_step as procedure with args np_app *, int
$define %func np_ui_find_next as procedure with args np_app *
$define %func np_ui_find_show as procedure with args np_app *
$define %func np_ui_find_hide as procedure with args np_app *
$define %func np_ui_ask_path as procedure with args np_app *, int
$define %func np_ui_ask_run as procedure with args np_app *
$define %func np_ui_ask_cancel as procedure with args np_app *

*/

/* !SPACE!

$space %internal np_ui_present, np_ui_bind, np_ui_rows_changed
$space %internal np_ui_on_new, np_ui_on_open, np_ui_on_save, np_ui_on_undo
$space %internal np_ui_on_redo, np_ui_on_find, np_ui_on_wrap
$space %internal np_ui_on_smaller, np_ui_on_larger
$space %internal np_ui_on_confirm_save, np_ui_on_confirm_discard
$space %internal np_ui_on_confirm_cancel, np_ui_confirm_text
$space %export np_ui_create, np_ui_init, np_ui_free, np_ui_draw, np_ui_tick
$space %export np_ui_note, np_ui_request, np_ui_ask, np_ui_pending_run
$space %export np_ui_font_step, np_ui_find_next, np_ui_find_show
$space %export np_ui_find_hide, np_ui_ask_path, np_ui_ask_run
$space %export np_ui_ask_cancel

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

/*
 * The window: LibG's XML tree for the chrome, and the two things the tree
 * cannot express - the document viewport and the unsaved-changes box.
 *
 * The editor is a Canvas in the XML, which takes part in the layout and paints
 * nothing, so the program owns every pixel inside it.  The confirm box is a
 * ContentDialog that is hidden until an action would lose text; it is the one
 * modal thing here, because silently discarding a document is the one thing a
 * notepad must never do.
 */

#include "notepad.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

#define NP_NOTE_MS	4000

/*
 * The handlers are static and defined below their use; the XML binding wants
 * them by address, so they are declared here in the order the toolbar has
 * them.
 */
static void	np_ui_on_new(libg_elem_t *elem, void *userdata);
static void	np_ui_on_open(libg_elem_t *elem, void *userdata);
static void	np_ui_on_save(libg_elem_t *elem, void *userdata);
static void	np_ui_on_undo(libg_elem_t *elem, void *userdata);
static void	np_ui_on_redo(libg_elem_t *elem, void *userdata);
static void	np_ui_on_find(libg_elem_t *elem, void *userdata);
static void	np_ui_on_wrap(libg_elem_t *elem, void *userdata);
static void	np_ui_on_smaller(libg_elem_t *elem, void *userdata);
static void	np_ui_on_larger(libg_elem_t *elem, void *userdata);
static void	np_ui_on_confirm_save(libg_elem_t *elem, void *userdata);
static void	np_ui_on_confirm_discard(libg_elem_t *elem, void *userdata);
static void	np_ui_on_confirm_cancel(libg_elem_t *elem, void *userdata);

static int
np_ui_present(void *userdata, const struct srapi_region *region)
{
	sprot_surface_t	*surface;

	surface = (sprot_surface_t *)userdata;
	if (surface == NULL) {
		return (-1);
	}
	if (region != NULL) {
		if (sprot_damage(surface, (int32_t)region->x,
		    (int32_t)region->y, region->width, region->height) != 0) {
			return (-1);
		}
	} else if (sprot_damage(surface, 0, 0,
	    sprot_surface_width(surface), sprot_surface_height(surface)) != 0) {
		return (-1);
	}
	return (sprot_commit(surface));
}

int
np_ui_create(np_app_t *app)
{
	libg_style_t	style;

	np_ui_free(app);
	libgDefaultStyle(&style);
	style.background = NP_COLOR_BG;
	style.panel = NP_COLOR_PANEL;
	style.panel_border = NP_COLOR_PANEL_EDGE;
	style.text = 0xffffffffU;
	style.text_muted = 0xffc5c5c5U;
	style.accent = NP_COLOR_ACCENT;
	if (libgCreateForTarget(sprot_surface_pixels(app->surface),
	    app->width, app->height, sprot_surface_stride(app->surface),
	    np_ui_present, app->surface, &style, &app->ui) != LIBG_OK ||
	    app->ui == NULL) {
		app->ui = NULL;
		return (-1);
	}
	return (0);
}

/*
 * Binds one named element to one handler.  A name the XML does not have is
 * not an error: the tree is data, and a build without a button should still
 * run - the keyboard shortcuts do not need the chrome at all.
 */
static void
np_ui_bind(np_app_t *app, const char *name, libg_click_fn fn)
{
	libg_elem_t	*elem;

	elem = libgElemFind(app->root, name);
	if (elem != NULL) {
		libgElemOnClick(elem, fn, app);
	}
}

int
np_ui_init(np_app_t *app)
{
	int	rc;

	if (app->ui == NULL) {
		return (-1);
	}
	rc = libgLoadXmlFile(app->ui, NP_UI_XML, &app->root);
	if (rc != LIBG_OK || app->root == NULL) {
		return (-1);
	}
	app->canvas = libgElemFind(app->root, "editor");
	app->status = libgElemFind(app->root, "status");
	app->find_box = libgElemFind(app->root, "box_find");
	app->find_row = libgElemFind(app->root, "findrow");
	app->wrap = libgElemFind(app->root, "toggle_wrap");
	app->confirm = libgElemFind(app->root, "confirm");
	app->confirm_text = libgElemFind(app->root, "confirm_text");
	if (app->canvas == NULL || app->status == NULL ||
	    app->confirm == NULL) {
		return (-1);
	}
	libgElemSetVisible(app->confirm, 0);
	if (app->find_row != NULL) {
		libgElemSetVisible(app->find_row, 0);
	}
	if (app->wrap != NULL) {
		libgToggleSet(app->wrap, app->wrap_on);
	}
	np_ui_bind(app, "btn_new", np_ui_on_new);
	np_ui_bind(app, "btn_open", np_ui_on_open);
	np_ui_bind(app, "btn_save", np_ui_on_save);
	np_ui_bind(app, "btn_undo", np_ui_on_undo);
	np_ui_bind(app, "btn_redo", np_ui_on_redo);
	np_ui_bind(app, "btn_find", np_ui_on_find);
	np_ui_bind(app, "toggle_wrap", np_ui_on_wrap);
	np_ui_bind(app, "btn_smaller", np_ui_on_smaller);
	np_ui_bind(app, "btn_larger", np_ui_on_larger);
	np_ui_bind(app, "btn_confirm_save", np_ui_on_confirm_save);
	np_ui_bind(app, "btn_confirm_discard", np_ui_on_confirm_discard);
	np_ui_bind(app, "btn_confirm_cancel", np_ui_on_confirm_cancel);
	libgHostSetRoot(app->ui, app->root);
	return (0);
}

void
np_ui_free(np_app_t *app)
{
	desktopFileDialogClose(app->file_dialog);
	app->file_dialog = NULL;
	if (app->ui != NULL) {
		libgDestroy(app->ui);
		app->ui = NULL;
	}
	app->root = NULL;
	app->canvas = NULL;
	app->status = NULL;
	app->find_box = NULL;
	app->find_row = NULL;
	app->wrap = NULL;
	app->confirm = NULL;
	app->confirm_text = NULL;
}

void
np_ui_draw(np_app_t *app)
{
	if (app->ui == NULL) {
		return;
	}
	(void)libgBegin(app->ui, NP_COLOR_BG);
	if (app->pending == NP_PENDING_NONE) {
		np_view_draw(app);
	}
	(void)libgPresent(app->ui);
}

void
np_ui_tick(np_app_t *app)
{
	uint64_t	now;
	libg_rect_t	box;

	if (app->ui == NULL) {
		return;
	}
	if (app->file_dialog != NULL) {
		if (desktopFileDialogNeedsPaint(app->file_dialog)) {
			(void)desktopFileDialogDraw(app->file_dialog);
		}
		np_ui_ask_run(app);
	}
	now = np_now_ms();
	if (app->file_dialog == NULL &&
	    (sprot_surface_state(app->surface) & SPROT_SURFACE_STATE_FOCUSED) &&
	    now >= app->caret_next_ms) {
		app->caret_on = app->caret_on == 0;
		app->caret_next_ms = now + NP_CARET_MS;
		app->dirty = 1;
	}
	if (app->msg[0] != '\0' && now >= app->note_until_ms) {
		app->msg[0] = '\0';
		np_file_refresh(app);
		app->dirty = 1;
	}
	/*
	 * The canvas is arranged inside libgPresent(), so its bounds are only
	 * known one frame after the tree is loaded or the window resized.  The
	 * layout is rebuilt here, where the width it must wrap for exists.
	 */
	if (app->canvas != NULL) {
		box = libgElemBounds(app->canvas);
		if (box.width != app->lay.canvas_w) {
			np_layout_build(app);
			np_file_refresh(app);
			app->dirty = 1;
		}
	}
}

void
np_ui_note(np_app_t *app, const char *text)
{
	if (text == NULL) {
		return;
	}
	snprintf(app->msg, sizeof(app->msg), "%s", text);
	app->note_until_ms = np_now_ms() + NP_NOTE_MS;
	np_file_refresh(app);
	app->dirty = 1;
}

static const char *
np_ui_confirm_text(int pending)
{
	switch (pending) {
	case NP_PENDING_NEW:
		return ("This file has unsaved changes.  Start a new one?");
	case NP_PENDING_OPEN:
		return ("This file has unsaved changes.  Open another one?");
	case NP_PENDING_QUIT:
		return ("This file has unsaved changes.  Close the notepad?");
	default:
		return ("Unsaved changes.");
	}
}

void
np_ui_ask(np_app_t *app, int pending)
{
	if (pending == NP_PENDING_NONE) {
		app->pending = NP_PENDING_NONE;
		if (app->confirm != NULL) {
			libgElemSetVisible(app->confirm, 0);
		}
		app->dirty = 1;
		return;
	}
	app->pending = (np_pending_t)pending;
	if (app->confirm_text != NULL) {
		libgElemSetText(app->confirm_text,
		    np_ui_confirm_text(pending));
	}
	if (app->confirm != NULL) {
		libgElemSetVisible(app->confirm, 1);
	}
	app->dirty = 1;
}

void
np_ui_request(np_app_t *app, int pending)
{
	if (app->doc.modified) {
		np_ui_ask(app, pending);
		return;
	}
	app->pending = (np_pending_t)pending;
	np_ui_pending_run(app);
}

void
np_ui_pending_run(np_app_t *app)
{
	np_pending_t	what;

	what = app->pending;
	np_ui_ask(app, NP_PENDING_NONE);
	switch (what) {
	case NP_PENDING_NEW:
		np_file_new(app);
		break;
	case NP_PENDING_OPEN:
		np_ui_ask_path(app, NP_ASK_OPEN);
		break;
	case NP_PENDING_QUIT:
		app->running = 0;
		break;
	default:
		break;
	}
}

void
np_ui_font_step(np_app_t *app, int dir)
{
	int	next;

	next = app->font_px + dir;
	if (next < NP_FONT_MIN) {
		next = NP_FONT_MIN;
	}
	if (next > NP_FONT_MAX) {
		next = NP_FONT_MAX;
	}
	if (next == app->font_px) {
		np_ui_note(app, dir < 0 ? "Smallest size" : "Largest size");
		return;
	}
	app->font_px = next;
	np_layout_build(app);
	np_view_caret_visible(app);
	np_file_refresh(app);
	app->dirty = 1;
}

void
np_ui_ask_path(np_app_t *app, int kind)
{
	desktop_file_options_t options;
	char message[NP_MSG_MAX];

	if (app->file_dialog != NULL) {
		return;
	}
	desktopFileOptionsInit(&options,
	    kind == NP_ASK_OPEN ? DESKTOP_FILE_OPEN : DESKTOP_FILE_SAVE);
	options.title =
	    kind == NP_ASK_OPEN ? "Open text file" : "Save text file";
	options.initial_path = app->path[0] != '\0' ? app->path : "/";
	options.default_name =
	    app->path[0] == '\0' && kind == NP_ASK_SAVE ? "untitled.txt" : NULL;
	options.patterns = "*.txt;*.c;*.h;*.md;*.log;*.conf;*.ini;*.xml;"
			   "*.json;*.toml;*.hive;*.sh";
	options.filter_name = "Text files";
	options.default_extension = "txt";
	if (desktopFileDialogOpen(app->surface, &options, &app->file_dialog) !=
	    0) {
		snprintf(message, sizeof(message),
		    "Cannot open file dialog: %s", strerror(errno));
		np_ui_note(app, message);
		return;
	}
	app->ask_kind = (np_ask_t)kind;
	app->ask_focus = app->focus;
	libgSetWindowState(app->ui, 0, 0);
	app->caret_on = 0;
	app->mouse_buttons = 0;
	app->drag_sel = app->drag_scroll = 0;
	app->dirty = 1;
}

void
np_ui_ask_cancel(np_app_t *app)
{
	desktopFileDialogClose(app->file_dialog);
	app->file_dialog = NULL;
	libgSetWindowState(app->ui, 0, 1);
	app->ask_kind = NP_ASK_NONE;
	/*
	 * A save that was asked for by "you have unsaved changes" is abandoned
	 * here, which is what Cancel on that dialog means too: the document
	 * stays exactly as it is.
	 */
	if (app->pending != NP_PENDING_NONE) {
		np_ui_ask(app, NP_PENDING_NONE);
	}
	app->mouse_buttons = 0;
	np_input_focus(app, app->ask_focus);
	app->dirty = 1;
}

void
np_ui_ask_run(np_app_t *app)
{
	char path[NP_PATH_MAX], message[NP_MSG_MAX];
	np_ask_t kind;
	int result, error;

	result = desktopFileDialogPoll(app->file_dialog, path, sizeof(path));
	if (result == DESKTOP_FILE_PENDING) {
		return;
	}
	if (result != DESKTOP_FILE_ACCEPTED) {
		error = errno;
		np_ui_ask_cancel(app);
		if (result < 0) {
			snprintf(message, sizeof(message), "File selection: %s",
			    strerror(error));
			np_ui_note(app, message);
		}
		return;
	}
	kind = app->ask_kind;
	desktopFileDialogClose(app->file_dialog);
	app->file_dialog = NULL;
	libgSetWindowState(app->ui, 0, 1);
	app->ask_kind = NP_ASK_NONE;
	app->mouse_buttons = 0;
	np_input_focus(app, app->ask_focus);
	app->dirty = 1;
	if (kind == NP_ASK_OPEN) {
		np_file_open(app, path);
	} else if (np_file_save(app, path) == 0) {
		if (app->pending != NP_PENDING_NONE) {
			np_ui_pending_run(app);
		}
	} else {
		np_ui_ask(app, NP_PENDING_NONE);
	}
}

/*
 * Showing or hiding the find row changes the editor's height but not the
 * width the wrap was computed for, so the layout is only re-clamped and the
 * frame repainted.
 */
static void
np_ui_rows_changed(np_app_t *app)
{
	np_view_clamp(app);
	np_file_refresh(app);
	app->dirty = 1;
}

void
np_ui_find_show(np_app_t *app)
{
	if (app->find_row != NULL) {
		libgElemSetVisible(app->find_row, 1);
	}
	np_input_focus(app, NP_FOCUS_FIND);
	np_ui_rows_changed(app);
}

void
np_ui_find_hide(np_app_t *app)
{
	if (app->find_row != NULL) {
		libgElemSetVisible(app->find_row, 0);
	}
	if (app->focus == NP_FOCUS_FIND) {
		np_input_focus(app, NP_FOCUS_EDITOR);
	}
	np_ui_rows_changed(app);
}

void
np_ui_find_next(np_app_t *app)
{
	const char	*needle;
	char		*hit;

	needle = libgElemText(app->find_box);
	if (needle == NULL || needle[0] == '\0') {
		np_ui_note(app, "Type what to look for in the Find field");
		np_ui_find_show(app);
		return;
	}
	hit = strstr(app->doc.text + app->doc.caret, needle);
	if (hit == NULL && app->doc.caret != 0) {
		hit = strstr(app->doc.text, needle);
		if (hit != NULL) {
			np_ui_note(app, "Searched on from the top");
		}
	}
	if (hit == NULL) {
		char	msg[NP_MSG_MAX];

		snprintf(msg, sizeof(msg), "Not found: %s", needle);
		np_ui_note(app, msg);
		return;
	}
	app->doc.anchor = (size_t)(hit - app->doc.text);
	app->doc.caret = app->doc.anchor + strlen(needle);
	app->doc.selected = 1;
	app->goal_active = 0;
	np_view_caret_visible(app);
	app->caret_on = 1;
	app->caret_next_ms = np_now_ms() + NP_CARET_MS;
	np_file_refresh(app);
	app->dirty = 1;
}

static void
np_ui_on_new(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	np_ui_request((np_app_t *)userdata, NP_PENDING_NEW);
}

static void
np_ui_on_open(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	np_ui_request((np_app_t *)userdata, NP_PENDING_OPEN);
}

static void
np_ui_on_save(libg_elem_t *elem, void *userdata)
{
	np_app_t	*app;

	(void)elem;
	app = (np_app_t *)userdata;
	if (app->path[0] == '\0') {
		np_ui_ask_path(app, NP_ASK_SAVE);
		return;
	}
	(void)np_file_save(app, app->path);
}

static void
np_ui_on_undo(libg_elem_t *elem, void *userdata)
{
	np_app_t	*app;

	(void)elem;
	app = (np_app_t *)userdata;
	if (np_doc_undo(&app->doc) != 0) {
		np_ui_note(app, "Nothing to undo");
		return;
	}
	np_layout_build(app);
	np_view_caret_visible(app);
	np_file_refresh(app);
	app->dirty = 1;
}

static void
np_ui_on_redo(libg_elem_t *elem, void *userdata)
{
	np_app_t	*app;

	(void)elem;
	app = (np_app_t *)userdata;
	if (np_doc_redo(&app->doc) != 0) {
		np_ui_note(app, "Nothing to redo");
		return;
	}
	np_layout_build(app);
	np_view_caret_visible(app);
	np_file_refresh(app);
	app->dirty = 1;
}

/*
 * The button does the one thing that is still missing: while the row is
 * hidden it brings it up, and once it is up it searches.
 */
static void
np_ui_on_find(libg_elem_t *elem, void *userdata)
{
	np_app_t	*app;

	(void)elem;
	app = (np_app_t *)userdata;
	if (app->find_row != NULL && app->focus != NP_FOCUS_FIND) {
		np_ui_find_show(app);
		return;
	}
	np_ui_find_next(app);
}

static void
np_ui_on_wrap(libg_elem_t *elem, void *userdata)
{
	np_app_t	*app;

	app = (np_app_t *)userdata;
	app->wrap_on = libgToggleChecked(elem) != 0;
	app->scroll_x = 0;
	app->goal_active = 0;
	np_layout_build(app);
	np_view_caret_visible(app);
	np_file_refresh(app);
	app->dirty = 1;
}

static void
np_ui_on_smaller(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	np_ui_font_step((np_app_t *)userdata, -1);
}

static void
np_ui_on_larger(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	np_ui_font_step((np_app_t *)userdata, 1);
}

static void
np_ui_on_confirm_save(libg_elem_t *elem, void *userdata)
{
	np_app_t	*app;

	(void)elem;
	app = (np_app_t *)userdata;
	if (app->path[0] == '\0') {
		/* The pending action survives: it runs once a name is given. */
		libgElemSetVisible(app->confirm, 0);
		np_ui_ask_path(app, NP_ASK_SAVE);
		return;
	}
	if (np_file_save(app, app->path) == 0) {
		np_ui_pending_run(app);
		return;
	}
	/* Nothing was written, so the action that asked is abandoned. */
	np_ui_ask(app, NP_PENDING_NONE);
}

static void
np_ui_on_confirm_discard(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	np_ui_pending_run((np_app_t *)userdata);
}

static void
np_ui_on_confirm_cancel(libg_elem_t *elem, void *userdata)
{
	(void)elem;
	np_ui_ask((np_app_t *)userdata, NP_PENDING_NONE);
}
