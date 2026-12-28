/* !DEFINES!

$define %type con_record_t as terminal input record length and EOF boundary
$define %type con_session_t as line discipline over two generic I/O streams
$define %type con_endpoint_t as an entity-owned console endpoint role
$define %type con_lookup as an entity catalog match and retained host id

$define %func con_data as function with args entity_id_t id
$define %func con_wake as procedure with args con_session_t *session, u32 events
$define %func con_stream_changed as function with args event_watch_t *watch, u32
	events
$define %func con_records_free as procedure with args con_record_t *record
$define %func con_session_release as procedure with args con_session_t *session
$define %func con_entity_release as procedure with args entity_id_t id
$define %func con_signal_group as procedure with args con_session_t *session,
	int signal
$define %func con_hangup as procedure with args con_session_t *session
$define %func con_destroy_exports as procedure with args con_session_t *session
$define %func con_set_compat_release as function with args entity_id_t id, void
	(*closed)(u32)
$define %func con_session_create as function with args struct process *owner,
	const struct api_con_size *window, entity_id_t ids[CON_ENDPOINT_COUNT]
$define %func con_session_publish as function with args entity_id_t host
$define %func con_session_discard as procedure with args entity_id_t host
$define %func con_endpoint as function with args entity_id_t id, u32 kind
$define %func con_endpoint_kind as function with args entity_id_t id
$define %func con_pty_number as function with args entity_id_t id
$define %func con_host_match as function with args entity_id_t id, void *data
$define %func con_find_host as function with args u32 number
$define %func con_session_metadata as function with args entity_id_t id, u32
	*sid, u32 *group
$define %func con_detach_process as procedure with args struct process *process
$define %func con_detach_session as function with args struct process *process,
	entity_id_t id
$define %func con_attach_process as function with args struct process *process,
	entity_id_t id, int delegated
$define %func con_commit_input as function with args con_session_t *session,
	const void *bytes, u32 count, u32 boundary, io_request_t *request
$define %func con_pending_locked as function with args con_session_t *session,
	io_request_t *request
$define %func con_pump_pending as procedure with args con_session_t *session
$define %func con_wait_input as function with args con_session_t *session,
	io_request_t *request, u32 needed
$define %func con_wait_output as function with args con_session_t *session,
	io_request_t *request, u32 needed
$define %func con_echo as procedure with args con_session_t *session, char c,
	const struct termios *term
$define %func con_erase_echo as procedure with args con_session_t *session,
	const struct termios *term
$define %func con_clear_input_locked as procedure with args con_session_t
	*session
$define %func con_flush as procedure with args con_session_t *session, u32
	queues
$define %func con_input_byte as function with args con_session_t *session, char
	c, const struct termios *term, io_request_t *request
$define %func con_host_write as function with args con_session_t *session,
	io_request_t *request
$define %func con_consume_records as procedure with args con_session_t *session,
	u32 count
$define %func con_client_read as function with args con_session_t *session,
	io_request_t *request
$define %func con_client_write as function with args con_session_t *session,
	io_request_t *request
$define %func con_state_locked as function with args con_session_t *session
$define %func con_set_foreground as function with args con_session_t *session,
	u32 group, u32 kind, io_request_t *request
$define %func con_factory_create as function with args io_request_t *request
$define %func con_control_size as function with args entity_id_t id, u64
	command, u32 *direction
$define %func con_control_access as function with args con_endpoint_t *endpoint,
	u64 command, io_request_t *request
$define %func con_native_control as function with args entity_id_t id, u64
	command, void *buffer, u64 length, io_request_t *request
$define %func con_poll as function with args entity_id_t id, event_watch_t
	*watch, struct api_io_info *info
$define %func con_opened as function with args entity_id_t id, u32 access
$define %func con_closed as procedure with args entity_id_t id, u32 access
$define %func con_log_read as function with args io_request_t *request
$define %func con_log_poll_hook as procedure with args void *arg
$define %func con_submit as function with args entity_id_t id, io_request_t
	*request
$define %func con_control_complete as procedure with args entity_id_t id,
	io_request_t *request, int committed
$define %func con_identify as procedure with args driver_t *driver, device_t
	parent
$define %func con_publish_interface as function with args const char *path, u32
	kind, u32 flags, entity_id_t *published
$define %func con_attach as function with args device_t device

*/

