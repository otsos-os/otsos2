/* !DEFINES!

$define %type nsfs_vnode as a pinned NSFS inode and its volume
$define %type nsfs_vop as the arguments of an open-inode change
$define %func node_stat as function with args nsfs_tx *, vnode_t *, u64,
	posix_stat_t *
$define %func node_submit as function with args vnode_t *, void *,
	struct vnode_request *
$define %func node_release as procedure with args vnode_t *
$define %func apply_vop as function with args nsfs_tx *, nsfs_vop *
$define %func apply_change as function with args nsfs_tx *, const vfs_change *
$define %func run_write as function with args nsfs_volume *, nsfs_tx *,
	const vfs_change *, nsfs_vop *
$define %func node_sync as function with args nsfs_volume *
$define %func volume_mount as function with args const struct vfs_mount_args *,
	void **
$define %func volume_unmount as procedure with args void *
$define %func volume_lookup as function with args void *, void *,
	const char *, vnode_t **
$define %func volume_change as function with args void *, void *,
	const vfs_change *
$define %func volume_info as function with args void *, vfs_fsinfo_t *
$define %func volume_begin as function with args void *, int, void **
$define %func volume_finish as function with args void *, int
$define %func root_identify as procedure with args driver_t *, device_t
$define %func live_boot as function with args void
$define %func root_attach as function with args device_t

*/

/* !SPACE!

$space %internal node_stat, node_submit
$space %internal node_release, apply_vop, apply_change, run_write
$space %internal node_sync
$space %internal volume_mount, volume_unmount, volume_lookup, volume_change
$space %internal volume_info, volume_begin, volume_finish
$space %internal root_identify, live_boot, root_attach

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

#include <kernel/api/errno.h>
#include <kernel/drivers/disk/bio.h>
#include <kernel/drivers/fs/vfs/back/vfs_back.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/multiboot2.h>
#include <mm/kmem.h>

#include "nsfs.h"

#define NSFS_RETRIES	16
#define NSFS_STAT_TYPE	0x4e534653U

struct nsfs_vnode {
	struct nsfs_volume *volume;
	u64 inode;
};

struct nsfs_vop {
	u64 inode, offset, length;
	uio_t *uio;
	uio_t cursor;
	const vfs_attr_t *attr;
	enum { NSFS_VWRITE, NSFS_VRESIZE, NSFS_VATTR } operation;
};

static const u32 file_modes[] = {
	0, POSIX_S_IFREG, POSIX_S_IFDIR, POSIX_S_IFLNK, POSIX_S_IFSOCK
};

static int
node_stat(struct nsfs_tx *tx, vnode_t *vn, u64 inode_number,
    posix_stat_t *st)
{
	struct nsfs_inode	inode;
	int			error;

	error = nsfs_get_inode(tx, inode_number, &inode);
	if (error != 0) {
		return (error);
	}
	memset(st, 0, sizeof(*st));
	st->st_dev = vn->mount_id;
	st->st_ino = inode_number;
	st->st_nlink = inode.links;
	st->st_mode = file_modes[inode.type] | inode.mode;
	st->st_uid = inode.uid;
	st->st_gid = inode.gid;
	st->st_size = inode.size;
	st->st_blksize = NSFS_UNIT;
	st->st_blocks = inode.allocated * (NSFS_UNIT / 512);
	st->st_atime = inode.accessed.seconds;
	st->st_atime_nsec = inode.accessed.nanoseconds;
	st->st_mtime = inode.modified.seconds;
	st->st_mtime_nsec = inode.modified.nanoseconds;
	st->st_ctime = inode.changed.seconds;
	st->st_ctime_nsec = inode.changed.nanoseconds;
	return (0);
}

static void
node_release(vnode_t *vn)
{
	struct nsfs_vnode *node;

	node = vn->data;
	nsfs_inode_drop(node->volume, node->inode);
}

static int
apply_vop(struct nsfs_tx *tx, struct nsfs_vop *op)
{
	switch (op->operation) {
	case NSFS_VWRITE:
		/* Each optimistic commit attempt starts at the same byte. */
		op->cursor = *op->uio;
		return (nsfs_write(tx, op->inode, &op->cursor, &op->offset));
	case NSFS_VRESIZE:
		return (nsfs_resize(tx, op->inode, op->length));
	case NSFS_VATTR:
		return (nsfs_setattr(tx, op->inode, op->attr));
	}
	return (-API_ERR_BAD_VALUE);
}

