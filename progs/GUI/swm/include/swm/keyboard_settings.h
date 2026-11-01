/* !DEFINES!
$define %type swm_keymap_entry_t as registry layout id, display name and path
*/
/* !SPACE!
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

#ifndef SWM_KEYBOARD_SETTINGS_H
#define SWM_KEYBOARD_SETTINGS_H

#include <stddef.h>
#include <stdint.h>

/* Registry contract shared by its writer (Settings) and reader (SWM). */
#define SWM_KEYMAP_HIVE "desktop"
#define SWM_KEYMAP_KEY "KeyMaps"
#define SWM_KEYMAP_IDS "EnabledLayouts"
#define SWM_KEYMAP_NAMES "LayoutNames"
#define SWM_KEYMAP_PATHS "LayoutPaths"
#define SWM_KEYMAP_SHORTCUT "SwitchKeys"
#define SWM_KEYMAP_PATH_CAP 512
#define SWM_KEYMAP_KEY_COUNT 256
#define SWM_KEYMAP_CHORD_BYTES (SWM_KEYMAP_KEY_COUNT / 8)

/* Entries in the three multi-strings have matching indices. */
typedef struct {
	char id[32];
	char name[96];
	char path[SWM_KEYMAP_PATH_CAP];
} swm_keymap_entry_t;

/* SwitchKeys is a byte array: bit n denotes physical USB HID usage n. */
#endif
