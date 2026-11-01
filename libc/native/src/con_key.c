/* !DEFINES!

$define %type con_key_reader as caller-owned buffered UTF-8 and ANSI decoder
$define %type api_key_event as a normalized event from a console byte stream

$define %func con_key_now as function with args void
$define %func con_key_character as procedure with args struct api_key_event
	*event, uint32_t value, uint32_t mods
$define %func con_key_utf8 as function with args const uint8_t *bytes, uint32_t
	length, uint32_t *value, uint32_t *used
$define %func con_key_modifiers as function with args uint32_t parameter
$define %func con_key_sequence as function with args struct con_key_reader
	*reader, struct api_key_event *event, uint32_t *used
$define %func con_key_consume as procedure with args struct con_key_reader
	*reader, uint32_t used
$define %func conKeyInit as procedure with args struct con_key_reader *reader,
	int handle
$define %func conReadKey as function with args struct con_key_reader *reader,
	struct api_key_event *event, uint32_t flags

*/

/* !SPACE!

$space %internal con_key_now
$space %internal con_key_character
$space %internal con_key_utf8
$space %internal con_key_modifiers
$space %internal con_key_sequence
$space %internal con_key_consume
$space %export conKeyInit
$space %export conReadKey

*/

/*
 * BSD 2-Clause License
 *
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

#include <errno.h>
#include <native.h>
#include <string.h>

#define CON_KEY_ESCAPE_MS 35
#define CON_KEY_SHIFT 0x00000003U
#define CON_KEY_CTRL 0x0000000cU
#define CON_KEY_ALT 0x00000030U

static uint64_t
con_key_now(void)
{
	struct api_timeinfo time;

	if (sysTimeInfo(&time) < 0) {
		return (0);
	}
	return (time.uptime_sec * 1000 + time.uptime_nsec / 1000000);
}

static void
con_key_character(struct api_key_event *event, uint32_t value, uint32_t mods)
{
	event->ch = value;
	event->mods = mods;
	event->flags = 1;
	if (value >= 'a' && value <= 'z') {
		event->key = value - 'a' + 0x04;
	} else if (value >= 'A' && value <= 'Z') {
		event->key = value - 'A' + 0x04;
		event->mods |= CON_KEY_SHIFT;
	} else if (value >= '1' && value <= '9') {
		event->key = value - '1' + 0x1e;
	} else {
		switch (value) {
		case '\r':
		case '\n':
			event->key = 0x28;
			break;
		case '\033':
			event->key = 0x29;
			break;
		case '\b':
		case 0x7f:
			event->key = 0x2a;
			break;
		case '\t':
			event->key = 0x2b;
			break;
		case ' ':
			event->key = 0x2c;
			break;
		case '0':
			event->key = 0x27;
			break;
		default:
			if (value > 0 && value <= 26) {
				event->key = value - 1 + 0x04;
				event->mods |= CON_KEY_CTRL;
			}
			break;
		}
	}
}

static int
con_key_utf8(const uint8_t *bytes, uint32_t length, uint32_t *value,
	uint32_t *used)
{
	uint32_t count, index, minimum, codepoint;
	uint8_t first;

	if (length == 0) {
		return (0);
	}
	first = bytes[0];
	if (first < 0x80) {
		*value = first;
		*used = 1;
		return (1);
	}
	if (first >= 0xc2 && first <= 0xdf) {
		count = 2;
		minimum = 0x80;
		codepoint = first & 0x1f;
	} else if (first >= 0xe0 && first <= 0xef) {
		count = 3;
		minimum = 0x800;
		codepoint = first & 0x0f;
	} else if (first >= 0xf0 && first <= 0xf4) {
		count = 4;
		minimum = 0x10000;
		codepoint = first & 0x07;
	} else {
		*value = 0xfffd;
		*used = 1;
		return (1);
	}
	for (index = 1; index < count; index++) {
		if (index >= length) {
			return (0);
		}
		if ((bytes[index] & 0xc0) != 0x80) {
			*value = 0xfffd;
			*used = 1;
			return (1);
		}
		codepoint = (codepoint << 6) | (bytes[index] & 0x3f);
	}
	if (codepoint < minimum || codepoint > 0x10ffff ||
		(codepoint >= 0xd800 && codepoint <= 0xdfff)) {
		codepoint = 0xfffd;
	}
	*value = codepoint;
	*used = count;
	return (1);
}

static uint32_t
con_key_modifiers(uint32_t parameter)
{
	uint32_t mods, bits;

	mods = 0;
	if (parameter < 2 || parameter > 8) {
		return (0);
	}
	bits = parameter - 1;
	if (bits & 1) {
		mods |= CON_KEY_SHIFT;
	}
	if (bits & 2) {
		mods |= CON_KEY_ALT;
	}
	if (bits & 4) {
		mods |= CON_KEY_CTRL;
	}
	return (mods);
}

static int
con_key_sequence(struct con_key_reader *reader, struct api_key_event *event,
	uint32_t *used)
{
	const uint8_t *bytes;
	uint32_t index, count, value, first, modifier, parameter;
	uint32_t key, mods;
	int have_separator;
	uint8_t final;

	bytes = reader->sequence;
	count = reader->length;
	if (count == 0) {
		return (0);
	}
	if (bytes[0] != 0x1b) {
		if (!con_key_utf8(bytes, count, &value, used)) {
			return (0);
		}
		con_key_character(event, value, 0);
		return (1);
	}
	if (count < 2) {
		return (0);
	}
	if (bytes[1] != '[' && bytes[1] != 'O') {
		if (!con_key_utf8(bytes + 1, count - 1, &value, used)) {
			return (0);
		}
		(*used)++;
		con_key_character(event, value, CON_KEY_ALT);
		return (1);
	}
	first = modifier = parameter = 0;
	have_separator = 0;
	for (index = 2; index < count; index++) {
		final = bytes[index];
		if (final >= 0x40 && final <= 0x7e) {
			break;
		}
		if (final >= '0' && final <= '9') {
			if (parameter <= 10000) {
				parameter = parameter * 10 + final - '0';
			}
		} else if (final == ';') {
			if (!have_separator) {
				first = parameter;
			}
			have_separator = 1;
			parameter = 0;
		} else {
			con_key_character(event, 0x1b, 0);
			*used = 1;
			return (1);
		}
	}
	if (index == count) {
		return (0);
	}
	if (have_separator) {
		modifier = parameter;
	} else {
		first = parameter;
	}
	mods = con_key_modifiers(modifier);
	key = 0;
	switch (bytes[index]) {
	case 'A':
		key = 0x52;
		break;
	case 'B':
		key = 0x51;
		break;
	case 'C':
		key = 0x4f;
		break;
	case 'D':
		key = 0x50;
		break;
	case 'H':
		key = 0x4a;
		break;
	case 'F':
		key = 0x4d;
		break;
	case 'P':
		key = 0x3a;
		break;
	case 'Q':
		key = 0x3b;
		break;
	case 'R':
		key = 0x3c;
		break;
	case 'S':
		key = 0x3d;
		break;
	case 'Z':
		key = 0x2b;
		mods |= CON_KEY_SHIFT;
		break;
	case '~':
		switch (first) {
		case 1:
		case 7:
			key = 0x4a;
			break;
		case 2:
			key = 0x49;
			break;
		case 3:
			key = 0x4c;
			break;
		case 4:
		case 8:
			key = 0x4d;
			break;
		case 5:
			key = 0x4b;
			break;
		case 6:
			key = 0x4e;
			break;
		case 11:
			key = 0x3a;
			break;
		case 12:
			key = 0x3b;
			break;
		case 13:
			key = 0x3c;
			break;
		case 14:
			key = 0x3d;
			break;
		case 15:
			key = 0x3e;
			break;
		case 17:
			key = 0x3f;
			break;
		case 18:
			key = 0x40;
			break;
		case 19:
			key = 0x41;
			break;
		case 20:
			key = 0x42;
			break;
		case 21:
			key = 0x43;
			break;
		case 23:
			key = 0x44;
			break;
		case 24:
			key = 0x45;
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}
	event->key = key;
	event->mods = mods;
	event->flags = 1;
	*used = index + 1;
	return (1);
}

static void
con_key_consume(struct con_key_reader *reader, uint32_t used)
{
	reader->length -= used;
	memmove(reader->sequence, reader->sequence + used, reader->length);
	reader->escape_started_ms =
		reader->length && reader->sequence[0] == 0x1b ? con_key_now()
							      : 0;
}

void
conKeyInit(struct con_key_reader *reader, int handle)
{
	if (reader == NULL) {
		return;
	}
	memset(reader, 0, sizeof(*reader));
	reader->handle = handle;
}

int
conReadKey(struct con_key_reader *reader, struct api_key_event *event,
	uint32_t flags)
{
	struct api_io_request request;
	uint64_t now;
	ssize_t count;
	uint32_t used;
	uint8_t byte;

	if (reader == NULL || event == NULL || (flags & ~IO_F_NONBLOCK)) {
		errno = EINVAL;
		return (-1);
	}
	memset(event, 0, sizeof(*event));
	for (;;) {
		used = 0;
		if (con_key_sequence(reader, event, &used)) {
			con_key_consume(reader, used);
			event->timestamp = con_key_now();
			return (1);
		}
		now = con_key_now();
		if (reader->length == sizeof(reader->sequence) ||
			(reader->length && reader->sequence[0] == 0x1b &&
				now >= reader->escape_started_ms &&
				now - reader->escape_started_ms >=
					CON_KEY_ESCAPE_MS)) {
			con_key_character(event, reader->sequence[0], 0);
			con_key_consume(reader, 1);
			event->timestamp = now;
			return (1);
		}
		memset(&request, 0, sizeof(request));
		request.size = sizeof(request);
		request.operation = IO_OP_READ;
		request.handle = reader->handle;
		request.flags = flags;
		request.buffer = (uint64_t)(uintptr_t)&byte;
		request.length = 1;
		request.timeout_ms =
			reader->length && reader->sequence[0] == 0x1b
				? CON_KEY_ESCAPE_MS
				: -1;
		count = ioRequest(&request);
		if (count < 0) {
			if (errno == ETIMEDOUT && reader->length &&
				reader->sequence[0] == 0x1b) {
				con_key_character(event, 0x1b, 0);
				con_key_consume(reader, 1);
				return (1);
			}
			if (errno == EAGAIN && (flags & IO_F_NONBLOCK)) {
				return (0);
			}
			return (-1);
		}
		if (count == 0) {
			if (reader->length == 0) {
				return (0);
			}
			con_key_character(event,
				reader->sequence[0] == 0x1b ? 0x1b : 0xfffd, 0);
			con_key_consume(reader, reader->length);
			return (1);
		}
		if (reader->length == 0 && byte == 0x1b) {
			reader->escape_started_ms = con_key_now();
		}
		reader->sequence[reader->length++] = byte;
	}
}
