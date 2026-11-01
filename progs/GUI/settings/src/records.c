/* !DEFINES!

$define %func settings_editor as function with args settings_app_t *
$define %func settings_editor_rows as function with args settings_editor_t *
$define %func settings_editor_new as procedure with args settings_editor_t *
$define %func settings_editor_bind as procedure with args settings_app_t *,
	settings_editor_t *, const char *const *
$define %func settingsEditorsLoad as function with args settings_app_t *
$define %func settingsEditorsFree as procedure with args settings_app_t *
$define %func settingsEditorsRefresh as procedure with args settings_app_t *
$define %func settingsRecordSelect as procedure with args libg_elem_t *, void *
$define %func settingsRecordNew as procedure with args libg_elem_t *, void *
$define %func settingsRecordEdit as procedure with args libg_elem_t *, void *
$define %func settingsRecordSave as procedure with args libg_elem_t *, void *
$define %func settingsRecordRemove as procedure with args libg_elem_t *, void *

*/

/* !SPACE!

$space %internal settings_editor
$space %internal settings_editor_rows
$space %internal settings_editor_new
$space %internal settings_editor_bind
$space %export settingsEditorsLoad
$space %export settingsEditorsFree
$space %export settingsEditorsRefresh
$space %export settingsRecordSelect
$space %export settingsRecordNew
$space %export settingsRecordEdit
$space %export settingsRecordSave
$space %export settingsRecordRemove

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

#include "settings.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static settings_editor_t *
settings_editor(settings_app_t *app)
{
	int index;

	index = app->page - 3;
	return (index >= 0 && index < SETTINGS_EDITOR_COUNT
		    ? &app->editors[index]
		    : NULL);
}

static int
settings_editor_rows(settings_editor_t *editor)
{
	libg_list_row_t *rows;
	settings_row_text_t *text;
	size_t i;

	rows = editor->store.count != 0
		   ? calloc(editor->store.count, sizeof(*rows))
		   : NULL;
	text = editor->store.count != 0
		   ? calloc(editor->store.count, sizeof(*text))
		   : NULL;
	if (editor->store.count != 0 && (rows == NULL || text == NULL)) {
		free(rows);
		free(text);
		return (-1);
	}
	for (i = 0; i < editor->store.count; i++) {
		snprintf(text[i].title, sizeof(text[i].title), "%s",
			 editor->store.kind == DESKTOP_STORE_ASSOCIATIONS
			     ? editor->store.records[i].extension
			     : editor->store.records[i].name);
		snprintf(text[i].id, sizeof(text[i].id), "%s",
			 editor->store.records[i].id);
		snprintf(text[i].detail, sizeof(text[i].detail), "%s%s",
			 editor->store.records[i].enabled ? ""
							  : "Disabled  /  ",
			 editor->store.records[i].path);
		rows[i].text = text[i].title;
		rows[i].detail = text[i].detail;
	}
	free(editor->rows);
	free(editor->row_text);
	editor->rows = rows;
	editor->row_text = text;
	editor->model.rows = rows;
	editor->model.count = editor->store.count;
	editor->model.revision++;
	editor->model_generation = editor->store.generation;
	editor->model_loaded = 1;
	return (0);
}

static void
settings_editor_new(settings_editor_t *editor)
{
	memset(&editor->draft, 0, sizeof(editor->draft));
	editor->draft.enabled = 1;
	editor->draft.abi = API_PROC_SPAWN_ABI_NATIVE;
	editor->draft.order =
	    editor->store.count == 0
		? 0
		: editor->store.records[editor->store.count - 1].order;
	if (editor->store.count != 0 && editor->draft.order < UINT32_MAX) {
		editor->draft.order++;
	}
	editor->selected = -1;
	editor->can_remove = 0;
	editor->dirty = 0;
	snprintf(editor->order, sizeof(editor->order), "%u",
		 editor->draft.order);
}

static void
settings_editor_bind(settings_app_t *app, settings_editor_t *editor,
		     const char *const *names)
{
	settingsBind(app, names[0], &editor->model, sizeof(editor->model),
		     LIBG_BIND_LIST);
	settingsBind(app, names[1], &editor->selected, sizeof(editor->selected),
		     LIBG_BIND_INT);
	settingsBind(app, names[2], editor->draft.name,
		     sizeof(editor->draft.name), LIBG_BIND_STRING);
	settingsBind(app, names[3], editor->draft.path,
		     sizeof(editor->draft.path), LIBG_BIND_STRING);
	settingsBind(app, names[4], editor->draft.arguments,
		     sizeof(editor->draft.arguments), LIBG_BIND_STRING);
	settingsBind(app, names[5], editor->draft.icon,
		     sizeof(editor->draft.icon), LIBG_BIND_STRING);
	settingsBind(app, names[6], editor->draft.extension,
		     sizeof(editor->draft.extension), LIBG_BIND_STRING);
	settingsBind(app, names[7], &editor->draft.enabled,
		     sizeof(editor->draft.enabled), LIBG_BIND_BOOL);
	settingsBind(app, names[8], editor->order, sizeof(editor->order),
		     LIBG_BIND_STRING);
	settingsBind(app, names[9], &editor->can_remove,
		     sizeof(editor->can_remove), LIBG_BIND_BOOL);
	settingsBind(app, names[10], &editor->draft.abi,
		     sizeof(editor->draft.abi), LIBG_BIND_BOOL);
}

int
settingsEditorsLoad(settings_app_t *app)
{
	static const char *const names[SETTINGS_EDITOR_COUNT][11] = {
	    {"DesktopRows", "DesktopSelected", "DesktopName", "DesktopPath",
	     "DesktopArguments", "DesktopIcon", "DesktopExtension",
	     "DesktopEnabled", "DesktopOrder", "DesktopCanRemove",
	     "DesktopNativeAbi"},
	    {"AssociationRows", "AssociationSelected", "AssociationName",
	     "AssociationPath", "AssociationArguments", "AssociationIcon",
	     "AssociationExtension", "AssociationEnabled", "AssociationOrder",
	     "AssociationCanRemove", "AssociationNativeAbi"},
	    {"AutostartRows", "AutostartSelected", "AutostartName",
	     "AutostartPath", "AutostartArguments", "AutostartIcon",
	     "AutostartExtension", "AutostartEnabled", "AutostartOrder",
	     "AutostartCanRemove", "AutostartNativeAbi"}};
	int i, result;

	result = 0;
	for (i = 0; i < SETTINGS_EDITOR_COUNT; i++) {
		app->editors[i].store.handle = -1;
	}
	for (i = 0; i < SETTINGS_EDITOR_COUNT; i++) {
		if (desktopStoreOpen(&app->editors[i].store, i) != 0 ||
		    settings_editor_rows(&app->editors[i]) != 0) {
			result = -1;
		}
		settings_editor_new(&app->editors[i]);
		settings_editor_bind(app, &app->editors[i], names[i]);
	}
	return (result);
}

void
settingsEditorsFree(settings_app_t *app)
{
	int i;

	for (i = 0; i < SETTINGS_EDITOR_COUNT; i++) {
		free(app->editors[i].rows);
		free(app->editors[i].row_text);
		desktopStoreClose(&app->editors[i].store);
	}
}

void
settingsEditorsRefresh(settings_app_t *app)
{
	settings_editor_t *editor;
	size_t index;
	int i, result;

	for (i = 0; i < SETTINGS_EDITOR_COUNT; i++) {
		editor = &app->editors[i];
		result = editor->store.handle < 0
			     ? desktopStoreOpen(&editor->store, i)
			     : desktopStoreRefresh(&editor->store);
		if (result < 0) {
			settingsError(app, "Cannot refresh program settings");
			continue;
		}
		if (editor->model_loaded &&
		    editor->model_generation == editor->store.generation) {
			continue;
		}
		if (settings_editor_rows(editor) != 0) {
			settingsError(app, "Cannot refresh program list");
			continue;
		}
		editor->selected = -1;
		for (index = 0; index < editor->store.count; index++) {
			if (strcmp(editor->draft.id,
				   editor->store.records[index].id) == 0) {
				editor->selected = (int)index;
				if (!editor->dirty) {
					editor->draft =
					    editor->store.records[index];
					snprintf(editor->order,
						 sizeof(editor->order), "%u",
						 editor->draft.order);
				}
				break;
			}
		}
		editor->can_remove = editor->selected >= 0;
	}
}

void
settingsRecordSelect(libg_elem_t *elem, void *userdata)
{
	settings_editor_t *editor;
	settings_app_t *app;
	size_t index;

	(void)elem;
	app = userdata;
	editor = settings_editor(app);
	if (editor == NULL || editor->selected < 0 ||
	    (size_t)editor->selected >= editor->model.count) {
		return;
	}
	for (index = 0; index < editor->store.count; index++) {
		if (strcmp(editor->row_text[editor->selected].id,
			   editor->store.records[index].id) == 0) {
			break;
		}
	}
	if (index == editor->store.count) {
		settingsNote(app,
			     "This item was removed. Refreshing the list.");
		settingsEditorsRefresh(app);
		return;
	}
	editor->draft = editor->store.records[index];
	editor->can_remove = 1;
	editor->dirty = 0;
	snprintf(editor->order, sizeof(editor->order), "%u",
		 editor->draft.order);
}

void
settingsRecordNew(libg_elem_t *elem, void *userdata)
{
	settings_editor_t *editor;
	settings_app_t *app;

	(void)elem;
	app = userdata;
	editor = settings_editor(app);
	if (editor != NULL) {
		settings_editor_new(editor);
		settingsNote(app, "Enter the new item and click Save.");
	}
}

void
settingsRecordEdit(libg_elem_t *elem, void *userdata)
{
	settings_editor_t *editor;
	settings_app_t *app;

	(void)elem;
	app = userdata;
	editor = settings_editor(app);
	if (editor != NULL) {
		editor->dirty = 1;
		settingsNote(app, "Changes are ready to save.");
	}
}

void
settingsRecordSave(libg_elem_t *elem, void *userdata)
{
	settings_editor_t *editor;
	settings_app_t *app;
	libg_image_t *icon;
	size_t i;

	(void)elem;
	app = userdata;
	editor = settings_editor(app);
	if (editor == NULL) {
		return;
	}
	if (settingsNumber(editor->order, 0, UINT32_MAX,
			   &editor->draft.order) != 0) {
		settingsNote(app, "Order must be a nonnegative whole number.");
		return;
	}
	if (editor->store.kind == DESKTOP_STORE_PROGRAMS &&
	    editor->draft.icon[0] != '\0') {
		icon = NULL;
		if (libgImageLoadFile(editor->draft.icon, &icon) != LIBG_OK) {
			settingsNote(app,
				     "Choose a readable SVG, PNG or BMP icon.");
			return;
		}
		libgImageFree(icon);
	}
	if (editor->store.kind == DESKTOP_STORE_ASSOCIATIONS) {
		snprintf(editor->draft.name, sizeof(editor->draft.name), "%s",
			 editor->draft.extension);
	}
	if (desktopStoreSave(&editor->store, &editor->draft) != 0) {
		settingsError(app, "Cannot save item");
		return;
	}
	if (settings_editor_rows(editor) != 0) {
		settingsError(
		    app, "Item saved, but the list could not be refreshed");
		return;
	}
	editor->selected = -1;
	for (i = 0; i < editor->store.count; i++) {
		if (strcmp(editor->draft.id, editor->store.records[i].id) ==
		    0) {
			editor->selected = (int)i;
			break;
		}
	}
	editor->can_remove = editor->selected >= 0;
	editor->dirty = 0;
	settingsNote(app, editor->store.kind == DESKTOP_STORE_AUTOSTART
			      ? "Autostart item saved. It will run when the "
				"desktop next starts."
			      : "Item saved and applied.");
}

void
settingsRecordRemove(libg_elem_t *elem, void *userdata)
{
	settings_editor_t *editor;
	settings_app_t *app;

	(void)elem;
	app = userdata;
	editor = settings_editor(app);
	if (editor == NULL || !editor->can_remove) {
		return;
	}
	if (desktopStoreRemove(&editor->store, editor->draft.id) != 0) {
		settingsError(app, "Cannot remove item");
		return;
	}
	settings_editor_new(editor);
	if (settings_editor_rows(editor) != 0) {
		settingsError(
		    app, "Item removed, but the list could not be refreshed");
		return;
	}
	settingsNote(app, "Item removed.");
}
