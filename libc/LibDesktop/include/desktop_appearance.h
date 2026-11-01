/* !DEFINES!
$define %type desktop_appearance_t as wallpaper path and opaque RGB background
$define %func desktopAppearanceDefault as procedure with args appearance
$define %func desktopAppearanceLoad as function with args appearance
$define %func desktopAppearanceSave as function with args appearance
$const DESKTOP_BACKGROUND_DEFAULT as the original desktop background RGB
*/
/* !SPACE!
$space %export desktop_appearance_t, desktopAppearanceDefault
$space %export desktopAppearanceLoad, desktopAppearanceSave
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

#ifndef DESKTOP_APPEARANCE_H
#define DESKTOP_APPEARANCE_H

#include <desktop_config.h>

#define DESKTOP_BACKGROUND_DEFAULT 0x181a20U
#define DESKTOP_APPEARANCE_KEY "Appearance"

typedef struct desktop_appearance {
	char wallpaper[DESKTOP_PATH_CAP];
	uint32_t color;
} desktop_appearance_t;

void
desktopAppearanceDefault(desktop_appearance_t *appearance);
int
desktopAppearanceLoad(desktop_appearance_t *appearance);
int
desktopAppearanceSave(const desktop_appearance_t *appearance);

#endif