/* !SPACE!

$space %internal con_data
$space %internal con_wake
$space %internal con_stream_changed
$space %internal con_records_free
$space %internal con_session_release
$space %internal con_entity_release
$space %internal con_signal_group
$space %internal con_hangup
$space %internal con_destroy_exports
$space %export con_set_compat_release
$space %export con_session_create
$space %export con_session_publish
$space %export con_session_discard
$space %export con_endpoint
$space %export con_endpoint_kind
$space %export con_pty_number
$space %internal con_host_match
$space %export con_find_host
$space %export con_session_metadata
$space %export con_detach_process
$space %export con_detach_session
$space %export con_attach_process
$space %internal con_commit_input
$space %internal con_pending_locked
$space %internal con_pump_pending
$space %internal con_wait_input
$space %internal con_wait_output
$space %internal con_echo
$space %internal con_erase_echo
$space %internal con_clear_input_locked
$space %internal con_flush
$space %internal con_input_byte
$space %internal con_host_write
$space %internal con_consume_records
$space %internal con_client_read
$space %internal con_client_write
$space %internal con_state_locked
$space %internal con_set_foreground
$space %internal con_factory_create
$space %internal con_control_size
$space %internal con_control_access
$space %export con_native_control
$space %internal con_poll
$space %internal con_opened
$space %internal con_closed
$space %internal con_log_read
$space %internal con_log_poll_hook
$space %internal con_submit
$space %internal con_control_complete
$space %internal con_identify
$space %internal con_publish_interface
$space %internal con_attach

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

#include <kernel/console/con.h>
#include <kernel/console/termios.h>
#include <kernel/api/errno.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/drivers/timer.h>
#include <kernel/drivers/uart/uart.h>
#include <kernel/event/event.h>
#include <kernel/io/stream.h>
#include <kernel/process.h>
#include <kernel/signal.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>

#define CON_BUFFER_SIZE 4096U
#define CON_ENDPOINT_FACTORY 4U
#define CON_ENDPOINT_LOG 5U

static event_source_t con_log_source;
static u64 con_log_cursor;

typedef struct con_record {
	struct con_record *next;
	u32 bytes, boundary;
} con_record_t;

typedef struct con_session {
	event_source_t source;
	event_watch_t input_watch, output_watch;
	io_stream_t input, output;
	mtx_t input_serial, output_serial, read_serial;
	spin_t lock;
	struct termios term;
	struct api_con_size window;
	entity_id_t ids[CON_ENDPOINT_COUNT];
	entity_id_t identity;
	con_record_t *first, *last;
	char *line;
	void (*compat_closed)(u32);
	u32 refs, host_open, input_open, output_open;
	u32 session, foreground, hungup, closing, destroyed;
	u32 slave_locked;
	u32 queued, record_count, line_length, output_column;
	u32 line_ready, line_boundary;
	int quoted, stopped;
} con_session_t;

typedef struct con_endpoint {
	con_session_t *session;
	u32 kind;
} con_endpoint_t;

static con_endpoint_t *
con_data(entity_id_t id)
{
	u64 value;

	if (entity_arch(id) != ENTITY_ARCH_CON ||
		entity_get_data(id, ENTITY_IO_PTR_BACKING, &value) != 0) {
		return (NULL);
	}
	return ((con_endpoint_t *)value);
}

static void
con_wake(con_session_t *session, u32 events)
{
	event_source_notify(&session->source, events);
	proc_wakeup(session);
}

static int
con_stream_changed(event_watch_t *watch, u32 events)
{
	con_session_t *session;

	session = watch->owner;
	con_wake(session, events | EVENT_ALWAYS);
	return (1);
}

static void
con_records_free(con_record_t *record)
{
	con_record_t *next;

	while (record != NULL) {
		next = record->next;
		kmem_free(record);
		record = next;
	}
}

static void
con_session_release(con_session_t *session)
{
	if (__atomic_sub_fetch(&session->refs, 1, __ATOMIC_ACQ_REL) != 0) {
		return;
	}
	event_lock();
	event_watch_detach(&session->input_watch);
	event_watch_detach(&session->output_watch);
	event_unlock();
	event_source_destroy(&session->source);
	io_stream_destroy(&session->input);
	io_stream_destroy(&session->output);
	con_records_free(session->first);
	kmem_free(session->line);
	kmem_free(session);
}

static void
con_entity_release(entity_id_t id)
{
	con_endpoint_t *endpoint;
	con_session_t *session;

	endpoint = con_data(id);
	if (endpoint == NULL) {
		return;
	}
	session = endpoint->session;
	(void)entity_set_data(id, ENTITY_IO_PTR_BACKING, 0);
	kmem_free(endpoint);
	if (session != NULL) {
		con_session_release(session);
	}
}

static void
con_signal_group(con_session_t *session, int signal)
{
	process_t *process;
	u32 group, sid, pid;
	int index, matched;

	spin_lock(&session->lock);
	group = session->foreground;
	sid = session->session;
	spin_unlock(&session->lock);
	if (group == 0) {
		return;
	}
	for (index = 0; index < MAX_PROCESSES; index++) {
		pid = process_table[index].pid;
		if (pid == 0) {
			continue;
		}
		process = process_ref(pid);
		if (process == NULL) {
			continue;
		}
		event_lock();
		matched = !process->reapable &&
			  !__atomic_load_n(&process->resources_closing,
				  __ATOMIC_ACQUIRE) &&
			  process->posix_session.pgid == group &&
			  process->posix_session.sid == sid;
		event_unlock();
		if (matched) {
			(void)process_send_signal(pid, signal);
		}
		process_unref(process);
	}
}

static void
con_hangup(con_session_t *session)
{
	u32 first;

	event_lock();
	spin_lock(&session->lock);
	first = !session->hungup;
	session->hungup = 1;
	session->stopped = 0;
	spin_unlock(&session->lock);
	io_stream_shutdown(&session->input, ENTITY_ACCESS_WRITE);
	io_stream_shutdown(&session->output, ENTITY_ACCESS_READ);
	con_wake(session, EVENT_ALL);
	event_unlock();
	if (first) {
		con_signal_group(session, SIGHUP);
		con_signal_group(session, SIGCONT);
	}
}

static void
con_destroy_exports(con_session_t *session)
{
	entity_id_t ids[CON_ENDPOINT_COUNT];
	void (*closed)(u32);
	u32 index;

	spin_lock(&session->lock);
	if (session->destroyed) {
		spin_unlock(&session->lock);
		return;
	}
	session->destroyed = 1;
	memcpy(ids, session->ids, sizeof(ids));
	closed = session->compat_closed;
	session->compat_closed = NULL;
	spin_unlock(&session->lock);
	con_hangup(session);
	if (closed != NULL) {
		closed(entity_id_index(session->identity));
	}
	for (index = 0; index < CON_ENDPOINT_COUNT; index++) {
		if (ids[index] != 0) {
			(void)entity_destroy(ids[index]);
		}
	}
}

int
con_set_compat_release(entity_id_t id, void (*closed)(u32))
{
	con_endpoint_t *endpoint;
	int error;

	endpoint = con_data(id);
	if (endpoint == NULL || endpoint->session == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	spin_lock(&endpoint->session->lock);
	error = endpoint->session->destroyed || endpoint->session->closing ||
				endpoint->session->hungup
			? -API_ERR_PIPE_CLOSED
			: 0;
	if (error == 0 && endpoint->session->compat_closed != NULL &&
		endpoint->session->compat_closed != closed) {
		error = -API_ERR_BUSY;
	}
	if (error == 0) {
		endpoint->session->compat_closed = closed;
	}
	spin_unlock(&endpoint->session->lock);
	return (error);
}

int
con_session_create(struct process *owner, const struct api_con_size *window,
	entity_id_t ids[CON_ENDPOINT_COUNT])
{
	con_session_t *session;
	con_endpoint_t *endpoint;
	entity_id_t id;
	u32 index;
	int error;

	session = kmem_calloc(1, sizeof(*session));
	if (session == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	session->refs = 1;
	session->line = kmem_alloc(CON_BUFFER_SIZE);
	if (session->line == NULL) {
		kmem_free(session);
		return (-API_ERR_NO_MEMORY);
	}
	event_source_init(&session->source);
	spin_init(&session->lock, "con_state", LO_BIO);
	mtx_init(&session->input_serial, "con_input", LO_PROC);
	mtx_init(&session->output_serial, "con_output", LO_PROC);
	mtx_init(&session->read_serial, "con_read", LO_PROC + 1);
	con_termios_default(&session->term);
	session->window = *window;
	if (session->window.rows == 0) {
		session->window.rows = 24;
	}
	if (session->window.cols == 0) {
		session->window.cols = 80;
	}
	error = io_stream_init(&session->input, CON_BUFFER_SIZE);
	if (error != 0) {
		kmem_free(session->line);
		kmem_free(session);
		return (error);
	}
	error = io_stream_init(&session->output, CON_BUFFER_SIZE);
	if (error != 0) {
		io_stream_destroy(&session->input);
		kmem_free(session->line);
		kmem_free(session);
		return (error);
	}
	event_watch_init(&session->input_watch, session, con_stream_changed,
		EVENT_ALL, 0);
	event_watch_init(&session->output_watch, session, con_stream_changed,
		EVENT_ALL, 0);
	event_lock();
	error = event_watch_attach(&session->input_watch,
		&session->input.source);
	if (error == 0) {
		error = event_watch_attach(&session->output_watch,
			&session->output.source);
	}
	event_unlock();
	memset(ids, 0, sizeof(entity_id_t) * CON_ENDPOINT_COUNT);
	for (index = 0; error == 0 && index < CON_ENDPOINT_COUNT; index++) {
		endpoint = kmem_calloc(1, sizeof(*endpoint));
		if (endpoint == NULL) {
			error = -API_ERR_NO_MEMORY;
			break;
		}
		id = entity_create(ENTITY_ARCH_CON, 0,
			owner != NULL ? owner->pid : 0,
			owner != NULL ? owner->uid : 0,
			owner != NULL ? owner->gid : 0,
			owner != NULL ? owner->euid : 0,
			owner != NULL ? owner->egid : 0,
			owner != NULL ? owner->kusr_auth : 0);
		if (id == 0) {
			kmem_free(endpoint);
			error = -API_ERR_NO_MEMORY;
			break;
		}
		endpoint->session = session;
		endpoint->kind = index;
		__atomic_add_fetch(&session->refs, 1, __ATOMIC_RELAXED);
		session->ids[index] = ids[index] = id;
		(void)entity_set_data(id, ENTITY_IO_PTR_BACKING, (u64)endpoint);
	}
	if (error != 0) {
		for (index = 0; index < CON_ENDPOINT_COUNT; index++) {
			if (ids[index] != 0) {
				(void)entity_destroy(ids[index]);
			}
		}
		con_session_release(session);
		return (error);
	}
	session->identity = ids[CON_ENDPOINT_HOST];
	con_session_release(session);
	return (0);
}

int
con_session_publish(entity_id_t host)
{
	char path[96];
	static const char *names[CON_ENDPOINT_COUNT] = {"Host", "Input",
		"Output", "Control"};
	con_endpoint_t *endpoint;
	con_session_t *session;
	u32 index;
	int error;

	endpoint = con_data(host);
	if (endpoint == NULL || endpoint->kind != CON_ENDPOINT_HOST) {
		return (-API_ERR_BAD_HANDLE);
	}
	session = endpoint->session;
	spin_lock(&session->lock);
	error = session->destroyed || session->closing || session->hungup
			? -API_ERR_PIPE_CLOSED
			: 0;
	for (index = 0; error == 0 && index < CON_ENDPOINT_COUNT; index++) {
		snprintf(path, sizeof(path), "/Entity/Interface/Con/%llx/%s",
			(unsigned long long)session->identity, names[index]);
		error = entity_ns_bind(path, session->ids[index]);
	}
	spin_unlock(&session->lock);
	return (error);
}

void
con_session_discard(entity_id_t host)
{
	con_endpoint_t *endpoint;
	con_session_t *session;

	endpoint = con_data(host);
	if (endpoint != NULL && endpoint->session != NULL) {
		session = endpoint->session;
		__atomic_add_fetch(&session->refs, 1, __ATOMIC_RELAXED);
		con_destroy_exports(session);
		con_session_release(session);
	}
}

entity_id_t
con_endpoint(entity_id_t id, u32 kind)
{
	con_endpoint_t *endpoint;
	entity_id_t selected;

	endpoint = con_data(id);
	if (endpoint == NULL || endpoint->session == NULL ||
		kind >= CON_ENDPOINT_COUNT) {
		return (0);
	}
	selected = endpoint->session->ids[kind];
	if (entity_retain_checked(selected) != 0) {
		return (0);
	}
	return (selected);
}

int
con_endpoint_kind(entity_id_t id)
{
	con_endpoint_t *endpoint;

	endpoint = con_data(id);
	return (endpoint != NULL ? (int)endpoint->kind : -1);
}

u32
con_pty_number(entity_id_t id)
{
	con_endpoint_t *endpoint;

	endpoint = con_data(id);
	return (endpoint != NULL && endpoint->session != NULL
			? entity_id_index(endpoint->session->identity)
			: 0);
}

struct con_lookup {
	entity_id_t host;
	u32 number;
};

static int
con_host_match(entity_id_t id, void *data)
{
	struct con_lookup *lookup;
	con_endpoint_t *endpoint;
	int match;

	lookup = data;
	if (entity_retain_checked(id) != 0) {
		return (0);
	}
	endpoint = con_data(id);
	match = endpoint != NULL && endpoint->kind == CON_ENDPOINT_HOST &&
		entity_id_index(id) == lookup->number;
	if (match) {
		spin_lock(&endpoint->session->lock);
		match = !endpoint->session->hungup &&
			endpoint->session->host_open != 0;
		spin_unlock(&endpoint->session->lock);
	}
	if (match) {
		lookup->host = id;
		return (1);
	}
	entity_release(id);
	return (0);
}

entity_id_t
con_find_host(u32 number)
{
	struct con_lookup lookup;

	memset(&lookup, 0, sizeof(lookup));
	lookup.number = number;
	(void)entity_foreach(ENTITY_ARCH_CON, 0, con_host_match, &lookup);
	return (lookup.host);
}

int
con_session_metadata(entity_id_t id, u32 *sid, u32 *group)
{
	con_endpoint_t *endpoint;
	con_session_t *session;

	endpoint = con_data(id);
	if (endpoint == NULL || endpoint->session == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	session = endpoint->session;
	spin_lock(&session->lock);
	if (sid != NULL) {
		*sid = session->session;
	}
	if (group != NULL) {
		*group = session->foreground;
	}
	spin_unlock(&session->lock);
	return (0);
}

void
con_detach_process(struct process *process)
{
	entity_id_t old;

	if (process == NULL) {
		return;
	}
	event_lock();
	old = __atomic_exchange_n(&process->posix_session.controlling_con, 0,
		__ATOMIC_ACQ_REL);
	event_unlock();
	if (old != 0) {
		entity_release(old);
	}
}

int
con_detach_session(struct process *process, entity_id_t id)
{
	con_endpoint_t *endpoint;
	entity_id_t old, expected;
	int detached;

	endpoint = con_data(id);
	if (process == NULL || endpoint == NULL || endpoint->session == NULL) {
		return (-API_ERR_NOT_TERM);
	}
	expected = endpoint->session->ids[CON_ENDPOINT_INPUT];
	event_lock();
	old = expected;
	detached = __atomic_compare_exchange_n(
		&process->posix_session.controlling_con, &old, 0, 0,
		__ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
	event_unlock();
	if (detached) {
		entity_release(expected);
	}
	return (detached ? 0 : -API_ERR_NOT_TERM);
}

int
con_attach_process(struct process *process, entity_id_t id, int delegated)
{
	con_endpoint_t *endpoint;
	con_session_t *session;
	entity_id_t input, old;
	u32 sid;
	int error;

	endpoint = con_data(id);
	if (endpoint == NULL || endpoint->session == NULL || process == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	session = endpoint->session;
	input = con_endpoint(id, CON_ENDPOINT_INPUT);
	if (input == 0) {
		return (-API_ERR_BAD_HANDLE);
	}
	old = 0;
	event_lock();
	spin_lock(&session->lock);
	error = 0;
	sid = session->session;
	if (process->pid == 0 || process->reapable ||
		__atomic_load_n(&process->resources_closing,
			__ATOMIC_ACQUIRE)) {
		error = -API_ERR_NO_PROC;
	} else if (session->hungup || session->closing || session->destroyed) {
		error = -API_ERR_PIPE_CLOSED;
	} else if (!delegated &&
		   (sid != 0 && sid != process->posix_session.sid)) {
		error = -API_ERR_PERM;
	} else if (!delegated && process->posix_session.controlling_con != 0 &&
		   process->posix_session.controlling_con != input) {
		error = -API_ERR_PERM;
	}
	if (error == 0) {
		if (delegated && sid == 0) {
			process->posix_session.sid = process->pid;
			process->posix_session.pgid = process->pid;
			process->posix_session.is_leader = 1;
		} else if (delegated && sid != process->posix_session.sid) {
			process->posix_session.sid = sid;
			process->posix_session.pgid = process->pid;
			process->posix_session.is_leader = sid == process->pid;
		}
		session->session = process->posix_session.sid;
		if (session->foreground == 0) {
			session->foreground = process->posix_session.pgid;
		}
		old = __atomic_exchange_n(
			&process->posix_session.controlling_con, input,
			__ATOMIC_ACQ_REL);
	}
	spin_unlock(&session->lock);
	event_unlock();
	if (error != 0) {
		entity_release(input);
		return (error);
	}
	if (old != 0) {
		entity_release(old);
	}
	con_wake(session, EVENT_ALL);
	return (0);
}

static int
con_commit_input(con_session_t *session, const void *bytes, u32 count,
	u32 boundary, io_request_t *request)
{
	con_record_t *record;
	u32 flags;
	int result;

	spin_lock(&session->lock);
	result = session->hungup ? -API_ERR_PIPE_CLOSED : 0;
	if (result == 0 && session->record_count >= CON_BUFFER_SIZE) {
		result = -API_ERR_RETRY;
	}
	spin_unlock(&session->lock);
	if (result != 0) {
		return (result);
	}
	record = kmem_calloc(1, sizeof(*record));
	if (record == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	flags = request->flags;
	request->flags |= IO_F_NONBLOCK | IO_F_ATOMIC;
	result = io_stream_write(&session->input, bytes, count, request);
	request->flags = flags;
	if (result < 0) {
		kmem_free(record);
		return (result);
	}
	record->bytes = count;
	record->boundary = boundary;
	spin_lock(&session->lock);
	if (!boundary && count != 0 && session->last != NULL &&
		!session->last->boundary) {
		session->last->bytes += count;
		session->queued += count;
		spin_unlock(&session->lock);
		kmem_free(record);
	} else {
		if (session->last != NULL) {
			session->last->next = record;
		} else {
			session->first = record;
		}
		session->last = record;
		session->record_count++;
		session->queued += count;
		spin_unlock(&session->lock);
	}
	con_wake(session, EVENT_READ);
	return (0);
}

static int
con_pending_locked(con_session_t *session, io_request_t *request)
{
	int error;

	if (!session->line_ready) {
		return (0);
	}
	error = con_commit_input(session, session->line, session->line_length,
		session->line_boundary, request);
	if (error == 0) {
		session->line_length = session->line_ready = 0;
		session->line_boundary = session->quoted = 0;
	}
	return (error);
}

static void
con_pump_pending(con_session_t *session)
{
	io_request_t request;

	(void)io_request_init(&request, IO_OP_WRITE, NULL, 0, IO_F_NONBLOCK,
		-1);
	mtx_lock(&session->input_serial);
	(void)con_pending_locked(session, &request);
	mtx_unlock(&session->input_serial);
}

static int
con_wait_input(con_session_t *session, io_request_t *request, u32 needed)
{
	u32 mask;
	int error, hungup, ready;

	for (;;) {
		event_lock();
		mask = io_stream_poll(&session->input, NULL);
		spin_lock(&session->lock);
		hungup = session->hungup;
		ready = session->record_count < CON_BUFFER_SIZE;
		spin_unlock(&session->lock);
		if (hungup || (mask & EVENT_ERR)) {
			event_unlock();
			return (-API_ERR_PIPE_CLOSED);
		}
		if (ready && io_stream_space(&session->input) >= needed) {
			event_unlock();
			return (io_request_check(request));
		}
		error = io_request_sleep(request, session, NULL);
		if (error != 0) {
			return (error);
		}
	}
}

static int
con_wait_output(con_session_t *session, io_request_t *request, u32 needed)
{
	u32 mask;
	int error, hungup, stopped;

	for (;;) {
		event_lock();
		mask = io_stream_poll(&session->output, NULL);
		spin_lock(&session->lock);
		hungup = session->hungup;
		stopped = session->stopped;
		spin_unlock(&session->lock);
		if (hungup || (mask & EVENT_ERR)) {
			event_unlock();
			return (-API_ERR_PIPE_CLOSED);
		}
		if (!stopped && io_stream_space(&session->output) >= needed) {
			event_unlock();
			return (io_request_check(request));
		}
		error = io_request_sleep(request, session, NULL);
		if (error != 0) {
			return (error);
		}
	}
}

static void
con_echo(con_session_t *session, char c, const struct termios *term)
{
	io_request_t request;
	u32 length;
	char bytes[3];

	if (!(term->c_lflag & ECHO) &&
		!(c == '\n' && (term->c_lflag & ECHONL))) {
		return;
	}
	bytes[0] = c;
	length = 1;
	if (c == '\n' && (term->c_oflag & OPOST) && (term->c_oflag & ONLCR)) {
		bytes[0] = '\r';
		bytes[1] = '\n';
		length = 2;
	} else if ((term->c_lflag & ECHOCTL) && c != '\t' && (u8)c < 32) {
		bytes[0] = '^';
		bytes[1] = c + '@';
		length = 2;
	}
	(void)io_request_init(&request, IO_OP_WRITE, bytes, length,
		IO_F_NONBLOCK | IO_F_ATOMIC, -1);
	/* Echo must not stop input control characters behind a full output. */
	(void)io_stream_write(&session->output, bytes, length, &request);
}

