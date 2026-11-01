/* !DEFINES!
$define %func keymapTranslate as function with args const keymap_t *,
	uint32_t, uint32_t
$define %func keymapUtf8 as function with args uint32_t, char *
*/
/* !SPACE!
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

#include <keymap.h>

uint32_t
keymapTranslate(const keymap_t *map, uint32_t usage, uint32_t modifiers)
{
	uint32_t level, flags, caps;

	if (map == NULL || usage >= KEYMAP_KEY_COUNT ||
	    (modifiers & (KEYMAP_MOD_CTRL | KEYMAP_MOD_LALT |
		KEYMAP_MOD_SUPER)) != 0) {
		return (0);
	}
	flags = map->flags[usage];
	level = (modifiers & KEYMAP_MOD_SHIFT) != 0;
	if ((flags & KEYMAP_KEY_NUM) != 0 &&
	    ((modifiers & KEYMAP_MOD_NUM) == 0 || level != 0)) {
		return (0);
	}
	caps = KEYMAP_KEY_CAPS;
	if ((modifiers & KEYMAP_MOD_ALTGR) != 0) {
		level += 2;
		caps = KEYMAP_KEY_CAPS_ALTGR;
	}
	if ((flags & caps) != 0 && (modifiers & KEYMAP_MOD_CAPS) != 0) {
		level ^= 1;
	}
	return (map->symbols[usage][level]);
}

size_t
keymapUtf8(uint32_t codepoint, char *out)
{
	if (out == NULL || codepoint == 0 || codepoint > 0x10ffff ||
	    (codepoint >= 0xd800 && codepoint <= 0xdfff)) {
		return (0);
	}
	if (codepoint < 0x80) {
		out[0] = (char)codepoint;
		return (1);
	}
	if (codepoint < 0x800) {
		out[0] = (char)(0xc0 | (codepoint >> 6));
		out[1] = (char)(0x80 | (codepoint & 0x3f));
		return (2);
	}
	if (codepoint < 0x10000) {
		out[0] = (char)(0xe0 | (codepoint >> 12));
		out[1] = (char)(0x80 | ((codepoint >> 6) & 0x3f));
		out[2] = (char)(0x80 | (codepoint & 0x3f));
		return (3);
	}
	out[0] = (char)(0xf0 | (codepoint >> 18));
	out[1] = (char)(0x80 | ((codepoint >> 12) & 0x3f));
	out[2] = (char)(0x80 | ((codepoint >> 6) & 0x3f));
	out[3] = (char)(0x80 | (codepoint & 0x3f));
	return (4);
}
