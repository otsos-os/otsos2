/* !DEFINES!

$define %type io_stream_t as interlocked bounded byte queue

$define %func io_stream_init as function with args io_stream_t *stream, u32
	capacity
$define %func io_stream_destroy as procedure with args io_stream_t *stream
$define %func io_stream_open as function with args io_stream_t *stream, u32
	access
$define %func io_stream_close as procedure with args io_stream_t *stream, u32
	access
$define %func io_stream_result as function with args io_request_t *request, int
	result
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
$space %internal io_stream_result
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

#include <kernel/api/errno.h>
#include <kernel/event/event.h>
#include <kernel/io/stream.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

int
io_stream_init(io_stream_t *stream, u32 capacity)
{
	u8 *buffer;

	if (stream == NULL || capacity == 0 || capacity > 0x7FFFFFFFU) {
		return (-API_ERR_BAD_VALUE);
	}
	buffer = kmem_alloc(capacity);
	if (buffer == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	memset(stream, 0, sizeof(*stream));
	event_source_init(&stream->source);
	spin_init(&stream->lock, "io_stream", LO_BIO);
	stream->buffer = buffer;
	stream->capacity = capacity;
	return (0);
}

void
io_stream_destroy(io_stream_t *stream)
{
	u8 *buffer;

	if (stream == NULL || stream->buffer == NULL) {
		return;
	}
	spin_lock(&stream->lock);
	buffer = stream->buffer;
	stream->shut = ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE;
	stream->readers = stream->writers = 0;
	spin_unlock(&stream->lock);
	io_stream_notify(stream, EVENT_ALL);
	event_source_destroy(&stream->source);
	stream->buffer = NULL;
	kmem_free(buffer);
}

int
io_stream_open(io_stream_t *stream, u32 access)
{
	int error;

	if (stream == NULL || stream->buffer == NULL ||
		(access & ~(ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE)) != 0 ||
		access == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	error = 0;
	spin_lock(&stream->lock);
	if ((stream->shut & access) != 0) {
		error = -API_ERR_PIPE_CLOSED;
	} else if (((access & ENTITY_ACCESS_READ) != 0 &&
			   stream->readers == 0xFFFFFFFFU) ||
		   ((access & ENTITY_ACCESS_WRITE) != 0 &&
			   stream->writers == 0xFFFFFFFFU)) {
		error = -API_ERR_TOO_BIG;
	} else {
		if ((access & ENTITY_ACCESS_READ) != 0) {
			stream->readers++;
		}
		if ((access & ENTITY_ACCESS_WRITE) != 0) {
			stream->writers++;
		}
	}
	spin_unlock(&stream->lock);
	if (error == 0) {
		io_stream_notify(stream, EVENT_ALL);
	}
	return (error);
}

void
io_stream_close(io_stream_t *stream, u32 access)
{
	if (stream == NULL || stream->buffer == NULL) {
		return;
	}
	spin_lock(&stream->lock);
	if ((access & ENTITY_ACCESS_READ) != 0 && stream->readers != 0) {
		stream->readers--;
	}
	if ((access & ENTITY_ACCESS_WRITE) != 0 && stream->writers != 0) {
		stream->writers--;
	}
	spin_unlock(&stream->lock);
	io_stream_notify(stream, EVENT_ALL);
}

static int
io_stream_result(io_request_t *request, int result)
{
	io_request_end(request);
	return (result);
}

int
io_stream_read(io_stream_t *stream, void *buffer, u32 count,
	io_request_t *request)
{
	io_request_t local;
	u32 bytes, first;
	int error;

	if (count == 0) {
		return (0);
	}
	if (stream == NULL || stream->buffer == NULL || buffer == NULL) {
		return (-API_ERR_BAD_ADDR);
	}
	if (request == NULL) {
		(void)io_request_init(&local, IO_OP_READ, buffer, count, 0, -1);
		request = &local;
	}
	error = io_request_begin(request);
	if (error != 0) {
		return (error);
	}
	for (;;) {
		spin_lock(&stream->lock);
		if ((stream->shut & ENTITY_ACCESS_READ) != 0) {
			spin_unlock(&stream->lock);
			return (io_stream_result(request, 0));
		}
		if (stream->used != 0) {
			break;
		}
		if (stream->writers == 0 ||
			(stream->shut & ENTITY_ACCESS_WRITE) != 0) {
			spin_unlock(&stream->lock);
			return (io_stream_result(request, 0));
		}
		error = io_request_sleep(request, stream, &stream->lock);
		if (error != 0) {
			return (io_stream_result(request, error));
		}
	}
	bytes = count < stream->used ? count : stream->used;
	error = io_request_check(request);
	if (error != 0) {
		spin_unlock(&stream->lock);
		return (io_stream_result(request, error));
	}
	first = stream->capacity - stream->read_pos;
	if (first > bytes) {
		first = bytes;
	}
	memcpy(buffer, stream->buffer + stream->read_pos, first);
	if (first < bytes) {
		memcpy((u8 *)buffer + first, stream->buffer, bytes - first);
	}
	stream->read_pos = (stream->read_pos + bytes) % stream->capacity;
	stream->used -= bytes;
	spin_unlock(&stream->lock);
	io_stream_notify(stream, EVENT_WRITE);
	return (io_stream_result(request, (int)bytes));
}

int
io_stream_write(io_stream_t *stream, const void *buffer, u32 count,
	io_request_t *request)
{
	io_request_t local;
	u32 bytes, first, space;
	int error, atomic;

	if (count == 0) {
		return (0);
	}
	if (stream == NULL || stream->buffer == NULL || buffer == NULL) {
		return (-API_ERR_BAD_ADDR);
	}
	if (request == NULL) {
		(void)io_request_init(&local, IO_OP_WRITE, (void *)buffer,
			count, 0, -1);
		request = &local;
	}
	atomic = (request->flags & IO_F_ATOMIC) != 0;
	if (atomic && count > stream->capacity) {
		return (-API_ERR_TOO_BIG);
	}
	error = io_request_begin(request);
	if (error != 0) {
		return (error);
	}
	for (;;) {
		spin_lock(&stream->lock);
		if (stream->readers == 0 || stream->shut != 0) {
			spin_unlock(&stream->lock);
			return (io_stream_result(request,
				-API_ERR_PIPE_CLOSED));
		}
		space = stream->capacity - stream->used;
		if (space != 0 && (!atomic || space >= count)) {
			break;
		}
		error = io_request_sleep(request, stream, &stream->lock);
		if (error != 0) {
			return (io_stream_result(request, error));
		}
	}
	bytes = count < space ? count : space;
	error = io_request_check(request);
	if (error != 0) {
		spin_unlock(&stream->lock);
		return (io_stream_result(request, error));
	}
	first = stream->capacity - stream->write_pos;
	if (first > bytes) {
		first = bytes;
	}
	memcpy(stream->buffer + stream->write_pos, buffer, first);
	if (first < bytes) {
		memcpy(stream->buffer, (const u8 *)buffer + first,
			bytes - first);
	}
	stream->write_pos = (stream->write_pos + bytes) % stream->capacity;
	stream->used += bytes;
	spin_unlock(&stream->lock);
	io_stream_notify(stream, EVENT_READ);
	return (io_stream_result(request, (int)bytes));
}

u32
io_stream_poll(io_stream_t *stream, event_watch_t *watch)
{
	u32 events;

	if (stream == NULL || stream->buffer == NULL) {
		return (EVENT_ERR | EVENT_HUP);
	}
	if (watch != NULL && event_watch_attach(watch, &stream->source) != 0) {
		return (EVENT_INVALID);
	}
	spin_lock(&stream->lock);
	events = stream->used != 0 ? EVENT_READ | EVENT_READ_NORMAL : 0;
	if (stream->writers == 0 || (stream->shut & ENTITY_ACCESS_WRITE) != 0) {
		events |= EVENT_READ | EVENT_READ_NORMAL | EVENT_HUP |
			  EVENT_READ_HUP;
	}
	if (stream->readers == 0 || stream->shut != 0) {
		events |= EVENT_ERR;
	} else if (stream->used < stream->capacity) {
		events |= EVENT_WRITE | EVENT_WRITE_NORMAL;
	}
	spin_unlock(&stream->lock);
	return (events);
}

u32
io_stream_available(io_stream_t *stream)
{
	u32 available;

	spin_lock(&stream->lock);
	available = stream->used;
	spin_unlock(&stream->lock);
	return (available);
}

u32
io_stream_space(io_stream_t *stream)
{
	u32 space;

	spin_lock(&stream->lock);
	space = stream->capacity - stream->used;
	spin_unlock(&stream->lock);
	return (space);
}

void
io_stream_flush(io_stream_t *stream)
{
	spin_lock(&stream->lock);
	stream->read_pos = stream->write_pos = stream->used = 0;
	spin_unlock(&stream->lock);
	io_stream_notify(stream, EVENT_READ | EVENT_WRITE);
}

void
io_stream_shutdown(io_stream_t *stream, u32 access)
{
	spin_lock(&stream->lock);
	stream->shut |= access & (ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE);
	if ((access & ENTITY_ACCESS_READ) != 0) {
		stream->read_pos = stream->write_pos = stream->used = 0;
	}
	spin_unlock(&stream->lock);
	io_stream_notify(stream, EVENT_ALL);
}

int
io_stream_drain(io_stream_t *stream, io_request_t *request)
{
	io_request_t local;
	int error;

	if (request == NULL) {
		(void)io_request_init(&local, IO_OP_WRITE, NULL, 0, 0, -1);
		request = &local;
	}
	error = io_request_begin(request);
	if (error != 0) {
		return (error);
	}
	for (;;) {
		spin_lock(&stream->lock);
		if (stream->used == 0) {
			spin_unlock(&stream->lock);
			return (io_stream_result(request, 0));
		}
		if (stream->readers == 0 ||
			(stream->shut & ENTITY_ACCESS_READ) != 0) {
			spin_unlock(&stream->lock);
			return (io_stream_result(request,
				-API_ERR_PIPE_CLOSED));
		}
		error = io_request_sleep(request, stream, &stream->lock);
		if (error != 0) {
			return (io_stream_result(request, error));
		}
	}
}

void
io_stream_notify(io_stream_t *stream, u32 events)
{
	/* Release the interlock before readiness callbacks query the stream. */
	event_source_notify(&stream->source, events);
	proc_wakeup(stream);
}