static void
con_erase_echo(con_session_t *session, const struct termios *term)
{
	io_request_t request;
	char bytes[3];

	if (!(term->c_lflag & ECHO)) {
		return;
	}
	if (term->c_lflag & ECHOE) {
		bytes[0] = bytes[2] = '\b';
		bytes[1] = ' ';
		(void)io_request_init(&request, IO_OP_WRITE, bytes,
			sizeof(bytes), IO_F_NONBLOCK | IO_F_ATOMIC, -1);
		(void)io_stream_write(&session->output, bytes, sizeof(bytes),
			&request);
	} else {
		con_echo(session, term->c_cc[VERASE], term);
	}
}

static void
con_clear_input_locked(con_session_t *session)
{
	con_record_t *records;

	mtx_lock(&session->read_serial);
	spin_lock(&session->lock);
	records = session->first;
	session->first = session->last = NULL;
	session->record_count = session->queued = 0;
	spin_unlock(&session->lock);
	io_stream_flush(&session->input);
	session->line_length = session->line_ready = 0;
	session->line_boundary = session->quoted = 0;
	mtx_unlock(&session->read_serial);
	con_records_free(records);
	con_wake(session, EVENT_READ | EVENT_WRITE);
}

static void
con_flush(con_session_t *session, u32 queues)
{
	if (queues & CON_FLUSH_INPUT) {
		mtx_lock(&session->input_serial);
		con_clear_input_locked(session);
		mtx_unlock(&session->input_serial);
	}
	if (queues & CON_FLUSH_OUTPUT) {
		spin_lock(&session->lock);
		session->output_column = 0;
		spin_unlock(&session->lock);
		io_stream_flush(&session->output);
		con_wake(session, EVENT_ALL);
	}
}

