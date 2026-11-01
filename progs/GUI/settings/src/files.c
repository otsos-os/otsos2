/* !DEFINES!
$define %func settings_file_event as function with args event, userdata
$define %func settings_file_draw as function with args userdata
$define %func settings_file_open as procedure with args app, destination,
	capacity, options, editor, kind
$define %func settingsFileInit as procedure with args app
$define %func settingsFileTick as procedure with args app
$define %func settingsFileClose as procedure with args app
$define %func settingsBrowseFont as procedure with args element, userdata
$define %func settingsBrowseProgram as procedure with args element, userdata
$define %func settingsBrowseIcon as procedure with args element, userdata
$define %func settingsBrowseKeyMap as procedure with args element, userdata
$define %func settingsBrowseWallpaper as procedure with args element, userdata
*/
/* !SPACE!
$space %internal settings_file_event, settings_file_draw, settings_file_open
$space %export settingsFileInit, settingsFileTick, settingsFileClose
$space %export settingsBrowseFont, settingsBrowseProgram, settingsBrowseIcon
$space %export settingsBrowseKeyMap
$space %export settingsBrowseWallpaper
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

#include "settings.h"

#include <errno.h>
#include <libg_window_sprot.h>
#include <string.h>

static int
settings_file_event(const sprot_event_t *event, void *userdata)
{
	settings_app_t *app;

	app = userdata;
	if (app->file_dialog != NULL &&
	    desktopFileDialogEvent(app->file_dialog, event)) {
		return (1);
	}
	return (settingsKeyMapsEvent(event, app));
}

static int
settings_file_draw(void *userdata)
{
	settings_app_t *app;

	app = userdata;
	if (app->file_dialog == NULL) {
		return (0);
	}
	if (desktopFileDialogNeedsPaint(app->file_dialog)) {
		(void)desktopFileDialogDraw(app->file_dialog);
	}
	return (0);
}

void
settingsFileInit(settings_app_t *app)
{
	libgWindowSetHandlers(
	    app->window, settings_file_event, settings_file_draw, app);
}

void
settingsFileClose(settings_app_t *app)
{
	desktopFileDialogClose(app->file_dialog);
	app->file_dialog = NULL;
	libgSetWindowState(libgWindowContext(app->window), 0, 1);
	app->file_destination = NULL;
}

static void
settings_file_open(settings_app_t *app, char *destination, size_t capacity,
    desktop_file_options_t *options, int editor, int kind)
{
	if (app->file_dialog != NULL) {
		return;
	}
	if (destination[0] != '\0') {
		options->initial_path = destination;
	}
	if (desktopFileDialogOpen(libgWindowSurface(app->window), options,
		&app->file_dialog) != 0) {
		settingsError(app, "Cannot open file selection");
		return;
	}
	libgSetWindowState(libgWindowContext(app->window), 0, 0);
	app->file_destination = destination;
	app->file_capacity = capacity;
	app->file_editor = editor;
	app->file_kind = kind;
}

void
settingsFileTick(settings_app_t *app)
{
	char path[DESKTOP_FILE_PATH_MAX];
	size_t length;
	int result, error;

	if (app->file_dialog == NULL) {
		return;
	}
	result = desktopFileDialogPoll(app->file_dialog, path, sizeof(path));
	if (result == DESKTOP_FILE_PENDING) {
		return;
	}
	error = errno;
	desktopFileDialogClose(app->file_dialog);
	app->file_dialog = NULL;
	libgSetWindowState(libgWindowContext(app->window), 0, 1);
	if (result < 0) {
		errno = error;
		settingsError(app, "Cannot select file");
	} else if (result == DESKTOP_FILE_ACCEPTED) {
		length = strlen(path);
		if (length >= app->file_capacity) {
			settingsNote(app, "The selected path is too long.");
		} else {
			memcpy(app->file_destination, path, length + 1);
			if (app->file_kind == 1) {
				settingsFontEdit(NULL, app);
			} else if (app->file_kind == 2) {
				settingsCustomizationEdit(NULL, app);
			} else if (app->file_editor >= 0) {
				app->editors[app->file_editor].dirty = 1;
				settingsNote(
				    app, "File selected. Click Save to apply.");
			}
		}
	}
	app->file_destination = NULL;
	(void)libgXmlRefresh(libgWindowRoot(app->window));
	libgInvalidateAll(libgWindowContext(app->window));
}

void
settingsBrowseFont(libg_elem_t *elem, void *userdata)
{
	desktop_file_options_t options;
	settings_app_t *app;

	(void)elem;
	app = userdata;
	desktopFileOptionsInit(&options, DESKTOP_FILE_OPEN);
	options.title = "Choose an interface font";
	options.initial_path = "/usr/fonts";
	options.patterns = "*.ttf;*.otf";
	options.filter_name = "Font files";
	settings_file_open(
	    app, app->font_path, sizeof(app->font_path), &options, -1, 1);
}

void
settingsBrowseProgram(libg_elem_t *elem, void *userdata)
{
	desktop_file_options_t options;
	settings_app_t *app;
	settings_editor_t *editor;
	int index;

	(void)elem;
	app = userdata;
	index = app->page - 3;
	if (index < 0 || index >= SETTINGS_EDITOR_COUNT) {
		return;
	}
	editor = &app->editors[index];
	desktopFileOptionsInit(&options, DESKTOP_FILE_OPEN);
	options.title = "Choose a program";
	options.initial_path = "/usr/bin";
	settings_file_open(app, editor->draft.path, sizeof(editor->draft.path),
	    &options, index, 0);
}

void
settingsBrowseIcon(libg_elem_t *elem, void *userdata)
{
	desktop_file_options_t options;
	settings_app_t *app;
	settings_editor_t *editor;
	int index;

	(void)elem;
	app = userdata;
	index = app->page - 3;
	if (index < 0 || index >= SETTINGS_EDITOR_COUNT) {
		return;
	}
	editor = &app->editors[index];
	desktopFileOptionsInit(&options, DESKTOP_FILE_OPEN);
	options.title = "Choose an icon";
	options.initial_path = "/usr/icons/programs";
	options.patterns = "*.svg;*.png;*.jpg;*.jpeg";
	options.filter_name = "Images";
	settings_file_open(app, editor->draft.icon, sizeof(editor->draft.icon),
	    &options, index, 0);
}

void
settingsBrowseWallpaper(libg_elem_t *elem, void *userdata)
{
	desktop_file_options_t options;
	settings_app_t *app;

	(void)elem;
	app = userdata;
	desktopFileOptionsInit(&options, DESKTOP_FILE_OPEN);
	options.title = "Choose a desktop image";
	options.patterns = "*.png;*.jpg;*.jpeg;*.svg";
	options.filter_name = "Images";
	settings_file_open(app, app->appearance.wallpaper,
	    sizeof(app->appearance.wallpaper), &options, -1, 2);
}

void
settingsBrowseKeyMap(libg_elem_t *elem, void *userdata)
{
	desktop_file_options_t options;
	settings_app_t *app;

	(void)elem;
	app = userdata;
	desktopFileOptionsInit(&options, DESKTOP_FILE_OPEN);
	options.title = "Choose a keyboard layout";
	options.patterns = "*.kmap";
	options.filter_name = "Keyboard layouts";
	settings_file_open(app, app->keymap_draft.path,
	    sizeof(app->keymap_draft.path), &options, -1, 0);
}
