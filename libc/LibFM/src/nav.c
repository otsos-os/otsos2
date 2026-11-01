/* !DEFINES!

$define %func fm_nav_open as function with args fm_app *, const char *, int
$define %func fm_nav_back as function with args fm_app *
$define %func fm_nav_forward as function with args fm_app *
$define %func fm_nav_up as function with args fm_app *
$define %func fm_nav_history_push as procedure with args fm_app *, const char *
$define %func fm_nav_restore_selection as procedure with args fm_app *, const
    char *

*/

/* !SPACE!

$space %export fm_nav_open, fm_nav_back, fm_nav_forward, fm_nav_up
$space %internal fm_nav_history_push, fm_nav_restore_selection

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

#include <errno.h>
#include <stdio.h>
#include <string.h>

static void
fm_nav_history_push(fm_app_t *app, const char *path)
{
	int i;

	if (app == NULL || path == NULL || path[0] == '\0') {
		return;
	}
	if (app->history_count > 0 && app->history_pos >= 0 &&
	    app->history_pos < app->history_count &&
	    strcmp(app->history[app->history_pos], path) == 0) {
		return;
	}
	/* A new branch invalidates everything ahead of the cursor. */
	app->history_count = app->history_pos + 1;
	if (app->history_count == FM_HISTORY_MAX) {
		for (i = 1; i < FM_HISTORY_MAX; i++) {
			memcpy(
			    app->history[i - 1], app->history[i], FM_PATH_MAX);
		}
		app->history_count--;
	}
	(void)snprintf(
	    app->history[app->history_count], FM_PATH_MAX, "%s", path);
	app->history_count++;
	app->history_pos = app->history_count - 1;
}

static void
fm_nav_restore_selection(fm_app_t *app, const char *name)
{
	int i;

	if (app == NULL || name == NULL || name[0] == '\0') {
		return;
	}
	for (i = 0; i < app->entry_count; i++) {
		if (strcmp(app->entries[i].name, name) == 0) {
			fm_model_select(app, i);
			fm_model_ensure_visible(app, i);
			return;
		}
	}
}

int
fm_nav_open(fm_app_t *app, const char *path, int push_history)
{
	char normalized[FM_PATH_MAX];
	char previous[FM_NAME_MAX];
	int selected, loaded;

	if (app == NULL || path == NULL) {
		errno = EINVAL;
		return (-1);
	}
	if (strlen(path) >= sizeof(normalized)) {
		errno = ENAMETOOLONG;
		fm_status_set(app, "Path is too long");
		return (-1);
	}
	if (path[0] != '/' && path[0] != '\0') {
		if (fm_path_join(
			normalized, sizeof(normalized), app->cwd, path) != 0) {
			fm_status_set(app, "Path is too long");
			return (-1);
		}
	} else {
		(void)snprintf(normalized, sizeof(normalized), "%s", path);
	}
	if (fm_path_normalize(normalized, sizeof(normalized)) != 0) {
		fm_status_set(app, "Path is too long");
		return (-1);
	}
	previous[0] = '\0';
	selected = app->selected;
	if (selected >= 0 && selected < app->entry_count) {
		(void)snprintf(previous, sizeof(previous), "%s",
		    app->entries[selected].name);
	}
	loaded = fm_model_load(app, normalized);
	if (loaded < 0) {
		fm_status_set(
		    app, "Cannot open %s: %s", normalized, strerror(errno));
		return (-1);
	}
	(void)snprintf(app->cwd, sizeof(app->cwd), "%s", normalized);
	if (push_history) {
		fm_nav_history_push(app, app->cwd);
	}
	fm_nav_restore_selection(app, previous);
	fm_model_clamp_scroll(app);
	(void)fm_model_dirs_reload(app);
	fm_status_set(app, "%d item%s", loaded, loaded == 1 ? "" : "s");
	app->menu_open = 0;
	app->last_click_index = -1;
	snprintf(
	    app->picker_location, sizeof(app->picker_location), "%s", app->cwd);
	app->dirty = 1;
	return (0);
}

int
fm_nav_back(fm_app_t *app)
{
	char target[FM_PATH_MAX];

	if (app == NULL || app->history_pos <= 0) {
		return (-1);
	}
	(void)snprintf(
	    target, sizeof(target), "%s", app->history[app->history_pos - 1]);
	if (fm_nav_open(app, target, 0) != 0) {
		return (-1);
	}
	app->history_pos--;
	return (0);
}

int
fm_nav_forward(fm_app_t *app)
{
	char target[FM_PATH_MAX];

	if (app == NULL || app->history_pos + 1 >= app->history_count) {
		return (-1);
	}
	(void)snprintf(
	    target, sizeof(target), "%s", app->history[app->history_pos + 1]);
	if (fm_nav_open(app, target, 0) != 0) {
		return (-1);
	}
	app->history_pos++;
	return (0);
}

int
fm_nav_up(fm_app_t *app)
{
	char parent[FM_PATH_MAX];

	if (app == NULL) {
		return (-1);
	}
	if (fm_path_parent(parent, sizeof(parent), app->cwd) != 0) {
		return (-1);
	}
	if (strcmp(parent, app->cwd) == 0) {
		return (0);
	}
	return (fm_nav_open(app, parent, 1));
}