static int
con_input_byte(con_session_t *session, char c, const struct termios *term,
	io_request_t *request)
{
	u32 erase, old_length;
	int signal, result, quoted;

	quoted = session->quoted;
	session->quoted = 0;
	if (term->c_iflag & ISTRIP) {
		c &= 0x7f;
	}
	if (c == '\r') {
		if (term->c_iflag & IGNCR) {
			return (0);
		}
		if (term->c_iflag & ICRNL) {
			c = '\n';
		}
	} else if (c == '\n' && (term->c_iflag & INLCR)) {
		c = '\r';
	}
	if (!quoted && (term->c_iflag & IXON)) {
		if (term->c_cc[VSTOP] != 0 && c == term->c_cc[VSTOP]) {
			spin_lock(&session->lock);
			session->stopped = 1;
			spin_unlock(&session->lock);
			con_wake(session, EVENT_WRITE);
			return (0);
		}
		if (term->c_cc[VSTART] != 0 && c == term->c_cc[VSTART]) {
			spin_lock(&session->lock);
			session->stopped = 0;
			spin_unlock(&session->lock);
			con_wake(session, EVENT_WRITE);
			return (0);
		}
		if (term->c_iflag & IXANY) {
			spin_lock(&session->lock);
			session->stopped = 0;
			spin_unlock(&session->lock);
			con_wake(session, EVENT_WRITE);
		}
	}
	if (!quoted && (term->c_lflag & IEXTEN) && term->c_cc[VLNEXT] != 0 &&
		c == term->c_cc[VLNEXT]) {
		session->quoted = 1;
		return (0);
	}
	signal = 0;
	if (!quoted && (term->c_lflag & ISIG)) {
		if (term->c_cc[VINTR] != 0 && c == term->c_cc[VINTR]) {
			signal = SIGINT;
		} else if (term->c_cc[VQUIT] != 0 && c == term->c_cc[VQUIT]) {
			signal = SIGQUIT;
		} else if (term->c_cc[VSUSP] != 0 && c == term->c_cc[VSUSP]) {
			signal = SIGTSTP;
		}
	}
	if (signal != 0) {
		if (!(term->c_lflag & NOFLSH)) {
			con_clear_input_locked(session);
			io_stream_flush(&session->output);
		}
		con_echo(session, c, term);
		con_echo(session, '\n', term);
		con_signal_group(session, signal);
		return (0);
	}
	result = con_pending_locked(session, request);
	if (result != 0) {
		session->quoted = quoted;
		return (result);
	}
	if (!(term->c_lflag & ICANON)) {
		result = con_commit_input(session, &c, 1, 0, request);
		if (result == 0) {
			con_echo(session, c, term);
		}
		return (result);
	}
	if (!quoted && term->c_cc[VERASE] != 0 && c == term->c_cc[VERASE]) {
		if (session->line_length != 0) {
			erase = session->line_length - 1;
			if (term->c_iflag & IUTF8) {
				while (erase != 0 && ((u8)session->line[erase] &
							     0xc0) == 0x80) {
					erase--;
				}
			}
			session->line_length = erase;
			con_erase_echo(session, term);
		}
		return (0);
	}
	if (!quoted && term->c_cc[VKILL] != 0 && c == term->c_cc[VKILL]) {
		while (session->line_length != 0) {
			session->line_length--;
			con_erase_echo(session, term);
		}
		if (term->c_lflag & ECHOK) {
			con_echo(session, '\n', term);
		}
		return (0);
	}
	if (!quoted && (term->c_lflag & IEXTEN) && term->c_cc[VWERASE] != 0 &&
		c == term->c_cc[VWERASE]) {
		while (session->line_length != 0 &&
			(session->line[session->line_length - 1] == ' ' ||
				session->line[session->line_length - 1] ==
					'\t')) {
			session->line_length--;
			con_erase_echo(session, term);
		}
		while (session->line_length != 0 &&
			session->line[session->line_length - 1] != ' ' &&
			session->line[session->line_length - 1] != '\t') {
			session->line_length--;
			con_erase_echo(session, term);
		}
		return (0);
	}
	if (!quoted && term->c_cc[VEOF] != 0 && c == term->c_cc[VEOF]) {
		session->line_ready = 1;
		session->line_boundary = 1;
		result = con_pending_locked(session, request);
		con_wake(session, EVENT_READ);
		return (result == -API_ERR_RETRY ? 0 : result);
	}
	if (!quoted &&
		(c == '\n' ||
			(term->c_cc[VEOL] != 0 && c == term->c_cc[VEOL]) ||
			(term->c_cc[VEOL2] != 0 && c == term->c_cc[VEOL2]))) {
		old_length = session->line_length;
		session->line[session->line_length++] = c;
		session->line_ready = session->line_boundary = 1;
		result = con_pending_locked(session, request);
		if (result == 0 || result == -API_ERR_RETRY) {
			con_echo(session, c, term);
			con_wake(session, EVENT_READ);
			return (0);
		}
		session->line_length = old_length;
		session->line_ready = session->line_boundary = 0;
		return (result);
	}
	if (session->line_length >= CON_BUFFER_SIZE - 1) {
		return (-API_ERR_TOO_BIG);
	}
	session->line[session->line_length++] = c;
	con_echo(session, c, term);
	return (0);
}

static s64
con_host_write(con_session_t *session, io_request_t *request)
{
	struct termios term;
	const char *bytes;
	u32 done, chunk, needed;
	int error, raw;

	bytes = request->buffer;
	done = 0;
	error = 0;
	while (done < request->count) {
		error = io_request_check(request);
		if (error != 0) {
			break;
		}
		mtx_lock(&session->input_serial);
		spin_lock(&session->lock);
		term = session->term;
		spin_unlock(&session->lock);
		needed = 1;
		if (!(term.c_cflag & CREAD)) {
			done = (u32)request->count;
		} else {
			raw = term.c_iflag == 0 &&
			      !(term.c_lflag &
				      (ICANON | ISIG | IEXTEN | ECHO));
			if (raw) {
				error = con_pending_locked(session, request);
				needed = session->line_ready
						 ? session->line_length : 1;
				if (error == 0) {
					chunk = (u32)request->count - done;
					if (chunk > CON_BUFFER_SIZE) {
						chunk = CON_BUFFER_SIZE;
					}
					needed = chunk;
					error = con_commit_input(session,
						bytes + done, chunk, 0, request);
					if (error == 0) {
						done += chunk;
					}
				}
			} else {
				error = con_input_byte(session, bytes[done], &term,
					request);
				needed = session->line_ready
						 ? session->line_length : 1;
				if (error == 0) {
					done++;
				}
			}
		}
		mtx_unlock(&session->input_serial);
		if (error == -API_ERR_RETRY &&
			!(request->flags & IO_F_NONBLOCK)) {
			/* Formatter state is released before waiting. */
			error = con_wait_input(session, request, needed);
			if (error == 0) {
				continue;
			}
		}
		if (error != 0) {
			break;
		}
	}
	return (done != 0 ? (s64)done : error);
}

static void
con_consume_records(con_session_t *session, u32 count)
{
	con_record_t *record, *released;
	u32 part;

	released = NULL;
	spin_lock(&session->lock);
	while (count != 0 && session->first != NULL) {
		record = session->first;
		part = record->bytes < count ? record->bytes : count;
		record->bytes -= part;
		session->queued -= part;
		count -= part;
		if (record->bytes != 0) {
			break;
		}
		session->first = record->next;
		session->record_count--;
		record->next = released;
		released = record;
		if (session->first == NULL) {
			session->last = NULL;
		}
	}
	spin_unlock(&session->lock);
	con_records_free(released);
	con_wake(session, EVENT_READ | EVENT_WRITE);
}

