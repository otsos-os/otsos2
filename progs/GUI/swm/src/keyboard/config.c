/* !DEFINES!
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

#include "config.h"

#include <native.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

void
swm_keyboard_config_free(swm_keyboard_config_t *config)
{
	free(config->entries);
	free(config->maps);
	memset(config, 0, sizeof(*config));
}

int
swm_keyboard_config_read(int reg, swm_keyboard_config_t *config,
    uint64_t *generation, keymap_error_t *error)
{
	swm_keyboard_config_t snapshot;
	struct api_reg_value chord;
	char **ids, **names, **paths;
	size_t count, name_count, path_count, i, j;
	uint64_t before, after;
	int result, saved_errno, any;

	memset(&snapshot, 0, sizeof(snapshot));
	memset(&chord, 0, sizeof(chord));
	ids = names = paths = NULL;
	count = name_count = path_count = 0;
	result = -1;
	if (regGeneration(reg, &before) != 0) {
		return (-1);
	}
	if (regGetStrings(reg, SWM_KEYMAP_IDS, &ids, &count) != 0 ||
	    regGetStrings(reg, SWM_KEYMAP_NAMES, &names, &name_count) != 0 ||
	    regGetStrings(reg, SWM_KEYMAP_PATHS, &paths, &path_count) != 0) {
		goto out;
	}
	if (count == 0 || count != name_count || count != path_count ||
	    count > SIZE_MAX / sizeof(*snapshot.entries) ||
	    count > SIZE_MAX / sizeof(*snapshot.maps)) {
		errno = EINVAL;
		goto out;
	}
	chord.name = SWM_KEYMAP_SHORTCUT;
	chord.data = snapshot.shortcut;
	chord.size = sizeof(snapshot.shortcut);
	if (regGet(reg, &chord) < 0) {
		goto out;
	}
	if (chord.type != API_REG_TYPE_BYTES ||
	    chord.bytes != sizeof(snapshot.shortcut)) {
		errno = EINVAL;
		goto out;
	}
	any = 0;
	for (i = 0; i < sizeof(snapshot.shortcut); i++) {
		any |= snapshot.shortcut[i];
	}
	if (!any || (snapshot.shortcut[0] & 0x0f) != 0) {
		errno = EINVAL;
		goto out;
	}
	snapshot.entries = calloc(count, sizeof(*snapshot.entries));
	snapshot.maps = calloc(count, sizeof(*snapshot.maps));
	if (snapshot.entries == NULL || snapshot.maps == NULL) {
		goto out;
	}
	snapshot.count = count;
	for (i = 0; i < count; i++) {
		if (!keymapIdValid(ids[i]) || names[i][0] == 0 ||
		    strlen(names[i]) >= sizeof(snapshot.entries[i].name) ||
		    paths[i][0] != '/' ||
		    strlen(paths[i]) >= sizeof(snapshot.entries[i].path)) {
			errno = EINVAL;
			goto out;
		}
		for (j = 0; j < i; j++) {
			if (strcmp(ids[i], ids[j]) == 0) {
				errno = EINVAL;
				goto out;
			}
		}
		strcpy(snapshot.entries[i].id, ids[i]);
		strcpy(snapshot.entries[i].name, names[i]);
		strcpy(snapshot.entries[i].path, paths[i]);
		if (keymapLoad(paths[i], &snapshot.maps[i], error) != 0) {
			goto out;
		}
	}
	result = 0;
out:
	saved_errno = errno;
	regFreeStrings(ids, count);
	regFreeStrings(names, name_count);
	regFreeStrings(paths, path_count);
	if (regGeneration(reg, &after) != 0) {
		result = -1;
		saved_errno = errno;
	} else if (before != after) {
		result = -1;
		saved_errno = EAGAIN;
	} else {
		*generation = after;
	}
	if (result == 0) {
		*config = snapshot;
	} else {
		swm_keyboard_config_free(&snapshot);
	}
	errno = saved_errno;
	return (result);
}
