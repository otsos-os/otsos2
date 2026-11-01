/* !DEFINES!
$define %func settings_keymap_key_name as procedure with args
	uint32_t key, char *out, size_t capacity
$define %func settings_keymap_shortcut_text as procedure with args
	settings_app_t *app, const uint8_t *keys
$define %func settings_keymap_write as function with args
        settings_app_t *app, const swm_keymap_entry_t *entries, size_t count,
	const uint8_t *shortcut
$define %func settings_keymap_commit as function with args
        settings_app_t *app, swm_keymap_entry_t *entries, size_t count, const
	uint8_t *shortcut
$define %func settingsKeyMapsLoad as procedure with args
	settings_app_t *app
$define %func settingsKeyMapsFree as procedure with args
	settings_app_t *app
$define %func settingsKeyMapsSelect as procedure with args
	libg_elem_t *elem, void *userdata
$define %func settingsKeyMapsAdd as procedure with args
	libg_elem_t *elem, void *userdata
$define %func settingsKeyMapsConfirm as procedure with args
	libg_elem_t *elem, void *userdata
$define %func settingsKeyMapsRemove as procedure with args
	libg_elem_t *elem, void *userdata
$define %func settingsKeyMapsReorder as procedure with args
	libg_elem_t *elem, void *userdata
$define %func settingsKeyMapsCancel as procedure with args
	libg_elem_t *elem, void *userdata
$define %func settingsKeyMapsRecord as procedure with args
	libg_elem_t *elem, void *userdata
$define %func settingsKeyMapsEvent as function with args
	const sprot_event_t *event, settings_app_t *app
*/
/* !SPACE!
$space %internal settings_keymap_key_name
$space %internal settings_keymap_shortcut_text
$space %internal settings_keymap_write
$space %internal settings_keymap_commit
$space %export settingsKeyMapsLoad
$space %export settingsKeyMapsFree
$space %export settingsKeyMapsSelect
$space %export settingsKeyMapsAdd
$space %export settingsKeyMapsConfirm
$space %export settingsKeyMapsRemove
$space %export settingsKeyMapsReorder
$space %export settingsKeyMapsCancel
$space %export settingsKeyMapsRecord
$space %export settingsKeyMapsEvent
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
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void
settings_keymap_key_name(uint32_t key, char *out, size_t capacity)
{
	static const char *const modifiers[] = {
		"Left Ctrl", "Left Shift", "Left Alt", "Left Super",
		"Right Ctrl", "Right Shift", "Right Alt", "Right Super"
	};
	static const char *const ordinary[] = {
		"Enter", "Escape", "Backspace", "Tab", "Space", "Minus",
		"Equal", "Left bracket", "Right bracket", "Backslash",
		"Non-US #", "Semicolon", "Quote", "Grave", "Comma", "Period",
		"Slash", "Caps Lock"
	};
	static const char *const navigation[] = {
		"Print Screen", "Scroll Lock", "Pause", "Insert", "Home",
		"Page Up", "Delete", "End", "Page Down", "Right", "Left",
		"Down", "Up", "Num Lock", "Keypad /", "Keypad *", "Keypad -",
		"Keypad +", "Keypad Enter", "Keypad 1", "Keypad 2", "Keypad 3",
		"Keypad 4", "Keypad 5", "Keypad 6", "Keypad 7", "Keypad 8",
		"Keypad 9", "Keypad 0", "Keypad .", "Non-US backslash", "Menu",
		"Power", "Keypad ="
	};

	if (key >= 0xe0 && key <= 0xe7) {
		snprintf(out, capacity, "%s", modifiers[key - 0xe0]);
	} else if (key >= 4 && key <= 0x1d) {
		snprintf(out, capacity, "%c", (int)('A' + key - 4));
	} else if (key >= 0x1e && key <= 0x27) {
		snprintf(out, capacity, "%u", (key - 0x1d) % 10);
	} else if (key >= 0x28 && key <= 0x39) {
		snprintf(out, capacity, "%s", ordinary[key - 0x28]);
	} else if (key >= 0x3a && key <= 0x45) {
		snprintf(out, capacity, "F%u", key - 0x39);
	} else if (key >= 0x46 && key <= 0x67) {
		snprintf(out, capacity, "%s", navigation[key - 0x46]);
	} else if (key >= 0x68 && key <= 0x73) {
		snprintf(out, capacity, "F%u", key - 0x68 + 13);
	} else {
		snprintf(out, capacity, "HID 0x%02X", key);
	}
}

static void
settings_keymap_shortcut_text(settings_app_t *app, const uint8_t *keys)
{
	char name[32];
	size_t used;
	uint32_t pass, key;
	int length;

	used = 0;
	app->keymap_shortcut_text[0] = 0;
	/* Present modifiers first without changing the stored physical keys. */
	for (pass = 0; pass < 2; pass++) {
		for (key = 4; key < SWM_KEYMAP_KEY_COUNT; key++) {
			if (((key >= 0xe0 && key <= 0xe7) != (pass == 0)) ||
			    (keys[key / 8] & (1u << (key % 8))) == 0) {
				continue;
			}
			settings_keymap_key_name(key, name, sizeof(name));
			length = snprintf(app->keymap_shortcut_text + used,
			    sizeof(app->keymap_shortcut_text) - used,
			    "%s%s", used != 0 ? " + " : "", name);
			if (length < 0 || (size_t)length >=
			    sizeof(app->keymap_shortcut_text) - used) {
				return;
			}
			used += (size_t)length;
		}
	}
}

