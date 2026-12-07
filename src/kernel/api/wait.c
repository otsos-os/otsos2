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

$define %type int as 32 bit signed
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type s32 as 32 bit signed
$define %type process_t as struct with process state
$define %type entity_id_t as 64 bit generation tagged object id

$define %func proc_wait_consume as function with args entity_id_t
$define %func proc_wait_take as function with args entity_id_t id, int *status
$define %func api_proc_wait as function with args int *status
$define %func api_proc_trywait as function with args int *status
$define %func api_proc_open as function with args u32 pid
$define %func api_proc_close as function with args int handle
$define %func api_proc_exitcode as function with args int handle, int *code
$define %func api_proc_waith as function with args int handle, int *code
$define %func api_proc_notify as function with args int handle, int mode
$define %func api_proc_upcall as function with args u64 handler, int special

*/

/* !SPACE!

$space %internal proc_wait_consume
$space %internal proc_wait_take
$space %export api_proc_wait
$space %export api_proc_trywait
$space %export api_proc_open
$space %export api_proc_close
$space %export api_proc_exitcode
$space %export api_proc_waith
$space %export api_proc_notify
$space %export api_proc_upcall

*/

#include <kernel/entity/entity.h>
#include <kernel/process.h>
#include <kernel/thread.h>
#include <kernel/useraddr.h>
#include <mlibc/stdio.h>

#define	PROC_WAIT_PASSES	4096

static int
proc_wait_consume(entity_id_t id)
{
	process_t *current;
	u64 parent;

	current = process_current();
	parent = 0;
	if (current == NULL ||
	    entity_get_data(id, PROC_REC_PARENT_ID, &parent) != 0 ||
	    current->entity != parent) {
		return (0);
	}
	return (process_record_consume(id));
}

static int
proc_wait_take(entity_id_t id, int *status)
{
	u32	pid, ppid;
	int	code, flags;

	if (process_record_read(id, &code, &flags, &pid, &ppid) != 0) {
		return (-API_ERR_NO_CHILD);
	}
	if (status != NULL && copyout(&code, status, sizeof(code)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (proc_wait_consume(id) != 0) {
		return (-API_ERR_NO_CHILD);
	}
	return ((int)pid);
}

int
api_proc_wait(int *status)
{
	process_t	*current;
	entity_id_t	id;
	int		pass, ret;

	current = process_current();
	if (!current || current->entity == 0) {
		return (-API_ERR_NO_CHILD);
	}

	for (pass = 0; pass < PROC_WAIT_PASSES; pass++) {
		id = process_record_find_child(current->entity, 0);
		if (id != 0) {
			ret = proc_wait_take(id, status);
			return (ret);
		}

		if (process_child_count(current->pid) == 0) {
			return (-API_ERR_NO_CHILD);
		}
		proc_sleep((void *)current);
	}

	return (-API_ERR_NO_CHILD);
}

int
api_proc_trywait(int *status)
{
	process_t	*current;
	entity_id_t	id;

	current = process_current();
	if (!current || current->entity == 0) {
		return (-API_ERR_NO_CHILD);
	}

	id = process_record_find_child(current->entity, 0);
	if (id == 0) {
		return (-API_ERR_NO_CHILD);
	}
	return (proc_wait_take(id, status));
}

int
api_proc_open(u32 pid)
{
	process_t	*current;
	entity_id_t	id;

	current = process_current();
	if (!current) {
		return (-API_ERR_BAD_VALUE);
	}
	if (pid == 0) {
		return (-API_ERR_BAD_VALUE);
	}

	id = process_entity_of_pid(pid);
	if (id == 0) {
		return (-API_ERR_NO_PROC);
	}
	return (entity_handle_alloc(current, id, ENTITY_ACCESS_READ));
}

int
api_proc_close(int handle)
{
	process_t	*current;

	current = process_current();
	if (!current) {
		return (-API_ERR_BAD_VALUE);
	}
	return (entity_handle_free(current, handle));
}

int
api_proc_exitcode(int handle, int *code)
{
	process_t	*current;
	entity_id_t	id;
	u32		access, pid, ppid;
	int		flags, value, ret;

	current = process_current();
	if (!current) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!code || !is_user_address(code, sizeof(int))) {
		return (-API_ERR_BAD_ADDR);
	}

	ret = entity_handle_lookup(current, handle, &id, &access);
	if (ret != 0) {
		return (ret);
	}
	if (entity_arch(id) != ENTITY_ARCH_PROCESS) {
		return (-API_ERR_BAD_HANDLE);
	}
	if (process_record_read(id, &value, &flags, &pid, &ppid) != 0) {
		return (-API_ERR_BAD_HANDLE);
	}
	(void)pid;
	(void)ppid;
	if ((flags & PROC_EXIT_EXITED) == 0) {
		return (0);
	}
	if (copyout(&value, code, sizeof(value)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	(void)proc_wait_consume(id);
	return (1);
}

int
api_proc_waith(int handle, int *code)
{
	process_t	*current;
	entity_id_t	id;
	u32		access, pid, ppid;
	int		flags, value, ret, pass;

	current = process_current();
	if (!current) {
		return (-API_ERR_BAD_VALUE);
	}

	ret = entity_handle_lookup(current, handle, &id, &access);
	if (ret != 0) {
		return (ret);
	}
	if (entity_arch(id) != ENTITY_ARCH_PROCESS) {
		return (-API_ERR_BAD_HANDLE);
	}

	for (pass = 0; pass < PROC_WAIT_PASSES; pass++) {
		if (process_record_read(id, &value, &flags, &pid, &ppid) != 0) {
			return (-API_ERR_BAD_HANDLE);
		}
		if (flags & PROC_EXIT_EXITED) {
			if (code != NULL &&
			    copyout(&value, code, sizeof(value)) != 0) {
				return (-API_ERR_BAD_ADDR);
			}
			(void)proc_wait_consume(id);
			return (0);
		}
		proc_sleep((void *)current);
	}
	return (-API_ERR_TIMED_OUT);
}

int
api_proc_notify(int handle, int mode)
{
	process_t	*current;
	entity_id_t	id;
	u64 parent;
	u32		access;
	int		ret;

	current = process_current();
	if (!current) {
		return (-API_ERR_BAD_VALUE);
	}

	ret = entity_handle_lookup(current, handle, &id, &access);
	if (ret != 0) {
		return (ret);
	}
	if (entity_arch(id) != ENTITY_ARCH_PROCESS) {
		return (-API_ERR_BAD_HANDLE);
	}
	parent = 0;
	if (entity_get_data(id, PROC_REC_PARENT_ID, &parent) != 0 ||
	    parent != current->entity) {
		return (-API_ERR_PERM);
	}
	return (process_record_set_notify(id, mode));
}

int
api_proc_upcall(u64 handler, int special)
{
	process_t	*current;

	current = process_current();
	if (!current) {
		return (-API_ERR_BAD_VALUE);
	}
	if (handler != 0 && !is_user_address((const void *)handler, 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	current->exit_upcall = handler;
	current->exit_upcall_special = special ? 1 : 0;
	return (0);
}
