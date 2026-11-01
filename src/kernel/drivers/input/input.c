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

#include <kernel/drivers/input/input.h>
#include <kernel/drivers/keyboard/keycodes.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/event/event.h>
#include <kernel/io/io.h>
#include <mlibc/mlibc.h>

static struct api_input_event	input_event_ring[INPUT_EVENT_RING_SIZE];
static u64			input_event_seq;
static u32			input_event_lock;
static u32			input_capture_active;
static u32			input_private_buttons;
static u8			input_event_private[INPUT_EVENT_RING_SIZE];
static u8			input_private_keys[256];
static u8			input_held_keys[256];
static u8			input_capture_block_keys[256];
static u8			input_event_suppressed[INPUT_EVENT_RING_SIZE];
static u32			input_held_buttons;
static u32			input_capture_block_buttons;
static u32			input_event_block_buttons[INPUT_EVENT_RING_SIZE];

static u64
input_irq_save(void)
{
	u64	flags;

	__asm__ volatile("pushfq; popq %0; cli"
	    : "=r"(flags)
	    :
	    : "memory");
	return (flags);
}

static void
input_irq_restore(u64 flags)
{
	if (flags & 0x200) {
		__asm__ volatile("sti" ::: "memory");
	}
}

static u64
input_lock(void)
{
	u64	flags;

	flags = input_irq_save();
	while (__atomic_exchange_n(&input_event_lock, 1,
	    __ATOMIC_ACQUIRE) != 0) {
		__asm__ volatile("pause");
	}
	return (flags);
}

static void
input_unlock(u64 flags)
{
	__atomic_store_n(&input_event_lock, 0, __ATOMIC_RELEASE);
	input_irq_restore(flags);
}

static int
input_event_put(struct api_input_event *event)
{
	u64	flags, seq;
	u32	private, suppressed, blocked_buttons;

	flags = input_lock();
	private = input_capture_active;
	suppressed = 0;
	blocked_buttons = 0;
	if (event->type == API_INPUT_TYPE_KEYBOARD && event->key < 256) {
		private |= input_private_keys[event->key];
		suppressed = input_capture_block_keys[event->key];
		if ((event->flags & KEY_EVENT_PRESS) &&
		    input_held_keys[event->key]) {
			event->flags |= KEY_EVENT_REPEAT;
		}
		if (event->flags & (KEY_EVENT_PRESS | KEY_EVENT_REPEAT)) {
			input_held_keys[event->key] = 1;
		}
		if (input_capture_active &&
		    (event->flags & (KEY_EVENT_PRESS | KEY_EVENT_REPEAT))) {
			input_private_keys[event->key] = 1;
		}
		if (event->flags & KEY_EVENT_RELEASE) {
			input_private_keys[event->key] = 0;
			input_held_keys[event->key] = 0;
			input_capture_block_keys[event->key] = 0;
		}
	} else if (event->type == API_INPUT_TYPE_MOUSE) {
		private |= input_private_buttons;
		blocked_buttons = input_capture_block_buttons & event->buttons;
		input_capture_block_buttons &= event->buttons;
		input_held_buttons = event->buttons;
		if (input_capture_active && event->buttons != 0) {
			input_private_buttons = 1;
		}
		if (event->buttons == 0) {
			input_private_buttons = 0;
		}
	}
	seq = input_event_seq++;
	event->seq = seq;
	if (private && !input_capture_active) {
		memset(&input_event_ring[seq % INPUT_EVENT_RING_SIZE], 0,
		    sizeof(*event));
	} else {
		input_event_ring[seq % INPUT_EVENT_RING_SIZE] = *event;
	}
	input_event_private[seq % INPUT_EVENT_RING_SIZE] = (u8)private;
	input_event_suppressed[seq % INPUT_EVENT_RING_SIZE] = (u8)suppressed;
	input_event_block_buttons[seq % INPUT_EVENT_RING_SIZE] = blocked_buttons;
	input_unlock(flags);

	event_lock();
	if (!private) {
		knote_notify_all(EVFILT_INPUT, 0, 0, 1);
	}
	proc_wakeup(&input_event_seq);
	event_unlock();
	return (private == 0);
}

int
input_event_keyboard(u64 timestamp, u16 key, u16 raw, u32 flags, u32 mods,
    u32 ch)
{
	struct api_input_event	event;

	memset(&event, 0, sizeof(event));
	event.timestamp = timestamp;
	event.type = API_INPUT_TYPE_KEYBOARD;
	event.device = API_INPUT_DEVICE_KEYBOARD0;
	event.flags = flags;
	event.key = key;
	event.raw = raw;
	event.mods = mods;
	event.ch = ch;
	return (input_event_put(&event));
}

void
input_event_mouse(u64 timestamp, s32 x, s32 y, s32 dx, s32 dy, s32 dz,
    u32 buttons, u32 flags)
{
	struct api_input_event	event;

	memset(&event, 0, sizeof(event));
	event.timestamp = timestamp;
	event.type = API_INPUT_TYPE_MOUSE;
	event.device = API_INPUT_DEVICE_MOUSE0;
	event.flags = flags;
	event.x = x;
	event.y = y;
	event.dx = dx;
	event.dy = dy;
	event.dz = dz;
	event.buttons = buttons;
	(void)input_event_put(&event);
}

u64
input_event_next_seq(void)
{
	u64	flags;
	u64	seq;

	flags = input_lock();
	seq = input_event_seq;
	input_unlock(flags);
	return (seq);
}