static int
apply_change(struct nsfs_tx *tx, const struct vfs_change *change)
{
	struct nsfs_inode inode;
	uio_t uio;
	u64 id, offset;
	int error;

	switch (change->kind) {
	case VFS_CREATE:
	case VFS_MKDIR:
		error = nsfs_create(tx, change->path,
		    change->kind == VFS_CREATE ? NSFS_REGULAR : NSFS_DIRECTORY,
		    NULL, &id);
		if (error == 0 && change->attributes != NULL) {
			error = nsfs_setattr(tx, id, change->attributes);
		}
		return (error);
	case VFS_MKSOCK:
	case VFS_SYMLINK:
		error = nsfs_create(tx, change->path,
		    change->kind == VFS_MKSOCK ? NSFS_SOCKET : NSFS_SYMLINK,
		    change->kind == VFS_SYMLINK ? change->other : NULL, &id);
		if (error == 0 && change->attributes != NULL) {
			error = nsfs_setattr(tx, id, change->attributes);
		}
		if (error == 0 && change->inode != NULL) {
			*change->inode = id;
		}
		return (error);
	case VFS_RMDIR:
		return (nsfs_remove(tx, change->path, 1));
	case VFS_UNLINK:
		return (nsfs_remove(tx, change->path, 0));
	case VFS_LINK:
	case VFS_RENAME:
		return (nsfs_move(tx, change->path, change->other,
		    change->kind == VFS_LINK));
	case VFS_TRUNCATE:
		error = nsfs_lookup(tx, change->path, &id, &inode);
		if (error == 0) {
			error = nsfs_resize(tx, id, change->length);
		}
		return (error);
	case VFS_REPLACE:
		error = nsfs_lookup(tx, change->path, &id, &inode);
		if (error == -API_ERR_NOT_FOUND) {
			error = nsfs_create(tx, change->path, NSFS_REGULAR,
			    NULL, &id);
			if (error == 0 && change->attributes != NULL) {
				error = nsfs_setattr(tx, id, change->attributes);
			}
		} else if (error == 0) {
			error = nsfs_resize(tx, id, 0);
		}
		if (error == 0 && change->length != 0) {
			offset = 0;
			uio_kernel(&uio, (void *)change->data, change->length);
			error = nsfs_write(tx, id, &uio, &offset);
		}
		return (error < 0 ? error : 0);
	}
	return (-API_ERR_BAD_VALUE);
}

