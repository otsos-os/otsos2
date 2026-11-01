/* !DEFINES!
$define %func desktopAppearanceDefault as procedure with args appearance
$define %func desktopAppearanceLoad as function with args appearance
$define %func desktopAppearanceSave as function with args appearance
*/
/* !SPACE!
$space %export desktopAppearanceDefault, desktopAppearanceLoad
$space %export desktopAppearanceSave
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

#include <desktop_appearance.h>
#include <errno.h>
#include <native.h>
#include <string.h>

void
desktopAppearanceDefault(desktop_appearance_t *appearance)
{
	memset(appearance, 0, sizeof(*appearance));
	appearance->color = DESKTOP_BACKGROUND_DEFAULT;
}

int
desktopAppearanceLoad(desktop_appearance_t *appearance)
{
	desktop_appearance_t next;
	int reg, result, error;

	desktopAppearanceDefault(&next);
	reg = regOpen("desktop", DESKTOP_APPEARANCE_KEY, API_REG_OPEN_READ, 1);
	if (reg < 0) {
		if (errno != ENOENT) {
			return (-1);
		}
		*appearance = next;
		return (0);
	}
	result = regGetString(reg, "Wallpaper", next.wallpaper,
	    sizeof(next.wallpaper));
	if (result < 0 && errno == ENOENT) {
		result = 0;
	}
	if (result == 0 &&
	    regGetU32(reg, "BackgroundColor", &next.color) < 0 &&
	    errno != ENOENT) {
		result = -1;
	}
	if (result == 0 && (next.color > 0xffffffU ||
	    (next.wallpaper[0] != '\0' && next.wallpaper[0] != '/'))) {
		errno = EINVAL;
		result = -1;
	}
	error = errno;
	(void)regClose(reg);
	errno = error;
	if (result == 0) {
		*appearance = next;
	}
	return (result);
}

int
desktopAppearanceSave(const desktop_appearance_t *appearance)
{
	desktop_appearance_t snapshot;
	struct api_reg_value values[2];
	size_t length;
	int reg, result, error;

	length = strnlen(appearance->wallpaper, sizeof(appearance->wallpaper));
	if (length == sizeof(appearance->wallpaper) ||
	    appearance->color > 0xffffffU ||
	    (length != 0 && appearance->wallpaper[0] != '/')) {
		errno = EINVAL;
		return (-1);
	}
	reg = regOpen("desktop", DESKTOP_APPEARANCE_KEY,
	    API_REG_OPEN_RW | API_REG_OPEN_CREATE, 1);
	if (reg < 0) {
		return (-1);
	}
	snapshot = *appearance;
	memset(values, 0, sizeof(values));
	values[0].name = "Wallpaper";
	values[0].type = API_REG_TYPE_STRING;
	values[0].data = snapshot.wallpaper;
	values[0].size = (uint32_t)length;
	values[1].name = "BackgroundColor";
	values[1].type = API_REG_TYPE_U32;
	values[1].data = &snapshot.color;
	values[1].size = sizeof(appearance->color);
	result = regSetMany(reg, values, 2);
	error = errno;
	(void)regClose(reg);
	errno = error;
	return (result);
}
