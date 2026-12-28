/* !DEFINES!

$define %type struct settings_row_text as fields title, detail, id
$define %type settings_row_text_t as owned row title, detail and stable
	identifier
$define %type struct settings_editor as fields draft, store, model, rows,
	row_text, model_generation, order, selected, can_remove, dirty,
	model_loaded
$define %type settings_editor_t as record draft and owned list model
$define %type struct settings_app as fields appearance, preview_items,
	wallpaper_preview, preview_count, preview_generation, preview_width,
	preview_height, wallpaper_loaded, background_hex, background_status,
	preview_clock, preview_stats, background_red, background_green,
	background_blue, background_dirty, background_valid,
	background_can_apply, editors, iface, ping, window,
	bindings, binding_count, dns_model, dns_rows, dns_manual, dns_display,
	dns_count, note, network_status, network_details, ping_status,
	dns_effective, ping_target, dns_server, dhcp_operation, screen_status,
	screen_details, screen_modes, width, height, font_path, font_size,
	next_status, next_ping, layout_width, network_handle, dhcp_pid, page,
	automatic_resize, can_modeset, dns_automatic, dns_selected,
	dns_can_remove, network_idle, ping_idle, dns_dirty, dns_valid,
	screen_dirty, font_dirty
$define %type settings_app_t as bound Settings application state
$define %func settingsKeyMapsLoad as procedure with args settings_app_t *
$define %func settingsKeyMapsFree as procedure with args settings_app_t *
$define %func settingsKeyMapsSelect as procedure with args libg_elem_t *,
	void *
$define %func settingsKeyMapsAdd as procedure with args libg_elem_t *, void *
$define %func settingsKeyMapsRemove as procedure with args libg_elem_t *,
	void *
$define %func settingsKeyMapsReorder as procedure with args libg_elem_t *,
	void *
$define %func settingsNote as procedure with args settings_app_t *, const char *
$define %func settingsError as procedure with args settings_app_t *, const char
	*
$define %func settingsNumber as function with args const char *, uint32_t,
	uint32_t, uint32_t *
$define %func settingsBind as procedure with args settings_app_t *, const char
	*, void *, size_t, int
$define %func settingsNetworkLoad as procedure with args settings_app_t *
$define %func settingsNetworkTick as procedure with args settings_app_t *,
	uint64_t
$define %func settingsDhcpConnect as procedure with args libg_elem_t *, void *
$define %func settingsDhcpRenew as procedure with args libg_elem_t *, void *
$define %func settingsDhcpRelease as procedure with args libg_elem_t *, void *
$define %func settingsDhcpStop as procedure with args libg_elem_t *, void *
$define %func settingsDhcpStatus as procedure with args libg_elem_t *, void *
$define %func settingsPing as procedure with args libg_elem_t *, void *
$define %func settingsDnsMode as procedure with args libg_elem_t *, void *
$define %func settingsDnsSelect as procedure with args libg_elem_t *, void *
$define %func settingsDnsAdd as procedure with args libg_elem_t *, void *
$define %func settingsDnsRemove as procedure with args libg_elem_t *, void *
$define %func settingsDnsNew as procedure with args libg_elem_t *, void *
$define %func settingsDnsSave as procedure with args libg_elem_t *, void *
$define %func settingsScreenLoad as procedure with args settings_app_t *
$define %func settingsScreenStatus as procedure with args settings_app_t *
$define %func settingsScreenEdit as procedure with args libg_elem_t *, void *
$define %func settingsScreenSave as procedure with args libg_elem_t *, void *
$define %func settingsFontLoad as procedure with args settings_app_t *
$define %func settingsFontSave as procedure with args libg_elem_t *, void *
$define %func settingsFontEdit as procedure with args libg_elem_t *, void *
$define %func settingsEditorsLoad as function with args settings_app_t *
$define %func settingsEditorsFree as procedure with args settings_app_t *
$define %func settingsEditorsRefresh as procedure with args settings_app_t *
$define %func settingsRecordSelect as procedure with args libg_elem_t *, void *
$define %func settingsRecordNew as procedure with args libg_elem_t *, void *
$define %func settingsRecordEdit as procedure with args libg_elem_t *, void *
$define %func settingsRecordSave as procedure with args libg_elem_t *, void *
$define %func settingsRecordRemove as procedure with args libg_elem_t *, void *
$define %func settingsBrowseFont as procedure with args element, userdata
$define %func settingsBrowseProgram as procedure with args element, userdata
$define %func settingsBrowseIcon as procedure with args element, userdata
$define %func settingsFileInit as procedure with args app
$define %func settingsFileTick as procedure with args app
$define %func settingsFileClose as procedure with args app
$define %func settingsCustomizationLoad as procedure with args app
$define %func settingsCustomizationInit as procedure with args app
$define %func settingsCustomizationTick as procedure with args app
$define %func settingsCustomizationFree as procedure with args app
$define %func settingsCustomizationEdit as procedure with args element, app
$define %func settingsCustomizationColor as procedure with args element, app
$define %func settingsCustomizationHex as procedure with args element, app
$define %func settingsCustomizationSave as procedure with args element, app
$define %func settingsCustomizationClear as procedure with args element, app
$define %func settingsCustomizationReset as procedure with args element, app
$define %func settingsBrowseWallpaper as procedure with args element, app

$define %func settingsKeyMapsCancel as procedure with args libg_elem_t *, void *
$define %func settingsKeyMapsConfirm as procedure with args libg_elem_t *,
	void *
$define %func settingsKeyMapsRecord as procedure with args libg_elem_t *, void *
$define %func settingsBrowseKeyMap as procedure with args libg_elem_t *, void *
$define %func settingsKeyMapsEvent as function with args const sprot_event_t *,
	settings_app_t *

*/

