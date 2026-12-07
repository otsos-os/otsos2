/* !DEFINES!

$define %type posix_io_node_t as an entity-backed POSIX open description

$define %func posix_io_read as function with args vnode_t *vnode, void *buffer,
	u64 count, u64 offset
$define %func posix_io_write as function with args vnode_t *vnode, const void
	*buffer, u64 count, u64 offset
$define %func posix_io_ioctl as function with args vnode_t *vnode, u64 command,
	void *arg
$define %func posix_io_poll as function with args vnode_t *vnode, event_watch_t
	*watch
$define %func posix_io_stat as function with args vnode_t *vnode, posix_stat_t
	*stat
$define %func posix_io_release as procedure with args vnode_t *vnode
$define %func posix_io_vnode_is as function with args vnode_t *vnode
$define %func posix_io_vnode_entity as function with args vnode_t *vnode
$define %func posix_io_build as function with args entity_id_t first, u32
	access, entity_id_t second, u32 second_access
$define %func posix_io_vnode_create as function with args entity_id_t id, u32
	access
$define %func posix_io_vnode_duplex as function with args entity_id_t input,
	entity_id_t output
$define %func posix_io_vnode_closed as procedure with args vnode_t *vnode
$define %func posix_io_vnode_request as function with args vnode_t *vnode,
	io_request_t *request
$define %func posix_io_transfer as function with args vnode_t *vnode, void
	*buffer, u32 count, int nonblock, u32 operation, int user_buffer
$define %func posix_io_vnode_read as function with args vnode_t *vnode, void
	*buffer, u32 count, int nonblock
$define %func posix_io_vnode_write as function with args vnode_t *vnode, const
	void *buffer, u32 count, int nonblock
$define %func posix_io_vnode_seek as function with args vnode_t *vnode, s64
	offset, int whence
$define %func posix_io_copyin as function with args void *kernel, const void
	*user, u32 size
$define %func posix_io_copyout as function with args void *user, const void
	*kernel, u32 size
$define %func posix_con_control as function with args entity_id_t id, u32
	access, u64 command, void *buffer, u32 size
$define %func posix_io_linux_control as function with args entity_id_t id, u32
	access, u64 command, void *arg

*/

