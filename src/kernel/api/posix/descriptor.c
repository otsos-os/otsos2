/* !DEFINES!

$define %type posix_fd_t as a descriptor slot referencing an open-file entity
$define %type posix_fd_info_t as copied descriptor identity and metadata

$define %func posix_file_access as function with args int flags
$define %func posix_file_install as function with args vnode_t *vn, int flags
$define %func posix_fd_retain_locked as function with args posix_fd_t *fd
$define %func posix_fd_retain as function with args posix_fd_t *fd
$define %func posix_fd_pin_locked as function with args struct process *, int,
	posix_fd_t *
$define %func posix_fd_pin as function with args struct process *proc, int fd,
	posix_fd_t *snapshot
$define %func posix_fd_list as function with args struct process *, u32,
	posix_fd_info_t *, u32, u32 *
$define %func posix_fd_snapshot as function with args struct process *, int,
	u64, posix_fd_info_t *, char *, size_t
$define %func posix_fd_publish as function with args struct process *proc,
	posix_fd_t *prepared, int count, int *indices
$define %func posix_fd_replace as function with args struct process *proc, int
	first, posix_fd_t *prepared, int count
$define %func posix_fd_duplicate as function with args struct process *proc, int
	source, int minimum, int target, int cloexec
$define %func posix_fd_close as function with args struct process *proc, int fd
$define %func posix_fd_unpin as procedure with args posix_fd_t *snapshot
$define %func posix_fd_release as procedure with args struct process *proc,
	posix_fd_t *fd

*/

/* !SPACE!

$space %internal posix_file_access
$space %export posix_file_install
$space %internal posix_fd_retain_locked
$space %export posix_fd_retain
$space %export posix_fd_pin, posix_fd_pin_locked
$space %export posix_fd_list, posix_fd_snapshot
$space %export posix_fd_publish
$space %export posix_fd_replace
$space %export posix_fd_duplicate
$space %export posix_fd_close
$space %export posix_fd_unpin
$space %export posix_fd_release

*/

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

#include <kernel/api/posix/posix.h>
#include <kernel/api/posix/io_entity.h>
#include <kernel/api/posix/posix_socket.h>
#include <kernel/api/posix/epoll/epoll.h>
#include <kernel/api/api.h>
#include <kernel/event/event.h>
#include <kernel/process.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>

/* Entity refs pin backing memory. FDS counts actual descriptors separately:
 * an epoll interest pins its target but must not keep that target open after
 * its final descriptor closes. Metadata updates share event_lock with ctl.
 */
static u32
posix_file_access(int flags)
{
	if ((flags & 3) == POSIX_O_RDONLY) {
		return (ENTITY_ACCESS_READ);
	}
	if ((flags & 3) == POSIX_O_WRONLY) {
		return (ENTITY_ACCESS_WRITE);
	}
	return (ENTITY_ACCESS_DEFAULT);
}

u64
posix_file_install(vnode_t *vn, int flags)
{
	u64	id;

	id = entity_io_create_raw(
		vn->type == VCHR ? ENTITY_ARCH_VNODE : ENTITY_ARCH_FILE, 0);
	if (!id) {
		return (0);
	}
	entity_io_set_ptr(id, ENTITY_IO_PTR_BACKING, vn);
	entity_io_set_i32(id, ENTITY_IO_I32_FLAGS,
		flags & ~(POSIX_O_CREAT | POSIX_O_EXCL | POSIX_O_CLOEXEC |
				POSIX_O_DIRECTORY | POSIX_O_NOFOLLOW |
				POSIX_O_LARGEFILE));
	entity_set_data(id, POSIX_FILE_FDS, 1);
	if (io_handle_opened(id, posix_file_access(flags)) != 0) {
		/* Failure keeps the vnode owned by the caller. */
		entity_io_set_ptr(id, ENTITY_IO_PTR_BACKING, NULL);
		entity_destroy(id);
		return (0);
	}
	return (id);
}

