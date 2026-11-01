/* !DEFINES!
$define %func keymap_error as function with args keymap_error_t *, uint32_t,
	const char *
$define %func keymapIdValid as function with args const char *
$define %func keymap_word as function with args char **
$define %func keymap_hex as function with args const char *, uint32_t *
$define %func keymap_symbol as function with args const char *, uint32_t *
$define %func keymap_entry as function with args keymap_t *, char **, size_t
$define %func keymapParse as function with args const char *, size_t,
	keymap_t *, keymap_error_t *
$define %func keymapLoad as function with args const char *, keymap_t *,
	keymap_error_t *
*/
/* !SPACE!
$space %internal keymap_error, keymap_word, keymap_hex, keymap_symbol
$space %internal keymap_entry
$space %export keymapIdValid, keymapParse, keymapLoad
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

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
keymap_error(keymap_error_t *error, uint32_t line, const char *message)
{
	if (error != NULL) {
		error->line = line;
		snprintf(error->message, sizeof(error->message), "%s", message);
	}
	errno = EINVAL;
	return (-1);
}

int
keymapIdValid(const char *id)
{
	size_t i;
	unsigned char ch;

	if (id == NULL || id[0] == '\0') {
		return (0);
	}
	for (i = 0; id[i] != '\0'; i++) {
		ch = (unsigned char)id[i];
		if (i >= KEYMAP_ID_CAP - 1 ||
		    !((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
			ch == '-' || ch == '_')) {
			return (0);
		}
	}
	return (1);
}

static char *
keymap_word(char **cursor)
{
	char *word, *p;

	p = *cursor;
	while (*p == ' ' || *p == '\t' || *p == '\r') {
		p++;
	}
	if (*p == '\0') {
		*cursor = p;
		return (NULL);
	}
	word = p;
	while (*p != '\0' && *p != ' ' && *p != '\t' && *p != '\r') {
		p++;
	}
	if (*p != '\0') {
		*p++ = '\0';
	}
	*cursor = p;
	return (word);
}

static int
keymap_hex(const char *text, uint32_t *out)
{
	size_t i;
	uint32_t value, digit;

	value = 0;
	for (i = 0; text[i] != '\0'; i++) {
		if (i >= 6) {
			return (-1);
		}
		if (text[i] >= '0' && text[i] <= '9') {
			digit = (uint32_t)(text[i] - '0');
		} else if (text[i] >= 'a' && text[i] <= 'f') {
			digit = (uint32_t)(text[i] - 'a' + 10);
		} else if (text[i] >= 'A' && text[i] <= 'F') {
			digit = (uint32_t)(text[i] - 'A' + 10);
		} else {
			return (-1);
		}
		value = value * 16 + digit;
	}
	*out = value;
	return (i != 0 ? 0 : -1);
}

static int
keymap_symbol(const char *text, uint32_t *out)
{
	uint32_t value;

	if (strcmp(text, "-") == 0) {
		*out = 0;
		return (0);
	}
	if (strncmp(text, "U+", 2) != 0 ||
	    keymap_hex(text + 2, &value) != 0 || value < 0x20 ||
	    (value >= 0x7f && value <= 0x9f) || value > 0x10ffff ||
	    (value >= 0xd800 && value <= 0xdfff)) {
		return (-1);
	}
	*out = value;
	return (0);
}

static int
keymap_entry(keymap_t *map, char **words, size_t count)
{
	uint32_t usage, i, flags;

	if (count != 7 || strncmp(words[1], "0x", 2) != 0 ||
	    keymap_hex(words[1] + 2, &usage) != 0 ||
	    !((usage >= 0x04 && usage <= 0x27) ||
		(usage >= 0x2c && usage <= 0x38) ||
		(usage >= 0x54 && usage <= 0x57) ||
		(usage >= 0x59 && usage <= 0x64) || usage == 0x67)) {
		return (-1);
	}
	if ((map->flags[usage] & KEYMAP_KEY_DEFINED) != 0) {
		return (-1);
	}
	flags = KEYMAP_KEY_DEFINED;
	if (strcmp(words[2], "caps") == 0) {
		flags |= KEYMAP_KEY_CAPS;
	} else if (strcmp(words[2], "caps-altgr") == 0) {
		flags |= KEYMAP_KEY_CAPS_ALTGR;
	} else if (strcmp(words[2], "caps-all") == 0) {
		flags |= KEYMAP_KEY_CAPS | KEYMAP_KEY_CAPS_ALTGR;
	} else if (strcmp(words[2], "num") == 0) {
		if (usage < 0x59 || usage > 0x63) {
			return (-1);
		}
		flags |= KEYMAP_KEY_NUM;
	} else if (strcmp(words[2], "plain") != 0) {
		return (-1);
	}
	for (i = 0; i < KEYMAP_LEVEL_COUNT; i++) {
		if (keymap_symbol(words[3 + i], &map->symbols[usage][i]) != 0) {
			return (-1);
		}
	}
	map->flags[usage] = (uint8_t)flags;
	return (0);
}

int
keymapParse(const char *data, size_t size, keymap_t *map,
    keymap_error_t *error)
{
	keymap_t parsed;
	char line[256];
	char *words[8], *cursor, *comment;
	size_t pos, start, length, count;
	uint32_t number, entries;
	int version;

	if (error != NULL) {
		memset(error, 0, sizeof(*error));
	}
	if (data == NULL || map == NULL || size == 0 ||
	    size > KEYMAP_FILE_MAX || memchr(data, '\0', size) != NULL) {
		return (keymap_error(error, 0, "Invalid keymap data or size"));
	}
	memset(&parsed, 0, sizeof(parsed));
	pos = 0;
	number = entries = 0;
	version = 0;
	while (pos < size) {
		start = pos;
		while (pos < size && data[pos] != '\n') {
			pos++;
		}
		length = pos - start;
		pos += pos < size;
		number++;
		if (length >= sizeof(line)) {
			return (keymap_error(error, number,
			    "Line is too long"));
		}
		memcpy(line, data + start, length);
		line[length] = '\0';
		comment = strchr(line, '#');
		if (comment != NULL) {
			*comment = '\0';
		}
		cursor = line;
		words[0] = keymap_word(&cursor);
		if (words[0] == NULL) {
			continue;
		}
		if (version && strcmp(words[0], "name") == 0) {
			while (*cursor == ' ' || *cursor == '\t') {
				cursor++;
			}
			length = strlen(cursor);
			while (length != 0 && (cursor[length - 1] == ' ' ||
			    cursor[length - 1] == '\t' ||
			    cursor[length - 1] == '\r')) {
				length--;
			}
			if (length == 0 || length >= sizeof(parsed.name) ||
			    parsed.name[0] != '\0') {
				return (keymap_error(error, number,
				    "Invalid or duplicate name"));
			}
			memcpy(parsed.name, cursor, length);
			parsed.name[length] = '\0';
			continue;
		}
		count = 1;
		while (count < 8 &&
		    (words[count] = keymap_word(&cursor)) != NULL) {
			count++;
		}
		if (!version) {
			if (count != 2 || strcmp(words[0], "kmap") != 0 ||
			    strcmp(words[1], "1") != 0) {
				return (keymap_error(error, number,
				    "Expected kmap 1 header"));
			}
			version = 1;
		} else if (strcmp(words[0], "id") == 0) {
			if (count != 2 || !keymapIdValid(words[1]) ||
			    parsed.id[0] != '\0') {
				return (keymap_error(error, number,
				    "Invalid or duplicate id"));
			}
			memcpy(parsed.id, words[1], strlen(words[1]) + 1);
		} else if (strcmp(words[0], "key") == 0) {
			if (keymap_entry(&parsed, words, count) != 0) {
				return (keymap_error(error, number,
				    "Invalid or duplicate key definition"));
			}
			entries++;
		} else {
			return (keymap_error(error, number,
			    "Unknown directive"));
		}
	}
	if (!version || parsed.id[0] == '\0' || parsed.name[0] == '\0' ||
	    entries == 0) {
		return (keymap_error(error, number,
		    "Keymap needs an id, name and key definitions"));
	}
	*map = parsed;
	return (0);
}

int
keymapLoad(const char *path, keymap_t *map, keymap_error_t *error)
{
	FILE *file;
	char *data;
	size_t size;
	int result, saved_errno;

	if (error != NULL) {
		memset(error, 0, sizeof(*error));
	}
	if (path == NULL || map == NULL) {
		return (keymap_error(error, 0, "Invalid keymap path"));
	}
	file = fopen(path, "rb");
	if (file == NULL) {
		return (-1);
	}
	data = malloc(KEYMAP_FILE_MAX + 1);
	if (data == NULL) {
		fclose(file);
		errno = ENOMEM;
		return (-1);
	}
	size = fread(data, 1, KEYMAP_FILE_MAX + 1, file);
	if (ferror(file)) {
		result = -1;
		errno = EIO;
	} else {
		result = keymapParse(data, size, map, error);
	}
	saved_errno = errno;
	free(data);
	fclose(file);
	errno = saved_errno;
	return (result);
}