static int
settings_keymap_write(settings_app_t *app, const swm_keymap_entry_t *entries,
    size_t count, const uint8_t *shortcut)
{
	keymap_t map;
	keymap_error_t error;
	struct api_reg_value values[4];
	const char **strings;
	void *packed[3];
	size_t i, j;
	uint32_t size;
	int reg, result, saved_errno, any;

	memset(values, 0, sizeof(values));
	memset(packed, 0, sizeof(packed));
	strings = NULL;
	result = -1;
	any = 0;
	for (i = 0; i < SWM_KEYMAP_CHORD_BYTES; i++) {
		any |= shortcut[i];
	}
	if (!any || (shortcut[0] & 0x0f) != 0) {
		strcpy(app->keymap_status, "Record a shortcut first.");
		errno = EINVAL;
		goto out;
	}
	if (count == 0 || count > INT_MAX / 128 ||
	    count > SIZE_MAX / sizeof(*strings)) {
		errno = EINVAL;
		goto out;
	}
	for (i = 0; i < count; i++) {
		if (!keymapIdValid(entries[i].id) || entries[i].name[0] == 0 ||
		    entries[i].path[0] != '/') {
			snprintf(app->keymap_status, sizeof(app->keymap_status),
			    "Enter the code, display name and absolute path.");
			errno = EINVAL;
			goto out;
		}
		for (j = 0; j < i; j++) {
			if (strcmp(entries[i].id, entries[j].id) == 0) {
				snprintf(app->keymap_status,
				    sizeof(app->keymap_status),
				    "This code name is already in use.");
				errno = EEXIST;
				goto out;
			}
		}
		memset(&error, 0, sizeof(error));
		if (keymapLoad(entries[i].path, &map, &error) != 0) {
			snprintf(app->keymap_status, sizeof(app->keymap_status),
			    "%.31s: %.150s", entries[i].id,
			    error.message[0] ? error.message : strerror(errno));
			goto out;
		}
	}
	strings = calloc(count, sizeof(*strings));
	if (strings == NULL) {
		goto out;
	}
	for (j = 0; j < 3; j++) {
		for (i = 0; i < count; i++) {
			strings[i] = j == 0 ? entries[i].id :
			    j == 1 ? entries[i].name : entries[i].path;
		}
		if (regPackStrings(strings, count, &packed[j], &size) != 0) {
			goto out;
		}
		values[j].name = j == 0 ? SWM_KEYMAP_IDS :
		    j == 1 ? SWM_KEYMAP_NAMES : SWM_KEYMAP_PATHS;
		values[j].type = API_REG_TYPE_MULTI_STRING;
		values[j].data = packed[j];
		values[j].size = size;
	}
	values[3].name = SWM_KEYMAP_SHORTCUT;
	values[3].type = API_REG_TYPE_BYTES;
	values[3].data = (void *)shortcut;
	values[3].size = SWM_KEYMAP_CHORD_BYTES;
	reg = regOpen(SWM_KEYMAP_HIVE, SWM_KEYMAP_KEY, API_REG_OPEN_RW, 1);
	if (reg < 0) {
		goto out;
	}
	result = regSetMany(reg, values, 4);
	saved_errno = errno;
	(void)regClose(reg);
	errno = saved_errno;
out:
	saved_errno = errno;
	free(strings);
	for (j = 0; j < 3; j++) {
		free(packed[j]);
	}
	if (result != 0 && app->keymap_status[0] == 0) {
		snprintf(app->keymap_status, sizeof(app->keymap_status),
		    "Cannot save layouts: %s", strerror(saved_errno));
	}
	errno = saved_errno;
	return (result);
}