static int
run_write(struct nsfs_volume *v, struct nsfs_tx *active,
    const struct vfs_change *change, struct nsfs_vop *operation)
{
	struct nsfs_tx local;
	u64 mutation, offset;
	int error, committed, attempt;

	if ((change == NULL) == (operation == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	if (active != NULL) {
		mutation = active->mutation;
		error = active->error;
		if (error == 0) {
			error = change != NULL ? apply_change(active, change) :
			    apply_vop(active, operation);
			if (error < 0 && mutation != active->mutation) {
				active->error = error;
			}
		}
		return (error);
	}
	nsfs_collect(v);
	offset = operation != NULL ? operation->offset : 0;
	for (attempt = 0; attempt < NSFS_RETRIES; attempt++) {
		nsfs_pin_view(v, &local);
		local.writable = 1;
		if (operation != NULL) {
			operation->offset = offset;
		}
		error = change != NULL ? apply_change(&local, change) :
		    apply_vop(&local, operation);
		if (error >= 0 && local.mutation != 0) {
			committed = nsfs_tx_commit(&local);
			if (committed != 0) {
				error = committed;
			}
		}
		nsfs_tx_end(&local);
		if (error != -API_ERR_RETRY) {
			break;
		}
	}
	if (error >= 0) {
		nsfs_collect(v);
	}
	return (error);
}

static int
node_sync(struct nsfs_volume *volume)
{
	int	error;

	mtx_lock(&volume->commit_lock);
	error = volume->failed ? -API_ERR_IO : 0;
	if (error == 0 && !volume->readonly) {
		error = bio_error(bio_flush(volume->disk));
	}
	mtx_unlock(&volume->commit_lock);
	return (error);
}

static int
node_submit(vnode_t *vn, void *view, struct vnode_request *request)
{
	struct nsfs_tx		local, *tx;
	struct nsfs_vop		op;
	uio_t			kernel;
	struct nsfs_vnode	*node;
	int			error;

	node = vn->data;
	op.inode = node->inode;
	op.offset = request->offset;
	op.length = request->length;
	switch (request->operation) {
	case VNODE_WRITE:
	case VNODE_APPEND:
		if (vn->type != VREG) {
			return (-API_ERR_BAD_VALUE);
		}
		op.operation = NSFS_VWRITE;
		op.uio = request->uio;
		if (op.uio == NULL) {
			uio_kernel(&kernel, (void *)request->input, op.length);
			op.uio = &kernel;
		}
		if (request->operation == VNODE_APPEND) {
			op.offset = ~0ULL;
		}
		error = run_write(node->volume, view, NULL, &op);
		if (error >= 0) {
			*op.uio = op.cursor;
			request->offset = op.offset;
		}
		return (error);
	case VNODE_RESIZE:
	case VNODE_SETATTR:
		if (request->operation == VNODE_RESIZE && vn->type != VREG) {
			return (-API_ERR_BAD_VALUE);
		}
		op.operation = request->operation == VNODE_RESIZE ?
		    NSFS_VRESIZE : NSFS_VATTR;
		op.attr = request->input;
		return (run_write(node->volume, view, NULL, &op));
	case VNODE_SYNC:
		if (view != NULL) {
			return (-API_ERR_BUSY);
		}
		return (node_sync(node->volume));
	default:
		break;
	}

	tx = view;
	if (tx == NULL) {
		nsfs_pin_view(node->volume, &local);
		tx = &local;
	}
	switch (request->operation) {
	case VNODE_READ:
	case VNODE_READLINK:
		if (request->uio == NULL) {
			uio_kernel(&kernel, request->output, request->length);
		}
		error = nsfs_read(tx, node->inode,
		    request->uio ? request->uio : &kernel, request->offset);
		break;
	case VNODE_STAT:
		error = node_stat(tx, vn, node->inode, request->output);
		break;
	case VNODE_DIRECTORY_PATH:
		error = nsfs_directory_path(tx, node->inode, request->output,
		    request->length);
		break;
	case VNODE_LISTDIR:
		error = nsfs_list(tx, node->inode, request->offset,
		    request->output, request->length, request->entries);
		break;
	default:
		error = -API_ERR_BAD_VALUE;
		break;
	}
	if (tx == &local) {
		nsfs_tx_end(tx);
	}
	return (error);
}

static int
volume_mount(const struct vfs_mount_args *mount, void **out)
{
	const multiboot2_root_volume_t	*expected;
	struct nsfs_volume		*volume;
	int				error;

	expected = mount->options;
	error = nsfs_mount_disk(mount->disk, expected != NULL ?
	    expected->uuid : NULL, expected != NULL ? expected->generation : 0,
	    (mount->flags & VFS_MNT_RDONLY) != 0, &volume);
	if (error == 0) {
		if (!volume->readonly) {
			nsfs_collect(volume);
		}
		*out = volume;
	}
	return (error);
}

static void
volume_unmount(void *context)
{
	nsfs_unmount_disk(context);
}

static int
volume_lookup(void *context, void *active, const char *path, vnode_t **out)
{
	static const int types[] = { 0, VREG, VDIR, VLNK, VSOCK };
	struct nsfs_inode inode;
	struct nsfs_tx local, *tx;
	struct nsfs_volume *v;
	struct nsfs_vnode *node;
	vnode_t *vn;
	const char *name, *end;
	u64 id;
	int error;

	*out = NULL;
	v = context;
	tx = active;
	if (tx == NULL) {
		nsfs_pin_view(v, &local);
		tx = &local;
	}
	error = nsfs_lookup(tx, path, &id, &inode);
	if (error == 0) {
		node = kmem_alloc(sizeof(*node));
		vn = vnode_alloc(types[inode.type], "");
		if (node == NULL || vn == NULL) {
			error = -API_ERR_NO_MEMORY;
		} else {
			error = nsfs_inode_hold(v, id);
		}
		if (error != 0) {
			kmem_free(node);
			vnode_release(vn);
		}
	}
	if (tx == &local) {
		nsfs_tx_end(tx);
	}
	if (error != 0) {
		return (error);
	}
	end = path + strlen(path);
	while (end > path + 1 && end[-1] == '/') {
		end--;
	}
	for (name = end; name > path && name[-1] != '/'; name--) {
	}
	memcpy(vn->name, name, end - name);
	vn->name[end - name] = '\0';
	node->volume = v;
	node->inode = id;
	vn->data = node;
	vn->data_owned = 1;
	vn->size = inode.size;
	vn->mode = file_modes[inode.type] | inode.mode;
	vn->uid = inode.uid;
	vn->gid = inode.gid;
	vn->release_fn = node_release;
	vn->submit = node_submit;
	if (inode.type == NSFS_REGULAR) {
		vn->flags |= VNODE_F_ATOMIC_WRITE | VNODE_F_UIO;
	}
	*out = vn;
	return (0);
}

static int
volume_change(void *volume, void *tx, const struct vfs_change *change)
{
	return (run_write(volume, tx, change, NULL));
}

static int
volume_info(void *context, vfs_fsinfo_t *info)
{
	struct nsfs_volume *v;

	v = context;
	mtx_lock(&v->state_lock);
	info->type = NSFS_STAT_TYPE;
	info->block_size = NSFS_UNIT;
	info->blocks = v->blocks - v->first;
	info->blocks_free = v->blocks - v->busy_count;
	info->blocks_available = info->blocks_free;
	if (v->failed || v->readonly) {
		info->flags |= VFS_MNT_RDONLY;
		info->blocks_available = 0;
	} else if (info->blocks_available > (v->blocks < 1024 ? 8 : 128)) {
		info->blocks_available -= v->blocks < 1024 ? 8 : 128;
	} else {
		info->blocks_available = 0;
	}
	/* Inodes are dynamically allocated out of the same free-unit pool. */
	info->files = v->checkpoint.inodes + info->blocks_available;
	info->files_free = info->blocks_available;
	info->name_max = NSFS_NAME_MAX;
	mtx_unlock(&v->state_lock);
	return (0);
}

static int
volume_begin(void *context, int write, void **out)
{
	struct nsfs_volume	*volume;
	struct nsfs_tx		*tx;

	volume = context;
	tx = kmem_alloc(sizeof(*tx));
	if (tx == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	if (write && volume->readonly) {
		kmem_free(tx);
		return (-API_ERR_READ_ONLY);
	}
	nsfs_pin_view(volume, tx);
	tx->writable = write;
	*out = tx;
	return (0);
}

static int
volume_finish(void *context, int commit)
{
	struct nsfs_tx *tx;
	struct nsfs_volume *v;
	int error;

	tx = context;
	v = tx->volume;
	error = commit ? nsfs_tx_commit(tx) : 0;
	nsfs_tx_end(tx);
	kmem_free(tx);
	if (commit) {
		nsfs_collect(v);
	}
	return (error);
}

static const vfs_back_ops_t nsfs_ops = {
	.name = "nsfs",
	.flags = VFS_BACK_MPSAFE | VFS_BACK_RELATIVE,
	.mount = volume_mount,
	.unmount = volume_unmount,
	.lookup = volume_lookup,
	.change = volume_change,
	.info = volume_info,
	.begin = volume_begin,
	.finish = volume_finish,
};

static void
root_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "nsfs_root", 0) == NULL) {
		(void)device_add_child(parent, "nsfs_root", 0);
	}
}

