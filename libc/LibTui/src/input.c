/*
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

/* !DEFINES!

$define %type con_key_reader as the screen console byte decoder
$define %type api_key_event as a key decoded from the caller console stream

$define %func tui_key_reset as procedure with args void
$define %func tui_key_from as procedure with args tui_key_t *key, const struct
	api_key_event *ev
$define %func tui_key_read as function with args tui_key_t *key
$define %func tui_key_poll as function with args tui_key_t *key

*/

/* !SPACE!

$space %export tui_key_reset
$space %internal tui_key_from
$space %export tui_key_read
$space %export tui_key_poll

*/

#include <native.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "tui_int.h"

static struct con_key_reader tui_reader;
static int tui_reader_ready;

void
tui_key_reset(void)
{
	conKeyInit(&tui_reader, ioGetStandard(IO_STANDARD_INPUT));
	tui_reader_ready = 1;
}

static void
tui_key_from(tui_key_t *key, const struct api_key_event *ev)
{
	memset(key, 0, sizeof(*key));
	key->code = (int)ev->key;
	key->ch = ev->ch;
	key->mods = ev->mods;
}

int
tui_key_read(tui_key_t *key)
{
	struct api_key_event event;
	int status, handle;

	if (key == NULL) {
		errno = EINVAL;
		return (-1);
	}
	handle = ioGetStandard(IO_STANDARD_INPUT);
	if (!tui_reader_ready || tui_reader.handle != handle) {
		tui_key_reset();
	}
	for (;;) {
		status = conReadKey(&tui_reader, &event, 0);
		if (status < 0 && errno == EINTR) {
			continue;
		}
		if (status <= 0) {
			memset(key, 0, sizeof(*key));
			key->code = TUI_KEY_ESC;
			return (status);
		}
		if (event.key == 0 && event.ch == 0) {
			continue;
		}
		tui_key_from(key, &event);
		return (1);
	}
}

int
tui_key_poll(tui_key_t *key)
{
	struct api_key_event event;
	int status, handle;

	if (key == NULL) {
		return (-1);
	}
	handle = ioGetStandard(IO_STANDARD_INPUT);
	if (!tui_reader_ready || tui_reader.handle != handle) {
		tui_key_reset();
	}
	for (;;) {
		status = conReadKey(&tui_reader, &event, IO_F_NONBLOCK);
		if (status <= 0) {
			return (status);
		}
		if (event.key == 0 && event.ch == 0) {
			continue;
		}
		tui_key_from(key, &event);
		return (1);
	}
}