static int
posix_fd_retain_locked(posix_fd_t *fd)
{
	u64	count;
	int error;

	if (fd->entity) {
		error = entity_retain_checked(fd->entity);
		if (error != 0) {
			return (-POSIX_ENOMEM);
		}
		count = 0;
		(void)entity_get_data(fd->entity, POSIX_FILE_FDS, &count);
		entity_set_data(fd->entity, POSIX_FILE_FDS, count + 1);
	} else if (fd->vnode) {
		vnode_acquire(fd->vnode);
	}
	return (0);
}

int
posix_fd_retain(posix_fd_t *fd)
{
	int error;

	if (event_lock_owned()) {
		return (posix_fd_retain_locked(fd));
	}
	event_lock();
	error = posix_fd_retain_locked(fd);
	event_unlock();
	return (error);
}

int
posix_fd_pin_locked(struct process *proc, int fd, posix_fd_t *snapshot)
{
	posix_fd_t	*slot;
	int		ret;

	memset(snapshot, 0, sizeof(*snapshot));
	slot = posix_get_fd(proc, fd);
	ret = -POSIX_EBADF;
	if (slot && slot->vnode &&
		!__atomic_load_n(&proc->resources_closing, __ATOMIC_ACQUIRE)) {
		*snapshot = *slot;
		if (slot->entity) {
			(void)entity_io_i32(slot->entity, ENTITY_IO_I32_FLAGS,
				&snapshot->flags);
		}
		if (slot->entity) {
			ret = entity_retain_checked(slot->entity) == 0
				      ? 0
				      : -POSIX_EBADF;
		} else {
			vnode_acquire(slot->vnode);
			ret = 0;
		}
	}
	if (ret) {
		memset(snapshot, 0, sizeof(*snapshot));
	}
	return (ret);
}

int
posix_fd_pin(struct process *proc, int fd, posix_fd_t *snapshot)
{
	int result;

	event_lock();
	result = posix_fd_pin_locked(proc, fd, snapshot);
	event_unlock();
	return (result);
}

