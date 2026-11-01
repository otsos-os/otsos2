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

#ifndef KERNEL_DRIVERS_INPUT_INPUT_H
#define KERNEL_DRIVERS_INPUT_INPUT_H

#include <kernel/api/input_abi.h>
#include <mlibc/mlibc.h>

#define	INPUT_EVENT_RING_SIZE	512

struct io_request;

int	input_event_keyboard(u64 timestamp, u16 key, u16 raw, u32 flags,
	    u32 mods, u32 ch);
void	input_event_mouse(u64 timestamp, s32 x, s32 y, s32 dx, s32 dy,
	    s32 dz, u32 buttons, u32 flags);
u64	input_event_next_seq(void);
int	input_event_pending(u64 cursor);
int	input_event_get_after(u64 *cursor, struct api_input_event *out);
void	input_event_reset(void);
/* Capture uses the same ring; native readers never receive private events. */
int	input_event_capture_begin(u64 *cursor);
int	input_event_capture_active(void);
int	input_event_capture_get_after(u64 *cursor,
	    struct api_input_event *out);
void	input_event_capture_end(void);
int	input_event_wait_after(u64 cursor, int capture,
	    struct io_request *request);

#endif
