/* !DEFINES!
$define %type swm_keyboard as loaded maps, registry generation and key chord
$define %func keyboard_cycle as procedure with args swm_keyboard_t *
$define %func swm_keyboard_snapshot as procedure with args swm_state_t *,
	const sprot_keymap_query_t *, sprot_keymap_reply_t *
$define %func swm_keyboard_init as function with args swm_state_t *
$define %func swm_keyboard_close as procedure with args swm_state_t *
$define %func swm_keyboard_refresh as procedure with args swm_state_t *
$define %func swm_keyboard_event as function with args swm_state_t *, const
	struct srapi_input_event *
$define %func swm_keyboard_text as procedure with args swm_state_t *,
	swm_surface_t *, const struct srapi_input_event *
*/
/* !SPACE!
$space %internal keyboard_cycle
$space %export swm_keyboard_snapshot
$space %export swm_keyboard_init, swm_keyboard_close, swm_keyboard_refresh
$space %export swm_keyboard_event, swm_keyboard_text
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

#include "keyboard.h"
#include "config.h"
#include "../protocol/protocol.h"
#include "../window/window.h"

#include <native.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct swm_keyboard {
	swm_keyboard_config_t config;
	uint64_t generation;
	uint64_t revision;
	size_t current;
	int reg, have_generation, configured, pending, blocked;
	uint8_t down[SWM_KEYMAP_CHORD_BYTES];
	uint8_t consumed[SWM_KEYMAP_CHORD_BYTES];
};

int
swm_keyboard_init(swm_state_t *swm)
{
	static const char recovery[] =
#include "../../build/keyboard/us.inc"
	;
	swm_keyboard_t *keyboard;

	keyboard = calloc(1, sizeof(*keyboard));
	if (keyboard == NULL) {
		return (-1);
	}
	keyboard->config.maps = calloc(1, sizeof(*keyboard->config.maps));
	keyboard->config.entries = calloc(1,
	    sizeof(*keyboard->config.entries));
	if (keyboard->config.maps == NULL ||
	    keyboard->config.entries == NULL ||
	    keymapParse(recovery, sizeof(recovery) - 1,
		keyboard->config.maps, NULL) != 0) {
		swm_keyboard_config_free(&keyboard->config);
		free(keyboard);
		return (-1);
	}
	strcpy(keyboard->config.entries[0].id, keyboard->config.maps[0].id);
	keyboard->config.count = 1;
	keyboard->reg = -1;
	keyboard->revision = 1;
	swm->keyboard = keyboard;
	swm_keyboard_refresh(swm);
	return (0);
}

void
swm_keyboard_close(swm_state_t *swm)
{
	swm_keyboard_t *keyboard;

	keyboard = swm->keyboard;
	if (keyboard == NULL) {
		return;
	}
	if (keyboard->reg >= 0) {
		(void)regClose(keyboard->reg);
	}
	swm_keyboard_config_free(&keyboard->config);
	free(keyboard);
	swm->keyboard = NULL;
}

void
swm_keyboard_refresh(swm_state_t *swm)
{
	swm_keyboard_config_t config;
	keymap_error_t error;
	swm_keyboard_t *keyboard;
	uint64_t generation;
	size_t i, current;

	keyboard = swm->keyboard;
	if (keyboard == NULL) {
		return;
	}
	if (keyboard->reg < 0) {
		keyboard->reg = regOpen(SWM_KEYMAP_HIVE, SWM_KEYMAP_KEY,
		    API_REG_OPEN_READ, 1);
		if (keyboard->reg < 0) {
			return;
		}
		keyboard->have_generation = 0;
	}
	if (regGeneration(keyboard->reg, &generation) != 0) {
		(void)regClose(keyboard->reg);
		keyboard->reg = -1;
		return;
	}
	if (keyboard->have_generation && generation == keyboard->generation) {
		return;
	}
	memset(&error, 0, sizeof(error));
	if (swm_keyboard_config_read(keyboard->reg, &config, &generation,
	    &error) != 0) {
		if (errno != EAGAIN) {
			keyboard->generation = generation;
			keyboard->have_generation = 1;
			fprintf(stderr, "swm: cannot apply KeyMaps: %s\n",
			    error.message[0] != 0 ? error.message :
				strerror(errno));
		}
		return;
	}
	current = 0;
	for (i = 0; keyboard->configured && i < config.count; i++) {
		if (strcmp(config.entries[i].id,
		    keyboard->config.entries[keyboard->current].id) == 0) {
			current = i;
			break;
		}
	}
	swm_keyboard_config_free(&keyboard->config);
	keyboard->config = config;
	keyboard->configured = 1;
	keyboard->current = current;
	keyboard->revision++;
	if (keyboard->revision == 0) {
		keyboard->revision = 1;
	}
	keyboard->generation = generation;
	keyboard->have_generation = 1;
	keyboard->pending = 0;
	/* Wait for held keys to be released after a configuration change. */
	keyboard->blocked = 0;
	for (i = 0; i < sizeof(keyboard->down); i++) {
		keyboard->blocked |= keyboard->down[i] != 0;
	}
}