int
posix_fd_list(struct process *proc, u32 start, posix_fd_info_t *entries,
    u32 maximum, u32 *count)
{
	posix_fd_info_t	*info;
	posix_fd_t	*slot;
	u32		index, seen;

	if (proc == NULL || count == NULL ||
	    (maximum != 0 && entries == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	*count = 0;
	seen = 0;
	event_lock();
	if (__atomic_load_n(&proc->resources_closing, __ATOMIC_ACQUIRE)) {
		event_unlock();
		return (0);
	}
	for (index = 0; index < MAX_POSIX_FDS && *count < maximum; index++) {
		slot = &proc->posix_fds[index];
		if (!slot->used || slot->vnode == NULL || seen++ < start) {
			continue;
		}
		info = &entries[*count];
		memset(info, 0, sizeof(*info));
		info->fd = (int)index;
		info->entity = slot->entity;
		info->cloexec = slot->cloexec;
		info->flags = slot->flags;
		if (slot->entity != 0) {
			(void)entity_io_i32(slot->entity, ENTITY_IO_I32_FLAGS,
			    &info->flags);
		}
		(*count)++;
	}
	event_unlock();
	return (0);
}

int
posix_fd_snapshot(struct process *proc, int fd, u64 identity,
    posix_fd_info_t *info, char *target, size_t target_size)
{
	posix_stat_t	stat;
	posix_fd_info_t	copied;
	posix_fd_t	pin;
	posix_fd_t	*slot;
	vnode_t		*backing;
	const char	*path;
	u64		object, position_owner;
	int		ret, length, archetype;

	if (proc == NULL || (target != NULL && target_size == 0)) {
		return (-API_ERR_BAD_VALUE);
	}
	if (info != NULL) {
		memset(info, 0, sizeof(*info));
	}
	if (target != NULL) {
		target[0] = '\0';
	}
	ret = posix_fd_pin(proc, fd, &pin);
	if (ret != 0) {
		return (-API_ERR_NOT_FOUND);
	}
	memset(&copied, 0, sizeof(copied));
	copied.fd = fd;
	copied.entity = pin.entity;
	ret = -API_ERR_NOT_FOUND;
	event_lock();
	slot = posix_get_fd(proc, fd);
	if (slot != NULL && slot->entity == pin.entity &&
	    slot->vnode == pin.vnode &&
	    (identity == 0 || identity == pin.entity) &&
	    !__atomic_load_n(&proc->resources_closing, __ATOMIC_ACQUIRE)) {
		copied.flags = pin.flags;
		copied.cloexec = slot->cloexec;
		copied.position = slot->offset;
		if (pin.entity != 0) {
			(void)entity_io_i32(pin.entity, ENTITY_IO_I32_FLAGS,
			    &copied.flags);
		}
		ret = 0;
	}
	event_unlock();
	if (ret != 0 || (info == NULL && target == NULL)) {
		posix_fd_unpin(&pin);
		return (ret);
	}
	backing = pin.vnode;
	object = posix_io_vnode_entity(backing);
	archetype = object != 0 ? entity_arch(object) : 0;
	if (archetype == ENTITY_ARCH_FILE || archetype == ENTITY_ARCH_VNODE) {
		backing = entity_io_ptr(object, ENTITY_IO_PTR_BACKING);
		if (backing == NULL) {
			posix_fd_unpin(&pin);
			return (-API_ERR_NOT_FOUND);
		}
	}
	if (info != NULL) {
		copied.mount_id = backing->mount_id;
		position_owner = object != 0 ? object : pin.entity;
		if (position_owner != 0 &&
		    (object == 0 || archetype == ENTITY_ARCH_FILE ||
		    archetype == ENTITY_ARCH_VNODE)) {
			(void)entity_get_data(position_owner, ENTITY_IO_DATA_OFFSET,
			    &copied.position);
		}
		memset(&stat, 0, sizeof(stat));
		if (vnode_stat(backing, &stat) == 0 && stat.st_ino != 0) {
			copied.inode = stat.st_ino;
		} else {
			copied.inode = object != 0 ? object : pin.entity;
		}
	}
	if (target != NULL) {
		path = backing->path;
		if (path != NULL) {
			length = snprintf(target, target_size, "%s", path);
		} else if (backing->type == VPIPE ||
		    archetype == ENTITY_ARCH_PIPE) {
			length = snprintf(target, target_size, "pipe:[%llu]",
			    object != 0 ? object : pin.entity);
		} else if (backing->type == VSOCK) {
			length = snprintf(target, target_size, "socket:[%llu]",
			    pin.entity);
		} else {
			length = snprintf(target, target_size, "anon_inode:[%s]",
			    backing->name[0] != '\0' ? backing->name : "io");
		}
		if (length < 0 || (size_t)length >= target_size) {
			ret = -API_ERR_TOO_BIG;
		}
	}
	posix_fd_unpin(&pin);
	if (ret == 0 && info != NULL) {
		*info = copied;
	}
	return (ret);
}

/* Prepared descriptions own their references before publication. The table
 * consumes all prepared rows together on success; failure leaves them owned
 * by the caller. Exit sets resources_closing before its table snapshot.
 */
int
posix_fd_publish(struct process *proc, posix_fd_t *prepared, int count,
	int *indices)
{
	int index, found, slot, error;

	if (proc == NULL || prepared == NULL || indices == NULL || count <= 0 ||
		count > MAX_POSIX_FDS) {
		return (-POSIX_EINVAL);
	}
	for (index = 0; index < count; index++) {
		if (!prepared[index].used || prepared[index].vnode == NULL) {
			return (-POSIX_EINVAL);
		}
	}
	event_lock();
	error = __atomic_load_n(&proc->resources_closing, __ATOMIC_ACQUIRE)
			? -POSIX_ESRCH
			: 0;
	found = 0;
	for (slot = 0; error == 0 && slot < MAX_POSIX_FDS; slot++) {
		if (!proc->posix_fds[slot].used) {
			indices[found++] = slot;
			if (found == count) {
				break;
			}
		}
	}
	if (error == 0 && found != count) {
		error = -POSIX_EMFILE;
	}
	if (error == 0) {
		for (index = 0; index < count; index++) {
			proc->posix_fds[indices[index]] = prepared[index];
			memset(&prepared[index], 0, sizeof(prepared[index]));
		}
	}
	event_unlock();
	return (error);
}

int
posix_fd_replace(struct process *proc, int first, posix_fd_t *prepared,
	int count)
{
	posix_fd_t *retired;
	int index, error;

	if (proc == NULL || prepared == NULL || first < 0 || count <= 0 ||
		count > MAX_POSIX_FDS - first) {
		return (-POSIX_EINVAL);
	}
	retired = kmem_calloc(count, sizeof(*retired));
	if (retired == NULL) {
		return (-POSIX_ENOMEM);
	}
	event_lock();
	error = __atomic_load_n(&proc->resources_closing, __ATOMIC_ACQUIRE)
			? -POSIX_ESRCH
			: 0;
	if (error == 0) {
		for (index = 0; index < count; index++) {
			retired[index] = proc->posix_fds[first + index];
			proc->posix_fds[first + index] = prepared[index];
			memset(&prepared[index], 0, sizeof(prepared[index]));
		}
	}
	event_unlock();
	for (index = 0; index < count; index++) {
		posix_fd_release(proc, &retired[index]);
	}
	kmem_free(retired);
	return (error);
}

int
posix_fd_duplicate(struct process *proc, int source, int minimum, int target,
	int cloexec)
{
	posix_fd_t retired, duplicate;
	posix_fd_t *slot;
	int error;

	memset(&retired, 0, sizeof(retired));
	if (proc == NULL || minimum < 0 || minimum >= MAX_POSIX_FDS ||
		target >= MAX_POSIX_FDS) {
		return (-POSIX_EBADF);
	}
	event_lock();
	slot = posix_get_fd(proc, source);
	error = slot != NULL && !__atomic_load_n(&proc->resources_closing,
					__ATOMIC_ACQUIRE)
			? 0
			: -POSIX_EBADF;
	if (error == 0 && target == source) {
		event_unlock();
		return (target);
	}
	if (error == 0 && target < 0) {
		for (target = minimum; target < MAX_POSIX_FDS; target++) {
			if (!proc->posix_fds[target].used) {
				break;
			}
		}
		if (target == MAX_POSIX_FDS) {
			error = -POSIX_EMFILE;
		}
	}
	if (error == 0) {
		duplicate = *slot;
		error = posix_fd_retain_locked(&duplicate);
		if (error == 0) {
			retired = proc->posix_fds[target];
			duplicate.cloexec = cloexec != 0;
			proc->posix_fds[target] = duplicate;
		}
	}
	event_unlock();
	posix_fd_release(proc, &retired);
	return (error != 0 ? error : target);
}

int
posix_fd_close(struct process *proc, int fd)
{
	posix_fd_t closing;
	posix_fd_t *slot;

	event_lock();
	slot = posix_get_fd(proc, fd);
	if (slot == NULL) {
		event_unlock();
		return (-POSIX_EBADF);
	}
	closing = *slot;
	memset(slot, 0, sizeof(*slot));
	event_unlock();
	posix_fd_release(proc, &closing);
	return (0);
}

void
posix_fd_unpin(posix_fd_t *snapshot)
{
	if (snapshot->entity) {
		entity_release(snapshot->entity);
	} else if (snapshot->vnode) {
		vnode_release(snapshot->vnode);
	}
	memset(snapshot, 0, sizeof(*snapshot));
}

void
posix_fd_release(struct process *proc, posix_fd_t *fd)
{
	posix_fd_t	closing;
	u64		count;

	if (!proc) {
		return;
	}
	event_lock();
	if (!fd->used) {
		event_unlock();
		return;
	}
	closing = *fd;
	memset(fd, 0, sizeof(*fd));
	count = 0;
	if (closing.entity) {
		entity_get_data(closing.entity, POSIX_FILE_FDS, &count);
		if (count) {
			entity_set_data(closing.entity, POSIX_FILE_FDS,
				--count);
		}
	}
	event_unlock();
	if (closing.entity && !count) {
		io_handle_closed(closing.entity,
			posix_file_access(closing.flags));
		posix_io_vnode_closed(closing.vnode);
		if (closing.vnode != NULL && closing.vnode->type == VSOCK) {
			posix_socket_vnode_closed(closing.vnode);
		}
		posix_epoll_file_closed(closing.entity);
	}
	/* File destructors run outside event_lock. */
	posix_fd_unpin(&closing);
}
