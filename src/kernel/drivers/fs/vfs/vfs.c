/*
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

/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type s64 as 64 bit signed
$define %type int as 32 bit signed
$define %type char as 8 bit signed
$define %type vfs_dirent_t as VFS directory entry
$define %type vnode_t as VFS vnode
$define %type event_watch_t as resource readiness consumer subscription
$define %type vfs_back_ops as backend operation table forward declaration
$define %type posix_stat_t as POSIX stat fields
$define %type vfs_attr_t as mutable VFS file attributes
$define %type vfs_mount_info_t as copied mount identity, path and policy
$define %type vfs_type_info_t as copied backend name and device requirement

$define %func vfs_init as procedure with args void
$define %func vfs_is_initialized as function with args void
$define %func vfs_mount as function with args
	const char *, const struct vfs_back_ops *
$define %func vfs_mount_source as function with args const char *,
	const char *, const char *, u64
$define %func vfs_create_socket as function with args const char *
$define %func vnode_append as function with args vnode_t *, const void *,
	u64, u64 *
$define %func vnode_resize as function with args vnode_t *, u64
$define %func vnode_sync as function with args vnode_t *
$define %func vfs_mount_named as function with args
	const char *, const char *, u64
$define %func vfs_umount as function with args const char *
$define %func vfs_unmount as function with args const char *
$define %func vfs_mount_can_exec as function with args const char *
$define %func vnode_alloc as function with args int, const char *
$define %func vnode_acquire as function with args vnode_t *
$define %func vnode_release as procedure with args vnode_t *
$define %func vfs_stat_access as function with args const posix_stat_t *, u32
$define %func vnode_access as function with args vnode_t *, u32
$define %func vfs_stat_setattr as function with args const posix_stat_t *,
	const vfs_attr_t *
$define %func vnode_can_exec as function with args vnode_t *
$define %func vnode_check_write as function with args vnode_t *
$define %func vnode_can_mmap as function with args vnode_t *
$define %func vfs_mount_list as function with args
	u32, vfs_mount_info_t *, u32, u32 *
$define %func vfs_type_list as function with args
	u32, vfs_type_info_t *, u32, u32 *
$define %func vnode_submit_view as function with args vnode_t *,
	struct vnode_request *, void *
$define %func vnode_submit as function with args vnode_t *,
	struct vnode_request *
$define %func vnode_read_committed as function with args vnode_t *, void *,
	u64, u64
$define %func vnode_listdir_chunk as function with args vnode_t *, u32,
	vfs_dirent_t *, u32, u32 *
$define %func vnode_uio as function with args vnode_t *, struct uio *,
	enum vnode_operation, u64 *
$define %func vnode_read as function with args vnode_t *, void *, u64, u64
$define %func vnode_write as function with args
	vnode_t *, const void *, u64, u64
$define %func vnode_stat as function with args vnode_t *, posix_stat_t *
$define %func vnode_setattr as function with args
	vnode_t *, const vfs_attr_t *
$define %func vnode_readdir as function with args vnode_t *, u32, char *, int *
$define %func vnode_listdir as function with args
	vnode_t *, u32, vfs_dirent_t *, u32, u32 *
$define %func vnode_ioctl as function with args vnode_t *, u64, void *
$define %func vnode_readlink as function with args vnode_t *, char *, size_t
$define %func vnode_fsinfo as function with args vnode_t *, vfs_fsinfo_t *
$define %func vnode_poll as function with args vnode_t *, event_watch_t *
$define %func vfs_resolve as function with args const char *, vnode_t **
$define %func vfs_resolve_nofollow as function with args
	const char *, vnode_t **
$define %func vfs_create_file as function with args const char *
$define %func vfs_mkdir as function with args const char *
$define %func vfs_rmdir as function with args const char *
$define %func vfs_unlink as function with args const char *
$define %func vfs_rename as function with args const char *, const char *
$define %func vfs_truncate as function with args const char *, u64
$define %func vfs_symlink as function with args const char *, const char *
$define %func vfs_link as function with args const char *, const char *
$define %func vfs_readlink as function with args const char *, char *, size_t
$define %func vfs_setattr as function with args
	const char *, const vfs_attr_t *
$define %func vfs_chdir as function with args const char *
$define %func vfs_getcwd as function with args char *, u32
$define %func vfs_read_file_full as function with args
	const char *, u8 *, u32, u32 *
$define %func vfs_write_file as function with args const char *, const u8 *, u32

*/

