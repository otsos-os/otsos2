/* !DEFINES!
$define %type keymap_t as physical key symbols at four modifier levels
$define %type keymap_error_t as source line and parse failure description
$define %func keymapIdValid as function with args const char *
$define %func keymapParse as function with args const char *, size_t,
	keymap_t *, keymap_error_t *
$define %func keymapLoad as function with args const char *, keymap_t *,
	keymap_error_t *
$define %func keymapTranslate as function with args const keymap_t *,
	uint32_t, uint32_t
$define %func keymapUtf8 as function with args uint32_t, char *
*/
/* !SPACE!
$space %export keymapIdValid, keymapParse, keymapLoad
$space %export keymapTranslate, keymapUtf8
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

#ifndef LIBKEYMAP_H
#define LIBKEYMAP_H

#include <stddef.h>
#include <stdint.h>

#define KEYMAP_ID_CAP 32
#define KEYMAP_NAME_CAP 96
#define KEYMAP_KEY_COUNT 256
#define KEYMAP_LEVEL_COUNT 4
#define KEYMAP_FILE_MAX 65536

/* Modifier bits match the native physical keyboard ABI. */
#define KEYMAP_MOD_SHIFT 0x0003u
#define KEYMAP_MOD_CTRL 0x000cu
#define KEYMAP_MOD_LALT 0x0010u
#define KEYMAP_MOD_ALTGR 0x0020u
#define KEYMAP_MOD_SUPER 0x00c0u
#define KEYMAP_MOD_CAPS 0x0100u
#define KEYMAP_MOD_NUM 0x0200u

#define KEYMAP_KEY_DEFINED 0x01u
#define KEYMAP_KEY_CAPS 0x02u
#define KEYMAP_KEY_NUM 0x04u
#define KEYMAP_KEY_CAPS_ALTGR 0x08u

typedef struct {
	uint32_t symbols[KEYMAP_KEY_COUNT][KEYMAP_LEVEL_COUNT];
	uint8_t flags[KEYMAP_KEY_COUNT];
	char id[KEYMAP_ID_CAP];
	char name[KEYMAP_NAME_CAP];
} keymap_t;

typedef struct {
	char message[160];
	uint32_t line;
} keymap_error_t;

int
keymapIdValid(const char *id);
/* On failure the destination is unchanged. */
int
keymapParse(const char *data, size_t size, keymap_t *map,
    keymap_error_t *error);
int
keymapLoad(const char *path, keymap_t *map, keymap_error_t *error);
uint32_t
keymapTranslate(const keymap_t *map, uint32_t usage, uint32_t modifiers);
/* Writes up to four bytes without a terminator; zero means invalid scalar. */
size_t
keymapUtf8(uint32_t codepoint, char *out);

#endif