int
input_event_pending(u64 cursor)
{
	u64	flags, oldest, seq, count;

	flags = input_lock();
	seq = input_event_seq;
	oldest = 0;
	if (seq > INPUT_EVENT_RING_SIZE) {
		oldest = seq - INPUT_EVENT_RING_SIZE;
	}
	if (cursor < oldest) {
		cursor = oldest;
	}
	count = 0;
	while (cursor < seq) {
		if (!input_event_private[cursor % INPUT_EVENT_RING_SIZE]) {
			count++;
		}
		cursor++;
	}
	input_unlock(flags);
	return ((int)count);
}

static int
input_event_read_after(u64 *cursor, struct api_input_event *out,
    int capture)
{
	struct api_input_event	event;
	u64			flags;
	u64			oldest, seq;
	u32			lost;

	if (!cursor) {
		return (0);
	}

	flags = input_lock();
	seq = input_event_seq;
	oldest = 0;
	if (seq > INPUT_EVENT_RING_SIZE) {
		oldest = seq - INPUT_EVENT_RING_SIZE;
	}

	lost = 0;
	if (*cursor < oldest) {
		lost = (u32)(oldest - *cursor);
		*cursor = oldest;
	}
	while (*cursor < seq && ((!capture &&
	    input_event_private[*cursor % INPUT_EVENT_RING_SIZE]) ||
	    (capture && input_event_suppressed[
	    *cursor % INPUT_EVENT_RING_SIZE]))) {
		(*cursor)++;
	}
	if (*cursor >= seq || (capture && !input_capture_active)) {
		input_unlock(flags);
		return (0);
	}

	event = input_event_ring[*cursor % INPUT_EVENT_RING_SIZE];
	if (capture && event.type == API_INPUT_TYPE_MOUSE) {
		event.buttons &= ~input_event_block_buttons[
		    *cursor % INPUT_EVENT_RING_SIZE];
	}
	(*cursor)++;
	input_unlock(flags);

	if (lost != 0) {
		event.flags |= API_INPUT_FLAG_DROPPED;
		event.lost += lost;
	}
	if (out) {
		*out = event;
	}
	return (1);
}

int
input_event_get_after(u64 *cursor, struct api_input_event *out)
{
	return (input_event_read_after(cursor, out, 0));
}

int
input_event_capture_get_after(u64 *cursor, struct api_input_event *out)
{
	return (input_event_read_after(cursor, out, 1));
}

int
input_event_capture_active(void)
{
	return (__atomic_load_n(&input_capture_active,
	    __ATOMIC_ACQUIRE) != 0);
}

int
input_event_capture_begin(u64 *cursor)
{
	u64	flags;

	if (cursor == NULL) {
		return (-1);
	}
	flags = input_lock();
	if (input_capture_active) {
		input_unlock(flags);
		return (-1);
	}
	*cursor = input_event_seq;
	memcpy(input_capture_block_keys, input_held_keys,
	    sizeof(input_capture_block_keys));
	input_capture_block_buttons = input_held_buttons;
	__atomic_store_n(&input_capture_active, 1, __ATOMIC_RELEASE);
	input_unlock(flags);
	return (0);
}

void
input_event_capture_end(void)
{
	volatile u8	*bytes;
	u64		flags;
	u32		index, offset;

	flags = input_lock();
	for (index = 0; index < INPUT_EVENT_RING_SIZE; index++) {
		if (!input_event_private[index]) {
			continue;
		}
		bytes = (volatile u8 *)&input_event_ring[index];
		for (offset = 0; offset < sizeof(input_event_ring[index]);
		    offset++) {
			bytes[offset] = 0;
		}
	}
	/* Held keys/buttons stay private until their release arrives. */
	__atomic_store_n(&input_capture_active, 0, __ATOMIC_RELEASE);
	input_unlock(flags);
}

void
input_event_reset(void)
{
	u64	flags;

	flags = input_lock();
	input_event_seq = 0;
	memset(input_event_ring, 0, sizeof(input_event_ring));
	memset(input_event_private, 0, sizeof(input_event_private));
	memset(input_private_keys, 0, sizeof(input_private_keys));
	input_private_buttons = 0;
	input_capture_active = 0;
	input_held_buttons = 0;
	input_capture_block_buttons = 0;
	memset(input_held_keys, 0, sizeof(input_held_keys));
	memset(input_capture_block_keys, 0, sizeof(input_capture_block_keys));
	memset(input_event_suppressed, 0, sizeof(input_event_suppressed));
	memset(input_event_block_buttons, 0, sizeof(input_event_block_buttons));
	input_unlock(flags);
}

int
input_event_wait_after(u64 cursor, int capture, struct io_request *request)
{
	int	pending;

	event_lock();
	pending = capture ? input_event_next_seq() > cursor :
	    input_event_pending(cursor) > 0;
	if (pending) {
		event_unlock();
		return (0);
	}
	return (io_request_sleep(request, &input_event_seq, NULL));
}

static void
input_core_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "input_core", 0) == NULL) {
		device_add_child(parent, "input_core", 0);
	}
}

static int
input_core_attach(device_t dev)
{
	(void)dev;
	input_event_reset();
	return (0);
}

static devclass_t input_core_devclass = {
	.name		= "input",
	.maxunit	= 1,
};

static driver_t input_core_driver = {
	.name		= "input_core",
	.identify	= input_core_identify,
	.probe		= NULL,
	.attach		= input_core_attach,
};

PSEUDO_DRIVER_MODULE(input_core, input_core_driver,
    input_core_devclass, NEWBUS_PASS_CORE, NEWBUS_ORDER_MIDDLE);