static int
settings_keymap_commit(settings_app_t *app, swm_keymap_entry_t *entries,
    size_t count, const uint8_t *shortcut)
{
	libg_list_row_t *rows;
	size_t i;

	rows = calloc(count, sizeof(*rows));
	if (rows == NULL) {
		return (-1);
	}
	for (i = 0; i < count; i++) {
		rows[i].text = entries[i].name;
		rows[i].detail = entries[i].id;
	}
	app->keymap_status[0] = 0;
	if (settings_keymap_write(app, entries, count, shortcut) != 0) {
		free(rows);
		return (-1);
	}
	if (entries != app->keymaps) {
		free(app->keymaps);
	}
	free(app->keymap_rows);
	app->keymaps = entries;
	app->keymap_count = count;
	app->keymap_rows = rows;
	app->keymap_model.rows = rows;
	app->keymap_model.count = count;
	app->keymap_model.revision++;
	memcpy(app->keymap_shortcut, shortcut, sizeof(app->keymap_shortcut));
	settings_keymap_shortcut_text(app, app->keymap_shortcut);
	settingsKeyMapsSelect(NULL, app);
	return (0);
}

void
settingsKeyMapsLoad(settings_app_t *app)
{
	struct api_reg_value chord;
	swm_keymap_entry_t *entries;
	libg_list_row_t *rows;
	char **ids, **names, **paths;
	uint8_t keys[SWM_KEYMAP_CHORD_BYTES];
	size_t count, name_count, path_count, i, j;
	uint64_t before, after;
	int reg, result, saved_errno, any;

	memset(&chord, 0, sizeof(chord));
	memset(keys, 0, sizeof(keys));
	ids = names = paths = NULL;
	entries = NULL;
	rows = NULL;
	count = name_count = path_count = 0;
	result = -1;
	app->keymap_selected = -1;
	reg = regOpen(SWM_KEYMAP_HIVE, SWM_KEYMAP_KEY, API_REG_OPEN_READ, 1);
	if (reg < 0) {
		goto out;
	}
	if (regGeneration(reg, &before) != 0 ||
	    regGetStrings(reg, SWM_KEYMAP_IDS, &ids, &count) != 0 ||
	    regGetStrings(reg, SWM_KEYMAP_NAMES, &names, &name_count) != 0 ||
	    regGetStrings(reg, SWM_KEYMAP_PATHS, &paths, &path_count) != 0) {
		goto out;
	}
	if (count == 0 || count != name_count || count != path_count ||
	    count > INT_MAX / 128 || count > SIZE_MAX / sizeof(*entries)) {
		errno = EINVAL;
		goto out;
	}
	chord.name = SWM_KEYMAP_SHORTCUT;
	chord.data = keys;
	chord.size = sizeof(keys);
	if (regGet(reg, &chord) < 0) {
		goto out;
	}
	any = 0;
	for (i = 0; i < sizeof(keys); i++) {
		any |= keys[i];
	}
	if (chord.type != API_REG_TYPE_BYTES || chord.bytes != sizeof(keys) ||
	    !any || (keys[0] & 0x0f) != 0) {
		errno = EINVAL;
		goto out;
	}
	entries = calloc(count, sizeof(*entries));
	rows = calloc(count, sizeof(*rows));
	if (entries == NULL || rows == NULL) {
		goto out;
	}
	for (i = 0; i < count; i++) {
		if (!keymapIdValid(ids[i]) || names[i][0] == 0 ||
		    strlen(names[i]) >= sizeof(entries[i].name) ||
		    paths[i][0] != '/' ||
		    strlen(paths[i]) >= sizeof(entries[i].path)) {
			errno = EINVAL;
			goto out;
		}
		for (j = 0; j < i; j++) {
			if (strcmp(ids[i], ids[j]) == 0) {
				errno = EINVAL;
				goto out;
			}
		}
		strcpy(entries[i].id, ids[i]);
		strcpy(entries[i].name, names[i]);
		strcpy(entries[i].path, paths[i]);
		rows[i].text = entries[i].name;
		rows[i].detail = entries[i].id;
	}
	if (regGeneration(reg, &after) != 0) {
		goto out;
	}
	if (before != after) {
		errno = EAGAIN;
		goto out;
	}
	free(app->keymaps);
	free(app->keymap_rows);
	app->keymaps = entries;
	app->keymap_rows = rows;
	app->keymap_count = count;
	app->keymap_model.rows = rows;
	app->keymap_model.count = count;
	app->keymap_model.revision++;
	entries = NULL;
	rows = NULL;
	memcpy(app->keymap_shortcut, keys, sizeof(keys));
	settings_keymap_shortcut_text(app, keys);
	result = 0;
out:
	saved_errno = errno;
	regFreeStrings(ids, count);
	regFreeStrings(names, name_count);
	regFreeStrings(paths, path_count);
	free(entries);
	free(rows);
	if (reg >= 0) {
		(void)regClose(reg);
	}
	if (result != 0) {
		snprintf(app->keymap_status, sizeof(app->keymap_status),
		    "Cannot read layouts: %s", strerror(saved_errno));
	}
	settingsKeyMapsSelect(NULL, app);
}