/* !SPACE!

$space %internal posix_io_read
$space %internal posix_io_write
$space %internal posix_io_ioctl
$space %internal posix_io_poll
$space %internal posix_io_stat
$space %internal posix_io_release
$space %export posix_io_vnode_is
$space %export posix_io_vnode_entity
$space %internal posix_io_build
$space %export posix_io_vnode_create
$space %export posix_io_vnode_duplex
$space %export posix_io_vnode_closed
$space %export posix_io_vnode_request
$space %internal posix_io_transfer
$space %export posix_io_vnode_read
$space %export posix_io_vnode_write
$space %export posix_io_vnode_seek
$space %internal posix_io_copyin
$space %internal posix_io_copyout
$space %internal posix_con_control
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

#include <kernel/api/posix/io_entity.h>
#include <kernel/api/posix/posix.h>
#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/console/con.h>
#include <kernel/console/termios.h>
#include <kernel/io/io.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mm/kmem.h>

typedef struct posix_io_node {
	entity_id_t ids[2];
	u32 access[2];
	u32 count, read_index, write_index;
	volatile u32 closed;
} posix_io_node_t;

static int
posix_io_read(vnode_t *, void *, u64, u64);
static int
posix_io_write(vnode_t *, const void *, u64, u64);
static int
posix_io_ioctl(vnode_t *, u64, void *);
static u32
posix_io_poll(vnode_t *, event_watch_t *);
static int
posix_io_stat(vnode_t *, posix_stat_t *);
static void
posix_io_release(vnode_t *);

int
posix_io_vnode_is(vnode_t *vnode)
{
	return (vnode != NULL && vnode->read_fn == posix_io_read);
}

entity_id_t
posix_io_vnode_entity(vnode_t *vnode)
{
	posix_io_node_t *node;

	if (!posix_io_vnode_is(vnode)) {
		return (0);
	}
	node = vnode->data;
	return (node != NULL ? node->ids[0] : 0);
}

static vnode_t *
posix_io_build(entity_id_t first, u32 access, entity_id_t second,
	u32 second_access)
{
	posix_io_node_t *node;
	vnode_t *vnode;
	u32 index, opened, retained;
	int error;

	node = kmem_calloc(1, sizeof(*node));
	if (node == NULL) {
		return (NULL);
	}
	node->ids[0] = first;
	node->access[0] = access;
	node->count = 1;
	if (second != 0 && second != first) {
		node->ids[1] = second;
		node->access[1] = second_access;
		node->write_index = 1;
		node->count = 2;
	}
	opened = retained = 0;
	error = 0;
	for (index = 0; index < node->count; index++) {
		error = entity_retain_checked(node->ids[index]);
		if (error != 0) {
			break;
		}
		retained++;
		error = io_handle_opened(node->ids[index], node->access[index]);
		if (error != 0) {
			break;
		}
		opened++;
	}
	vnode = error == 0 ? vnode_alloc(VCHR, "io") : NULL;
	if (vnode == NULL) {
		for (index = 0; index < opened; index++) {
			io_handle_closed(node->ids[index], node->access[index]);
		}
		for (index = 0; index < retained; index++) {
			entity_release(node->ids[index]);
		}
		kmem_free(node);
		return (NULL);
	}
	vnode->data = node;
	vnode->read_fn = posix_io_read;
	vnode->write_fn = posix_io_write;
	vnode->ioctl_fn = posix_io_ioctl;
	vnode->stat_fn = posix_io_stat;
	vnode->poll_fn = posix_io_poll;
	vnode->release_fn = posix_io_release;
	vnode->mode = POSIX_S_IFCHR | 0620;
	vnode->uid = entity_euid(first);
	vnode->gid = entity_egid(first);
	return (vnode);
}

vnode_t *
posix_io_vnode_create(entity_id_t id, u32 access)
{
	if (id == 0 || access == 0 || (access & ~ENTITY_ACCESS_DEFAULT) != 0) {
		return (NULL);
	}
	return (posix_io_build(id, access, 0, 0));
}

vnode_t *
posix_io_vnode_duplex(entity_id_t input, entity_id_t output)
{
	return (posix_io_build(input, ENTITY_ACCESS_DEFAULT, output,
		ENTITY_ACCESS_DEFAULT));
}

void
posix_io_vnode_closed(vnode_t *vnode)
{
	posix_io_node_t *node;
	u32 index;

	if (!posix_io_vnode_is(vnode)) {
		return;
	}
	node = vnode->data;
	if (node == NULL ||
		__atomic_exchange_n(&node->closed, 1, __ATOMIC_ACQ_REL) != 0) {
		return;
	}
	io_closed_notify(&node->closed);
	for (index = 0; index < node->count; index++) {
		io_handle_closed(node->ids[index], node->access[index]);
	}
}

int
posix_io_vnode_request(vnode_t *vnode, io_request_t *request)
{
	io_request_t nested;
	posix_io_node_t *node;
	u32 index, required;

	if (!posix_io_vnode_is(vnode) || request == NULL ||
		(request->operation != IO_OP_READ &&
			request->operation != IO_OP_WRITE)) {
		return (-API_ERR_BAD_HANDLE);
	}
	node = vnode->data;
	if (node == NULL || __atomic_load_n(&node->closed, __ATOMIC_ACQUIRE)) {
		return (-API_ERR_BAD_HANDLE);
	}
	index = request->operation == IO_OP_READ ? node->read_index
						 : node->write_index;
	required = request->operation == IO_OP_READ ? ENTITY_ACCESS_READ
						    : ENTITY_ACCESS_WRITE;
	if (!(node->access[index] & required)) {
		return (-API_ERR_ACCESS);
	}
	io_request_clone(&nested, request);
	nested.closed = &node->closed;
	nested.access = node->access[index];
	if (request->operation == IO_OP_WRITE &&
		request->count <= PIPE_BUF_SIZE &&
		entity_arch(node->ids[index]) == ENTITY_ARCH_PIPE) {
		nested.flags |= IO_F_ATOMIC;
	}
	return ((int)io_entity_request(node->ids[index], &nested));
}

static void
posix_io_release(vnode_t *vnode)
{
	posix_io_node_t *node;
	u32 index;

	node = vnode->data;
	posix_io_vnode_closed(vnode);
	if (node == NULL) {
		return;
	}
	for (index = 0; index < node->count; index++) {
		entity_release(node->ids[index]);
	}
	kmem_free(node);
	vnode->data = NULL;
}

static int
posix_io_transfer(vnode_t *vnode, void *buffer, u32 count, int nonblock,
	u32 operation, int user_buffer)
{
	io_request_t request;
	posix_io_node_t *node;
	s64 result;
	u32 index, access, flags;
	int error;

	if (!posix_io_vnode_is(vnode)) {
		return (-POSIX_EBADF);
	}
	node = vnode->data;
	if (node == NULL || __atomic_load_n(&node->closed, __ATOMIC_ACQUIRE)) {
		return (-POSIX_EBADF);
	}
	index = operation == IO_OP_READ ? node->read_index : node->write_index;
	access = operation == IO_OP_READ ? ENTITY_ACCESS_READ
					 : ENTITY_ACCESS_WRITE;
	if (!(node->access[index] & access)) {
		return (-POSIX_EBADF);
	}
	flags = nonblock ? IO_F_NONBLOCK : 0;
	if (operation == IO_OP_WRITE && count <= PIPE_BUF_SIZE &&
		entity_arch(node->ids[index]) == ENTITY_ARCH_PIPE) {
		flags |= IO_F_ATOMIC;
	}
	if (user_buffer) {
		result = io_user_entity_transfer(node->ids[index],
			node->access[index], buffer, count, operation, flags,
			&node->closed);
	} else {
		error = io_request_init(&request, operation, buffer, count,
			flags, -1);
		if (error != 0) {
			return (error);
		}
		request.access = node->access[index];
		request.closed = &node->closed;
		result = io_entity_request(node->ids[index], &request);
	}
	if (result > 0x7FFFFFFF) {
		return (-POSIX_EINVAL);
	}
	return ((int)result);
}

int
posix_io_vnode_read(vnode_t *vnode, void *buffer, u32 count, int nonblock)
{
	return (posix_io_transfer(vnode, buffer, count, nonblock, IO_OP_READ,
		1));
}

int
posix_io_vnode_write(vnode_t *vnode, const void *buffer, u32 count,
	int nonblock)
{
	return (posix_io_transfer(vnode, (void *)buffer, count, nonblock,
		IO_OP_WRITE, 1));
}

static int
posix_io_read(vnode_t *vnode, void *buffer, u64 count, u64 offset)
{
	io_request_t request;
	struct api_io_info info;
	posix_io_node_t *node;

	if (count > 0x7FFFFFFF) {
		return (-POSIX_EINVAL);
	}
	(void)io_request_init(&request, IO_OP_READ, buffer, count, 0, -1);
	node = vnode->data;
	(void)io_poll(node->ids[node->read_index], NULL, &info);
	if (info.capabilities & IO_CAP_SEEK) {
		request.flags |= IO_F_OFFSET;
		request.offset = offset;
	}
	return (posix_io_vnode_request(vnode, &request));
}

static int
posix_io_write(vnode_t *vnode, const void *buffer, u64 count, u64 offset)
{
	io_request_t request;
	struct api_io_info info;
	posix_io_node_t *node;

	if (count > 0x7FFFFFFF) {
		return (-POSIX_EINVAL);
	}
	(void)io_request_init(&request, IO_OP_WRITE, (void *)buffer, count, 0,
		-1);
	node = vnode->data;
	(void)io_poll(node->ids[node->write_index], NULL, &info);
	if (info.capabilities & IO_CAP_SEEK) {
		request.flags |= IO_F_OFFSET;
		request.offset = offset;
	}
	return (posix_io_vnode_request(vnode, &request));
}

s64
posix_io_vnode_seek(vnode_t *vnode, s64 offset, int whence)
{
	io_request_t request;
	posix_io_node_t *node;
	int error;

	if (!posix_io_vnode_is(vnode)) {
		return (-POSIX_EBADF);
	}
	node = vnode->data;
	error = io_request_init(&request, IO_OP_SEEK, NULL, 0, 0, -1);
	if (error != 0) {
		return (error);
	}
	request.offset = (u64)offset;
	request.command = (u64)whence;
	request.access = node->access[0];
	request.closed = &node->closed;
	return (io_entity_request(node->ids[0], &request));
}

static u32
posix_io_poll(vnode_t *vnode, event_watch_t *watch)
{
	posix_io_node_t *node;
	u32 mask, write_mask;

	node = vnode->data;
	if (node == NULL || __atomic_load_n(&node->closed, __ATOMIC_ACQUIRE)) {
		return (EVENT_HUP | EVENT_ERR);
	}
	mask = io_poll(node->ids[node->read_index], watch, NULL);
	if (node->write_index != node->read_index) {
		/* Duplex Con endpoints share an aggregate source. */
		write_mask = io_poll(node->ids[node->write_index], NULL, NULL);
		mask = (mask & ~EVENT_WRITE) | (write_mask & EVENT_WRITE);
		mask |= write_mask & (EVENT_ERR | EVENT_HUP);
	}
	return (mask);
}

