/* !DEFINES!

$define %func settingsNote as procedure with args settings_app_t *, const char *
$define %func settingsError as procedure with args settings_app_t *, const char
	*
$define %func settingsNumber as function with args const char *, uint32_t,
	uint32_t, uint32_t *
$define %func settingsBind as procedure with args settings_app_t *, const char
	*, void *, size_t, int
$define %func settings_about as procedure with args libg_elem_t *, void *
$define %func settings_close as procedure with args libg_elem_t *, void *
$define %func settings_page as procedure with args libg_elem_t *, void *
$define %func settings_bindings as procedure with args settings_app_t *
$define %func settings_layout as procedure with args settings_app_t *
$define %func settings_tick as procedure with args libg_window_t *, uint64_t,
	void *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %export settingsNote
$space %export settingsError
$space %export settingsNumber
$space %export settingsBind
$space %internal settings_about
$space %internal settings_close
$space %internal settings_page
$space %internal settings_bindings
$space %internal settings_layout
$space %internal settings_tick
$space %export main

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

void
settingsNote(settings_app_t *app, const char *message)
{
	snprintf(app->note, sizeof(app->note), "%s", message);
}

void
settingsError(settings_app_t *app, const char *message)
{
	int error;

	error = errno;
	snprintf(app->note, sizeof(app->note), "%s: %s", message,
		 strerror(error));
}

int
settingsNumber(const char *text, uint32_t minimum, uint32_t maximum,
	       uint32_t *value)
{
	uint64_t number;

	if (text == NULL || *text == '\0' || value == NULL) {
		return (-1);
	}
	number = 0;
	while (*text != '\0') {
		if (*text < '0' || *text > '9') {
			return (-1);
		}
		number = number * 10 + (unsigned int)(*text++ - '0');
		if (number > maximum) {
			return (-1);
		}
	}
	if (number < minimum) {
		return (-1);
	}
	*value = (uint32_t)number;
	return (0);
}

void
settingsBind(settings_app_t *app, const char *name, void *data, size_t capacity,
	     int kind)
{
	libg_binding_t *binding;

	binding = &app->bindings[app->binding_count++];
	binding->name = name;
	binding->data = data;
	binding->capacity = capacity;
	binding->kind = kind;
}

static void
settings_about(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	if (procSpawnArguments("/usr/bin/about", "", NULL,
			       API_PROC_SPAWN_ABI_NATIVE) < 0) {
		settingsError(app, "Cannot open About");
	}
}

static void
settings_close(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	libgWindowStop(app->window);
}

static void
settings_page(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	settingsEditorsRefresh(app);
	settingsCustomizationTick(app);
}

static void
settings_bindings(settings_app_t *app)
{
#define BIND_TEXT(name, member)                                   \
	settingsBind(app, name, app->member, sizeof(app->member), \
		     LIBG_BIND_STRING)
#define BIND_BOOL(name, member)                                    \
	settingsBind(app, name, &app->member, sizeof(app->member), \
		     LIBG_BIND_BOOL)
	BIND_TEXT("Note", note);
	BIND_TEXT("NetworkStatus", network_status);
	BIND_TEXT("NetworkDetails", network_details);
	BIND_TEXT("PingStatus", ping_status);
	BIND_TEXT("PingTarget", ping_target);
	BIND_TEXT("DnsServer", dns_server);
	BIND_TEXT("EffectiveDns", dns_effective);
	BIND_TEXT("ScreenStatus", screen_status);
	BIND_TEXT("ScreenDetails", screen_details);
	BIND_TEXT("ScreenModes", screen_modes);
	BIND_TEXT("Width", width);
	BIND_TEXT("Height", height);
	BIND_TEXT("FontPath", font_path);
	BIND_TEXT("FontSize", font_size);
	BIND_TEXT("KeyMapStatus", keymap_status);
	BIND_TEXT("BackgroundHex", background_hex);
	BIND_TEXT("BackgroundStatus", background_status);
	BIND_BOOL("BackgroundCanApply", background_can_apply);
	settingsBind(app, "Wallpaper", app->appearance.wallpaper,
	    sizeof(app->appearance.wallpaper), LIBG_BIND_STRING);
	settingsBind(app, "BackgroundRed", &app->background_red,
	    sizeof(app->background_red), LIBG_BIND_INT);
	settingsBind(app, "BackgroundGreen", &app->background_green,
	    sizeof(app->background_green), LIBG_BIND_INT);
	settingsBind(app, "BackgroundBlue", &app->background_blue,
	    sizeof(app->background_blue), LIBG_BIND_INT);
	BIND_BOOL("AutoResize", automatic_resize);
	BIND_BOOL("CanModeset", can_modeset);
	BIND_BOOL("DnsAutomatic", dns_automatic);
	BIND_BOOL("DnsCanRemove", dns_can_remove);
	BIND_BOOL("NetworkIdle", network_idle);
	BIND_BOOL("PingIdle", ping_idle);
	BIND_BOOL("KeyMapCanRemove", keymap_can_remove);
	BIND_BOOL("KeyMapHasSelection", keymap_has_selection);
	BIND_BOOL("KeyMapAdding", keymap_adding);
	BIND_BOOL("KeyMapRecording", keymap_recording);
	BIND_TEXT("KeyMapShortcutText", keymap_shortcut_text);
	settingsBind(app, "KeyMapCode", app->keymap_draft.id,
	    sizeof(app->keymap_draft.id), LIBG_BIND_STRING);
	settingsBind(app, "KeyMapName", app->keymap_draft.name,
	    sizeof(app->keymap_draft.name), LIBG_BIND_STRING);
	settingsBind(app, "KeyMapPath", app->keymap_draft.path,
	    sizeof(app->keymap_draft.path), LIBG_BIND_STRING);
	settingsBind(app, "KeyMapSelected", &app->keymap_selected,
	    sizeof(app->keymap_selected), LIBG_BIND_INT);
	settingsBind(app, "KeyMapRows", &app->keymap_model,
	    sizeof(app->keymap_model), LIBG_BIND_LIST);
	settingsBind(app, "Page", &app->page, sizeof(app->page), LIBG_BIND_INT);
	settingsBind(app, "DnsSelected", &app->dns_selected,
		     sizeof(app->dns_selected), LIBG_BIND_INT);
	settingsBind(app, "DnsRows", &app->dns_model, sizeof(app->dns_model),
		     LIBG_BIND_LIST);
#undef BIND_TEXT
#undef BIND_BOOL
}

static void
settings_layout(settings_app_t *app)
{
	static const char *const names[][2] = {
		{ "DesktopColumns", "DesktopEditor" },
		{ "AssociationColumns", "AssociationEditor" },
		{ "AutostartColumns", "AutostartEditor" },
		{ "CustomizationColumns", "CustomizationControls" }
	};
	libg_elem_t *root, *grid, *editor;
	size_t i;
	uint32_t width;
	int compact;

	width = libgWidth(libgWindowContext(app->window));
	if (width == app->layout_width) {
		return;
	}
	app->layout_width = width;
	compact = width < 900;
	root = libgWindowRoot(app->window);
	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
		grid = libgElemFind(root, names[i][0]);
		editor = libgElemFind(root, names[i][1]);
		libgGridSetColumns(grid, compact ? 1 : 2);
		libgGridSetRows(grid, compact ? 2 : 1);
		(void)libgGridSetRowSize(grid, 0, LIBG_SIZE_AUTO);
		(void)libgGridSetRowSize(grid, 1, LIBG_SIZE_AUTO);
		libgGridPlace(editor, compact ? 0 : 1, compact ? 1 : 0);
	}
}

static void
settings_tick(libg_window_t *window, uint64_t now, void *userdata)
{
	settings_app_t *app;
	int pid, status;

	(void)window;
	app = userdata;
	settings_layout(app);
	while ((pid = procTryWait(&status)) > 0) {
		if (pid == app->dhcp_pid) {
			app->dhcp_pid = 0;
			app->network_idle = 1;
			if (status == 0) {
				snprintf(app->note, sizeof(app->note),
					 "%s completed.", app->dhcp_operation);
			} else {
				snprintf(app->note, sizeof(app->note),
					 "%s failed (exit code %d).",
					 app->dhcp_operation, status);
			}
			app->next_status = 0;
		}
	}
	settingsNetworkTick(app, now);
	if (now >= app->next_status) {
		settingsScreenStatus(app);
		settingsEditorsRefresh(app);
		settingsCustomizationTick(app);
		app->next_status = now + 1000;
	}
	(void)libgXmlRefresh(libgWindowRoot(app->window));
	settingsFileTick(app);
}

int
main(int argc, char **argv, char **envp)
{
	static const libg_action_t actions[] = { { "About", settings_about },
		{ "Close", settings_close }, { "PageChanged", settings_page },
		{ "Connect", settingsDhcpConnect },
		{ "Renew", settingsDhcpRenew },
		{ "Release", settingsDhcpRelease },
		{ "StopDhcp", settingsDhcpStop },
		{ "NetworkStatus", settingsDhcpStatus },
		{ "Ping", settingsPing }, { "DnsMode", settingsDnsMode },
		{ "DnsSelect", settingsDnsSelect },
		{ "DnsAdd", settingsDnsAdd },
		{ "DnsRemove", settingsDnsRemove },
		{ "DnsNew", settingsDnsNew }, { "DnsSave", settingsDnsSave },
		{ "ScreenEdit", settingsScreenEdit },
		{ "ScreenSave", settingsScreenSave },
		{ "FontSave", settingsFontSave },
		{ "FontEdit", settingsFontEdit },
		{ "BrowseFont", settingsBrowseFont },
		{ "BrowseProgram", settingsBrowseProgram },
		{ "BrowseIcon", settingsBrowseIcon },
		{ "RecordSelect", settingsRecordSelect },
		{ "RecordNew", settingsRecordNew },
		{ "RecordEdit", settingsRecordEdit },
		{ "RecordSave", settingsRecordSave },
		{ "RecordRemove", settingsRecordRemove },
		{ "KeyMapSelect", settingsKeyMapsSelect },
		{ "KeyMapAdd", settingsKeyMapsAdd },
		{ "KeyMapRemove", settingsKeyMapsRemove },
		{ "KeyMapReorder", settingsKeyMapsReorder },
		{ "KeyMapCancel", settingsKeyMapsCancel },
		{ "KeyMapConfirm", settingsKeyMapsConfirm },
		{ "KeyMapRecord", settingsKeyMapsRecord },
		{ "BrowseKeyMap", settingsBrowseKeyMap },
		{ "BrowseWallpaper", settingsBrowseWallpaper },
		{ "BackgroundColor", settingsCustomizationColor },
		{ "BackgroundHex", settingsCustomizationHex },
		{ "BackgroundSave", settingsCustomizationSave },
		{ "BackgroundClear", settingsCustomizationClear },
		{ "BackgroundReset", settingsCustomizationReset } };
	settings_app_t *app;
	int result;

	(void)argc;
	(void)argv;
	(void)envp;
	personality(API_PERSONALITY_NATIVE);
	app = calloc(1, sizeof(*app));
	if (app == NULL) {
		fprintf(stderr, "settings: out of memory\n");
		return (1);
	}
	app->network_handle = -1;
	netPingInit(&app->ping);
	app->dns_selected = -1;
	app->network_idle = 1;
	app->ping_idle = 1;
	settingsNetworkLoad(app);
	settingsScreenLoad(app);
	settingsFontLoad(app);
	settingsKeyMapsLoad(app);
	settingsCustomizationLoad(app);
	settings_bindings(app);
	if (settingsEditorsLoad(app) != 0) {
		settingsError(app, "Cannot load program settings");
	}
	result =
	    libgWindowOpen("Settings", SETTINGS_XML, 940, 680, &app->window);
	if (result == LIBG_OK) {
		result = libgXmlBind(libgWindowRoot(app->window), app->bindings,
				     app->binding_count, actions,
				     sizeof(actions) / sizeof(actions[0]), app);
	}
	if (result == LIBG_OK) {
		settingsFileInit(app);
		settingsCustomizationInit(app);
		result = libgWindowRun(app->window, settings_tick, app);
	}
	if (result != LIBG_OK) {
		fprintf(stderr, "settings: window error %d\n", result);
	}
	netPingClose(&app->ping);
	if (app->network_handle >= 0) {
		(void)dataClose(app->network_handle);
	}
	settingsFileClose(app);
	libgWindowClose(app->window);
	settingsEditorsFree(app);
	settingsKeyMapsFree(app);
	settingsCustomizationFree(app);
	free(app);
	return (result == LIBG_OK ? 0 : 1);
}
