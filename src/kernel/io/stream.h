/* !DEFINES!

$define %type io_stream_t as interlocked byte queue and resource readiness

$define %func io_stream_init as function with args io_stream_t *stream, u32
	capacity
$define %func io_stream_destroy as procedure with args io_stream_t *stream
$define %func io_stream_open as function with args io_stream_t *stream, u32
	access
$define %func io_stream_close as procedure with args io_stream_t *stream, u32
	access
$define %func io_stream_read as function with args io_stream_t *stream, void
	*buffer, u32 count, io_request_t *request
$define %func io_stream_write as function with args io_stream_t *stream, const
	void *buffer, u32 count, io_request_t *request
$define %func io_stream_poll as function with args io_stream_t *stream,
	event_watch_t *watch
$define %func io_stream_available as function with args io_stream_t *stream
$define %func io_stream_space as function with args io_stream_t *stream
$define %func io_stream_flush as procedure with args io_stream_t *stream
$define %func io_stream_shutdown as procedure with args io_stream_t *stream, u32
	access
$define %func io_stream_drain as function with args io_stream_t *stream,
	io_request_t *request
$define %func io_stream_notify as procedure with args io_stream_t *stream, u32
	events

*/

/* !SPACE!

$space %export io_stream_init
$space %export io_stream_destroy
$space %export io_stream_open
$space %export io_stream_close
$space %export io_stream_read
$space %export io_stream_write
$space %export io_stream_poll
$space %export io_stream_available
$space %export io_stream_space
$space %export io_stream_flush
$space %export io_stream_shutdown
$space %export io_stream_drain
$space %export io_stream_notify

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

#ifndef KERNEL_IO_STREAM_H
#define KERNEL_IO_STREAM_H

#include <kernel/io/io.h>

/* Owners retain the containing resource across operations. Open/close count
 * endpoint access separately from memory references. destroy requires no
 * active operations; it detaches readiness subscriptions before freeing the
 * buffer. Fields are internal: consumers use accessors, not raw ring state.
 */
typedef struct io_stream {
	event_source_t source;
	spin_t lock;
	u8 *buffer;
	u32 capacity, read_pos, write_pos, used;
	u32 readers, writers, shut;
} io_stream_t;

int
io_stream_init(io_stream_t *stream, u32 capacity);
void
io_stream_destroy(io_stream_t *stream);
int
io_stream_open(io_stream_t *stream, u32 access);
void
io_stream_close(io_stream_t *stream, u32 access);
int
io_stream_read(io_stream_t *stream, void *buffer, u32 count,
	io_request_t *request);
int
io_stream_write(io_stream_t *stream, const void *buffer, u32 count,
	io_request_t *request);
u32
io_stream_poll(io_stream_t *stream, event_watch_t *watch);
u32
io_stream_available(io_stream_t *stream);
u32
io_stream_space(io_stream_t *stream);
void
io_stream_flush(io_stream_t *stream);
void
io_stream_shutdown(io_stream_t *stream, u32 access);
int
io_stream_drain(io_stream_t *stream, io_request_t *request);
void
io_stream_notify(io_stream_t *stream, u32 events);

#endif
