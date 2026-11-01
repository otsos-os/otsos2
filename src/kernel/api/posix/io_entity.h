/* !DEFINES!

$define %func posix_io_vnode_create as function with args entity_id_t id, u32
	access
$define %func posix_io_vnode_duplex as function with args entity_id_t input,
	entity_id_t output
$define %func posix_io_vnode_is as function with args vnode_t *vnode
$define %func posix_io_vnode_request as function with args vnode_t *vnode,
	io_request_t *request
$define %func posix_io_vnode_read as function with args vnode_t *vnode, void
	*buffer, u32 count, int nonblock
$define %func posix_io_vnode_write as function with args vnode_t *vnode, const
	void *buffer, u32 count, int nonblock
$define %func posix_io_vnode_seek as function with args vnode_t *vnode, s64
	offset, int whence
$define %func posix_io_vnode_closed as procedure with args vnode_t *vnode
$define %func posix_io_vnode_entity as function with args vnode_t *vnode
$define %func posix_io_linux_control as function with args entity_id_t id, u32
	access, u64 command, void *arg

*/

/* !SPACE!

$space %export posix_io_vnode_create
$space %export posix_io_vnode_duplex
$space %export posix_io_vnode_is
$space %export posix_io_vnode_request
$space %export posix_io_vnode_read
$space %export posix_io_vnode_write
$space %export posix_io_vnode_seek
$space %export posix_io_vnode_closed
$space %export posix_io_vnode_entity
$space %export posix_io_linux_control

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

#ifndef KERNEL_API_POSIX_IO_ENTITY_H
#define KERNEL_API_POSIX_IO_ENTITY_H

#include <kernel/entity/entity.h>
#include <kernel/io/io.h>
#include <kernel/drivers/fs/vfs/vfs.h>

vnode_t *
posix_io_vnode_create(entity_id_t id, u32 access);
vnode_t *
posix_io_vnode_duplex(entity_id_t input, entity_id_t output);
int
posix_io_vnode_is(vnode_t *vnode);
int
posix_io_vnode_request(vnode_t *vnode, io_request_t *request);
int
posix_io_vnode_read(vnode_t *vnode, void *buffer, u32 count, int nonblock);
int
posix_io_vnode_write(vnode_t *vnode, const void *buffer, u32 count,
	int nonblock);
s64
posix_io_vnode_seek(vnode_t *vnode, s64 offset, int whence);
void
posix_io_vnode_closed(vnode_t *vnode);
entity_id_t
posix_io_vnode_entity(vnode_t *vnode);
int
posix_io_linux_control(entity_id_t id, u32 access, u64 command, void *arg);

#endif
