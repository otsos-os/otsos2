/* !DEFINES!

$define %func con_session_create as function with args struct process *owner,
	const struct api_con_size *size, entity_id_t ids[CON_ENDPOINT_COUNT]
$define %func con_session_publish as function with args entity_id_t host
$define %func con_session_discard as procedure with args entity_id_t host
$define %func con_endpoint as function with args entity_id_t id, u32 kind
$define %func con_endpoint_kind as function with args entity_id_t id
$define %func con_pty_number as function with args entity_id_t id
$define %func con_find_host as function with args u32 number
$define %func con_attach_process as function with args struct process *proc,
	entity_id_t input, int delegated
$define %func con_detach_process as procedure with args struct process *proc
$define %func con_detach_session as function with args struct process *proc,
	entity_id_t id
$define %func con_session_metadata as function with args entity_id_t id, u32
	*sid, u32 *pgid
$define %func con_native_control as function with args entity_id_t id, u64
	command, void *buffer, u64 length, io_request_t *request
$define %func con_set_compat_release as function with args entity_id_t id, void
	(*closed)(u32)

*/

/* !SPACE!

$space %export con_session_create
$space %export con_session_publish
$space %export con_session_discard
$space %export con_endpoint
$space %export con_endpoint_kind
$space %export con_pty_number
$space %export con_find_host
$space %export con_attach_process
$space %export con_detach_process
$space %export con_detach_session
$space %export con_session_metadata
$space %export con_native_control
$space %export con_set_compat_release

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

#ifndef KERNEL_CONSOLE_CON_H
#define KERNEL_CONSOLE_CON_H

#include <kernel/api/con_abi.h>
#include <kernel/io/io.h>

#define CON_ENDPOINT_HOST 0U
#define CON_ENDPOINT_INPUT 1U
#define CON_ENDPOINT_OUTPUT 2U
#define CON_ENDPOINT_CONTROL 3U
#define CON_ENDPOINT_COUNT 4U

struct process;

/* Returned IDs carry the session's creation references until host close. */
int
con_session_create(struct process *owner, const struct api_con_size *size,
	entity_id_t ids[CON_ENDPOINT_COUNT]);
int
con_session_publish(entity_id_t host);
void
con_session_discard(entity_id_t host);
/* Returned endpoint/host IDs are retained; callers must release them. */
entity_id_t
con_endpoint(entity_id_t id, u32 kind);
int
con_endpoint_kind(entity_id_t id);
u32
con_pty_number(entity_id_t id);
entity_id_t
con_find_host(u32 number);
int
con_attach_process(struct process *proc, entity_id_t input, int delegated);
void
con_detach_process(struct process *proc);
int
con_detach_session(struct process *proc, entity_id_t id);
int
con_session_metadata(entity_id_t id, u32 *sid, u32 *pgid);
s64
con_native_control(entity_id_t id, u64 command, void *buffer, u64 length,
	io_request_t *request);
int
con_set_compat_release(entity_id_t id, void (*closed)(u32));

#endif
