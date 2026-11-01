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

$define %type process_t as process control block

$define %func api_session_setsid as function with args void
$define %func api_session_getsid as function with args void
$define %func api_session_init as procedure with args process_t *process
$define %func api_session_fork as function with args process_t *parent,
	process_t *child

*/

/* !SPACE!

$space %export api_session_setsid
$space %export api_session_getsid
$space %export api_session_init
$space %export api_session_fork

*/

#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/api/session.h>
#include <kernel/entity/entity.h>
#include <kernel/event/event.h>
#include <kernel/process.h>

int
api_session_setsid(void)
{
	process_t	*process;
	entity_id_t	old;
	int		error;

	process = process_current();
	if (process == NULL) {
		return (-API_ERR_NO_PROC);
	}
	event_lock();
	error = 0;
	old = 0;
	if (__atomic_load_n(&process->resources_closing, __ATOMIC_ACQUIRE)) {
		error = -API_ERR_NO_PROC;
	} else if (process->posix_session.is_leader ||
	    process->posix_session.pgid == process->pid) {
		error = -API_ERR_PERM;
	} else {
		old = __atomic_exchange_n(
		    &process->posix_session.controlling_con, 0,
		    __ATOMIC_ACQ_REL);
		process->posix_session.sid = process->pid;
		process->posix_session.pgid = process->pid;
		process->posix_session.is_leader = 1;
	}
	event_unlock();
	if (old != 0) {
		entity_release(old);
	}
	return (error != 0 ? error : (int)process->pid);
}

int
api_session_getsid(void)
{
	process_t	*process;
	int		sid;

	process = process_current();
	if (process == NULL) {
		return (-API_ERR_NO_PROC);
	}
	event_lock();
	sid = (int)process->posix_session.sid;
	event_unlock();
	return (sid);
}

void
api_session_init(process_t *process)
{
	memset(&process->posix_session, 0, sizeof(process->posix_session));
	process->posix_session.sid = process->pid;
	process->posix_session.pgid = process->pid;
	process->posix_session.is_leader = 1;
}

int
api_session_fork(process_t *parent, process_t *child)
{
	entity_id_t	controlling, old;
	int		error;

	if (parent == NULL || child == NULL) {
		return (-API_ERR_NO_PROC);
	}
	error = 0;
	old = 0;
	event_lock();
	if (__atomic_load_n(&parent->resources_closing, __ATOMIC_ACQUIRE) ||
	    __atomic_load_n(&child->resources_closing, __ATOMIC_ACQUIRE)) {
		error = -API_ERR_NO_PROC;
	}
	controlling = parent->posix_session.controlling_con;
	if (error == 0 && controlling != 0) {
		error = entity_retain_checked(controlling);
	}
	if (error == 0) {
		child->posix_session.sid = parent->posix_session.sid;
		child->posix_session.pgid = parent->posix_session.pgid;
		child->posix_session.is_leader = 0;
		old = __atomic_exchange_n(&child->posix_session.controlling_con,
		    controlling, __ATOMIC_ACQ_REL);
	}
	event_unlock();
	if (old != 0) {
		entity_release(old);
	}
	return (error);
}
