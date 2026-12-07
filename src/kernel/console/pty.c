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

#include <kernel/console/pty.h>
#include <kernel/console/con.h>
#include <kernel/api/posix/io_entity.h>
#include <kernel/api/posix/posix.h>
#include <kernel/api/errno.h>
#include <kernel/drivers/fs/posix/devfs.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/io/io.h>
#include <kernel/process.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

static int pty_initialized;

static void
pty_unpublish(u32 number)
{
	char name[32];

	snprintf(name, sizeof(name), "pts/%u", number);
	(void)devfs_unregister(name);
}

static int
pty_control(entity_id_t id, u64 command, void *buffer, u32 size)
{
	io_request_t request;
	int error;

	error = io_request_init(&request, IO_OP_CONTROL, buffer, size, 0, -1);
	if (error != 0) {
		return (error);
	}
	request.access = ENTITY_ACCESS_DEFAULT;
	request.command = command;
	return ((int)io_entity_request(id, &request));
}

static vnode_t *
pty_slave_from_host(void *data)
{
	struct api_con_lock lock;
	entity_id_t host, input, output;
	vnode_t *vnode;
	process_t *process;
	int error;

	host = (entity_id_t)(uintptr_t)data;
	if (entity_retain_checked(host) != 0) {
		return (NULL);
	}
	process = process_current();
	error = entity_access(process, host, ENTITY_ACCESS_DEFAULT);
	if (error == 0) {
		error = pty_control(host, CON_CTL_GET_LOCK, &lock,
			sizeof(lock));
	}
	if (error != 0 || lock.locked != 0) {
		entity_release(host);
		return (NULL);
	}
	input = con_endpoint(host, CON_ENDPOINT_INPUT);
	output = con_endpoint(host, CON_ENDPOINT_OUTPUT);
	vnode = input != 0 && output != 0 ? posix_io_vnode_duplex(input, output)
					  : NULL;
	if (input != 0) {
		entity_release(input);
	}
	if (output != 0) {
		entity_release(output);
	}
	entity_release(host);
	return (vnode);
}

int
pty_publish_session(entity_id_t endpoint)
{
	char name[32];
	entity_id_t host;
	int error;

	host = con_endpoint(endpoint, CON_ENDPOINT_HOST);
	if (host == 0) {
		return (-POSIX_ENOTTY);
	}
	snprintf(name, sizeof(name), "pts/%u", con_pty_number(host));
	error = devfs_register_open(name, DEVFS_DEV_PTS, pty_slave_from_host,
		(void *)(uintptr_t)host);
	if (error == 0 || error == -API_ERR_EXISTS) {
		error = con_set_compat_release(host, pty_unpublish);
		if (error != 0) {
			(void)devfs_unregister(name);
		}
	}
	entity_release(host);
	return (error);
}

int
pty_open_master(vnode_t **out)
{
	entity_id_t ids[CON_ENDPOINT_COUNT];
	struct api_con_size window;
	struct api_con_lock lock;
	vnode_t *vnode;
	int error;

	if (out == NULL) {
		return (-POSIX_EINVAL);
	}
	memset(&window, 0, sizeof(window));
	error = con_session_create(process_current(), &window, ids);
	if (error != 0) {
		return (error);
	}
	vnode = posix_io_vnode_create(ids[CON_ENDPOINT_HOST],
		ENTITY_ACCESS_DEFAULT);
	if (vnode == NULL) {
		con_session_discard(ids[CON_ENDPOINT_HOST]);
		return (-POSIX_ENOMEM);
	}
	memset(&lock, 0, sizeof(lock));
	lock.locked = 1;
	error = pty_control(ids[CON_ENDPOINT_HOST], CON_CTL_SET_LOCK, &lock,
		sizeof(lock));
	if (error == 0) {
		error = con_session_publish(ids[CON_ENDPOINT_HOST]);
	}
	if (error == 0) {
		error = pty_publish_session(ids[CON_ENDPOINT_HOST]);
	}
	if (error != 0) {
		vnode_release(vnode);
		return (error);
	}
	*out = vnode;
	return (0);
}

static vnode_t *
pty_master_open(void *data)
{
	vnode_t *vnode;

	(void)data;
	vnode = NULL;
	if (pty_open_master(&vnode) != 0) {
		return (NULL);
	}
	return (vnode);
}

vnode_t *
pty_create_slave_vnode(u32 number)
{
	entity_id_t host;
	vnode_t *vnode;

	host = con_find_host(number);
	if (host == 0) {
		return (NULL);
	}
	vnode = pty_slave_from_host((void *)(uintptr_t)host);
	entity_release(host);
	return (vnode);
}

static vnode_t *
pty_controlling_open(void *data)
{
	process_t *process;
	entity_id_t input, output;
	vnode_t *vnode;

	(void)data;
	process = process_current();
	if (process == NULL) {
		return (NULL);
	}
	input = __atomic_load_n(&process->posix_session.controlling_con,
		__ATOMIC_ACQUIRE);
	if (input == 0 || entity_retain_checked(input) != 0) {
		return (NULL);
	}
	output = con_endpoint(input, CON_ENDPOINT_OUTPUT);
	vnode = output != 0 ? posix_io_vnode_duplex(input, output) : NULL;
	if (output != 0) {
		entity_release(output);
	}
	entity_release(input);
	return (vnode);
}

int
pty_name(u32 number, char *buffer, int length)
{
	entity_id_t host;

	if (buffer == NULL || length <= 0) {
		return (-POSIX_EINVAL);
	}
	host = con_find_host(number);
	if (host == 0) {
		return (-POSIX_ENOTTY);
	}
	snprintf(buffer, (u32)length, "/dev/pts/%u", number);
	entity_release(host);
	return (0);
}

int
pty_init(void)
{
	int error;

	if (pty_initialized) {
		return (0);
	}
	error = devfs_register_open("tty", DEVFS_DEV_TTY, pty_controlling_open,
		NULL);
	if (error != 0) {
		return (error);
	}
	error = devfs_register_open("ptmx", DEVFS_DEV_PTMX, pty_master_open,
		NULL);
	if (error != 0) {
		(void)devfs_unregister("tty");
		return (error);
	}
	error = devfs_register_directory("pts");
	if (error != 0) {
		(void)devfs_unregister("ptmx");
		(void)devfs_unregister("tty");
		return (error);
	}
	pty_initialized = 1;
	return (0);
}

static void
pty_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "posix_pty", 0) == NULL) {
		(void)device_add_child(parent, "posix_pty", 0);
	}
}

static int
pty_attach(device_t device)
{
	(void)device;
	return (pty_init());
}

static devclass_t pty_devclass = {
	.name = "posix_pty",
	.maxunit = 1,
};

static driver_t pty_driver = {
	.name = "posix_pty",
	.identify = pty_identify,
	.attach = pty_attach,
};

PSEUDO_DRIVER_MODULE(posix_pty, pty_driver, pty_devclass,
	NEWBUS_PASS_FILESYSTEM, NEWBUS_ORDER_LATE + 2);
