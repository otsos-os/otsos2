/* !DEFINES!

$define %func fm_status_set as procedure with args fm_app *, const char *, ...
$define %func fm_action_activate as procedure with args fm_app *
$define %func fm_action_open as procedure with args fm_app *, int
$define %func fm_action_prompt_text as procedure with args fm_app *, const
	char *, size_t
$define %func fm_action_prompt_backspace as procedure with args fm_app *
$define %func fm_action_prompt_new_dir as procedure with args fm_app *
$define %func fm_action_prompt_rename as procedure with args fm_app *
$define %func fm_action_prompt_delete as procedure with args fm_app *
$define %func fm_action_prompt_cancel as procedure with args fm_app *
$define %func fm_action_prompt_accept as procedure with args fm_app *
$define %func fm_action_delete_path as function with args const char *
$define %func fm_action_delete_tree as function with args const char *
$define %func fm_action_menu_open as procedure with args fm_app *, int, int32_t,
    int32_t
$define %func fm_action_menu_close as procedure with args fm_app *
$define %func fm_action_menu_choose as procedure with args fm_app *, int

*/

/* !SPACE!

$space %export fm_status_set, fm_action_activate, fm_action_open
$space %export fm_action_prompt_text, fm_action_prompt_backspace
$space %export fm_action_prompt_new_dir, fm_action_prompt_rename
$space %export fm_action_prompt_delete, fm_action_prompt_cancel
$space %export fm_action_prompt_accept
$space %export fm_action_menu_open, fm_action_menu_close, fm_action_menu_choose
$space %internal fm_action_delete_tree
$space %internal fm_action_delete_path, fm_action_prompt_reset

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
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void
fm_status_set(fm_app_t *app, const char *fmt, ...)
{
	va_list ap;

	if (app == NULL || fmt == NULL) {
		return;
	}
	va_start(ap, fmt);
	(void)vsnprintf(app->status, sizeof(app->status), fmt, ap);
	va_end(ap);
	app->dirty = 1;
}

static void
fm_action_prompt_reset(fm_app_t *app)
{
	app->prompt = FM_PROMPT_NONE;
	app->prompt_rename = 0;
	app->prompt_target = -1;
	app->prompt_title[0] = '\0';
	app->prompt_hint[0] = '\0';
	app->prompt_buf[0] = '\0';
	app->prompt_len = 0;
	app->dirty = 1;
}

void
fm_action_open(fm_app_t *app, int index)
{
	fm_entry_t *entry;
	char full[FM_PATH_MAX];

	if (app == NULL || index < 0 || index >= app->entry_count) {
		return;
	}
	entry = &app->entries[index];
	if (fm_path_join(full, sizeof(full), app->cwd, entry->name) != 0) {
		fm_status_set(app, "Path too long");
		return;
	}
	fm_model_select(app, index);
	if (entry->type == API_FS_TYPE_DIR) {
		(void)fm_nav_open(app, full, 1);
		return;
	}
	if (app->picker_mode != FM_VIEW_BROWSE) {
		fm_picker_accept(app);
		return;
	}
	/*
	 * A regular file goes to whatever the registry associates with its
	 * extension; when no association matches, try launching the file
	 * itself as a program before reporting that no association exists.
	 */
	if (fm_assoc_launch(app, full, entry->name) == 0) {
		fm_status_set(app, "Opening %s", entry->name);
		return;
	}
	if (errno == ENOENT) {
		fm_status_set(app, "No association for %s", entry->name);
		return;
	}
	fm_status_set(app, "Cannot open %s: %s", entry->name, strerror(errno));
}

void
fm_action_activate(fm_app_t *app)
{
	if (app == NULL || app->selected < 0) {
		return;
	}
	fm_action_open(app, app->selected);
}

void
fm_action_prompt_text(fm_app_t *app, const char *text, size_t length)
{
	if (app == NULL || app->prompt != FM_PROMPT_NAME || text == NULL ||
	    length == 0 ||
	    (size_t)app->prompt_len + length >= sizeof(app->prompt_buf)) {
		return;
	}
	memcpy(app->prompt_buf + app->prompt_len, text, length);
	app->prompt_len += (int)length;
	app->prompt_buf[app->prompt_len] = '\0';
	app->dirty = 1;
}