void
settingsKeyMapsFree(settings_app_t *app)
{
	free(app->keymaps);
	free(app->keymap_rows);
}

void
settingsKeyMapsSelect(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	app->keymap_has_selection = app->keymap_selected >= 0 &&
	    (size_t)app->keymap_selected < app->keymap_count;
	app->keymap_can_remove = app->keymap_has_selection &&
	    app->keymap_count > 1;
}

void
settingsKeyMapsAdd(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;
	libg_elem_t *input;

	(void)elem;
	app = userdata;
	if (app->keymap_recording) {
		settingsKeyMapsCancel(NULL, app);
		if (app->keymap_recording) {
			return;
		}
	}
	memset(&app->keymap_draft, 0, sizeof(app->keymap_draft));
	app->keymap_adding = 1;
	app->keymap_status[0] = 0;
	input = libgElemFind(libgWindowRoot(app->window), "KeyMapCode");
	(void)libgXmlRefresh(libgWindowRoot(app->window));
	(void)libgElemFocus(input);
}

void
settingsKeyMapsConfirm(libg_elem_t *elem, void *userdata)
{
	swm_keymap_entry_t *entries;
	settings_app_t *app;
	size_t count;

	(void)elem;
	app = userdata;
	count = app->keymap_count + 1;
	if (count > SIZE_MAX / sizeof(*entries)) {
		return;
	}
	entries = calloc(count, sizeof(*entries));
	if (entries == NULL) {
		settingsError(app, "Cannot add layout");
		return;
	}
	if (app->keymap_count != 0) {
		memcpy(entries, app->keymaps,
		    app->keymap_count * sizeof(*entries));
	}
	entries[count - 1] = app->keymap_draft;
	if (settings_keymap_commit(app, entries, count,
	    app->keymap_shortcut) != 0) {
		free(entries);
		return;
	}
	app->keymap_adding = 0;
	app->keymap_selected = -1;
	settingsKeyMapsSelect(NULL, app);
}

void
settingsKeyMapsRemove(libg_elem_t *elem, void *userdata)
{
	swm_keymap_entry_t *entries;
	settings_app_t *app;
	size_t index, count;

	(void)elem;
	app = userdata;
	if (!app->keymap_can_remove) {
		return;
	}
	index = (size_t)app->keymap_selected;
	count = app->keymap_count - 1;
	entries = calloc(count, sizeof(*entries));
	if (entries == NULL) {
		return;
	}
	memcpy(entries, app->keymaps, index * sizeof(*entries));
	memcpy(entries + index, app->keymaps + index + 1,
	    (count - index) * sizeof(*entries));
	if (settings_keymap_commit(app, entries, count,
	    app->keymap_shortcut) != 0) {
		free(entries);
		return;
	}
	app->keymap_selected = -1;
	settingsKeyMapsSelect(NULL, app);
}

void
settingsKeyMapsReorder(libg_elem_t *elem, void *userdata)
{
	swm_keymap_entry_t entry;
	swm_keymap_entry_t *entries;
	settings_app_t *app;
	int from, to;

	app = userdata;
	if (libgListReorderIndices(elem, &from, &to) != LIBG_OK ||
	    from < 0 || to < 0 || (size_t)from >= app->keymap_count ||
	    (size_t)to >= app->keymap_count || from == to) {
		return;
	}
	entries = calloc(app->keymap_count, sizeof(*entries));
	if (entries == NULL) {
		app->keymap_model.revision++;
		return;
	}
	memcpy(entries, app->keymaps, app->keymap_count * sizeof(*entries));
	entry = entries[from];
	if (from < to) {
		memmove(entries + from, entries + from + 1,
		    (size_t)(to - from) * sizeof(*entries));
	} else {
		memmove(entries + to + 1, entries + to,
		    (size_t)(from - to) * sizeof(*entries));
	}
	entries[to] = entry;
	if (settings_keymap_commit(app, entries, app->keymap_count,
	    app->keymap_shortcut) != 0) {
		free(entries);
		app->keymap_model.revision++;
		app->keymap_selected = from;
	} else {
		app->keymap_selected = to;
	}
	settingsKeyMapsSelect(NULL, app);
}