static int
posix_io_stat(vnode_t *vnode, posix_stat_t *stat)
{
	struct api_io_info info;
	posix_io_node_t *node;
	vnode_t *source;
	u16 archetype;

	node = vnode->data;
	archetype = entity_arch(node->ids[0]);
	if (archetype == ENTITY_ARCH_FILE || archetype == ENTITY_ARCH_VNODE) {
		source = entity_io_ptr(node->ids[0], ENTITY_IO_PTR_BACKING);
		if (source != NULL && source->stat_fn != NULL) {
			return (source->stat_fn(source, stat));
		}
	}
	memset(stat, 0, sizeof(*stat));
	memset(&info, 0, sizeof(info));
	(void)io_poll(node->ids[0], NULL, &info);
	stat->st_mode = POSIX_S_IFCHR | 0620;
	if (archetype == ENTITY_ARCH_PIPE) {
		stat->st_mode = POSIX_S_IFIFO | 0600;
	} else if (info.capabilities & IO_CAP_SEEK) {
		stat->st_mode = POSIX_S_IFREG | 0600;
		stat->st_size = info.extent;
	}
	stat->st_ino = node->ids[0];
	stat->st_uid = vnode->uid;
	stat->st_gid = vnode->gid;
	stat->st_nlink = 1;
	return (0);
}

