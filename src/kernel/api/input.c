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

$define %type u32 as 32 bit unsigned
$define %type size_t as unsigned address sized byte count
$define %type int as 32 bit signed
$define %type api_key_event as struct with normalized keyboard input event
$define %type kbd_event as struct with kernel keyboard input event

$define %func input_poll_hardware as procedure with args void
$define %func input_copy_event as procedure with args struct api_key_event *dst,
	struct kbd_event *src
$define %func api_input_read as function with args struct api_key_event *buf,
	u32 count, u32 flags
$define %func api_input_poll as function with args void
$define %func api_input_flush as function with args void

*/

/* !SPACE!

$space %internal input_poll_hardware
$space %internal input_copy_event
$space %export api_input_read
$space %export api_input_poll
$space %export api_input_flush

*/

#include <kernel/api/api.h>
#include <kernel/drivers/keyboard/keyboard.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>

static void
input_poll_hardware(void)
{
	keyboard_poll();
}

static void
input_copy_event(struct api_key_event *dst, struct kbd_event *src)
{
	dst->timestamp = src->timestamp;
	dst->key = src->key;
	dst->raw = src->raw;
	dst->flags = src->flags;
	dst->mods = src->mods;
	dst->ch = src->ch;
}

int
api_input_read(struct api_key_event *buf, u32 count, u32 flags)
{
	struct api_key_event event;
	struct kbd_event	ev;
	size_t bytes;
	u32			n;
	int error;

	if (count == 0) {
		return (0);
	}
	bytes = (size_t)count * sizeof(*buf);
	if (!buf || !is_user_address(buf, bytes)) {
		return (-API_ERR_BAD_ADDR);
	}

	n = 0;
	while (n < count) {
		input_poll_hardware();
		if (!user_range_fault_in(&buf[n], sizeof(*buf), 1)) {
			return (n > 0 ? (int)n : -API_ERR_BAD_ADDR);
		}
		if (kbd_event_get(&ev) == 1) {
			memset(&event, 0, sizeof(event));
			input_copy_event(&event, &ev);
			if (copyout(&event, &buf[n], sizeof(event)) != 0) {
				return (n > 0 ? (int)n : -API_ERR_BAD_ADDR);
			}
			n++;
			continue;
		}
		if (n > 0) {
			break;
		}
		if (flags & API_INPUT_NONBLOCK) {
			break;
		}

		error = kbd_event_wait();
		if (error != 0) {
			return (error);
		}
	}

	return ((int)n);
}

int
api_input_poll(void)
{
	input_poll_hardware();
	return (kbd_event_count());
}

int
api_input_flush(void)
{
	keyboard_flush_input();
	return (0);
}