void
fm_action_prompt_backspace(fm_app_t *app)
{
	if (app == NULL || app->prompt != FM_PROMPT_NAME) {
		return;
	}
	if (app->prompt_len <= 0) {
		return;
	}
	app->prompt_len = (int)libgUtf8Prev(app->prompt_buf,
	    (size_t)app->prompt_len);
	app->prompt_buf[app->prompt_len] = '\0';
	app->dirty = 1;
}

void
fm_action_prompt_new_dir(fm_app_t *app)
{
	if (app == NULL) {
		return;
	}
	app->prompt = FM_PROMPT_NAME;
	app->prompt_rename = 0;
	app->prompt_target = -1;
	(void)snprintf(
	    app->prompt_title, sizeof(app->prompt_title), "New folder");
	(void)snprintf(app->prompt_hint, sizeof(app->prompt_hint),
	    "Name of the folder to create:");
	(void)snprintf(app->prompt_buf, sizeof(app->prompt_buf), "New folder");
	app->prompt_len = (int)strlen(app->prompt_buf);
	app->menu_open = 0;
	app->dirty = 1;
}

void
fm_action_prompt_rename(fm_app_t *app)
{
	fm_entry_t *entry;

	if (app == NULL || app->selected < 0 ||
	    app->selected >= app->entry_count) {
		fm_status_set(app, "Select an item to rename");
		return;
	}
	entry = &app->entries[app->selected];
	app->prompt = FM_PROMPT_NAME;
	app->prompt_rename = 1;
	app->prompt_target = app->selected;
	(void)snprintf(app->prompt_title, sizeof(app->prompt_title), "Rename");
	(void)snprintf(app->prompt_hint, sizeof(app->prompt_hint),
	    "New name for %s:", entry->name);
	(void)snprintf(
	    app->prompt_buf, sizeof(app->prompt_buf), "%s", entry->name);
	app->prompt_len = (int)strlen(app->prompt_buf);
	app->menu_open = 0;
	app->dirty = 1;
}

void
fm_action_prompt_delete(fm_app_t *app)
{
	fm_entry_t *entry;

	if (app == NULL || app->selected < 0 ||
	    app->selected >= app->entry_count) {
		fm_status_set(app, "Select an item to delete");
		return;
	}
	entry = &app->entries[app->selected];
	app->prompt = FM_PROMPT_DELETE;
	app->prompt_rename = 0;
	app->prompt_target = app->selected;
	(void)snprintf(app->prompt_title, sizeof(app->prompt_title), "Delete");
	(void)snprintf(app->prompt_hint, sizeof(app->prompt_hint),
	    "Delete \"%s\"? This cannot be undone.", entry->name);
	(void)snprintf(
	    app->prompt_buf, sizeof(app->prompt_buf), "%s", entry->name);
	app->prompt_len = (int)strlen(app->prompt_buf);
	app->menu_open = 0;
	app->dirty = 1;
}

void
fm_action_prompt_cancel(fm_app_t *app)
{
	if (app == NULL) {
		return;
	}
	fm_action_prompt_reset(app);
}

static int
fm_action_delete_tree(const char *path)
{
	struct api_dirent batch[FM_DIRENT_BATCH];
	struct api_fs_stat st;
	char child[FM_PATH_MAX];
	uint32_t offset;
	int got, i, removed;

	offset = 0;
	for (;;) {
		got = fsListdirAt(path, offset, batch, FM_DIRENT_BATCH);
		if (got < 0) {
			return (-1);
		}
		if (got == 0) {
			break;
		}
		removed = 0;
		for (i = 0; i < got; i++) {
			if (strcmp(batch[i].name, ".") == 0 ||
			    strcmp(batch[i].name, "..") == 0) {
				continue;
			}
			if (fm_path_join(child, sizeof(child), path,
				batch[i].name) != 0) {
				errno = EINVAL;
				return (-1);
			}
			memset(&st, 0, sizeof(st));
			if (fsStat(child, &st, 0) != 0) {
				return (-1);
			}
			if (st.type == API_FS_TYPE_DIR) {
				if (fm_action_delete_tree(child) != 0) {
					return (-1);
				}
				removed = 1;
				continue;
			}
			if (fsUnlink(child) != 0) {
				return (-1);
			}
			removed = 1;
		}

		if (!removed) {
			break;
		}
		offset = 0;
	}
	if (dataDir(API_DATA_DIR_RMDIR, path, NULL) != 0) {
		return (-1);
	}
	return (0);
}

