/* !DEFINES!
$define %type swm_keyboard_config_t as owned validated session configuration
$define %func swm_keyboard_config_read as function with args int,
	swm_keyboard_config_t *, uint64_t *, keymap_error_t *
$define %func swm_keyboard_config_free as procedure with args
	swm_keyboard_config_t *
*/
/* !SPACE!
$space %export swm_keyboard_config_read, swm_keyboard_config_free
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

#ifndef SWM_KEYBOARD_CONFIG_H
#define SWM_KEYBOARD_CONFIG_H

#include <swm/keyboard_settings.h>
#include <keymap.h>

typedef struct {
	swm_keymap_entry_t *entries;
	keymap_t *maps;
	size_t count;
	uint8_t shortcut[SWM_KEYMAP_CHORD_BYTES];
} swm_keyboard_config_t;

int
swm_keyboard_config_read(int reg, swm_keyboard_config_t *config,
    uint64_t *generation, keymap_error_t *error);
void
swm_keyboard_config_free(swm_keyboard_config_t *config);

#endif