static int
live_boot(void)
{
	const newbus_bootinfo_t *info;
	void *module;
	u32 size;

	info = newbus_get_bootinfo();
	if (info == NULL || info->mb2 == NULL) {
		return (0);
	}
	return (multiboot2_find_module((multiboot2_info_t *)info->mb2,
	    "init", &module, &size) == 0 && size != 0);
}

static int
root_attach(device_t dev)
{
	struct vfs_mount_args		mount;
	const newbus_bootinfo_t		*info;
	const multiboot2_root_volume_t	*boot;
	disk_t				*disk;
	int				i, live, error, result;

	(void)dev;
	error = vfs_back_register_ops(&nsfs_ops);
	if (error != 0) {
		return (error);
	}
	if (vfs_root_disk() != NULL) {
		return (0);
	}
	live = live_boot();
	info = newbus_get_bootinfo();
	boot = NULL;
	if (!live && info != NULL && info->mb2 != NULL) {
		boot = (const void *)multiboot2_find_tag(
		    (multiboot2_info_t *)info->mb2,
		    MULTIBOOT2_TAG_TYPE_ROOT_VOLUME);
		if (boot != NULL && boot->size != sizeof(*boot)) {
			return (-API_ERR_IO);
		}
	}
	mount.options = boot;
	mount.flags = 0;
	result = -API_ERR_NODEV;
	for (i = 0; i < disk_count(); i++) {
		disk = disk_get(i);
		if (disk == NULL || (disk->type == DISK_TYPE_RAM) != live) {
			continue;
		}
		mount.disk = disk;
		error = vfs_back_mount_disk("/", &nsfs_ops, &mount);
		if (live && error == -API_ERR_NOT_FOUND) {
			error = disk_claim(disk, DISK_CLAIM_WRITE);
			if (error == 0) {
				error = nsfs_format_disk(disk, 0);
				disk_unclaim(disk);
			}
			if (error == 0) {
				error = vfs_back_mount_disk("/", &nsfs_ops,
				    &mount);
			}
		}
		if (error == 0) {
			drivers_log("[NSFS] root mounted from %s\n",
			    disk->name);
			return (0);
		}
		if (error != -API_ERR_NOT_FOUND) {
			drivers_log("[NSFS] root mount failed on %s (%d)\n",
			    disk->name, error);
			result = error;
		}
	}
	return (result);
}

static devclass_t nsfs_root_devclass = {
	.name = "nsfs",
	.maxunit = 1,
};

static driver_t nsfs_root_driver = {
	.name = "nsfs_root",
	.identify = root_identify,
	.attach = root_attach,
};

PSEUDO_DRIVER_MODULE(nsfs_root, nsfs_root_driver, nsfs_root_devclass,
    NEWBUS_PASS_FILESYSTEM, NEWBUS_ORDER_MIDDLE);
