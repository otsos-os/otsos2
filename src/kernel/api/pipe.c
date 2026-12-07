/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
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

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type int as 32 bit signed
$define %type entity_id as 64 bit packed archetype/generation/index
$define %type pipe_t as shared generic io_stream_t byte queue

$define %func pipe_read as function with args pipe_t *pipe, void *buffer, u32
	count
$define %func pipe_write as function with args pipe_t *pipe, const void *buffer,
	u32 count
$define %func api_data_pipe as function with args int handles_out[2]

*/

/* !SPACE!

$space %export pipe_read
$space %export pipe_write
$space %export api_data_pipe

*/

#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/io/pipe.h>
#include <kernel/entity/entity.h>
#include <kernel/event/event.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mm/kmem.h>

int
pipe_read(pipe_t *pipe, void *buffer, u32 count)
{
	return (io_stream_read(pipe, buffer, count, NULL));
}

int
pipe_write(pipe_t *pipe, const void *buffer, u32 count)
{
	io_request_t	request;

	(void)io_request_init(&request, IO_OP_WRITE, (void *)buffer, count,
	    count <= PIPE_BUF_SIZE ? IO_F_ATOMIC : 0, -1);
	return (io_stream_write(pipe, buffer, count, &request));
}

int
api_data_pipe(int handles_out[2])
{
	entity_id_t	endpoints[2];
	int		handles[2];
	int		error;

	if (!is_user_address(handles_out, sizeof(handles)) ||
	    !user_range_fault_in(handles_out, sizeof(handles), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	error = io_pipe_create(endpoints);
	if (error != 0) {
		return (error);
	}
	handles[0] = entity_io_attach(endpoints[0], ENTITY_ACCESS_READ);
	if (handles[0] < 0) {
		entity_destroy(endpoints[0]);
		entity_destroy(endpoints[1]);
		return (handles[0]);
	}
	handles[1] = entity_io_attach(endpoints[1], ENTITY_ACCESS_WRITE);
	if (handles[1] < 0) {
		entity_handle_free(process_current(), handles[0]);
		entity_destroy(endpoints[1]);
		return (handles[1]);
	}
	if (copyout(handles, handles_out, sizeof(handles)) != 0) {
		(void)entity_handle_free(process_current(), handles[0]);
		(void)entity_handle_free(process_current(), handles[1]);
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}
