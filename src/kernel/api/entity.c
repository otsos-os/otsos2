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
$define %type u64 as 64 bit unsigned
$define %type s32 as 32 bit signed
$define %type int as 32 bit signed
$define %type process as struct with process control block
$define %type entity_id as 64 bit packed archetype/generation/index
$define %type api_entity_create_args as native entity create descriptor
$define %type api_entity_stat as native entity stat descriptor
$define %type api_entity_entry as native entity list entry
$define %type api_entity_data as native entity data access descriptor
$define %type api_entity_list as native entity namespace list descriptor
$define %type api_entity_query as native entity query descriptor
$define %type entity_snapshot_t as copied entity metadata and namespace name

$define %func entity_ns_kernel_reserved as function with args const char *name
$define %func entity_copy_user_string as function with args const char *user,
	char *buf, u32 bufsize
$define %func entity_access_valid as function with args u32 access
$define %func entity_fill_stat as function with args entity_id_t id, struct
	api_entity_stat *st
$define %func entity_fill_entry as procedure with args entity_id_t id, struct
	api_entity_entry *entry
$define %func entity_query_cb as function with args entity_id_t id, void *ctx
$define %func api_entity_create as function with args const struct
	api_entity_create_args *uargs
$define %func api_entity_open as function with args const char *uname, u32
	access
$define %func api_entity_close as function with args int handle
$define %func api_entity_dup as function with args int handle, u32 access
$define %func api_entity_stat as function with args int handle, struct
	api_entity_stat *ustat
$define %func api_entity_list as function with args const struct api_entity_list
	*ulist
$define %func api_entity_query as function with args const struct
	api_entity_query *uquery
$define %func api_entity_read as function with args int handle, void *buf, u32
	count
$define %func api_entity_write as function with args int handle, const void
	*buf, u32 count
$define %func api_entity_seek as function with args int handle, long offset, int
	whence
$define %func api_entity_ctl_inner as function with args int handle, u32 op,
	void *uarg
$define %func api_entity_ctl as function with args int handle, u32 op, void
	*argument

*/

/* !SPACE!

$space %internal entity_ns_kernel_reserved
$space %internal entity_copy_user_string
$space %internal entity_access_valid
$space %internal entity_fill_stat
$space %internal entity_fill_entry
$space %internal entity_query_cb
$space %export api_entity_create
$space %export api_entity_open
$space %export api_entity_close
$space %export api_entity_dup
$space %export api_entity_stat
$space %export api_entity_list
$space %export api_entity_query
$space %export api_entity_read
$space %export api_entity_write
$space %export api_entity_seek
$space %internal api_entity_ctl_inner
$space %export api_entity_ctl

*/

#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/io/io.h>
#include <kernel/entity/entity.h>
#include <kernel/process.h>
#include <kernel/thread.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>

typedef struct entity_query_ctx {
	struct api_entity_entry	*entries;
	u32			max_entries;
	u32			*count;
} entity_query_ctx_t;

static int
entity_ns_kernel_reserved(const char *name)
{
	return (strncmp(name, "/Entity/Interface/", 18) == 0);
}

static int
entity_copy_user_string(const char *user, char *buf, u32 bufsize)
{
	return (copyinstr(user, buf, bufsize) == 0 ?
	    0 : -API_ERR_BAD_ADDR);
}

static int
entity_access_valid(u32 access)
{
	if (access == 0) {
		return (0);
	}
	return ((access & ~ENTITY_ACCESS_ALL) == 0);
}

static int
entity_fill_stat(entity_id_t id, struct api_entity_stat *st)
{
	entity_snapshot_t snapshot;
	int error;

	_Static_assert(sizeof(st->name) <= sizeof(snapshot.name),
	    "native entity name exceeds snapshot storage");
	error = entity_snapshot(id, &snapshot);
	if (error != 0) {
		return (error);
	}
	memset(st, 0, sizeof(*st));
	st->id = snapshot.id;
	st->archetype = snapshot.archetype;
	st->state = snapshot.state;
	st->flags = snapshot.flags;
	st->refs = snapshot.refs;
	st->owner_pid = snapshot.owner_pid;
	st->uid = snapshot.uid;
	st->gid = snapshot.gid;
	st->euid = snapshot.euid;
	st->egid = snapshot.egid;
	st->size = snapshot.size;
	st->created = snapshot.created;
	memcpy(st->name, snapshot.name, sizeof(st->name));
	st->name[sizeof(st->name) - 1] = '\0';
	return (0);
}