/* !SPACE!

$space %export settingsNote
$space %export settingsError
$space %export settingsNumber
$space %export settingsBind
$space %export settingsNetworkLoad
$space %export settingsNetworkTick
$space %export settingsDhcpConnect
$space %export settingsDhcpRenew
$space %export settingsDhcpRelease
$space %export settingsDhcpStop
$space %export settingsDhcpStatus
$space %export settingsPing
$space %export settingsDnsMode
$space %export settingsDnsSelect
$space %export settingsDnsAdd
$space %export settingsDnsRemove
$space %export settingsDnsNew
$space %export settingsDnsSave
$space %export settingsScreenLoad
$space %export settingsScreenStatus
$space %export settingsScreenEdit
$space %export settingsScreenSave
$space %export settingsFontLoad
$space %export settingsFontSave
$space %export settingsFontEdit
$space %export settingsEditorsLoad
$space %export settingsEditorsFree
$space %export settingsEditorsRefresh
$space %export settingsRecordSelect
$space %export settingsRecordNew
$space %export settingsRecordEdit
$space %export settingsRecordSave
$space %export settingsRecordRemove
$space %export settingsBrowseFont, settingsBrowseProgram, settingsBrowseIcon
$space %export settingsFileInit, settingsFileTick, settingsFileClose
$space %export settingsCustomizationLoad, settingsCustomizationInit
$space %export settingsCustomizationTick, settingsCustomizationFree
$space %export settingsCustomizationEdit, settingsCustomizationColor
$space %export settingsCustomizationHex, settingsCustomizationSave
$space %export settingsCustomizationClear, settingsCustomizationReset
$space %export settingsBrowseWallpaper
$space %export settingsKeyMapsLoad, settingsKeyMapsFree, settingsKeyMapsSelect
$space %export settingsKeyMapsAdd, settingsKeyMapsRemove, settingsKeyMapsReorder
$space %export settingsKeyMapsCancel, settingsKeyMapsConfirm,
	settingsKeyMapsRecord, settingsBrowseKeyMap, settingsKeyMapsEvent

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

#ifndef SETTINGS_H
#define SETTINGS_H

#include <desktop_config.h>
#include <desktop_dialog.h>
#include <desktop_view.h>
#include <libg.h>
#include <keymap.h>
#include <swm/keyboard_settings.h>
#include <sprot/client.h>
#include <native.h>
#include <stddef.h>
#include <stdint.h>

#define SETTINGS_XML "/usr/share/settings/settings.xml"
#define SETTINGS_DNS_MAX NATIVE_DNS_MAX_SERVERS
#define SETTINGS_EDITOR_COUNT 3
#define SETTINGS_CUSTOMIZATION_PAGE 7

typedef struct settings_row_text {
	char title[DESKTOP_NAME_CAP];
	char detail[DESKTOP_PATH_CAP + 32];
	char id[DESKTOP_KEY_CAP];
} settings_row_text_t;

typedef struct settings_editor {
	desktop_record_t draft;
	desktop_store_t store;
	libg_list_model_t model;
	libg_list_row_t *rows;
	settings_row_text_t *row_text;
	uint64_t model_generation;
	char order[16];
	int selected, can_remove, dirty, model_loaded;
} settings_editor_t;

typedef struct settings_app {
	desktop_appearance_t appearance;
	desktop_item_t *preview_items;
	libg_image_t *wallpaper_preview;
	size_t preview_count;
	uint64_t preview_generation;
	uint32_t preview_width, preview_height;
	char wallpaper_loaded[DESKTOP_PATH_CAP];
	char background_hex[8], background_status[160];
	desktop_panel_stats_t preview_stats;
	char preview_clock[8];
	int background_red, background_green, background_blue;
	int background_dirty, background_valid, background_can_apply;
	swm_keymap_entry_t *keymaps;
	libg_list_row_t *keymap_rows;
	libg_list_model_t keymap_model;
	size_t keymap_count;
	swm_keymap_entry_t keymap_draft;
	char keymap_status[192], keymap_shortcut_text[4096];
	uint8_t keymap_shortcut[SWM_KEYMAP_CHORD_BYTES];
	uint8_t keymap_down[SWM_KEYMAP_CHORD_BYTES];
	uint8_t keymap_pending[SWM_KEYMAP_CHORD_BYTES];
	int keymap_selected, keymap_has_selection, keymap_can_remove;
	int keymap_adding, keymap_recording, keymap_armed;
	int keymap_releasing, keymap_capture_invalid;
	settings_editor_t editors[SETTINGS_EDITOR_COUNT];
	struct api_net_iface iface;
	struct native_ping ping;
	libg_window_t *window;
	desktop_file_dialog_t *file_dialog;
	char *file_destination;
	size_t file_capacity;
	int file_editor, file_kind;
	libg_binding_t bindings[96];
	size_t binding_count;
	libg_list_model_t dns_model;
	libg_list_row_t dns_rows[SETTINGS_DNS_MAX];
	char dns_manual[SETTINGS_DNS_MAX][16];
	char dns_display[SETTINGS_DNS_MAX][16];
	size_t dns_count;
	char note[256];
	char network_status[80], network_details[256], ping_status[96];
	char dns_effective[512], ping_target[64], dns_server[64];
	char dhcp_operation[32];
	char screen_status[192], screen_details[192], screen_modes[192];
	char width[16], height[16], font_path[DESKTOP_PATH_CAP];
	char font_size[16];
	uint64_t next_status, next_ping;
	uint32_t layout_width;
	int network_handle, dhcp_pid;
	int page, automatic_resize, can_modeset, dns_automatic;
	int dns_selected, dns_can_remove, network_idle, ping_idle;
	int dns_dirty, dns_valid, screen_dirty, font_dirty;
} settings_app_t;

void
settingsNote(settings_app_t *app, const char *message);
void
settingsError(settings_app_t *app, const char *message);
int
settingsNumber(const char *text, uint32_t minimum, uint32_t maximum,
	       uint32_t *value);
void
settingsBind(settings_app_t *app, const char *name, void *data, size_t capacity,
	     int kind);
void
settingsNetworkLoad(settings_app_t *app);
void
settingsNetworkTick(settings_app_t *app, uint64_t now);
void
settingsDhcpConnect(libg_elem_t *elem, void *userdata);
void
settingsDhcpRenew(libg_elem_t *elem, void *userdata);
void
settingsDhcpRelease(libg_elem_t *elem, void *userdata);
void
settingsDhcpStop(libg_elem_t *elem, void *userdata);
void
settingsDhcpStatus(libg_elem_t *elem, void *userdata);
void
settingsPing(libg_elem_t *elem, void *userdata);
void
settingsDnsMode(libg_elem_t *elem, void *userdata);
void
settingsDnsSelect(libg_elem_t *elem, void *userdata);
void
settingsDnsAdd(libg_elem_t *elem, void *userdata);
void
settingsDnsRemove(libg_elem_t *elem, void *userdata);
void
settingsDnsNew(libg_elem_t *elem, void *userdata);
void
settingsDnsSave(libg_elem_t *elem, void *userdata);
void
settingsScreenLoad(settings_app_t *app);
void
settingsScreenStatus(settings_app_t *app);
void
settingsScreenEdit(libg_elem_t *elem, void *userdata);
void
settingsScreenSave(libg_elem_t *elem, void *userdata);
void
settingsFontLoad(settings_app_t *app);
void
settingsFontSave(libg_elem_t *elem, void *userdata);
void
settingsFontEdit(libg_elem_t *elem, void *userdata);
int
settingsEditorsLoad(settings_app_t *app);
void
settingsEditorsFree(settings_app_t *app);
void
settingsEditorsRefresh(settings_app_t *app);
void
settingsRecordSelect(libg_elem_t *elem, void *userdata);
void
settingsRecordNew(libg_elem_t *elem, void *userdata);
void
settingsRecordEdit(libg_elem_t *elem, void *userdata);
void
settingsRecordSave(libg_elem_t *elem, void *userdata);
void
settingsRecordRemove(libg_elem_t *elem, void *userdata);
void
settingsBrowseFont(libg_elem_t *elem, void *userdata);
void
settingsBrowseProgram(libg_elem_t *elem, void *userdata);
void
settingsBrowseIcon(libg_elem_t *elem, void *userdata);
void
settingsFileInit(settings_app_t *app);
void
settingsFileTick(settings_app_t *app);
void
settingsFileClose(settings_app_t *app);
void
settingsKeyMapsLoad(settings_app_t *app);
void
settingsKeyMapsFree(settings_app_t *app);
void
settingsKeyMapsSelect(libg_elem_t *elem, void *userdata);
void
settingsKeyMapsAdd(libg_elem_t *elem, void *userdata);
void
settingsKeyMapsRemove(libg_elem_t *elem, void *userdata);
void
settingsKeyMapsReorder(libg_elem_t *elem, void *userdata);

void
settingsKeyMapsCancel(libg_elem_t *elem, void *userdata);

void
settingsKeyMapsConfirm(libg_elem_t *elem, void *userdata);

void
settingsKeyMapsRecord(libg_elem_t *elem, void *userdata);

void
settingsBrowseKeyMap(libg_elem_t *elem, void *userdata);

int
settingsKeyMapsEvent(const sprot_event_t *event, settings_app_t *app);

void
settingsCustomizationLoad(settings_app_t *app);
void
settingsCustomizationInit(settings_app_t *app);
void
settingsCustomizationTick(settings_app_t *app);
void
settingsCustomizationFree(settings_app_t *app);
void
settingsCustomizationEdit(libg_elem_t *elem, void *userdata);
void
settingsCustomizationColor(libg_elem_t *elem, void *userdata);
void
settingsCustomizationHex(libg_elem_t *elem, void *userdata);
void
settingsCustomizationSave(libg_elem_t *elem, void *userdata);
void
settingsCustomizationClear(libg_elem_t *elem, void *userdata);
void
settingsCustomizationReset(libg_elem_t *elem, void *userdata);
void
settingsBrowseWallpaper(libg_elem_t *elem, void *userdata);

#endif