/* !SPACE!

$space %export vfs_init, vfs_is_initialized
$space %export vfs_mount_source, vfs_create_socket, vnode_append, vnode_resize
$space %internal vnode_submit
$space %export vnode_sync, vnode_submit_view, vnode_read_committed
$space %export vnode_listdir_chunk
$space %export vfs_mount, vfs_mount_named
$space %export vfs_umount, vfs_unmount, vfs_mount_can_exec
$space %export vfs_stat_access, vnode_access, vfs_stat_setattr
$space %export vnode_alloc, vnode_acquire, vnode_release, vnode_can_exec
$space %export vnode_check_write, vnode_can_mmap
$space %export vfs_mount_list, vfs_type_list
$space %export vnode_uio, vnode_read, vnode_write, vnode_stat, vnode_setattr
$space %export vnode_readdir
$space %export vnode_listdir, vnode_ioctl, vnode_readlink
$space %export vnode_fsinfo
$space %export vnode_poll
$space %export vfs_resolve, vfs_resolve_nofollow, vfs_create_file
$space %export vfs_mkdir, vfs_rmdir, vfs_unlink, vfs_rename
$space %export vfs_truncate, vfs_symlink, vfs_link, vfs_readlink
$space %export vfs_setattr
$space %export vfs_chdir, vfs_getcwd
$space %export vfs_read_file_full, vfs_write_file

*/

#include <kernel/api/posix/posix.h>
#include <kernel/api/errno.h>
#include <kernel/drivers/fs/vfs/back/vfs_back.h>
#include <kernel/io/io.h>
#include <kernel/io/uio.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/drivers/newbus/newbus.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>
#include <kernel/process.h>

static int	vfs_initialized;

void
vfs_init(void)
{
	if (vfs_initialized) {
		return;
	}

	if (vfs_back_init() != 0) {
		drivers_log("[VFS] backend init failed\n");
		return;
	}

	vfs_initialized = 1;
	drivers_log("[VFS] initialized (dynamic vnodes)\n");
}

static void
vfs_core_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "vfs_core", 0) == NULL) {
		(void)device_add_child(parent, "vfs_core", 0);
	}
}

static int
vfs_core_attach(device_t dev)
{
	(void)dev;
	vfs_init();
	return (vfs_is_initialized() ? 0 : -1);
}

static devclass_t vfs_core_devclass = {
	.name		= "vfs",
	.maxunit	= 1,
};

static driver_t vfs_core_driver = {
	.name		= "vfs_core",
	.identify	= vfs_core_identify,
	.probe		= NULL,
	.attach		= vfs_core_attach,
};

PSEUDO_DRIVER_MODULE(vfs_core, vfs_core_driver,
    vfs_core_devclass, NEWBUS_PASS_FILESYSTEM, NEWBUS_ORDER_FIRST);

int
vfs_is_initialized(void)
{
	return (vfs_initialized);
}