static int
posix_io_ioctl(vnode_t *vnode, u64 command, void *arg)
{
	posix_io_node_t *node;

	node = vnode->data;
	if (node == NULL || __atomic_load_n(&node->closed, __ATOMIC_ACQUIRE)) {
		return (-POSIX_EBADF);
	}
	return (posix_io_linux_control(node->ids[0], node->access[0], command,
		arg));
}

static int
posix_io_copyin(void *kernel, const void *user, u32 size)
{
	if (user == NULL || !is_user_address(user, size) ||
		!user_range_fault_in(user, size, 0)) {
		return (-POSIX_EFAULT);
	}
	if (copyin(user, kernel, size) != 0) {
		return (-POSIX_EFAULT);
	}
	return (0);
}

static int
posix_io_copyout(void *user, const void *kernel, u32 size)
{
	if (user == NULL || !is_user_address(user, size) ||
		!user_range_fault_in(user, size, 1)) {
		return (-POSIX_EFAULT);
	}
	if (copyout(kernel, user, size) != 0) {
		return (-POSIX_EFAULT);
	}
	return (0);
}

static int
posix_con_control(entity_id_t id, u32 access, u64 command, void *buffer,
	u32 size)
{
	io_request_t request;
	int error;

	error = io_request_init(&request, IO_OP_CONTROL, buffer, size, 0, -1);
	if (error != 0) {
		return (error);
	}
	request.access = access;
	request.command = command;
	return ((int)io_entity_request(id, &request));
}

