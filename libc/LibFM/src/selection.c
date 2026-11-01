/* !DEFINES!
$define %func fm_picker_matches as function with args app, name, type
$define %func fm_picker_accept as procedure with args app
$define %func fm_picker_cancel as procedure with args app
$define %func fm_picker_selected as procedure with args app
$define %func fm_picker_key as function with args app, event
$define %func fm_picker_text as procedure with args app, text, length
$define %func fm_picker_hit as function with args app, x, y
$define %func fm_picker_rect as procedure with args app, part, out rectangle
$define %func picker_pattern as function with args name, pattern, end
*/
/* !SPACE!
$space %internal picker_pattern
$space %export fm_picker_matches, fm_picker_accept, fm_picker_cancel
$space %export fm_picker_selected, fm_picker_key, fm_picker_hit, fm_picker_rect
$space %export fm_picker_text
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

#include "fm_internal.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

static int
picker_pattern(const char *name, const char *pattern, const char *end)
{
	const char *star, *restart;
	unsigned char a, b;

	star = restart = NULL;
	while (*name != '\0') {
		a = (unsigned char)*name;
		b = pattern < end ? (unsigned char)*pattern : 0;
		if (a >= 'A' && a <= 'Z') {
			a += 'a' - 'A';
		}
		if (b >= 'A' && b <= 'Z') {
			b += 'a' - 'A';
		}
		if (b == '?' || (b != 0 && a == b)) {
			name++;
			pattern++;
		} else if (b == '*') {
			star = ++pattern;
			restart = name;
		} else if (star != NULL) {
			pattern = star;
			name = ++restart;
		} else {
			return (0);
		}
	}
	while (pattern < end && *pattern == '*') {
		pattern++;
	}
	return (pattern == end);
}

int
fm_picker_matches(const fm_app_t *app, const char *name, int type)
{
	const char *start, *end, *next;

	if (app->picker_mode == FM_VIEW_BROWSE) {
		return (1);
	}
	if (!(app->picker_flags & FM_VIEW_SHOW_HIDDEN) && name[0] == '.') {
		return (0);
	}
	if (type == API_FS_TYPE_DIR) {
		return (1);
	}
	if (app->picker_mode == FM_VIEW_DIRECTORY) {
		return (0);
	}
	if (app->picker_all || app->picker_patterns[0] == '\0') {
		return (1);
	}
	start = app->picker_patterns;
	while (*start != '\0') {
		while (*start == ';' || *start == ',' || *start == ' ') {
			start++;
		}
		end = start;
		while (*end != '\0' && *end != ';' && *end != ',') {
			end++;
		}
		next = end;
		while (end > start && end[-1] == ' ') {
			end--;
		}
		if (picker_pattern(name, start, end)) {
			return (1);
		}
		start = next;
	}
	return (0);
}

void
fm_picker_selected(fm_app_t *app)
{
	const fm_entry_t *entry;

	if (app->picker_mode == FM_VIEW_BROWSE || app->selected < 0 ||
	    app->selected >= app->entry_count) {
		return;
	}
	entry = &app->entries[app->selected];
	if (entry->type != API_FS_TYPE_DIR) {
		snprintf(app->picker_name, sizeof(app->picker_name), "%s",
		    entry->name);
	}
	app->picker_focus = 0;
	app->picker_select_all = 0;
}

void
fm_picker_cancel(fm_app_t *app)
{
	app->picker_result = FM_VIEW_CANCELLED;
	app->dirty = 1;
}

void
fm_picker_accept(fm_app_t *app)
{
	struct api_fs_stat stat;
	char full[FM_PATH_MAX], name[FM_PATH_MAX], parent[FM_PATH_MAX];
	const fm_entry_t *entry;
	const char *base;
	int exists, length;

	entry = app->selected >= 0 && app->selected < app->entry_count
	    ? &app->entries[app->selected]
	    : NULL;
	if (app->picker_mode == FM_VIEW_DIRECTORY) {
		if (entry != NULL && entry->type == API_FS_TYPE_DIR) {
			if (fm_path_join(full, sizeof(full), app->cwd,
				entry->name) != 0) {
				fm_status_set(app, "Path is too long");
				return;
			}
		} else {
			snprintf(full, sizeof(full), "%s", app->cwd);
		}
	} else if (entry != NULL && entry->type == API_FS_TYPE_DIR &&
	    app->picker_focus != 1) {
		fm_action_open(app, app->selected);
		return;
	} else {
		if (app->picker_name[0] == '\0') {
			fm_status_set(app, "Choose a file or enter its name");
			return;
		}
		length = snprintf(name, sizeof(name), "%s%s%s",
		    app->picker_name,
		    app->picker_mode == FM_VIEW_SAVE &&
			    app->picker_extension[0] != '\0' &&
			    strchr(fm_path_base(app->picker_name), '.') == NULL
			? "."
			: "",
		    app->picker_mode == FM_VIEW_SAVE &&
			    strchr(fm_path_base(app->picker_name), '.') == NULL
			? app->picker_extension
			: "");
		if (length < 0 || length >= (int)sizeof(name)) {
			fm_status_set(app, "File name is too long");
			return;
		}
		if (name[0] == '/') {
			snprintf(full, sizeof(full), "%s", name);
		} else if (fm_path_join(full, sizeof(full), app->cwd, name) !=
		    0) {
			fm_status_set(app, "Path is too long");
			return;
		}
	}
	if (fm_path_normalize(full, sizeof(full)) != 0) {
		fm_status_set(app, "Path is too long");
		return;
	}
	exists = fsStat(full, &stat, 0) == 0;
	if (exists && stat.type == API_FS_TYPE_DIR &&
	    app->picker_mode != FM_VIEW_DIRECTORY) {
		(void)fm_nav_open(app, full, 1);
		return;
	}
	if (app->picker_mode == FM_VIEW_DIRECTORY) {
		if (!exists || stat.type != API_FS_TYPE_DIR) {
			fm_status_set(app, "Choose an existing folder");
			return;
		}
	} else {
		base = fm_path_base(full);
		if (base[0] == '\0' || strlen(base) >= FM_NAME_MAX ||
		    !fm_picker_matches(app, base, API_FS_TYPE_REG)) {
			fm_status_set(
			    app, "Choose a file of the selected type");
			return;
		}
		if (app->picker_mode == FM_VIEW_OPEN && !exists) {
			fm_status_set(
			    app, "Cannot open file: %s", strerror(errno));
			return;
		}
		if (exists && stat.type != API_FS_TYPE_REG) {
			fm_status_set(app, "Choose a regular file");
			return;
		}
		if (!exists && errno != ENOENT) {
			fm_status_set(
			    app, "Cannot use file: %s", strerror(errno));
			return;
		}
		if (!exists &&
		    (fm_path_parent(parent, sizeof(parent), full) != 0 ||
			fsStat(parent, &stat, 0) != 0 ||
			stat.type != API_FS_TYPE_DIR)) {
			fm_status_set(
			    app, "Choose an existing destination folder");
			return;
		}
		if (app->picker_mode == FM_VIEW_SAVE && exists &&
		    (app->picker_flags & FM_VIEW_CONFIRM_REPLACE)) {
			snprintf(app->picker_path, sizeof(app->picker_path),
			    "%s", full);
			app->prompt = FM_PROMPT_REPLACE;
			snprintf(app->prompt_title, sizeof(app->prompt_title),
			    "Replace file?");
			snprintf(app->prompt_hint, sizeof(app->prompt_hint),
			    "%s already exists. Replace it?", base);
			app->dirty = 1;
			return;
		}
	}
	snprintf(app->picker_path, sizeof(app->picker_path), "%s", full);
	app->picker_result = FM_VIEW_ACCEPTED;
	app->dirty = 1;
}

void
fm_picker_rect(const fm_app_t *app, int part, libg_rect_t *out)
{
	int top, width;

	top = (int)app->height - FM_STATUS_H - FM_PICKER_H;
	width = (int)app->width;
	*out = (libg_rect_t){ 92, top + 8, width - 108, 30 };
	if (part == FM_PICKER_ACCEPT || part == FM_PICKER_CANCEL) {
		out->x = width - (part == FM_PICKER_ACCEPT ? 224 : 116);
		out->y = top + 46;
		out->width = 100;
	} else if (part == FM_PICKER_FILTER) {
		out->x = 8;
		out->y = top + 46;
		out->width = width - 240;
	}
	if (out->width < 0) {
		out->width = 0;
	}
}

int
fm_picker_hit(const fm_app_t *app, int32_t x, int32_t y)
{
	libg_rect_t rect;
	int part;

	if (app->picker_mode == FM_VIEW_BROWSE) {
		return (0);
	}
	for (part = FM_PICKER_NAME; part <= FM_PICKER_FILTER; part++) {
		if (part == FM_PICKER_NAME &&
		    app->picker_mode == FM_VIEW_DIRECTORY) {
			continue;
		}
		if (part == FM_PICKER_FILTER &&
		    (app->picker_patterns[0] == '\0' ||
			app->picker_mode == FM_VIEW_DIRECTORY)) {
			continue;
		}
		fm_picker_rect(app, part, &rect);
		if (libgRectContains(rect, x, y)) {
			return (part);
		}
	}
	return (0);
}

int
fm_picker_key(fm_app_t *app, const sprot_event_t *event)
{
	static const int focuses[] = { 0, 1, 5, 3, 4 };
	char *field;
	size_t length;
	uint32_t code, mods;
	int index, step;

	code = event->u.key.scancode;
	mods = event->u.key.modifiers;
	if (app->picker_mode == FM_VIEW_BROWSE && app->picker_focus != 2 &&
	    !((mods & SRAPI_MOD_CTRL) && code == 0x0f)) {
		return (0);
	}
	if (code == FM_KEY_ESCAPE) {
		if (app->picker_focus == 2) {
			app->picker_focus = 0;
			app->dirty = 1;
			snprintf(app->picker_location,
			    sizeof(app->picker_location), "%s", app->cwd);
		} else if (app->picker_mode != FM_VIEW_BROWSE) {
			fm_picker_cancel(app);
		}
		return (1);
	}
	if ((mods & SRAPI_MOD_CTRL) && code == 0x0f) {
		app->picker_focus = 2;
		app->picker_select_all = 1;
		snprintf(app->picker_location, sizeof(app->picker_location),
		    "%s", app->cwd);
	} else if (code == 0x2b) {
		step = (mods & FM_MOD_SHIFT) ? -1 : 1;
		index = 0;
		while (index < 4 && focuses[index] != app->picker_focus) {
			index++;
		}
		do {
			index = (index + step + 5) % 5;
		} while ((focuses[index] == 1 &&
			     app->picker_mode == FM_VIEW_DIRECTORY) ||
		    (focuses[index] == 5 &&
			(app->picker_patterns[0] == '\0' ||
			    app->picker_mode == FM_VIEW_DIRECTORY)));
		app->picker_focus = focuses[index];
		app->picker_select_all = 1;
	} else if (app->picker_focus >= 3) {
		if (code == FM_KEY_ENTER || code == FM_KEY_KP_ENTER ||
		    code == 0x2c) {
			if (app->picker_focus == 3) {
				fm_picker_accept(app);
			} else if (app->picker_focus == 4) {
				fm_picker_cancel(app);
			} else {
				app->picker_all = !app->picker_all;
				(void)fm_nav_open(app, app->cwd, 0);
			}
		}
	} else if (app->picker_focus != 0) {
		field = app->picker_focus == 2 ? app->picker_location
					       : app->picker_name;
		length = strlen(field);
		if (code == FM_KEY_ENTER || code == FM_KEY_KP_ENTER) {
			if (app->picker_focus == 2) {
				if (fm_nav_open(app, field, 1) == 0) {
					app->picker_focus = 0;
				}
			} else {
				fm_picker_accept(app);
			}
		} else if ((mods & SRAPI_MOD_CTRL) && code == 0x04) {
			app->picker_select_all = 1;
		} else if (code == FM_KEY_BACKSPACE || code == FM_KEY_DELETE) {
			if (app->picker_select_all) {
				field[0] = '\0';
			} else if (length != 0) {
				length--;
				while (length > 0 &&
				    ((unsigned char)field[length] & 0xc0) ==
					0x80) {
					length--;
				}
				field[length] = '\0';
			}
			app->picker_select_all = 0;
		}
	} else {
		return (0);
	}
	app->dirty = 1;
	return (1);
}

void
fm_picker_text(fm_app_t *app, const char *text, size_t length)
{
	char *field;
	size_t old_length;

	if (app->picker_focus != 1 && app->picker_focus != 2) {
		return;
	}
	field = app->picker_focus == 2 ? app->picker_location : app->picker_name;
	old_length = app->picker_select_all ? 0 : strlen(field);
	if (length == 0 || old_length + length >= FM_PATH_MAX) {
		return;
	}
	memcpy(field + old_length, text, length);
	field[old_length + length] = '\0';
	app->picker_select_all = 0;
	app->dirty = 1;
}