static void
entity_fill_entry(entity_id_t id, struct api_entity_entry *entry)
{
	memset(entry, 0, sizeof(*entry));
	entry->id = id;
	entry->archetype = entity_arch(id);
	entry->state = entity_state(id);
	entry->owner_pid = entity_owner(id);
	entity_name(id, entry->name, sizeof(entry->name));
}

static int
entity_query_cb(entity_id_t id, void *ctx)
{
	entity_query_ctx_t	*qc;

	qc = (entity_query_ctx_t *)ctx;
	if (*qc->count >= qc->max_entries) {
		return (1);
	}
	entity_fill_entry(id, &qc->entries[*qc->count]);
	(*qc->count)++;
	return (0);
}

int
api_entity_create(const struct api_entity_create_args *uargs)
{
	char				name[ENTITY_PATH_MAX];
	struct api_entity_create_args	args;
	process_t			*proc;
	vnode_t				*master_vn;
	entity_id_t			id;
	u32				uid, gid, euid, egid;
	int				handle, kusr, ret;

	if (!uargs || !is_user_address(uargs, sizeof(args))) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(uargs, &args, sizeof(args)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (args.archetype == 0 || args.archetype > ENTITY_ARCH_MAX) {
		return (-API_ERR_BAD_VALUE);
	}
	if (args.archetype == ENTITY_ARCH_NB_DEVICE ||
		args.archetype == ENTITY_ARCH_NB_INTERFACE ||
		args.archetype == ENTITY_ARCH_CON) {
		return (-API_ERR_PERM);
	}
	if (!entity_access_valid(args.access)) {
		return (-API_ERR_BAD_VALUE);
	}
	proc = process_current();
	name[0] = '\0';
	if (args.name) {
		ret = entity_copy_user_string(args.name, name, sizeof(name));
		if (ret != 0) {
			return (ret);
		}
		if (name[0] != '\0' && !entity_ns_is_path(name)) {
			return (-API_ERR_BAD_VALUE);
		}
		if (name[0] != '\0' && entity_ns_kernel_reserved(name) &&
			(proc == NULL || !proc->kusr_auth)) {
			return (-API_ERR_PERM);
		}
	}
	uid = proc ? proc->uid : 0;
	gid = proc ? proc->gid : 0;
	euid = proc ? proc->euid : 0;
	egid = proc ? proc->egid : 0;
	kusr = proc ? proc->kusr_auth : 0;
	id = entity_create(args.archetype, args.flags, proc ? proc->pid : 0,
		uid, gid, euid, egid, kusr);
	if (id == 0) {
		return (-API_ERR_NO_MEMORY);
	}

	if (name[0] != '\0') {
		ret = entity_ns_bind(name, id);
		if (ret != 0) {
			entity_destroy(id);
			return (ret);
		}
	}
	handle = entity_handle_alloc(proc, id, args.access);
	if (handle < 0) {
		entity_destroy(id);
		return (handle);
	}
	entity_release(id);
	return (handle);
}

int
api_entity_open(const char *uname, u32 access)
{
	char		name[ENTITY_PATH_MAX];
	process_t	*proc;
	entity_id_t	id;
	int		ret;

	if (!entity_access_valid(access)) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = entity_copy_user_string(uname, name, sizeof(name));
	if (ret != 0) {
		return (ret);
	}
	if (!entity_ns_is_path(name)) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = entity_ns_lookup(name, &id);
	if (ret != 0) {
		return (ret);
	}
	proc = process_current();
	ret = entity_access(proc, id, access);
	if (ret != 0) {
		return (ret);
	}
	return (entity_handle_alloc(proc, id, access));
}

int
api_entity_close(int handle)
{
	return (entity_handle_free(process_current(), handle));
}

int
api_entity_dup(int handle, u32 access)
{
	return (entity_handle_dup(process_current(), handle, access));
}

int
api_entity_stat(int handle, struct api_entity_stat *ustat)
{
	struct api_entity_stat	out;
	process_t		*proc;
	entity_id_t		id;
	u32			access;
	int			ret;

	if (!ustat || !is_user_address(ustat, sizeof(out)) ||
		!user_range_fault_in(ustat, sizeof(out), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	proc = process_current();
	ret = entity_handle_lookup(proc, handle, &id, &access);
	if (ret != 0) {
		return (ret);
	}
	if ((access & ENTITY_ACCESS_READ) == 0) {
		return (-API_ERR_ACCESS);
	}
	ret = entity_access(proc, id, ENTITY_ACCESS_READ);
	if (ret != 0) {
		return (ret);
	}
	ret = entity_fill_stat(id, &out);
	if (ret != 0) {
		return (ret);
	}
	if (copyout(&out, ustat, sizeof(out)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

int
api_entity_list(const struct api_entity_list *ulist)
{
	char			path[ENTITY_PATH_MAX];
	struct api_entity_list	list;
	struct api_entity_entry *entries;
	size_t			bytes;
	int			ret;

	if (!ulist || !is_user_address(ulist, sizeof(list)) ||
		!user_range_fault_in(ulist, sizeof(list), 0)) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(ulist, &list, sizeof(list)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (list.max_entries == 0 ||
		list.max_entries > API_ENTITY_LIST_MAX_ENTRIES) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!list.entries) {
		return (-API_ERR_BAD_ADDR);
	}
	bytes = (size_t)list.max_entries * sizeof(*list.entries);
	if (!is_user_address(list.entries, bytes) ||
		!user_range_fault_in(list.entries, bytes, 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	ret = entity_copy_user_string(list.path, path, sizeof(path));
	if (ret != 0) {
		return (ret);
	}
	if (!entity_ns_is_path(path)) {
		return (-API_ERR_BAD_VALUE);
	}
	list.count = 0;
	entries = kmem_calloc(list.max_entries, sizeof(*entries));
	if (entries == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	ret = entity_ns_list(path, entries, list.max_entries, &list.count);
	if (list.count > list.max_entries ||
	    copyout(entries, list.entries, list.count * sizeof(*entries)) != 0 ||
	    copyout(&list, (void *)ulist, sizeof(list)) != 0) {
		ret = -API_ERR_BAD_ADDR;
	}
	kmem_free(entries);
	return (ret);
}

int
api_entity_query(const struct api_entity_query *uquery)
{
	struct api_entity_query	query;
	entity_query_ctx_t	qc;
	size_t			bytes;
	int			ret;

	if (!uquery || !is_user_address(uquery, sizeof(query)) ||
		!user_range_fault_in(uquery, sizeof(query), 0)) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(uquery, &query, sizeof(query)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (query.archetype > ENTITY_ARCH_MAX) {
		return (-API_ERR_BAD_VALUE);
	}
	if (query.max_entries == 0 ||
		query.max_entries > API_ENTITY_LIST_MAX_ENTRIES) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!query.entries) {
		return (-API_ERR_BAD_ADDR);
	}
	bytes = (size_t)query.max_entries * sizeof(*query.entries);
	if (!is_user_address(query.entries, bytes) ||
		!user_range_fault_in(query.entries, bytes, 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	qc.entries = kmem_calloc(query.max_entries, sizeof(*qc.entries));
	if (qc.entries == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	qc.max_entries = query.max_entries;
	qc.count = &query.count;
	query.count = 0;
	ret = entity_foreach(query.archetype, query.start, entity_query_cb,
		&qc);
	(void)ret;
	ret = 0;
	if (copyout(qc.entries, query.entries,
	    query.count * sizeof(*qc.entries)) != 0 ||
	    copyout(&query, (void *)uquery, sizeof(query)) != 0) {
		ret = -API_ERR_BAD_ADDR;
	}
	kmem_free(qc.entries);
	return (ret);
}

int
api_entity_read(int handle, void *buf, u32 count)
{
	return (io_user_transfer(process_current(), handle, IO_OP_READ, buf,
		count));
}

int
api_entity_write(int handle, const void *buf, u32 count)
{
	return (io_user_transfer(process_current(), handle, IO_OP_WRITE,
		(void *)buf, count));
}

long
api_entity_seek(int handle, long offset, int whence)
{
	io_request_t request;

	(void)io_request_init(&request, IO_OP_SEEK, NULL, 0, 0, -1);
	request.offset = (u64)offset;
	request.command = (u64)whence;
	return ((long)io_handle_request(process_current(), handle, &request));
}

static int
api_entity_ctl_inner(int handle, u32 op, void *uarg)
{
	process_t	*proc;
	entity_id_t	id;
	u32		access;
	int		ret;

	proc = process_current();
	ret = entity_handle_lookup(proc, handle, &id, &access);
	if (ret != 0) {
		return (ret);
	}
	if ((op == ENTITY_CTL_GET_DATA || op == ENTITY_CTL_SET_DATA ||
		    op == ENTITY_CTL_SET_I32) &&
		entity_arch(id) != ENTITY_ARCH_GENERIC) {
		return (-API_ERR_PERM);
	}
	if ((op == ENTITY_CTL_BIND || op == ENTITY_CTL_UNBIND ||
		    op == ENTITY_CTL_DELETE) &&
		io_provider_get(entity_arch(id)) != NULL &&
		!proc_has_privilege(proc)) {
		return (-API_ERR_PERM);
	}
	switch (op) {
	case ENTITY_CTL_GET_INFO:
		return (api_entity_stat(handle,
			(struct api_entity_stat *)uarg));
	case ENTITY_CTL_GET_DATA: {
		struct api_entity_data	data;
		u64			value;

		if ((access & ENTITY_ACCESS_READ) == 0) {
			return (-API_ERR_ACCESS);
		}
		ret = entity_access(proc, id, ENTITY_ACCESS_READ);
		if (ret != 0) {
			return (ret);
		}
		if (!uarg || !is_user_address(uarg, sizeof(data)) ||
			!user_range_fault_in(uarg, sizeof(data), 1)) {
			return (-API_ERR_BAD_ADDR);
		}
		if (copyin(uarg, &data, sizeof(data)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		ret = entity_get_data(id, data.index, &value);
		if (ret != 0) {
			return (ret);
		}
		data.value = value;
		if (copyout(&data, uarg, sizeof(data)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		return (0);
	}
	case ENTITY_CTL_SET_DATA: {
		struct api_entity_data	data;

		if ((access & ENTITY_ACCESS_WRITE) == 0) {
			return (-API_ERR_ACCESS);
		}
		ret = entity_access(proc, id, ENTITY_ACCESS_WRITE);
		if (ret != 0) {
			return (ret);
		}
		if (!uarg || !is_user_address(uarg, sizeof(data)) ||
			!user_range_fault_in(uarg, sizeof(data), 0)) {
			return (-API_ERR_BAD_ADDR);
		}
		if (copyin(uarg, &data, sizeof(data)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		return (entity_set_data(id, data.index, data.value));
	}
	case ENTITY_CTL_GET_I32: {
		struct api_entity_data	data;
		s32			value;

		if ((access & ENTITY_ACCESS_READ) == 0) {
			return (-API_ERR_ACCESS);
		}
		ret = entity_access(proc, id, ENTITY_ACCESS_READ);
		if (ret != 0) {
			return (ret);
		}
		if (!uarg || !is_user_address(uarg, sizeof(data)) ||
			!user_range_fault_in(uarg, sizeof(data), 1)) {
			return (-API_ERR_BAD_ADDR);
		}
		if (copyin(uarg, &data, sizeof(data)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		ret = entity_get_i32(id, data.index, &value);
		if (ret != 0) {
			return (ret);
		}
		data.value = (u64)(s64)value;
		if (copyout(&data, uarg, sizeof(data)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		return (0);
	}
	case ENTITY_CTL_SET_I32: {
		struct api_entity_data	data;

		if ((access & ENTITY_ACCESS_WRITE) == 0) {
			return (-API_ERR_ACCESS);
		}
		ret = entity_access(proc, id, ENTITY_ACCESS_WRITE);
		if (ret != 0) {
			return (ret);
		}
		if (!uarg || !is_user_address(uarg, sizeof(data)) ||
			!user_range_fault_in(uarg, sizeof(data), 0)) {
			return (-API_ERR_BAD_ADDR);
		}
		if (copyin(uarg, &data, sizeof(data)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		return (entity_set_i32(id, data.index, (s32)data.value));
	}
	case ENTITY_CTL_BIND: {
		char	name[ENTITY_PATH_MAX];

		if ((access & ENTITY_ACCESS_WRITE) == 0) {
			return (-API_ERR_ACCESS);
		}
		if (entity_arch(id) == ENTITY_ARCH_NB_DEVICE ||
			entity_arch(id) == ENTITY_ARCH_NB_INTERFACE) {
			if (!proc || !proc->kusr_auth) {
				return (-API_ERR_PERM);
			}
		}
		ret = entity_access(proc, id, ENTITY_ACCESS_WRITE);
		if (ret != 0) {
			return (ret);
		}
		ret = entity_copy_user_string((const char *)uarg, name,
			sizeof(name));
		if (ret != 0) {
			return (ret);
		}
		if (!entity_ns_is_path(name)) {
			return (-API_ERR_BAD_VALUE);
		}
		if (entity_ns_kernel_reserved(name) &&
			(proc == NULL || !proc->kusr_auth)) {
			return (-API_ERR_PERM);
		}
		return (entity_ns_bind(name, id));
	}
	case ENTITY_CTL_UNBIND:
		if ((access & ENTITY_ACCESS_WRITE) == 0) {
			return (-API_ERR_ACCESS);
		}
		if (entity_arch(id) == ENTITY_ARCH_NB_DEVICE ||
			entity_arch(id) == ENTITY_ARCH_NB_INTERFACE) {
			if (!proc || !proc->kusr_auth) {
				return (-API_ERR_PERM);
			}
		}
		ret = entity_access(proc, id, ENTITY_ACCESS_WRITE);
		if (ret != 0) {
			return (ret);
		}
		return (entity_ns_unbind_id(id));
	case ENTITY_CTL_DELETE:
		if ((access & ENTITY_ACCESS_WRITE) == 0) {
			return (-API_ERR_ACCESS);
		}
		if (entity_arch(id) == ENTITY_ARCH_NB_DEVICE ||
			entity_arch(id) == ENTITY_ARCH_NB_INTERFACE) {
			if (!proc || !proc->kusr_auth) {
				return (-API_ERR_PERM);
			}
		}
		ret = entity_access(proc, id, ENTITY_ACCESS_WRITE);
		if (ret != 0) {
			return (ret);
		}
		ret = entity_destroy(id);
		if (ret != 0) {
			return (ret);
		}
		return (entity_handle_drop(proc, handle, 0));
	case ENTITY_CTL_GET_FLAGS: {
		u32	flags;

		if (!uarg || !is_user_address(uarg, sizeof(flags)) ||
			!user_range_fault_in(uarg, sizeof(flags), 1)) {
			return (-API_ERR_BAD_ADDR);
		}
		ret = entity_handle_get_flags(proc, handle, &flags);
		if (ret != 0) {
			return (ret);
		}
		if (copyout(&flags, uarg, sizeof(flags)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		return (0);
	}
	case ENTITY_CTL_SET_FLAGS: {
		u32	flags;

		if (!uarg || !is_user_address(uarg, sizeof(flags)) ||
			!user_range_fault_in(uarg, sizeof(flags), 0)) {
			return (-API_ERR_BAD_ADDR);
		}
		if (copyin(uarg, &flags, sizeof(flags)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		return (entity_handle_set_flags(proc, handle, flags));
	}
	case ENTITY_CTL_IOCTL: {
		struct api_entity_ioctl	io;

		if (!uarg || !is_user_address(uarg, sizeof(io)) ||
			!user_range_fault_in(uarg, sizeof(io), 0)) {
			return (-API_ERR_BAD_ADDR);
		}
		if (copyin(uarg, &io, sizeof(io)) != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		return (io_handle_control(proc, handle, io.cmd,
			(void *)io.arg));
	}
	default:
		return (-API_ERR_NOT_SUPPORTED);
	}
}

int
api_entity_ctl(int handle, u32 op, void *argument)
{
	entity_id_t id;
	u32 access;
	int error;

	error = entity_handle_pin(process_current(), handle, &id, &access);
	if (error != 0) {
		return (error);
	}
	error = api_entity_ctl_inner(handle, op, argument);
	entity_release(id);
	return (error);
}