static int
fm_action_delete_path(const char *path)
{
	struct api_fs_stat st;

	if (path == NULL || path[0] == '\0' || strcmp(path, "/") == 0) {
		errno = EINVAL;
		return (-1);
	}
	memset(&st, 0, sizeof(st));
	if (fsStat(path, &st, 0) != 0) {
		return (-1);
	}
	if (st.type == API_FS_TYPE_DIR) {
		return (fm_action_delete_tree(path));
	}
	return (fsUnlink(path));
}

void
fm_action_prompt_accept(fm_app_t *app)
{
	char full[FM_PATH_MAX];
	char old_path[FM_PATH_MAX];
	char target[FM_NAME_MAX];
	char *name;
	int code;

	if (app == NULL || app->prompt == FM_PROMPT_NONE) {
		return;
	}
	if (app->prompt == FM_PROMPT_REPLACE) {
		app->picker_result = FM_VIEW_ACCEPTED;
		fm_action_prompt_reset(app);
		return;
	}
	name = app->prompt_buf;
	if (app->prompt == FM_PROMPT_DELETE) {
		if (fm_path_join(full, sizeof(full), app->cwd, name) != 0) {
			fm_status_set(app, "Path too long");
			return;
		}
		if (fm_action_delete_path(full) != 0) {
			code = errno;
			fm_status_set(
			    app, "Cannot delete %s: %s", name, strerror(code));
			return;
		}
		fm_action_prompt_reset(app);
		(void)fm_nav_open(app, app->cwd, 0);
		fm_status_set(app, "Deleted %s", name);
		return;
	}
	if (name[0] == '\0') {
		fm_status_set(app, "Name is empty");
		return;
	}
	if (strchr(name, '/') != NULL) {
		fm_status_set(app, "Name cannot contain '/'");
		return;
	}
	if (!app->prompt_rename) {
		if (fm_path_join(full, sizeof(full), app->cwd, name) != 0) {
			fm_status_set(app, "Path too long");
			return;
		}
		if (dataDir(API_DATA_DIR_MKDIR, full, NULL) != 0) {
			code = errno;
			fm_status_set(
			    app, "Cannot create %s: %s", name, strerror(code));
			return;
		}
		fm_action_prompt_reset(app);
		(void)fm_nav_open(app, app->cwd, 0);
		fm_status_set(app, "Created %s", name);
		return;
	}
	if (app->prompt_target < 0 || app->prompt_target >= app->entry_count) {
		fm_action_prompt_reset(app);
		return;
	}
	(void)snprintf(target, sizeof(target), "%s",
	    app->entries[app->prompt_target].name);
	if (strcmp(name, target) == 0) {
		fm_action_prompt_reset(app);
		return;
	}
	if (fm_path_join(old_path, sizeof(old_path), app->cwd, target) != 0 ||
	    fm_path_join(full, sizeof(full), app->cwd, name) != 0) {
		fm_status_set(app, "Path too long");
		return;
	}
	if (fsRename(old_path, full) != 0) {
		code = errno;
		fm_status_set(
		    app, "Cannot rename %s: %s", target, strerror(code));
		return;
	}
	fm_action_prompt_reset(app);
	(void)fm_nav_open(app, app->cwd, 0);
	fm_status_set(app, "Renamed %s to %s", target, name);
}

void
fm_action_menu_open(fm_app_t *app, int index, int32_t x, int32_t y)
{
	if (app == NULL) {
		return;
	}
	if (index >= 0 && index < app->entry_count) {
		fm_model_select(app, index);
	}
	app->menu_open = 1;
	app->menu_target = index;
	app->menu_x = x;
	app->menu_y = y;
	app->dirty = 1;
}

void
fm_action_menu_close(fm_app_t *app)
{
	if (app == NULL) {
		return;
	}
	app->menu_open = 0;
	app->dirty = 1;
}

void
fm_action_menu_choose(fm_app_t *app, int item)
{
	if (app == NULL) {
		return;
	}
	fm_action_menu_close(app);
	switch (item) {
	case FM_MENU_OPEN:
		fm_action_activate(app);
		break;
	case FM_MENU_RENAME:
		fm_action_prompt_rename(app);
		break;
	case FM_MENU_DELETE:
		fm_action_prompt_delete(app);
		break;
	case FM_MENU_NEW_DIR:
		fm_action_prompt_new_dir(app);
		break;
	default:
		break;
	}
}