static void
keyboard_cycle(swm_keyboard_t *keyboard)
{
	keyboard->current = (keyboard->current + 1) % keyboard->config.count;
	keyboard->revision++;
	if (keyboard->revision == 0) {
		keyboard->revision = 1;
	}
}

void
swm_keyboard_snapshot(swm_state_t *swm, const sprot_keymap_query_t *query,
    sprot_keymap_reply_t *reply)
{
	swm_keyboard_t *keyboard;
	const keymap_t *map;

	_Static_assert(KEYMAP_KEY_COUNT == SPROT_KEYMAP_KEYS, "key range");
	_Static_assert(KEYMAP_LEVEL_COUNT == SPROT_KEYMAP_LEVELS, "key levels");
	memset(reply, 0, sizeof(*reply));
	keyboard = swm->keyboard;
	if (keyboard == NULL) {
		reply->status = ENODEV;
		return;
	}
	if (query->count == 0 || query->count > SPROT_KEYMAP_CHUNK ||
	    query->first > SPROT_KEYMAP_KEYS ||
	    query->count > SPROT_KEYMAP_KEYS - query->first) {
		reply->status = EINVAL;
		return;
	}
	if (query->generation != 0 && query->generation != keyboard->revision) {
		reply->status = EAGAIN;
		return;
	}
	map = &keyboard->config.maps[keyboard->current];
	reply->generation = keyboard->revision;
	reply->first = query->first;
	reply->count = query->count;
	memcpy(reply->symbols, &map->symbols[query->first],
	    (size_t)query->count * sizeof(map->symbols[0]));
	memcpy(reply->flags, &map->flags[query->first], query->count);
	memcpy(reply->id, map->id, sizeof(reply->id));
	memcpy(reply->name, map->name, sizeof(reply->name));
}

int
swm_keyboard_event(swm_state_t *swm, const struct srapi_input_event *event)
{
	swm_keyboard_t *keyboard;
	swm_surface_t *focused;
	uint32_t usage, byte, bit;
	size_t i;
	int press, release, any, match, consumed;

	keyboard = swm->keyboard;
	if (keyboard == NULL) {
		return (0);
	}
	if ((event->flags & SRAPI_INPUT_DROPPED) != 0) {
		keyboard->pending = keyboard->blocked = 0;
		memset(keyboard->down, 0, sizeof(keyboard->down));
		memset(keyboard->consumed, 0, sizeof(keyboard->consumed));
		return (1);
	}
	usage = event->key;
	if (usage < 4 || usage >= SWM_KEYMAP_KEY_COUNT) {
		return (0);
	}
	byte = usage / 8;
	bit = 1u << (usage % 8);
	press = (event->flags & SRAPI_KEY_PRESS) != 0;
	release = (event->flags & SRAPI_KEY_RELEASE) != 0;
	if (press) {
		keyboard->down[byte] |= bit;
	} else if (release) {
		keyboard->down[byte] &= ~bit;
	}
	consumed = (keyboard->consumed[byte] & bit) != 0;
	if (release) {
		keyboard->consumed[byte] &= ~bit;
	}
	focused = swm_window_keyboard(swm);
	if (focused != NULL && focused->shortcuts_inhibited) {
		keyboard->pending = keyboard->blocked = 0;
		for (i = 0; i < sizeof(keyboard->down); i++) {
			keyboard->blocked |= keyboard->down[i] != 0;
		}
		return (consumed);
	}
	any = 0;
	match = 1;
	for (i = 0; i < sizeof(keyboard->down); i++) {
		any |= keyboard->down[i];
		match &= keyboard->down[i] == keyboard->config.shortcut[i];
	}
	if (press && (keyboard->config.shortcut[byte] & bit) == 0) {
		keyboard->blocked = 1;
	}
	if (press && match && !keyboard->blocked) {
		keyboard->pending = 1;
		keyboard->consumed[byte] |= bit;
		consumed = 1;
	}
	if (!any) {
		if (keyboard->pending && !keyboard->blocked) {
			keyboard_cycle(keyboard);
		}
		keyboard->pending = keyboard->blocked = 0;
	}
	return (consumed);
}

void
swm_keyboard_text(swm_state_t *swm, swm_surface_t *surface,
    const struct srapi_input_event *event)
{
	sprot_body_text_t text;
	swm_keyboard_t *keyboard;
	uint32_t codepoint;

	keyboard = swm->keyboard;
	if (keyboard == NULL || surface == NULL || surface->owner == NULL ||
	    surface->owner->version_minor < 9 ||
	    (event->flags & (SRAPI_KEY_PRESS | SRAPI_KEY_REPEAT)) == 0) {
		return;
	}
	codepoint = keymapTranslate(&keyboard->config.maps[keyboard->current],
	    event->key, event->mods);
	memset(&text, 0, sizeof(text));
	text.length = (uint32_t)keymapUtf8(codepoint, text.utf8);
	if (text.length != 0) {
		(void)swm_protocol_send_event(swm, surface->owner->peer,
		    SPROT_EVT_TEXT, surface->id, 0, &text, sizeof(text));
	}
}
