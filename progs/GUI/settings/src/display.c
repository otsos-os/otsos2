/* !DEFINES!

$define %func settings_modes as function with args struct api_drm_modes *
$define %func settingsScreenStatus as procedure with args settings_app_t *
$define %func settingsScreenLoad as procedure with args settings_app_t *
$define %func settingsScreenEdit as procedure with args libg_elem_t *, void *
$define %func settings_screen_write as function with args int, int, uint32_t,
	uint32_t
$define %func settingsScreenSave as procedure with args libg_elem_t *, void *
$define %func settingsFontLoad as procedure with args settings_app_t *
$define %func settingsFontEdit as procedure with args libg_elem_t *, void *
$define %func settingsFontSave as procedure with args libg_elem_t *, void *

*/

/* !SPACE!

$space %internal settings_modes
$space %export settingsScreenStatus
$space %export settingsScreenLoad
$space %export settingsScreenEdit
$space %internal settings_screen_write
$space %export settingsScreenSave
$space %export settingsFontLoad
$space %export settingsFontEdit
$space %export settingsFontSave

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
#include <libttf.h>

static int
settings_modes(struct api_drm_modes *modes)
{
	memset(modes, 0, sizeof(*modes));
	if (drmGetModes(modes) != 0 || modes->count == 0) {
		return (-1);
	}
	modes->max_entries = modes->count;
	modes->entries = calloc(modes->count, sizeof(*modes->entries));
	if (modes->entries == NULL) {
		return (-1);
	}
	if (drmGetModes(modes) != 0) {
		free(modes->entries);
		modes->entries = NULL;
		return (-1);
	}
	return (0);
}

void
settingsScreenStatus(settings_app_t *app)
{
	struct api_drm_info info;
	struct api_drm_modes modes;
	const struct api_drm_mode *preferred;

	memset(&info, 0, sizeof(info));
	if (drmInfo(&info) != 0 || !info.available) {
		app->can_modeset = 0;
		snprintf(app->screen_status, sizeof(app->screen_status),
			 "No display is available.");
		app->screen_details[0] = '\0';
		app->screen_modes[0] = '\0';
		return;
	}
	app->can_modeset = (info.capabilities & API_DRM_CAP_MODESET) != 0;
	snprintf(app->screen_status, sizeof(app->screen_status),
		 "%u x %u pixels", info.width, info.height);
	snprintf(app->screen_details, sizeof(app->screen_details),
		 "Graphics driver: %s\nColor depth: %u bits", info.driver_name,
		 info.bpp);
	if (settings_modes(&modes) == 0) {
		preferred = modes.preferred < modes.count
				? &modes.entries[modes.preferred]
				: NULL;
		if (preferred != NULL) {
			snprintf(app->screen_modes, sizeof(app->screen_modes),
				 "%u supported modes. Preferred: %u x %u.",
				 modes.count, preferred->width,
				 preferred->height);
		} else {
			snprintf(app->screen_modes, sizeof(app->screen_modes),
				 "%u supported modes.", modes.count);
		}
		free(modes.entries);
	}
	if (!app->can_modeset) {
		snprintf(app->screen_modes, sizeof(app->screen_modes),
			 "This display uses a fixed firmware resolution.");
	}
}

void
settingsScreenLoad(settings_app_t *app)
{
	struct api_drm_info info;
	uint32_t width, height;
	int reg;

	memset(&info, 0, sizeof(info));
	(void)drmInfo(&info);
	width = info.width != 0 ? info.width : 1024;
	height = info.height != 0 ? info.height : 768;
	app->automatic_resize = 1;
	reg = regOpen("SYSTEM", "Drm.Screen", API_REG_OPEN_READ, 0);
	if (reg >= 0) {
		(void)regGetBool(reg, "AutoResize", &app->automatic_resize);
		(void)regGetU32(reg, "Width", &width);
		(void)regGetU32(reg, "Height", &height);
		(void)regClose(reg);
	}
	snprintf(app->width, sizeof(app->width), "%u", width);
	snprintf(app->height, sizeof(app->height), "%u", height);
	settingsScreenStatus(app);
}

void
settingsScreenEdit(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	app->screen_dirty = 1;
	settingsNote(app, "Screen changes are ready to apply.");
}

static int
settings_screen_write(int reg, int automatic, uint32_t width, uint32_t height)
{
	struct api_reg_value values[3];
	uint8_t enabled;

	enabled = automatic ? 1 : 0;
	memset(values, 0, sizeof(values));
	values[0].name = "AutoResize";
	values[0].type = API_REG_TYPE_BOOL;
	values[0].data = &enabled;
	values[0].size = sizeof(enabled);
	values[1].name = "Width";
	values[1].type = API_REG_TYPE_U32;
	values[1].data = &width;
	values[1].size = sizeof(width);
	values[2].name = "Height";
	values[2].type = API_REG_TYPE_U32;
	values[2].data = &height;
	values[2].size = sizeof(height);
	return (regSetMany(reg, values, 3));
}

void
settingsScreenSave(libg_elem_t *elem, void *userdata)
{
	struct api_drm_modes modes;
	settings_app_t *app;
	uint32_t width, height, old_width, old_height, i;
	int reg, old_automatic, supported, result, error;

	(void)elem;
	app = userdata;
	if (!app->can_modeset) {
		settingsNote(app,
			     "This graphics driver cannot change resolution.");
		return;
	}
	width = 1024;
	height = 768;
	if (!app->automatic_resize &&
	    (settingsNumber(app->width, 1, 16384, &width) != 0 ||
	     settingsNumber(app->height, 1, 16384, &height) != 0)) {
		settingsNote(
		    app, "Width and Height must be valid pixel dimensions.");
		return;
	}
	if (!app->automatic_resize) {
		supported = 0;
		if (settings_modes(&modes) != 0) {
			settingsNote(app,
				     "Cannot read supported display modes.");
			return;
		}
		for (i = 0; i < modes.count; i++) {
			if (modes.entries[i].width == width &&
			    modes.entries[i].height == height) {
				supported = 1;
				break;
			}
		}
		free(modes.entries);
		if (!supported) {
			settingsNote(
			    app,
			    "This display does not support that resolution.");
			return;
		}
	}
	reg = regOpen("SYSTEM", "Drm.Screen", API_REG_OPEN_RW, 0);
	if (reg < 0) {
		settingsError(app, "Cannot open screen settings");
		return;
	}
	old_width = width;
	old_height = height;
	old_automatic = 1;
	(void)regGetU32(reg, "Width", &old_width);
	(void)regGetU32(reg, "Height", &old_height);
	(void)regGetBool(reg, "AutoResize", &old_automatic);
	if (app->automatic_resize) {
		width = old_width;
		height = old_height;
	}
	result =
	    settings_screen_write(reg, app->automatic_resize, width, height);
	if (result == 0) {
		result = regUpd(API_REG_CONSUMER_DRM);
		if (result != 0) {
			error = errno;
			(void)settings_screen_write(reg, old_automatic,
						    old_width, old_height);
			(void)regUpd(API_REG_CONSUMER_DRM);
			errno = error;
		}
	}
	(void)regClose(reg);
	if (result != 0) {
		settingsError(app, "Cannot apply screen settings");
		return;
	}
	app->screen_dirty = 0;
	snprintf(app->width, sizeof(app->width), "%u", width);
	snprintf(app->height, sizeof(app->height), "%u", height);
	settingsScreenStatus(app);
	settingsNote(app, "Screen settings saved and applied.");
}

void
settingsFontLoad(settings_app_t *app)
{
	uint32_t size;
	int reg;

	snprintf(app->font_path, sizeof(app->font_path), "%s",
		 LIBG_DEFAULT_FONT);
	size = LIBG_DEFAULT_FONT_SIZE_EM;
	reg = regOpen("libg", "Font", API_REG_OPEN_READ, 1);
	if (reg >= 0) {
		(void)regGetString(reg, "Path", app->font_path,
				   sizeof(app->font_path));
		(void)regGetU32(reg, "Size", &size);
		(void)regClose(reg);
	}
	snprintf(app->font_size, sizeof(app->font_size), "%u", size);
}

void
settingsFontEdit(libg_elem_t *elem, void *userdata)
{
	settings_app_t *app;

	(void)elem;
	app = userdata;
	app->font_dirty = 1;
	settingsNote(app, "Font changes are ready to apply.");
}

void
settingsFontSave(libg_elem_t *elem, void *userdata)
{
	struct api_reg_value values[2];
	settings_app_t *app;
	ttf_font_t *font;
	uint32_t size;
	int reg, result;

	(void)elem;
	app = userdata;
	if (settingsNumber(app->font_size, 8, 48, &size) != 0) {
		settingsNote(app, "Font size must be between 8 and 48 pixels.");
		return;
	}
	font = NULL;
	if (app->font_path[0] != '/' ||
	    ttfLoadFile(app->font_path, &font) != TTF_OK) {
		settingsNote(
		    app, "Choose a readable TrueType or OpenType font file.");
		return;
	}
	ttfFree(font);
	reg = regOpen("libg", "Font", API_REG_OPEN_RW | API_REG_OPEN_CREATE, 1);
	if (reg < 0) {
		settingsError(app, "Cannot open font settings");
		return;
	}
	memset(values, 0, sizeof(values));
	values[0].name = "Path";
	values[0].type = API_REG_TYPE_STRING;
	values[0].data = app->font_path;
	values[0].size = (uint32_t)strlen(app->font_path);
	values[1].name = "Size";
	values[1].type = API_REG_TYPE_U32;
	values[1].data = &size;
	values[1].size = sizeof(size);
	result = regSetMany(reg, values, 2);
	(void)regClose(reg);
	if (result != 0) {
		settingsError(app, "Cannot save font settings");
		return;
	}
	app->font_dirty = 0;
	settingsNote(app, "Font settings saved and applied.");
}