int
posix_io_linux_control(entity_id_t id, u32 access, u64 command, void *arg)
{
	struct api_con_set_mode mode;
	struct api_con_mode current;
	struct api_io_info io_info;
	posix_termios_t termios;
	struct api_con_size size;
	struct api_con_foreground foreground;
	struct api_con_lock lock;
	struct api_con_flush flush;
	process_t *process;
	entity_id_t input;
	u32 sid, group, value;
	int error, queue, number, kind;

	kind = con_endpoint_kind(id);
	if (command == POSIX_FIONREAD) {
		memset(&io_info, 0, sizeof(io_info));
		(void)io_poll(id, NULL, &io_info);
		number = io_info.readable > 0x7FFFFFFF ? 0x7FFFFFFF
						       : (int)io_info.readable;
		return (posix_io_copyout(arg, &number, sizeof(number)));
	}
	if (kind < 0) {
		return (-POSIX_ENOTTY);
	}
	switch (command) {
	case POSIX_TCGETS:
		error = posix_con_control(id, access, CON_CTL_GET_MODE,
			&current, sizeof(current));
		if (error != 0) {
			return (error);
		}
		memset(&termios, 0, sizeof(termios));
		termios.c_iflag = current.iflag;
		termios.c_oflag = current.oflag;
		termios.c_cflag = current.cflag;
		termios.c_lflag = current.lflag;
		memcpy(termios.c_cc, current.cc, sizeof(termios.c_cc));
		return (posix_io_copyout(arg, &termios, sizeof(termios)));
	case POSIX_TCSETS:
	case POSIX_TCSETSW:
	case POSIX_TCSETSF:
		error = posix_io_copyin(&termios, arg, sizeof(termios));
		if (error != 0) {
			return (error);
		}
		memset(&mode, 0, sizeof(mode));
		error = posix_con_control(id, access, CON_CTL_GET_MODE,
			&mode.mode, sizeof(mode.mode));
		if (error != 0) {
			return (error);
		}
		mode.mode.iflag = termios.c_iflag;
		mode.mode.oflag = termios.c_oflag;
		mode.mode.cflag = termios.c_cflag;
		mode.mode.lflag = termios.c_lflag;
		memcpy(mode.mode.cc, termios.c_cc, sizeof(termios.c_cc));
		mode.action =
			command == POSIX_TCSETS
				? CON_MODE_NOW
				: (command == POSIX_TCSETSW ? CON_MODE_DRAIN
							    : CON_MODE_FLUSH);
		return (posix_con_control(id, access, CON_CTL_SET_MODE, &mode,
			sizeof(mode)));
	case POSIX_TIOCGWINSZ:
		error = posix_con_control(id, access, CON_CTL_GET_SIZE, &size,
			sizeof(size));
		if (error != 0) {
			return (error);
		}
		return (posix_io_copyout(arg, &size, sizeof(size)));
	case POSIX_TIOCSWINSZ:
		error = posix_io_copyin(&size, arg, sizeof(size));
		if (error != 0) {
			return (error);
		}
		return (posix_con_control(id, access, CON_CTL_SET_SIZE, &size,
			sizeof(size)));
	case POSIX_TCFLSH:
		queue = (int)(uintptr_t)arg;
		memset(&flush, 0, sizeof(flush));
		if (queue == POSIX_TCIFLUSH) {
			flush.queues = CON_FLUSH_INPUT;
		} else if (queue == POSIX_TCOFLUSH) {
			flush.queues = CON_FLUSH_OUTPUT;
		} else if (queue == POSIX_TCIOFLUSH) {
			flush.queues = CON_FLUSH_INPUT | CON_FLUSH_OUTPUT;
		} else {
			return (-POSIX_EINVAL);
		}
		return (posix_con_control(id, access, CON_CTL_FLUSH, &flush,
			sizeof(flush)));
	case POSIX_TIOCGPGRP:
		error = posix_con_control(id, access, CON_CTL_GET_FOREGROUND,
			&foreground, sizeof(foreground));
		if (error != 0) {
			return (error);
		}
		number = (int)foreground.pgid;
		return (posix_io_copyout(arg, &number, sizeof(number)));
	case POSIX_TIOCSPGRP:
		error = posix_io_copyin(&number, arg, sizeof(number));
		if (error != 0) {
			return (error);
		}
		if (number <= 0) {
			return (-POSIX_EINVAL);
		}
		process = process_current();
		input = con_endpoint(id, CON_ENDPOINT_INPUT);
		if (process == NULL || input == 0) {
			if (input != 0) {
				entity_release(input);
			}
			return (-POSIX_ENOTTY);
		}
		error = con_session_metadata(id, &sid, &group);
		if (error == 0 &&
			(__atomic_load_n(
				 &process->posix_session.controlling_con,
				 __ATOMIC_ACQUIRE) != input ||
				process->posix_session.sid != sid)) {
			error = -POSIX_ENOTTY;
		}
		entity_release(input);
		if (error != 0) {
			return (error);
		}
		memset(&foreground, 0, sizeof(foreground));
		foreground.pgid = (u32)number;
		return (posix_con_control(id, access, CON_CTL_SET_FOREGROUND,
			&foreground, sizeof(foreground)));
	case POSIX_TIOCGSID:
		error = con_session_metadata(id, &sid, &group);
		if (error != 0) {
			return (error);
		}
		return (posix_io_copyout(arg, &sid, sizeof(sid)));
	case POSIX_TIOCSCTTY:
		if (kind == CON_ENDPOINT_HOST) {
			return (-POSIX_ENOTTY);
		}
		process = process_current();
		if (process == NULL || !process->posix_session.is_leader) {
			return (-POSIX_EPERM);
		}
		input = con_endpoint(id, CON_ENDPOINT_INPUT);
		if (input == 0) {
			return (-POSIX_ENOTTY);
		}
		value = __atomic_load_n(&process->posix_session.controlling_con,
				__ATOMIC_ACQUIRE) != 0 &&
			process->posix_session.controlling_con != input;
		entity_release(input);
		if (value) {
			return (-POSIX_EPERM);
		}
		return (con_attach_process(process, id, 0));
	case POSIX_TIOCNOTTY:
		process = process_current();
		if (process == NULL) {
			return (-POSIX_ENOTTY);
		}
		return (con_detach_session(process, id));
	case POSIX_TIOCGPTN:
		if (kind != CON_ENDPOINT_HOST) {
			return (-POSIX_ENOTTY);
		}
		value = con_pty_number(id);
		return (posix_io_copyout(arg, &value, sizeof(value)));
	case POSIX_TIOCSPTLCK:
		if (kind != CON_ENDPOINT_HOST) {
			return (-POSIX_ENOTTY);
		}
		error = posix_io_copyin(&number, arg, sizeof(number));
		if (error != 0) {
			return (error);
		}
		if (number != 0 && number != 1) {
			return (-POSIX_EINVAL);
		}
		memset(&lock, 0, sizeof(lock));
		lock.locked = (u32)number;
		return (posix_con_control(id, access, CON_CTL_SET_LOCK, &lock,
			sizeof(lock)));
	case POSIX_TIOCGPTLCK:
		if (kind != CON_ENDPOINT_HOST) {
			return (-POSIX_ENOTTY);
		}
		error = posix_con_control(id, access, CON_CTL_GET_LOCK, &lock,
			sizeof(lock));
		if (error != 0) {
			return (error);
		}
		number = (int)lock.locked;
		return (posix_io_copyout(arg, &number, sizeof(number)));
	default:
		return (-POSIX_ENOTTY);
	}
}
