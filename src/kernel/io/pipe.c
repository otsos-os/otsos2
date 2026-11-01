/* !DEFINES!

$define %type io_pipe_t as shared stream backing two endpoint entities

$define %func io_pipe_poll as function with args entity_id_t id, event_watch_t
	*watch, struct api_io_info *info
$define %func io_pipe_submit as function with args entity_id_t id, io_request_t
	*request
$define %func io_pipe_opened as function with args entity_id_t id, u32 access
$define %func io_pipe_closed as procedure with args entity_id_t id, u32 access
$define %func io_pipe_init as procedure with args void
$define %func io_pipe_create as function with args entity_id_t endpoints[2]
$define %func io_pipe_release as procedure with args entity_id_t id

*/

/* !SPACE!

$space %internal io_pipe_poll
$space %internal io_pipe_submit
$space %internal io_pipe_opened
$space %internal io_pipe_closed
$space %export io_pipe_init
$space %export io_pipe_create
$space %export io_pipe_release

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

#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/io/pipe.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

#define IO_PIPE_ACCESS_COLUMN 2

typedef struct io_pipe {
	io_stream_t stream;
	u32 entities;
} io_pipe_t;

static u32
io_pipe_poll(entity_id_t id, event_watch_t *watch, struct api_io_info *info)
{
	io_pipe_t *pipe;
	s32 access;
	u32 events;

	pipe = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (pipe == NULL) {
		return (EVENT_ERR | EVENT_HUP);
	}
	access = 0;
	if (entity_get_i32(id, IO_PIPE_ACCESS_COLUMN, &access) != 0) {
		return (EVENT_ERR | EVENT_HUP);
	}
	events = io_stream_poll(&pipe->stream, watch);
	if ((access & ENTITY_ACCESS_READ) == 0) {
		events &= ~(EVENT_READ | EVENT_READ_NORMAL | EVENT_READ_HUP);
	}
	if ((access & ENTITY_ACCESS_WRITE) == 0) {
		events &= ~(EVENT_WRITE | EVENT_WRITE_NORMAL);
	}
	if (info != NULL) {
		info->capabilities &= access == ENTITY_ACCESS_READ
					      ? ~IO_CAP_WRITE
					      : ~IO_CAP_READ;
		info->readable = io_stream_available(&pipe->stream);
		info->writable = io_stream_space(&pipe->stream);
	}
	return (events);
}

static s64
io_pipe_submit(entity_id_t id, io_request_t *request)
{
	struct api_io_info info;
	io_pipe_t *pipe;
	s32 access;

	pipe = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (pipe == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	access = 0;
	if (entity_get_i32(id, IO_PIPE_ACCESS_COLUMN, &access) != 0) {
		return (-API_ERR_BAD_HANDLE);
	}
	if (request->operation == IO_OP_QUERY) {
		if (request->buffer == NULL || request->count < sizeof(info)) {
			return (-API_ERR_BAD_VALUE);
		}
		(void)io_poll(id, NULL, &info);
		memcpy(request->buffer, &info, sizeof(info));
		return (0);
	}
	if (request->count > 0x7FFFFFFFU) {
		return (-API_ERR_TOO_BIG);
	}
	if (request->operation == IO_OP_READ &&
		(access & ENTITY_ACCESS_READ) != 0) {
		return (io_stream_read(&pipe->stream, request->buffer,
			(u32)request->count, request));
	}
	if (request->operation == IO_OP_WRITE &&
		(access & ENTITY_ACCESS_WRITE) != 0) {
		return (io_stream_write(&pipe->stream, request->buffer,
			(u32)request->count, request));
	}
	return (-API_ERR_NOT_SUPPORTED);
}

static int
io_pipe_opened(entity_id_t id, u32 access)
{
	io_pipe_t *pipe;
	s32 role;

	pipe = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	role = 0;
	(void)entity_get_i32(id, IO_PIPE_ACCESS_COLUMN, &role);
	if (pipe == NULL || (access & ~(u32)role) != 0) {
		return (-API_ERR_ACCESS);
	}
	return (io_stream_open(&pipe->stream, access));
}

static void
io_pipe_closed(entity_id_t id, u32 access)
{
	io_pipe_t *pipe;

	pipe = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (pipe != NULL) {
		io_stream_close(&pipe->stream, access);
	}
}

static const io_provider_t io_pipe_provider = {
	.capabilities = IO_CAP_READ | IO_CAP_WRITE | IO_CAP_POLL |
			IO_CAP_STREAM | IO_CAP_ATOMIC,
	.submit = io_pipe_submit,
	.poll = io_pipe_poll,
	.opened = io_pipe_opened,
	.closed = io_pipe_closed,
};

void
io_pipe_init(void)
{
	(void)io_provider_register(ENTITY_ARCH_PIPE, &io_pipe_provider);
}

int
io_pipe_create(entity_id_t endpoints[2])
{
	io_pipe_t *pipe;
	entity_id_t read_id, write_id;
	int error;

	pipe = kmem_alloc(sizeof(*pipe));
	if (pipe == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	error = io_stream_init(&pipe->stream, PIPE_BUF_SIZE);
	if (error != 0) {
		kmem_free(pipe);
		return (error);
	}
	read_id = entity_io_create_raw(ENTITY_ARCH_PIPE, 0);
	if (read_id == 0) {
		io_stream_destroy(&pipe->stream);
		kmem_free(pipe);
		return (-API_ERR_NO_MEMORY);
	}
	pipe->entities = 1;
	(void)entity_io_set_ptr(read_id, ENTITY_IO_PTR_BACKING, pipe);
	(void)entity_set_i32(read_id, IO_PIPE_ACCESS_COLUMN,
		ENTITY_ACCESS_READ);
	write_id = entity_io_create_raw(ENTITY_ARCH_PIPE, 0);
	if (write_id == 0) {
		entity_destroy(read_id);
		return (-API_ERR_NO_MEMORY);
	}
	pipe->entities = 2;
	(void)entity_io_set_ptr(write_id, ENTITY_IO_PTR_BACKING, pipe);
	(void)entity_set_i32(write_id, IO_PIPE_ACCESS_COLUMN,
		ENTITY_ACCESS_WRITE);
	endpoints[0] = read_id;
	endpoints[1] = write_id;
	return (0);
}

void
io_pipe_release(entity_id_t id)
{
	io_pipe_t *pipe;

	pipe = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (pipe != NULL &&
		__atomic_sub_fetch(&pipe->entities, 1, __ATOMIC_ACQ_REL) == 0) {
		io_stream_destroy(&pipe->stream);
		kmem_free(pipe);
	}
}