void
settingsKeyMapsCancel(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	if (app->keymap_recording &&
	    sprot_inhibit_shortcuts(libgWindowSurface(app->window), 0) != 0) {
		settingsError(app, "Cannot finish shortcut recording");
		return;
	}
	app->keymap_recording = app->keymap_adding = 0;
	app->keymap_selected = -1;
	app->keymap_status[0] = 0;
	settings_keymap_shortcut_text(app, app->keymap_shortcut);
	settingsKeyMapsSelect(NULL, app);
}

void
settingsKeyMapsRecord(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;
	size_t i;
	int held;

	(void)elem;
	app = userdata;
	if (app->keymap_recording) {
		return;
	}
	if (sprot_inhibit_shortcuts(libgWindowSurface(app->window), 1) != 0) {
		settingsError(app, "Cannot begin shortcut recording");
		return;
	}
	held = 0;
	for (i = 0; i < sizeof(app->keymap_down); i++) {
		held |= app->keymap_down[i];
	}
	app->keymap_armed = !held;
	app->keymap_recording = 1;
	app->keymap_releasing = app->keymap_capture_invalid = 0;
	memset(app->keymap_pending, 0, sizeof(app->keymap_pending));
	snprintf(app->keymap_shortcut_text, sizeof(app->keymap_shortcut_text),
	    "%s", held ? "Release held keys first" : "Press your combination");
}

int
settingsKeyMapsEvent(const sprot_event_t *event, settings_app_t *app)
{
	uint32_t key, byte, bit;
	size_t i;
	int held, any, press;

	if (event->object_id !=
	    sprot_surface_id(libgWindowSurface(app->window))) {
		return (0);
	}
	if (event->kind == SPROT_EVENT_SURFACE_FOCUS &&
	    (event->u.focus.state & SPROT_SURFACE_STATE_FOCUSED) == 0) {
		memset(app->keymap_down, 0, sizeof(app->keymap_down));
		if (app->keymap_recording) {
			settingsKeyMapsCancel(NULL, app);
		}
		return (0);
	}
	if (event->kind == SPROT_EVENT_TEXT) {
		return (app->keymap_recording);
	}
	if (event->kind != SPROT_EVENT_KEY) {
		return (0);
	}
	key = event->u.key.scancode;
	if (key < 4 || key >= SWM_KEYMAP_KEY_COUNT) {
		return (app->keymap_recording);
	}
	byte = key / 8;
	bit = 1u << (key % 8);
	press = event->u.key.state == SPROT_KEY_STATE_PRESSED;
	if (press) {
		app->keymap_down[byte] |= bit;
	} else {
		app->keymap_down[byte] &= ~bit;
	}
	if (!app->keymap_recording) {
		return (0);
	}
	held = any = 0;
	for (i = 0; i < sizeof(app->keymap_down); i++) {
		held |= app->keymap_down[i];
		any |= app->keymap_pending[i];
	}
	if (!app->keymap_armed) {
		if (!held) {
			app->keymap_armed = 1;
			strcpy(app->keymap_shortcut_text,
			    "Press your combination");
		}
		return (1);
	}
	if (press) {
		if (app->keymap_releasing &&
		    (app->keymap_pending[byte] & bit) == 0) {
			app->keymap_capture_invalid = 1;
		} else if (!app->keymap_releasing) {
			memcpy(app->keymap_pending, app->keymap_down,
			    sizeof(app->keymap_pending));
			settings_keymap_shortcut_text(app, app->keymap_pending);
		}
	} else {
		app->keymap_releasing = 1;
		if (!held && any) {
			if (!app->keymap_capture_invalid) {
				(void)settings_keymap_commit(app, app->keymaps,
				    app->keymap_count, app->keymap_pending);
			}
			if (sprot_inhibit_shortcuts(
			    libgWindowSurface(app->window), 0) == 0) {
				app->keymap_recording = 0;
			}
			if (app->keymap_capture_invalid) {
				strcpy(app->keymap_status,
				    "Hold all keys together, then release.");
			}
			settings_keymap_shortcut_text(app,
			    app->keymap_shortcut);
		}
	}
	return (1);
}