static s64
con_client_read(con_session_t *session, io_request_t *request)
{
	struct termios term;
	con_record_t *record;
	u64 original_deadline, terminal_deadline, now, interval;
	u32 minimum, available, previous, bytes, flags, mask;
	int error, canonical, ready, timed, eof;

	original_deadline = request->deadline;
	terminal_deadline = 0;
	previous = 0;
	for (;;) {
		con_pump_pending(session);
		event_lock();
		mask = io_stream_poll(&session->input, NULL);
		spin_lock(&session->lock);
		eof = session->hungup || (mask & EVENT_READ_HUP);
		term = session->term;
		available = session->queued;
		canonical = (term.c_lflag & ICANON) != 0;
		minimum = term.c_cc[VMIN];
		if (minimum > request->count) {
			minimum = (u32)request->count;
		}
		ready = session->first != NULL &&
			(eof || canonical || session->first->bytes == 0 ||
				(request->flags & IO_F_NONBLOCK) ||
				available >= minimum);
		if (!canonical && term.c_cc[VTIME] != 0 &&
			(minimum == 0 || available != 0)) {
			now = timer_get_ticks();
			interval =
				((u64)term.c_cc[VTIME] * timer_get_frequency() +
					9) /
				10;
			if (interval == 0) {
				interval = 1;
			}
			if (terminal_deadline == 0 || available > previous) {
				terminal_deadline = now + interval;
				if (terminal_deadline < now) {
					terminal_deadline = ~0ULL;
				}
			}
			if (original_deadline == 0 ||
				terminal_deadline < original_deadline) {
				request->deadline = terminal_deadline;
			}
		}
		previous = available;
		timed = terminal_deadline != 0 &&
			timer_get_ticks() >= terminal_deadline;
		if (ready || (timed && available != 0)) {
			spin_unlock(&session->lock);
			event_unlock();
			mtx_lock(&session->read_serial);
			spin_lock(&session->lock);
			record = session->first;
			if (record == NULL) {
				spin_unlock(&session->lock);
				mtx_unlock(&session->read_serial);
				continue;
			}
			if (record->bytes == 0) {
				session->first = record->next;
				session->record_count--;
				if (session->first == NULL) {
					session->last = NULL;
				}
				spin_unlock(&session->lock);
				mtx_unlock(&session->read_serial);
				kmem_free(record);
				con_pump_pending(session);
				con_wake(session, EVENT_READ | EVENT_WRITE);
				request->deadline = original_deadline;
				return (0);
			}
			bytes = canonical ? record->bytes : session->queued;
			if (bytes > request->count) {
				bytes = (u32)request->count;
			}
			if (!canonical) {
				bytes = 0;
				for (; record != NULL; record = record->next) {
					if (record->bytes == 0) {
						break;
					}
					if (record->bytes >=
						request->count - bytes) {
						bytes = (u32)request->count;
						break;
					}
					bytes += record->bytes;
				}
			}
			spin_unlock(&session->lock);
			/* VTIME has selected the available partial result. */
			request->deadline = original_deadline;
			flags = request->flags;
			request->flags |= IO_F_NONBLOCK;
			error = io_stream_read(&session->input, request->buffer,
				bytes, request);
			request->flags = flags;
			if (error > 0) {
				con_consume_records(session, (u32)error);
			}
			mtx_unlock(&session->read_serial);
			con_pump_pending(session);
			request->deadline = original_deadline;
			return (error);
		}
		if (eof ||
			(!canonical && minimum == 0 && term.c_cc[VTIME] == 0) ||
			timed) {
			spin_unlock(&session->lock);
			event_unlock();
			request->deadline = original_deadline;
			return (0);
		}
		spin_unlock(&session->lock);
		error = io_request_sleep(request, session, NULL);
		if (error != 0 && error != -API_ERR_TIMED_OUT) {
			request->deadline = original_deadline;
			return (error);
		}
		if (error == -API_ERR_TIMED_OUT &&
			(terminal_deadline == 0 ||
				timer_get_ticks() < terminal_deadline)) {
			request->deadline = original_deadline;
			return (error);
		}
	}
}

static s64
con_client_write(con_session_t *session, io_request_t *request)
{
	struct termios term;
	const char *bytes;
	u32 done, length, flags, column, span;
	int error, stopped;
	char output[2], c;

	bytes = request->buffer;
	done = 0;
	error = 0;
	while (done < request->count) {
		error = io_request_check(request);
		if (error != 0) {
			break;
		}
		mtx_lock(&session->output_serial);
		spin_lock(&session->lock);
		stopped = session->stopped;
		error = session->hungup ? -API_ERR_PIPE_CLOSED : 0;
		term = session->term;
		column = session->output_column;
		spin_unlock(&session->lock);
		if (error != 0 || stopped) {
			mtx_unlock(&session->output_serial);
			if (error != 0) {
				break;
			}
			error = con_wait_output(session, request, 1);
			if (error != 0) {
				break;
			}
			continue;
		}
		span = 0;
		while (span < request->count - done && span < CON_BUFFER_SIZE) {
			c = bytes[done + span];
			if ((term.c_oflag & OPOST) &&
				(c == '\r' || c == '\n' || c == '\b' ||
					c == '\t')) {
				break;
			}
			span++;
		}
		flags = request->flags;
		request->flags |= IO_F_NONBLOCK;
		length = span;
		if (span != 0) {
			error = io_stream_write(&session->output, bytes + done,
				span, request);
			if (error > 0) {
				column += (u32)error;
				done += (u32)error;
				length = 1;
			}
		} else {
			c = bytes[done];
			length = 1;
			output[0] = c;
			if (c == '\r' && (term.c_oflag & ONOCR) &&
				column == 0) {
				done++;
				error = 0;
			} else {
				if (c == '\r' && (term.c_oflag & OCRNL)) {
					c = '\n';
				}
				if (c == '\n' && (term.c_oflag & ONLCR)) {
					output[0] = '\r';
					output[1] = '\n';
					length = 2;
				} else {
					output[0] = c;
				}
				request->flags |= IO_F_ATOMIC;
				error = io_stream_write(&session->output,
					output, length, request);
				if (error > 0) {
					if (c == '\r' ||
						(c == '\n' &&
							(term.c_oflag &
								(ONLCR |
									ONLRET)))) {
						column = 0;
					} else if (c == '\b' && column != 0) {
						column--;
					} else if (c == '\t') {
						column = (column + 8) & ~7U;
					}
					done++;
				}
			}
		}
		request->flags = flags;
		spin_lock(&session->lock);
		session->output_column = column;
		spin_unlock(&session->lock);
		mtx_unlock(&session->output_serial);
		if (error == -API_ERR_RETRY && !(flags & IO_F_NONBLOCK)) {
			error = con_wait_output(session, request, length);
			if (error == 0) {
				continue;
			}
		}
		if (error < 0) {
			break;
		}
	}
	return (done != 0 ? (s64)done : error);
}

static u32
con_state_locked(con_session_t *session)
{
	u32 state;

	state = session->hungup ? CON_STATE_HUNGUP : 0;
	if (session->slave_locked) {
		state |= CON_STATE_SLAVE_LOCKED;
	}
	if (session->host_open != 0) {
		state |= CON_STATE_HOST_OPEN;
	}
	if (session->input_open != 0) {
		state |= CON_STATE_INPUT_OPEN;
	}
	if (session->output_open != 0) {
		state |= CON_STATE_OUTPUT_OPEN;
	}
	return (state);
}