int
vfs_mount(const char *path, const struct vfs_back_ops *ops)
{
	vnode_t	*vn;
	int	ret;

	if (!vfs_initialized || !path || !ops || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	if (strcmp(path, "/") == 0) {
		return (-API_ERR_BUSY);
	}
	ret = vfs_resolve_nofollow(path, &vn);
	if (ret != 0) {
		return (ret);
	}
	if (!vn) {
		return (-API_ERR_NOT_FOUND);
	}
	if (vn->type != VDIR) {
		vnode_release(vn);
		return (-API_ERR_NOT_DIR);
	}

	vnode_release(vn);
	return (vfs_back_mount(path, ops));
}

int
vfs_mount_named(const char *path, const char *fstype, u64 flags)
{
	return (vfs_mount_source(NULL, path, fstype, flags));
}

int
vfs_mount_source(struct disk *disk, const char *path, const char *fstype,
    u64 flags)
{
	if (!vfs_initialized || path == NULL || fstype == NULL ||
	    path[0] != '/' || fstype[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	if ((flags & ~VFS_MNT_SUPPORTED) != 0) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	return (vfs_back_mount_named(disk, path, fstype, flags));
}

int
vfs_umount(const char *path)
{
	if (!vfs_initialized || !path || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	return (vfs_back_umount(path));
}

int
vfs_unmount(const char *path)
{
	return (vfs_umount(path));
}

int
vfs_mount_can_exec(const char *path)
{
	vnode_t	*vn;
	int	ok, ret;

	if (!vfs_initialized || !path || path[0] == '\0') {
		return (0);
	}
	ret = vfs_resolve(path, &vn);
	if (ret != 0 || !vn) {
		return (0);
	}
	ok = vnode_can_exec(vn);
	vnode_release(vn);
	return (ok);
}

vnode_t *
vnode_alloc(int type, const char *name)
{
	vnode_t	*vn;
	int	i;

	vn = kmem_calloc(1, sizeof(*vn));
	if (vn == NULL) {
		return (NULL);
	}

	vn->type = type;
	vn->refcount = 1;
	vn->data_owned = 0;
	vn->uid = 0;
	vn->gid = 0;

	if (name) {
		for (i = 0; i < VFS_NAME_MAX - 1 && name[i] != '\0'; i++) {
			vn->name[i] = name[i];
		}
		vn->name[i] = '\0';
	}

	switch (type) {
	case VREG:
		vn->mode = POSIX_S_IFREG | 0644;
		break;
	case VDIR:
		vn->mode = POSIX_S_IFDIR | 0755;
		break;
	case VCHR:
		vn->mode = POSIX_S_IFCHR | 0666;
		break;
	case VPIPE:
		vn->mode = POSIX_S_IFIFO | 0600;
		break;
	case VLNK:
		vn->mode = POSIX_S_IFLNK | 0777;
		break;
	case VSOCK:
		vn->mode = POSIX_S_IFSOCK | 0600;
		break;
	default:
		vn->mode = 0;
		break;
	}

	return (vn);
}

vnode_t *
vnode_acquire(vnode_t *vn)
{
	int	references, desired;

	if (vn == NULL) {
		return (NULL);
	}
	references = __atomic_load_n(&vn->refcount, __ATOMIC_RELAXED);
	while (references > 0) {
		if (__builtin_add_overflow(references, 1, &desired)) {
			return (NULL);
		}
		if (__atomic_compare_exchange_n(&vn->refcount, &references,
		    desired, 0, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) {
			return (vn);
		}
	}
	return (NULL);
}

void
vnode_release(vnode_t *vn)
{
	int	references;

	if (vn == NULL) {
		return;
	}

	references = __atomic_load_n(&vn->refcount, __ATOMIC_RELAXED);
	do {
		if (references <= 0) {
			return;
		}
	} while (!__atomic_compare_exchange_n(&vn->refcount, &references,
	    references - 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED));
	if (references != 1) {
		return;
	}

	if (vn->release_fn) {
		vn->release_fn(vn);
	}
	if (vn->data_owned && vn->data) {
		kmem_free(vn->data);
	}
	kmem_free(vn->path);
	vfs_back_vnode_unpin(vn);
	kmem_free(vn);
}

/* access uses the Unix read/write/search bits: 4, 2 and 1. */
int
vfs_stat_access(const posix_stat_t *stat, u32 access)
{
	process_t *proc;
	u32 mode;

	if (stat == NULL || (access & ~7U) != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	proc = process_current();
	if (proc == NULL || proc_has_privilege(proc)) {
		if ((access & 1) != 0 &&
		    (stat->st_mode & POSIX_S_IFMT) != POSIX_S_IFDIR &&
		    (stat->st_mode & 0111) == 0) {
			return (-API_ERR_ACCESS);
		}
		return (0);
	}
	if (proc == NULL) {
		return (-API_ERR_ACCESS);
	}
	mode = stat->st_mode;
	if (proc->euid == stat->st_uid) {
		mode >>= 6;
	} else if (proc->egid == stat->st_gid) {
		mode >>= 3;
	}
	return ((mode & access) == access ? 0 : -API_ERR_ACCESS);
}

int
vnode_access(vnode_t *vn, u32 access)
{
	posix_stat_t stat;
	int error;

	error = vnode_stat(vn, &stat);
	return (error != 0 ? error : vfs_stat_access(&stat, access));
}

int
vfs_stat_setattr(const posix_stat_t *stat, const vfs_attr_t *attr)
{
	process_t *proc;

	proc = process_current();
	if (proc == NULL || proc_has_privilege(proc)) {
		return (0);
	}
	if (proc == NULL || proc->euid != stat->st_uid ||
	    ((attr->mask & VFS_ATTR_UID) != 0 && attr->uid != stat->st_uid) ||
	    ((attr->mask & VFS_ATTR_GID) != 0 && attr->gid != stat->st_gid &&
	    attr->gid != proc->egid)) {
		return (-API_ERR_PERM);
	}
	if ((attr->mask & VFS_ATTR_MODE) != 0 &&
	    (attr->mode & POSIX_S_ISGID) != 0 &&
	    (((attr->mask & VFS_ATTR_GID) != 0 ? attr->gid : stat->st_gid) !=
	    proc->egid)) {
		return (-API_ERR_PERM);
	}
	return (0);
}

int
vnode_can_exec(vnode_t *vn)
{
	if (!vfs_initialized || !vn) {
		return (0);
	}
	return (vn->type == VREG &&
	    vfs_back_mount_can_exec_id(vn->mount_id) &&
	    vnode_access(vn, 1) == 0);
}

int
vnode_check_write(vnode_t *vn)
{
	int	error;

	if (vn == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	if (vn->mount_id != 0 && (vn->type == VREG || vn->type == VDIR ||
	    vn->type == VLNK)) {
		error = vfs_back_tx_check_mount(vn->mount_id);
		if (error != 0) {
			return (error);
		}
	}
	return (vfs_back_mount_check_write(vn->mount_id));
}

int
vnode_can_mmap(vnode_t *vn)
{
	return (vn != NULL && vn->type == VREG &&
	    (vn->flags & VNODE_F_NOMMAP) == 0);
}

int
vfs_mount_list(u32 start, vfs_mount_info_t *entries, u32 maximum,
    u32 *count)
{
	return (vfs_back_mount_list(start, entries, maximum, count));
}

int
vfs_type_list(u32 start, vfs_type_info_t *entries, u32 maximum,
    u32 *count)
{
	return (vfs_back_type_list(start, entries, maximum, count));
}

int
vnode_submit_view(vnode_t *vn, struct vnode_request *request, void *view)
{
	struct io_execution	execution;
	int			error;

	error = io_execution_enter(&execution);
	if (error == 0) {
		error = vn->submit(vn, view, request);
		io_execution_leave(&execution);
	}
	return (error);
}

static int
vnode_submit(vnode_t *vn, struct vnode_request *request)
{
	struct vfs_transaction	*view;
	entity_id_t		pin;
	int			error;

	pin = vfs_back_tx_pin(&view);
	error = vnode_submit_view(vn, request,
	    vfs_back_tx_view(view, vn->mount_id));
	if (pin != 0) {
		entity_release(pin);
	}
	return (error);
}

int
vnode_uio(vnode_t *vn, struct uio *uio, enum vnode_operation operation,
    u64 *offset)
{
	struct vnode_request	request;
	int			error;

	if (!vn || !vn->submit || !(vn->flags & VNODE_F_UIO) ||
	    !uio || !offset) {
		return (-API_ERR_BAD_VALUE);
	}
	if (operation == VNODE_READ) {
		if (!vfs_back_mount_can_read(vn->mount_id)) {
			return (-API_ERR_ACCESS);
		}
	} else if (operation == VNODE_WRITE || operation == VNODE_APPEND) {
		error = vnode_check_write(vn);
		if (error != 0) {
			return (error);
		}
	} else {
		return (-API_ERR_BAD_VALUE);
	}
	request = (struct vnode_request){ .uio = uio, .offset = *offset,
	    .length = uio->resid, .operation = operation };
	error = vnode_submit(vn, &request);
	if (error >= 0 && operation == VNODE_APPEND) {
		*offset = request.offset;
	}
	return (error);
}

int
vnode_read_committed(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	struct vnode_request	request;

	if (vn == NULL || buf == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!vfs_back_mount_can_read(vn->mount_id)) {
		return (-API_ERR_ACCESS);
	}
	if (vn->submit != NULL) {
		request = (struct vnode_request){ .output = buf,
		    .length = count, .offset = offset,
		    .operation = VNODE_READ };
		return (vnode_submit_view(vn, &request, NULL));
	}
	return (vn->read_fn != NULL ? vn->read_fn(vn, buf, count, offset) :
	    -API_ERR_NOT_SUPPORTED);
}

int
vnode_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	struct vnode_request	request;

	if (vn == NULL || vn->submit == NULL) {
		return (vnode_read_committed(vn, buf, count, offset));
	}
	if (buf == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!vfs_back_mount_can_read(vn->mount_id)) {
		return (-API_ERR_ACCESS);
	}
	request = (struct vnode_request){ .output = buf, .length = count,
	    .offset = offset, .operation = VNODE_READ };
	return (vnode_submit(vn, &request));
}

int
vnode_write(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	struct vnode_request	request;
	int			ret;

	if (!vn || !buf) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vnode_check_write(vn);
	if (ret != 0) {
		return (ret);
	}
	if (vn->submit != NULL) {
		request = (struct vnode_request){ .input = buf,
		    .length = count, .offset = offset,
		    .operation = VNODE_WRITE };
		return (vnode_submit(vn, &request));
	}
	if (!vn->write_fn) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	return (vn->write_fn(vn, buf, count, offset));
}

int
vnode_append(vnode_t *vn, const void *buf, u64 count, u64 *offset)
{
	posix_stat_t		stat;
	struct vnode_request	request;
	int			error;

	if (buf == NULL || offset == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	error = vnode_check_write(vn);
	if (error != 0) {
		return (error);
	}
	if (vn->submit != NULL) {
		request = (struct vnode_request){ .input = buf,
		    .length = count, .operation = VNODE_APPEND };
		error = vnode_submit(vn, &request);
		if (error >= 0) {
			*offset = request.offset;
		}
		return (error);
	}
	error = vnode_stat(vn, &stat);
	if (error != 0) {
		return (error);
	}
	*offset = stat.st_size;
	return (vnode_write(vn, buf, count, *offset));
}

int
vnode_resize(vnode_t *vn, u64 size)
{
	struct vnode_request	request;
	int			error;

	error = vnode_check_write(vn);
	if (error != 0) {
		return (error);
	}
	if (vn->submit != NULL) {
		request = (struct vnode_request){ .length = size,
		    .operation = VNODE_RESIZE };
		return (vnode_submit(vn, &request));
	}
	return (vn->path != NULL ? vfs_truncate(vn->path, size) :
	    -API_ERR_NOT_SUPPORTED);
}

int
vnode_sync(vnode_t *vn)
{
	struct vnode_request	request;

	if (vn == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!vfs_back_mount_can_read(vn->mount_id)) {
		return (-API_ERR_ACCESS);
	}
	if (vn->submit == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	request = (struct vnode_request){ .operation = VNODE_SYNC };
	return (vnode_submit(vn, &request));
}

int
vnode_stat(vnode_t *vn, posix_stat_t *st)
{
	struct vnode_request	request;

	if (!vn || !st) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!vfs_back_mount_can_read(vn->mount_id)) {
		return (-API_ERR_ACCESS);
	}

	if (vn->submit != NULL) {
		request = (struct vnode_request){ .output = st,
		    .operation = VNODE_STAT };
		return (vnode_submit(vn, &request));
	}
	if (vn->stat_fn) {
		return (vn->stat_fn(vn, st));
	}

	memset(st, 0, sizeof(posix_stat_t));
	st->st_mode = vn->mode;
	st->st_size = (s64)vn->size;
	st->st_blksize = 512;
	st->st_blocks = (s64)((vn->size + 511) / 512);
	st->st_nlink = 1;
	st->st_uid = vn->uid;
	st->st_gid = vn->gid;
	return (0);
}

int
vnode_setattr(vnode_t *vn, const vfs_attr_t *attr)
{
	posix_stat_t stat;
	struct vnode_request	request;
	int			ret;

	if (vn == NULL || attr == NULL || attr->mask == 0 ||
	    (attr->mask & ~VFS_ATTR_ALL) != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vnode_check_write(vn);
	if (ret != 0) {
		return (ret);
	}
	ret = vnode_stat(vn, &stat);
	if (ret == 0) {
		ret = vfs_stat_setattr(&stat, attr);
	}
	if (ret != 0) {
		return (ret);
	}
	if (vn->submit != NULL) {
		request = (struct vnode_request){ .input = attr,
		    .operation = VNODE_SETATTR };
		return (vnode_submit(vn, &request));
	}
	if (vn->setattr_fn == NULL) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	ret = vn->setattr_fn(vn, attr);
	if (ret == 0) {
		if ((attr->mask & VFS_ATTR_MODE) != 0) {
			vn->mode = (vn->mode & POSIX_S_IFMT) |
			    (attr->mode & ~POSIX_S_IFMT);
		}
		if ((attr->mask & VFS_ATTR_UID) != 0) {
			vn->uid = attr->uid;
		}
		if ((attr->mask & VFS_ATTR_GID) != 0) {
			vn->gid = attr->gid;
		}
	}
	return (ret);
}

int
vnode_readdir(vnode_t *vn, u32 index, char *name, int *type)
{
	vfs_dirent_t	entry;
	u32		count;
	int		ret;

	if (!vn || !name) {
		return (-API_ERR_BAD_VALUE);
	}
	if (vn->type != VDIR) {
		return (-API_ERR_NOT_DIR);
	}
	if (!vfs_back_mount_can_read(vn->mount_id)) {
		return (-API_ERR_ACCESS);
	}
	if (!vn->readdir_fn && !vn->listdir_fn && vn->submit == NULL) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (vn->readdir_fn) {
		return (vn->readdir_fn(vn, index, name, type));
	}

	memset(&entry, 0, sizeof(entry));
	count = 0;
	ret = vnode_listdir(vn, index, &entry, 1, &count);
	if (ret != 0) {
		return (ret);
	}
	if (count == 0) {
		return (0);
	}
	memcpy(name, entry.name, sizeof(entry.name));
	name[sizeof(entry.name) - 1] = '\0';
	if (type) {
		*type = entry.type;
	}
	return (1);
}

int
vnode_listdir(vnode_t *vn, u32 start, vfs_dirent_t *entries,
    u32 max_entries, u32 *count)
{
	char	name[VFS_NAME_MAX];
	u32	i, out;
	int	type, ret;

	if (!vn || !entries || !count) {
		return (-API_ERR_BAD_VALUE);
	}
	if (vn->type != VDIR) {
		return (-API_ERR_NOT_DIR);
	}
	if (!vfs_back_mount_can_read(vn->mount_id)) {
		return (-API_ERR_ACCESS);
	}

	*count = 0;
	if (max_entries == 0) {
		return (0);
	}
	memset(entries, 0, (size_t)max_entries * sizeof(*entries));
	if (vn->listdir_fn != NULL || vn->submit != NULL) {
		if (vn->path != NULL && strcmp(vn->path, "/") == 0) {
			return (vfs_back_list_root(vn, start, entries,
			    max_entries, count));
		}
		return (vnode_listdir_chunk(vn, start, entries, max_entries,
		    count));
	}
	if (!vn->readdir_fn) {
		return (-API_ERR_NOT_SUPPORTED);
	}

	out = 0;
	for (i = 0; i < max_entries; i++) {
		memset(name, 0, sizeof(name));
		type = 0;
		ret = vn->readdir_fn(vn, start + i, name, &type);
		if (ret < 0) {
			return (ret);
		}
		if (ret == 0) {
			break;
		}
		memset(&entries[out], 0, sizeof(entries[out]));
		memcpy(entries[out].name, name, sizeof(entries[out].name) - 1);
		entries[out].name[sizeof(entries[out].name) - 1] = '\0';
		entries[out].type = type;
		out++;
	}

	*count = out;
	return (0);
}

int
vnode_listdir_chunk(vnode_t *vn, u32 start, vfs_dirent_t *entries,
    u32 maximum, u32 *count)
{
	struct vnode_request	request;

	if (vn->submit != NULL) {
		request = (struct vnode_request){ .output = entries,
		    .entries = count, .offset = start, .length = maximum,
		    .operation = VNODE_LISTDIR };
		return (vnode_submit(vn, &request));
	}
	return (vn->listdir_fn(vn, start, entries, maximum, count));
}

int
vnode_ioctl(vnode_t *vn, u64 cmd, void *arg)
{
	if (!vn) {
		return (-POSIX_ENOTTY);
	}
	if (!vfs_back_mount_can_read(vn->mount_id)) {
		return (-API_ERR_ACCESS);
	}
	if (vn->ioctl_fn) {
		return (vn->ioctl_fn(vn, cmd, arg));
	}
	return (-POSIX_ENOTTY);
}

int
vnode_fsinfo(vnode_t *vn, vfs_fsinfo_t *info)
{
	if (vn == NULL || info == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	return (vfs_back_fsinfo(vn->mount_id, info));
}

int
vnode_readlink(vnode_t *vn, char *buf, size_t bufsize)
{
	struct vnode_request	request;

	if (!vn || !buf || bufsize == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if (vn->type != VLNK ||
	    (vn->readlink_fn == NULL && vn->submit == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!vfs_back_mount_can_read(vn->mount_id)) {
		return (-API_ERR_ACCESS);
	}
	if (vn->submit != NULL) {
		request = (struct vnode_request){ .output = buf,
		    .length = bufsize, .operation = VNODE_READLINK };
		return (vnode_submit(vn, &request));
	}
	return (vn->readlink_fn(vn, buf, bufsize));
}

int
vfs_resolve_nofollow(const char *path, vnode_t **out)
{
	return (vfs_back_resolve(path, out, 0));
}

int
vfs_resolve(const char *path, vnode_t **out)
{
	return (vfs_back_resolve(path, out, 1));
}

int
vfs_setattr(const char *path, const vfs_attr_t *attr)
{
	vnode_t	*vn;
	int	ret;

	if (path == NULL || attr == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_resolve_nofollow(path, &vn);
	if (ret != 0) {
		return (ret);
	}
	ret = vnode_setattr(vn, attr);
	vnode_release(vn);
	return (ret);
}

int
vfs_create_file(const char *path)
{
	return (vfs_back_create_file(path));
}

int
vfs_create_socket(const char *path, u64 *inode, u32 *mount_id)
{
	struct vfs_change	change;

	change = (struct vfs_change){ .kind = VFS_MKSOCK, .path = path,
	    .inode = inode, .mount_id = mount_id,
	    .flags = VFS_CHANGE_IMMEDIATE };
	return (vfs_back_change(&change));
}

int
vfs_create(const char *path, int type, const vfs_attr_t *attr, int nofollow)
{
	return (vfs_create_at(NULL, path, type, attr, nofollow));
}

int
vfs_create_at(vnode_t *directory, const char *path, int type,
    const vfs_attr_t *attr, int nofollow)
{
	struct vfs_change	change;

	if (type != VREG && type != VDIR) {
		return (-API_ERR_BAD_VALUE);
	}
	change = (struct vfs_change){ .path = path, .attributes = attr,
	    .directory = directory,
	    .kind = type == VDIR ? VFS_MKDIR : VFS_CREATE,
	    .flags = nofollow ? VFS_CHANGE_NOFOLLOW : 0 };
	return (vfs_back_change(&change));
}

int
vfs_mkdir(const char *path)
{
	return (vfs_back_mkdir(path));
}

int
vfs_rmdir(const char *path)
{
	return (vfs_back_rmdir(path));
}

int
vfs_unlink(const char *path)
{
	return (vfs_back_unlink(path));
}

int
vfs_rename(const char *oldpath, const char *newpath)
{
	return (vfs_back_rename(oldpath, newpath));
}

int
vfs_truncate(const char *path, u64 length)
{
	return (vfs_back_truncate(path, length));
}

int
vfs_symlink(const char *target, const char *linkpath)
{
	return (vfs_back_symlink(target, linkpath));
}

int
vfs_link(const char *oldpath, const char *newpath)
{
	return (vfs_back_link(oldpath, newpath));
}

int
vfs_readlink(const char *path, char *buf, size_t bufsize)
{
	return (vfs_back_readlink(path, buf, bufsize));
}

int
vfs_chdir(const char *path)
{
	vnode_t	*vn;
	int	ret;

	if (!path || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_resolve(path, &vn);
	if (ret != 0) {
		return (ret);
	}
	if (!vn) {
		return (-API_ERR_NOT_FOUND);
	}
	if (vn->type != VDIR) {
		vnode_release(vn);
		return (-API_ERR_NOT_DIR);
	}

	vnode_release(vn);
	ret = vfs_back_chdir(path);
	return (ret);
}

int
vfs_getcwd(char *buf, u32 size)
{
	if (!buf || size == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	return (vfs_back_getcwd(buf, size));
}

int
vfs_read_file_full(const char *path, u8 *buf, u32 bufsize,
    u32 *bytes_read)
{
	posix_stat_t	st;
	vnode_t		*vn;
	u32		file_size, total, want;
	int		n, ret;
	u8		extra;

	if (!bytes_read || (!buf && bufsize != 0)) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_resolve(path, &vn);
	if (ret != 0) {
		return (ret);
	}
	if (!vn) {
		return (-API_ERR_NOT_FOUND);
	}
	if (vn->type == VDIR) {
		vnode_release(vn);
		return (-API_ERR_IS_DIR);
	}
	if ((vn->flags & VNODE_F_DYNAMIC) != 0) {
		total = 0;
		ret = 0;
		while (total < bufsize) {
			want = bufsize - total;
			if (want > 0x7fffffffU) {
				want = 0x7fffffffU;
			}
			n = vnode_read(vn, buf + total, want, total);
			if (n <= 0) {
				ret = n;
				break;
			}
			if ((u32)n > want) {
				ret = -API_ERR_IO;
				break;
			}
			total += (u32)n;
		}
		if (ret == 0 && total == bufsize) {
			n = vnode_read(vn, &extra, 1, total);
			ret = n > 0 ? -API_ERR_TOO_BIG : n;
		}
		vnode_release(vn);
		if (ret != 0) {
			return (ret);
		}
		*bytes_read = total;
		return (0);
	}
	ret = vnode_stat(vn, &st);
	if (ret != 0) {
		vnode_release(vn);
		return (ret);
	}

	file_size = (u32)st.st_size;
	if (file_size == 0) {
		vnode_release(vn);
		*bytes_read = 0;
		return (0);
	}
	if (file_size > bufsize) {
		vnode_release(vn);
		return (-API_ERR_TOO_BIG);
	}

	n = vnode_read(vn, buf, file_size, 0);
	if (n < 0) {
		vnode_release(vn);
		return (n);
	}

	vnode_release(vn);
	*bytes_read = (u32)n;
	return (0);
}

int
vfs_write_file(const char *path, const u8 *data, u32 size)
{
	return (vfs_back_write_file(path, data, size));
}

/* Caller owns event_lock; resource callbacks may only query and subscribe. */
u32
vnode_poll(vnode_t *vn, event_watch_t *watch)
{
	if (!vn) {
		return (EVENT_INVALID);
	}
	if (vn->poll_fn) {
		return (vn->poll_fn(vn, watch));
	}
	if (vn->type == VREG || vn->type == VDIR || vn->type == VCHR) {
		return (EVENT_READ | EVENT_READ_NORMAL |
		    EVENT_WRITE | EVENT_WRITE_NORMAL);
	}
	return (EVENT_INVALID);
}