static int
con_set_foreground(con_session_t *session, u32 group, u32 kind,
	io_request_t *request)
{
	process_t *pins[MAX_PROCESSES];
	process_t *process;
	u32 sid, pid;
	int found, index, count, error;

	if (group == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	count = 0;
	event_lock();
	spin_lock(&session->lock);
	sid = session->session;
	error = session->hungup || session->closing ? -API_ERR_PIPE_CLOSED : 0;
	if (error == 0 &&
		(kind == CON_ENDPOINT_INPUT || kind == CON_ENDPOINT_OUTPUT) &&
		(request->owner == NULL ||
			request->owner->posix_session.controlling_con !=
				session->ids[CON_ENDPOINT_INPUT] ||
			request->owner->posix_session.sid != sid)) {
		error = -API_ERR_NOT_TERM;
	}
	spin_unlock(&session->lock);
	found = 0;
	for (index = 0; error == 0 && !found && index < MAX_PROCESSES;
		index++) {
		pid = __atomic_load_n(&process_table[index].pid,
			__ATOMIC_ACQUIRE);
		process = process_ref(pid);
		if (process == NULL) {
			continue;
		}
		pins[count++] = process;
		found = !process->reapable &&
			!__atomic_load_n(&process->resources_closing,
				__ATOMIC_ACQUIRE) &&
			process->posix_session.pgid == group &&
			process->posix_session.sid == sid;
	}
	if (error == 0 && !found) {
		error = -API_ERR_PERM;
	}
	if (error == 0) {
		spin_lock(&session->lock);
		session->foreground = group;
		spin_unlock(&session->lock);
	}
	event_unlock();
	for (index = 0; index < count; index++) {
		process_unref(pins[index]);
	}
	if (error == 0) {
		con_wake(session, EVENT_ALL);
	}
	return (error);
}

static int
con_factory_create(io_request_t *request)
{
	entity_id_t ids[CON_ENDPOINT_COUNT];
	int handles[CON_ENDPOINT_COUNT];
	struct api_con_create *create;
	u32 index, count;
	int error;

	create = request->buffer;
	if (create->size != sizeof(*create) || create->flags != 0 ||
		request->owner == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	error = con_session_create(request->owner, &create->initial_size, ids);
	if (error != 0) {
		return (error);
	}
	/* Exit may close Host before the remaining rows are installed. Keep its
	 * endpoint alive until publication or rollback has finished.
	 */
	error = entity_retain_checked(ids[CON_ENDPOINT_HOST]);
	if (error != 0) {
		con_session_discard(ids[CON_ENDPOINT_HOST]);
		return (error);
	}
	for (index = 0; index < CON_ENDPOINT_COUNT; index++) {
		handles[index] = -1;
	}
	count = 0;
	for (index = 0; index < CON_ENDPOINT_COUNT; index++) {
		handles[index] = entity_handle_alloc(request->owner, ids[index],
			ENTITY_ACCESS_DEFAULT);
		if (handles[index] < 0) {
			error = handles[index];
			break;
		}
		count++;
	}
	if (error == 0) {
		error = io_request_check(request);
	}
	if (error == 0) {
		error = con_session_publish(ids[CON_ENDPOINT_HOST]);
	}
	if (error == 0) {
		error = io_request_check(request);
	}
	if (error != 0) {
		while (count != 0) {
			count--;
			(void)entity_handle_free(request->owner,
				handles[count]);
		}
		con_session_discard(ids[CON_ENDPOINT_HOST]);
	} else {
		create->host = handles[CON_ENDPOINT_HOST];
		create->input = handles[CON_ENDPOINT_INPUT];
		create->output = handles[CON_ENDPOINT_OUTPUT];
		create->control = handles[CON_ENDPOINT_CONTROL];
		create->session_id = ids[CON_ENDPOINT_HOST];
	}
	entity_release(ids[CON_ENDPOINT_HOST]);
	return (error);
}

static u32
con_control_size(entity_id_t id, u64 command, u32 *direction)
{
	con_endpoint_t *endpoint;

	endpoint = con_data(id);
	*direction = 0;
	if (endpoint == NULL) {
		return (IO_CONTROL_UNSUPPORTED);
	}
	if (endpoint->kind == CON_ENDPOINT_FACTORY) {
		if (command != CON_CTL_CREATE) {
			return (IO_CONTROL_UNSUPPORTED);
		}
		*direction = IO_CONTROL_IN | IO_CONTROL_OUT;
		return (sizeof(struct api_con_create));
	}
	if (endpoint->kind == CON_ENDPOINT_LOG) {
		return (IO_CONTROL_UNSUPPORTED);
	}
	switch (command) {
	case CON_CTL_GET_INFO:
		*direction = IO_CONTROL_OUT;
		return (sizeof(struct api_con_info));
	case CON_CTL_GET_MODE:
		*direction = IO_CONTROL_OUT;
		return (sizeof(struct api_con_mode));
	case CON_CTL_SET_MODE:
		*direction = IO_CONTROL_IN;
		return (sizeof(struct api_con_set_mode));
	case CON_CTL_GET_SIZE:
		*direction = IO_CONTROL_OUT;
		return (sizeof(struct api_con_size));
	case CON_CTL_SET_SIZE:
		*direction = IO_CONTROL_IN;
		return (sizeof(struct api_con_size));
	case CON_CTL_FLUSH:
		*direction = IO_CONTROL_IN;
		return (sizeof(struct api_con_flush));
	case CON_CTL_GET_FOREGROUND:
		*direction = IO_CONTROL_OUT;
		return (sizeof(struct api_con_foreground));
	case CON_CTL_SET_FOREGROUND:
		*direction = IO_CONTROL_IN;
		return (sizeof(struct api_con_foreground));
	case CON_CTL_ATTACH:
		*direction = IO_CONTROL_IN;
		return (sizeof(struct api_con_attach));
	case CON_CTL_GET_STATE:
		*direction = IO_CONTROL_OUT;
		return (sizeof(struct api_con_state));
	case CON_CTL_GET_LOCK:
		*direction = IO_CONTROL_OUT;
		return (sizeof(struct api_con_lock));
	case CON_CTL_SET_LOCK:
		if (endpoint->kind != CON_ENDPOINT_HOST) {
			return (IO_CONTROL_UNSUPPORTED);
		}
		*direction = IO_CONTROL_IN;
		return (sizeof(struct api_con_lock));
	case CON_CTL_DRAIN:
	case CON_CTL_DETACH:
	case CON_CTL_HANGUP:
		return (0);
	default:
		return (IO_CONTROL_UNSUPPORTED);
	}
}

static int
con_control_access(con_endpoint_t *endpoint, u64 command, io_request_t *request)
{
	con_session_t *session;
	u32 required, kind;
	int attached;

	if (request == NULL || endpoint == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	kind = endpoint->kind;
	if (kind == CON_ENDPOINT_FACTORY) {
		return ((request->access & ENTITY_ACCESS_WRITE) != 0
				? 0
				: -API_ERR_ACCESS);
	}
	session = endpoint->session;
	if (session == NULL) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	switch (command) {
	case CON_CTL_GET_INFO:
	case CON_CTL_GET_MODE:
	case CON_CTL_GET_SIZE:
	case CON_CTL_GET_FOREGROUND:
	case CON_CTL_GET_STATE:
	case CON_CTL_GET_LOCK:
	case CON_CTL_DETACH:
		return ((request->access & ENTITY_ACCESS_DEFAULT) != 0
				? 0
				: -API_ERR_ACCESS);
	case CON_CTL_SET_LOCK:
		if (kind != CON_ENDPOINT_HOST) {
			return (-API_ERR_ACCESS);
		}
		break;
	case CON_CTL_HANGUP:
		if (kind != CON_ENDPOINT_HOST && kind != CON_ENDPOINT_CONTROL) {
			return (-API_ERR_ACCESS);
		}
		break;
	case CON_CTL_ATTACH:
		if (kind != CON_ENDPOINT_HOST && kind != CON_ENDPOINT_CONTROL &&
			kind != CON_ENDPOINT_INPUT) {
			return (-API_ERR_ACCESS);
		}
		break;
	case CON_CTL_SET_FOREGROUND:
		if (kind == CON_ENDPOINT_INPUT || kind == CON_ENDPOINT_OUTPUT) {
			event_lock();
			attached =
				request->owner != NULL &&
				request->owner->posix_session.controlling_con ==
					session->ids[CON_ENDPOINT_INPUT];
			event_unlock();
			if (!attached) {
				return (-API_ERR_NOT_TERM);
			}
		}
		break;
	default:
		break;
	}
	required = kind == CON_ENDPOINT_INPUT ? ENTITY_ACCESS_READ
					      : ENTITY_ACCESS_WRITE;
	return ((request->access & required) != 0 ? 0 : -API_ERR_ACCESS);
}

s64
con_native_control(entity_id_t id, u64 command, void *buffer, u64 length,
	io_request_t *request)
{
	struct termios term;
	struct api_con_info *info;
	struct api_con_set_mode *mode;
	struct api_con_flush *flush;
	struct api_con_attach *attach;
	struct api_con_foreground *foreground;
	struct api_con_state *state;
	struct api_con_lock *lock;
	con_endpoint_t *endpoint;
	con_session_t *session;
	process_t *process;
	u32 direction, size;
	int error;

	size = con_control_size(id, command, &direction);
	if (size == IO_CONTROL_UNSUPPORTED) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (length != size || (size != 0 && buffer == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	endpoint = con_data(id);
	error = con_control_access(endpoint, command, request);
	if (error != 0) {
		return (error);
	}
	if (endpoint->kind == CON_ENDPOINT_FACTORY) {
		return (con_factory_create(request));
	}
	session = endpoint->session;
	switch (command) {
	case CON_CTL_GET_INFO:
		info = buffer;
		memset(info, 0, sizeof(*info));
		info->size = sizeof(*info);
		spin_lock(&session->lock);
		info->session_id = session->identity;
		info->window = session->window;
		info->input_bytes = session->queued;
		info->foreground_pgrp = session->foreground;
		info->session = session->session;
		info->state = con_state_locked(session);
		spin_unlock(&session->lock);
		info->output_bytes = io_stream_available(&session->output);
		return (0);
	case CON_CTL_GET_MODE:
		spin_lock(&session->lock);
		con_termios_export(&session->term, buffer);
		spin_unlock(&session->lock);
		return (0);
	case CON_CTL_SET_MODE:
		mode = buffer;
		if (mode->reserved != 0 || mode->action > CON_MODE_FLUSH) {
			return (-API_ERR_BAD_VALUE);
		}
		if (mode->action != CON_MODE_NOW) {
			error = io_stream_drain(&session->output, request);
			if (error != 0) {
				return (error);
			}
		}
		if (mode->action == CON_MODE_FLUSH) {
			con_flush(session, CON_FLUSH_INPUT);
		}
		mtx_lock(&session->input_serial);
		spin_lock(&session->lock);
		term = session->term;
		spin_unlock(&session->lock);
		if ((term.c_lflag & ICANON) && !(mode->mode.lflag & ICANON) &&
			session->line_length != 0) {
			session->line_ready = 1;
			session->line_boundary = 0;
		}
		spin_lock(&session->lock);
		con_termios_import(&session->term, &mode->mode);
		if (!(session->term.c_iflag & IXON)) {
			session->stopped = 0;
		}
		spin_unlock(&session->lock);
		mtx_unlock(&session->input_serial);
		con_pump_pending(session);
		con_wake(session, EVENT_ALL);
		return (0);
	case CON_CTL_GET_SIZE:
		spin_lock(&session->lock);
		memcpy(buffer, &session->window, sizeof(session->window));
		spin_unlock(&session->lock);
		return (0);
	case CON_CTL_SET_SIZE:
		spin_lock(&session->lock);
		if (memcmp(&session->window, buffer,
		    sizeof(session->window)) == 0) {
			spin_unlock(&session->lock);
			return (0);
		}
		memcpy(&session->window, buffer, sizeof(session->window));
		spin_unlock(&session->lock);
		con_signal_group(session, SIGWINCH);
		con_wake(session, EVENT_ALL);
		return (0);
	case CON_CTL_FLUSH:
		flush = buffer;
		if (flush->reserved != 0 ||
			(flush->queues &
				~(CON_FLUSH_INPUT | CON_FLUSH_OUTPUT)) != 0) {
			return (-API_ERR_BAD_VALUE);
		}
		con_flush(session, flush->queues);
		return (0);
	case CON_CTL_DRAIN:
		return (io_stream_drain(&session->output, request));
	case CON_CTL_GET_FOREGROUND:
		foreground = buffer;
		memset(foreground, 0, sizeof(*foreground));
		spin_lock(&session->lock);
		foreground->pgid = session->foreground;
		spin_unlock(&session->lock);
		return (0);
	case CON_CTL_SET_FOREGROUND:
		foreground = buffer;
		if (foreground->reserved != 0) {
			return (-API_ERR_BAD_VALUE);
		}
		return (con_set_foreground(session, foreground->pgid,
			endpoint->kind, request));
	case CON_CTL_ATTACH:
		attach = buffer;
		if (attach->flags != 0 || request->owner == NULL) {
			return (-API_ERR_BAD_VALUE);
		}
		if (endpoint->kind == CON_ENDPOINT_INPUT && attach->pid != 0 &&
			attach->pid != request->owner->pid) {
			return (-API_ERR_ACCESS);
		}
		process = process_ref(
			attach->pid != 0 ? attach->pid : request->owner->pid);
		if (process == NULL) {
			return (-API_ERR_NO_PROC);
		}
		error = 0;
		event_lock();
		if (process->reapable || process->entity == 0 ||
			__atomic_load_n(&process->resources_closing,
				__ATOMIC_ACQUIRE)) {
			error = -API_ERR_NO_PROC;
		} else if (process != request->owner &&
			   !proc_has_privilege(request->owner) &&
			   request->owner->euid != process->euid) {
			error = -API_ERR_PERM;
		}
		event_unlock();
		if (error == 0) {
			error = con_attach_process(process, id, 1);
		}
		process_unref(process);
		return (error);
	case CON_CTL_DETACH:
		return (con_detach_session(request->owner, id));
	case CON_CTL_HANGUP:
		con_hangup(session);
		return (0);
	case CON_CTL_GET_STATE:
		state = buffer;
		memset(state, 0, sizeof(*state));
		spin_lock(&session->lock);
		state->state = con_state_locked(session);
		state->input_bytes = session->queued;
		spin_unlock(&session->lock);
		state->output_bytes = io_stream_available(&session->output);
		return (0);
	case CON_CTL_GET_LOCK:
		lock = buffer;
		memset(lock, 0, sizeof(*lock));
		spin_lock(&session->lock);
		lock->locked = session->slave_locked;
		spin_unlock(&session->lock);
		return (0);
	case CON_CTL_SET_LOCK:
		lock = buffer;
		if (lock->locked > 1 || lock->reserved != 0) {
			return (-API_ERR_BAD_VALUE);
		}
		spin_lock(&session->lock);
		session->slave_locked = lock->locked;
		spin_unlock(&session->lock);
		con_wake(session, EVENT_ALL);
		return (0);
	default:
		return (-API_ERR_NOT_SUPPORTED);
	}
}

static u32
con_poll(entity_id_t id, event_watch_t *watch, struct api_io_info *info)
{
	con_endpoint_t *endpoint;
	con_session_t *session;
	u32 mask, input_mask, output_mask, capabilities, minimum;
	u32 queued, state, kind;
	int canonical;

	endpoint = con_data(id);
	if (endpoint == NULL) {
		return (EVENT_INVALID);
	}
	kind = endpoint->kind;
	capabilities = IO_CAP_CONTROL | IO_CAP_POLL;
	if (kind == CON_ENDPOINT_FACTORY) {
		mask = EVENT_WRITE;
	} else if (kind == CON_ENDPOINT_LOG) {
		if (watch != NULL &&
			event_watch_attach(watch, &con_log_source) != 0) {
			return (EVENT_INVALID);
		}
		capabilities = IO_CAP_READ | IO_CAP_WRITE | IO_CAP_POLL |
			       IO_CAP_STREAM;
		mask = EVENT_WRITE;
		queued = stdio_log_pending(con_log_cursor);
		if (queued != 0) {
			mask |= EVENT_READ | EVENT_READ_NORMAL;
		}
		if (info != NULL) {
			info->readable = queued;
			info->writable = 0xFFFFFFFFU;
		}
	} else {
		session = endpoint->session;
		if (watch != NULL &&
			event_watch_attach(watch, &session->source)) {
			return (EVENT_INVALID);
		}
		input_mask = io_stream_poll(&session->input, NULL);
		output_mask = io_stream_poll(&session->output, NULL);
		spin_lock(&session->lock);
		queued = session->queued;
		state = con_state_locked(session);
		minimum = session->term.c_cc[VMIN];
		canonical = (session->term.c_lflag & ICANON) != 0;
		mask = 0;
		if (kind == CON_ENDPOINT_HOST) {
			capabilities |=
				IO_CAP_READ | IO_CAP_WRITE | IO_CAP_STREAM;
			mask = output_mask &
			       (EVENT_READ | EVENT_HUP | EVENT_READ_HUP |
				       EVENT_ERR);
			mask |= input_mask & (EVENT_WRITE | EVENT_ERR);
			if (session->hungup) {
				mask |= EVENT_HUP;
			}
		} else if (kind == CON_ENDPOINT_INPUT) {
			capabilities |= IO_CAP_READ | IO_CAP_STREAM;
			if (session->first != NULL &&
				(canonical || session->first->bytes == 0 ||
					session->term.c_cc[VTIME] != 0 ||
					queued >= minimum)) {
				mask |= EVENT_READ | EVENT_READ_NORMAL;
			}
			if (session->hungup || (input_mask & EVENT_READ_HUP)) {
				mask |= EVENT_READ | EVENT_HUP | EVENT_READ_HUP;
			}
		} else if (kind == CON_ENDPOINT_OUTPUT) {
			capabilities |= IO_CAP_WRITE | IO_CAP_STREAM;
			mask = output_mask &
			       (EVENT_WRITE | EVENT_ERR | EVENT_HUP);
			if (session->stopped) {
				mask &= ~EVENT_WRITE;
			}
		} else {
			mask = session->hungup ? EVENT_HUP : EVENT_WRITE;
		}
		spin_unlock(&session->lock);
		if (info != NULL) {
			info->readable =
				kind == CON_ENDPOINT_HOST
					? io_stream_available(&session->output)
					: queued;
			info->writable =
				kind == CON_ENDPOINT_HOST
					? io_stream_space(&session->input)
					: io_stream_space(&session->output);
			info->flags = state;
		}
	}
	if (info != NULL) {
		info->capabilities = capabilities;
		info->readiness = mask;
	}
	return (mask);
}

static int
con_opened(entity_id_t id, u32 access)
{
	con_endpoint_t *endpoint;
	con_session_t *session;
	u32 input, output;
	int error;

	endpoint = con_data(id);
	if (endpoint == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	if (endpoint->kind == CON_ENDPOINT_LOG) {
		return (0);
	}
	if (endpoint->kind == CON_ENDPOINT_FACTORY) {
		return (0);
	}
	session = endpoint->session;
	input = output = 0;
	if (endpoint->kind == CON_ENDPOINT_HOST) {
		input = (access & ENTITY_ACCESS_WRITE) ? ENTITY_ACCESS_WRITE
						       : 0;
		output = (access & ENTITY_ACCESS_READ) ? ENTITY_ACCESS_READ : 0;
	} else if (endpoint->kind == CON_ENDPOINT_INPUT) {
		input = (access & ENTITY_ACCESS_READ) ? ENTITY_ACCESS_READ : 0;
	} else if (endpoint->kind == CON_ENDPOINT_OUTPUT) {
		output = (access & ENTITY_ACCESS_WRITE) ? ENTITY_ACCESS_WRITE
							: 0;
	}
	event_lock();
	spin_lock(&session->lock);
	if (session->hungup || session->closing || session->destroyed) {
		spin_unlock(&session->lock);
		event_unlock();
		return (-API_ERR_PIPE_CLOSED);
	}
	if (endpoint->kind == CON_ENDPOINT_HOST) {
		session->host_open++;
	} else if (input != 0) {
		session->input_open++;
	} else if (output != 0) {
		session->output_open++;
	}
	spin_unlock(&session->lock);
	error = input != 0 ? io_stream_open(&session->input, input) : 0;
	if (error == 0 && output != 0) {
		error = io_stream_open(&session->output, output);
		if (error != 0 && input != 0) {
			io_stream_close(&session->input, input);
		}
	}
	if (error != 0) {
		spin_lock(&session->lock);
		if (endpoint->kind == CON_ENDPOINT_HOST) {
			session->host_open--;
		} else if (input != 0) {
			session->input_open--;
		} else if (output != 0) {
			session->output_open--;
		}
		spin_unlock(&session->lock);
	}
	event_unlock();
	con_wake(session, EVENT_ALL);
	return (error);
}

static void
con_closed(entity_id_t id, u32 access)
{
	con_endpoint_t *endpoint;
	con_session_t *session;
	u32 input, output, destroy;

	endpoint = con_data(id);
	if (endpoint == NULL || endpoint->session == NULL) {
		return;
	}
	session = endpoint->session;
	input = output = destroy = 0;
	if (endpoint->kind == CON_ENDPOINT_HOST) {
		input = (access & ENTITY_ACCESS_WRITE) ? ENTITY_ACCESS_WRITE
						       : 0;
		output = (access & ENTITY_ACCESS_READ) ? ENTITY_ACCESS_READ : 0;
	} else if (endpoint->kind == CON_ENDPOINT_INPUT) {
		input = (access & ENTITY_ACCESS_READ) ? ENTITY_ACCESS_READ : 0;
	} else if (endpoint->kind == CON_ENDPOINT_OUTPUT) {
		output = (access & ENTITY_ACCESS_WRITE) ? ENTITY_ACCESS_WRITE
							: 0;
	}
	event_lock();
	spin_lock(&session->lock);
	if (endpoint->kind == CON_ENDPOINT_HOST && session->host_open != 0) {
		destroy = --session->host_open == 0;
		if (destroy) {
			session->closing = 1;
		}
	} else if (input != 0 && session->input_open != 0) {
		session->input_open--;
	} else if (output != 0 && session->output_open != 0) {
		session->output_open--;
	}
	spin_unlock(&session->lock);
	if (input != 0) {
		io_stream_close(&session->input, input);
	}
	if (output != 0) {
		io_stream_close(&session->output, output);
	}
	event_unlock();
	if (destroy) {
		con_destroy_exports(session);
	} else {
		con_wake(session, EVENT_ALL);
	}
}

static s64
con_log_read(io_request_t *request)
{
	u32 count;
	int error;

	if (request->count == 0) {
		return (0);
	}
	error = io_request_begin(request);
	if (error != 0) {
		return (error);
	}
	for (;;) {
		event_lock();
		error = io_request_check(request);
		if (error != 0) {
			event_unlock();
			break;
		}
		count = stdio_log_read(&con_log_cursor, request->buffer,
			(u32)request->count);
		if (count != 0) {
			event_unlock();
			io_request_end(request);
			return ((s64)count);
		}
		error = io_request_sleep(request, &con_log_cursor, NULL);
		if (error != 0) {
			break;
		}
	}
	io_request_end(request);
	return (error);
}

static void
con_log_poll_hook(void *arg)
{
	(void)arg;
	if (!stdio_log_take_dirty()) {
		return;
	}
	/* Producer paths never acquire event_lock or call readiness hooks. */
	event_source_notify(&con_log_source, EVENT_READ);
	proc_wakeup(&con_log_cursor);
}

static s64
con_submit(entity_id_t id, io_request_t *request)
{
	con_endpoint_t *endpoint;

	endpoint = con_data(id);
	if (endpoint == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	if (request->operation == IO_OP_CONTROL) {
		return (con_native_control(id, request->command,
			request->buffer, request->count, request));
	}
	if (request->operation == IO_OP_QUERY) {
		if (request->count != sizeof(struct api_io_info)) {
			return (-API_ERR_BAD_VALUE);
		}
		(void)con_poll(id, NULL, request->buffer);
		return (0);
	}
	if (request->count > 0xFFFFFFFFU ||
		(request->count != 0 && request->buffer == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	if (request->count == 0) {
		return (0);
	}
	if (request->operation == IO_OP_READ) {
		if (endpoint->kind == CON_ENDPOINT_LOG) {
			return (con_log_read(request));
		}
		if (endpoint->kind == CON_ENDPOINT_HOST) {
			return (io_stream_read(&endpoint->session->output,
				request->buffer, (u32)request->count, request));
		}
		if (endpoint->kind == CON_ENDPOINT_INPUT) {
			return (con_client_read(endpoint->session, request));
		}
		return (-API_ERR_ACCESS);
	}
	if (request->operation == IO_OP_WRITE) {
		if (endpoint->kind == CON_ENDPOINT_HOST) {
			return (con_host_write(endpoint->session, request));
		}
		if (endpoint->kind == CON_ENDPOINT_OUTPUT) {
			return (con_client_write(endpoint->session, request));
		}
		if (endpoint->kind == CON_ENDPOINT_LOG) {
			stdio_log_write(request->buffer, (u32)request->count);
			return ((s64)request->count);
		}
		return (-API_ERR_ACCESS);
	}
	return (-API_ERR_NOT_SUPPORTED);
}

static void
con_control_complete(entity_id_t id, io_request_t *request, int committed)
{
	int handles[CON_ENDPOINT_COUNT];
	struct api_con_create *create;
	con_endpoint_t *endpoint;
	entity_id_t host;
	u32 index;

	endpoint = con_data(id);
	if (committed || endpoint == NULL ||
		endpoint->kind != CON_ENDPOINT_FACTORY ||
		request->command != CON_CTL_CREATE || request->owner == NULL ||
		request->buffer == NULL || request->count != sizeof(*create)) {
		return;
	}
	create = request->buffer;
	host = entity_retain_checked(create->session_id) == 0
		       ? create->session_id
		       : 0;
	handles[CON_ENDPOINT_HOST] = create->host;
	handles[CON_ENDPOINT_INPUT] = create->input;
	handles[CON_ENDPOINT_OUTPUT] = create->output;
	handles[CON_ENDPOINT_CONTROL] = create->control;
	for (index = CON_ENDPOINT_COUNT; index != 0; index--) {
		(void)entity_handle_free(request->owner, handles[index - 1]);
	}
	if (host != 0) {
		con_session_discard(host);
		entity_release(host);
	}
}

static const io_provider_t con_provider = {
	.capabilities = IO_CAP_READ | IO_CAP_WRITE | IO_CAP_CONTROL |
			IO_CAP_POLL | IO_CAP_STREAM,
	.submit = con_submit,
	.poll = con_poll,
	.opened = con_opened,
	.closed = con_closed,
	.control_size = con_control_size,
	.control_complete = con_control_complete,
};

static void
con_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "con", 0) == NULL) {
		(void)device_add_child(parent, "con", 0);
	}
}

static int
con_publish_interface(const char *path, u32 kind, u32 flags,
	entity_id_t *published)
{
	con_endpoint_t *endpoint;
	entity_id_t id;
	int error;

	endpoint = kmem_calloc(1, sizeof(*endpoint));
	if (endpoint == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	id = entity_create(ENTITY_ARCH_CON, flags, 0, 0, 0, 0, 0, 1);
	if (id == 0) {
		kmem_free(endpoint);
		return (-API_ERR_NO_MEMORY);
	}
	endpoint->kind = kind;
	(void)entity_set_data(id, ENTITY_IO_PTR_BACKING, (u64)endpoint);
	error = entity_ns_bind(path, id);
	if (error != 0) {
		(void)entity_destroy(id);
	} else {
		*published = id;
	}
	return (error);
}

static int
con_attach(device_t device)
{
	entity_id_t factory, log;
	int error;

	(void)device;
	factory = log = 0;
	event_source_init(&con_log_source);
	con_log_cursor = 0;
	error = entity_arch_release_register(ENTITY_ARCH_CON,
		con_entity_release);
	if (error == 0) {
		error = io_provider_register(ENTITY_ARCH_CON, &con_provider);
	}
	if (error == 0) {
		error = con_publish_interface(CON_FACTORY_PATH,
			CON_ENDPOINT_FACTORY,
			ENTITY_F_PUBLIC_READ | ENTITY_F_PUBLIC_WRITE, &factory);
	}
	if (error == 0) {
		error = con_publish_interface(CON_LOG_PATH, CON_ENDPOINT_LOG,
			ENTITY_F_PUBLIC_READ | ENTITY_F_PUBLIC_WRITE, &log);
	}
	if (error == 0) {
		error = bus_setup_poll(device, NB_POLL_TIMER, con_log_poll_hook,
			NULL, NULL);
	}
	if (error != 0 && log != 0) {
		(void)entity_destroy(log);
	}
	if (error != 0 && factory != 0) {
		(void)entity_destroy(factory);
	}
	return (error);
}

static devclass_t con_devclass = {
	.name = "con",
	.maxunit = 1,
};

static driver_t con_driver = {
	.name = "con",
	.identify = con_identify,
	.attach = con_attach,
};

PSEUDO_DRIVER_MODULE(con, con_driver, con_devclass, NEWBUS_PASS_CORE,
	NEWBUS_ORDER_LATE);
