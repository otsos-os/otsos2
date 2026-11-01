/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type char as 8 bit signed
$define %type vnode_t as VFS vnode
$define %type vfs_dirent_t as VFS directory entry
$define %type vfs_back_ops_t as backend operation table
$define %type vfs_mount_t as mounted backend slot
$define %type vfs_mount_info_t as copied mount identity, path and policy
$define %type vfs_type_info_t as copied backend name and device requirement
$define %type chainfs_file_entry_t as ChainFS file table entry

$define %func vfs_path_starts_with as function with args
	const char *, const char *
$define %func vfs_mount_path_copy as function with args
	const char *, char *, int
$define %func vfs_path_expand_link as function with args
	const char *, size_t, const char *, const char *, char *
$define %func vfs_back_resolve_path as function with args
	const char *, char **, int, int
$define %func vfs_back_root_mount as function with args void
$define %func vfs_back_find_ops as function with args const char *
$define %func vfs_back_find_mount as function with args const char *
$define %func vfs_back_find_mount_id as function with args u32
$define %func vfs_back_mount_access_ok as function with args
	vfs_mount_t *, int, int
$define %func vfs_back_lookup as function with args const char *, vnode_t **
$define %func vfs_mount_root_name as function with args
	const char *, char *, int
$define %func chainfs_back_ready as function with args void
$define %func chainfs_entry_vtype as function with args u8
$define %func chainfs_entry_dtype as function with args u8
$define %func chainfs_copy_name as procedure with args const char *, char *
$define %func chainfs_vnode_read as function with args
	vnode_t *, void *, u64, u64
$define %func chainfs_vnode_write as function with args
	vnode_t *, const void *, u64, u64
$define %func chainfs_vnode_readlink as function with args
	vnode_t *, char *, size_t
$define %func chainfs_vnode_stat as function with args vnode_t *, posix_stat_t *
$define %func chainfs_vnode_setattr as function with args
	vnode_t *, const vfs_attr_t *
$define %func chainfs_vnode_readdir as function with args
	vnode_t *, u32, char *, int *
$define %func chainfs_vnode_listdir as function with args
	vnode_t *, u32, vfs_dirent_t *, u32, u32 *
$define %func vfs_root_readdir as function with args
	vnode_t *, u32, char *, int *
$define %func vfs_root_listdir as function with args
	vnode_t *, u32, vfs_dirent_t *, u32, u32 *
$define %func vfs_root_chain_name_exists as function with args const char *
$define %func chainfs_back_lookup as function with args const char *
$define %func chainfs_back_init as function with args void
$define %func chainfs_back_create_file as function with args const char *
$define %func chainfs_back_mkdir as function with args const char *
$define %func chainfs_back_rmdir as function with args const char *
$define %func chainfs_back_unlink as function with args const char *
$define %func chainfs_back_rename as function with args
	const char *, const char *
$define %func chainfs_back_truncate as function with args const char *, u64
$define %func chainfs_back_symlink as function with args
	const char *, const char *
$define %func chainfs_back_link as function with args const char *, const char *
$define %func chainfs_back_write_file as function with args
	const char *, const u8 *, u32
$define %func devfs_back_init as function with args void
$define %func devfs_back_lookup as function with args const char *
$define %func vfs_back_init as function with args void
$define %func vfs_back_register_ops as function with args const vfs_back_ops_t *
$define %func vfs_chainfs_back_ops as function with args void
$define %func vfs_devfs_back_ops as function with args void
$define %func vfs_back_mount as function with args
	const char *, const vfs_back_ops_t *
$define %func vfs_back_mount_flags as function with args
	const char *, const vfs_back_ops_t *, u64
$define %func vfs_back_mount_named as function with args
	const char *, const char *, u64
$define %func vfs_back_umount as function with args const char *
$define %func vfs_back_mount_can_read as function with args u32
$define %func vfs_back_mount_can_write as function with args u32
$define %func vfs_back_mount_can_exec as function with args const char *
$define %func vfs_back_mount_can_exec_id as function with args u32
$define %func vfs_back_mount_ref as function with args u32
$define %func vfs_back_mount_unref as function with args u32
$define %func vfs_back_resolve as function with args
	const char *, vnode_t **, int
$define %func vfs_back_create_file as function with args const char *
$define %func vfs_back_mkdir as function with args const char *
$define %func vfs_back_rmdir as function with args const char *
$define %func vfs_back_unlink as function with args const char *
$define %func vfs_back_rename as function with args const char *, const char *
$define %func vfs_back_truncate as function with args const char *, u64
$define %func vfs_back_symlink as function with args const char *, const char *
$define %func vfs_back_link as function with args const char *, const char *
$define %func vfs_back_readlink as function with args
	const char *, char *, size_t
$define %func vfs_back_fsinfo as function with args u32, vfs_fsinfo_t *
$define %func vfs_back_mount_check_write as function with args u32
$define %func vfs_back_mount_list as function with args
	u32, vfs_mount_info_t *, u32, u32 *
$define %func vfs_back_type_list as function with args
	u32, vfs_type_info_t *, u32, u32 *
$define %func vfs_back_chdir as function with args const char *
$define %func vfs_back_getcwd as function with args char *, u32
$define %func vfs_back_write_file as function with args
	const char *, const u8 *, u32

*/

/* !SPACE!

$space %internal vfs_path_starts_with, vfs_mount_path_copy
$space %internal vfs_path_expand_link, vfs_back_resolve_path
$space %internal vfs_back_root_mount, vfs_back_find_ops
$space %internal vfs_back_find_mount, vfs_back_find_mount_id
$space %internal vfs_back_mount_access_ok, vfs_back_lookup
$space %internal vfs_mount_root_name
$space %internal chainfs_back_ready, chainfs_entry_vtype
$space %internal chainfs_entry_dtype, chainfs_copy_name
$space %internal chainfs_vnode_read, chainfs_vnode_write
$space %internal chainfs_vnode_readlink, chainfs_vnode_stat
$space %internal chainfs_vnode_readdir, chainfs_vnode_listdir
$space %internal vfs_root_readdir, vfs_root_listdir
$space %internal vfs_root_chain_name_exists
$space %internal chainfs_back_lookup, chainfs_back_init
$space %internal chainfs_back_create_file, chainfs_back_mkdir
$space %internal chainfs_back_rmdir, chainfs_back_unlink
$space %internal chainfs_back_rename, chainfs_back_truncate
$space %internal chainfs_back_symlink, chainfs_back_link
$space %internal chainfs_back_write_file
$space %internal devfs_back_init, devfs_back_lookup
$space %export vfs_back_init, vfs_back_register_ops
$space %export vfs_chainfs_back_ops, vfs_devfs_back_ops
$space %export vfs_back_mount, vfs_back_mount_flags
$space %export vfs_back_mount_named, vfs_back_umount
$space %export vfs_back_mount_can_read, vfs_back_mount_can_write
$space %export vfs_back_mount_check_write
$space %export vfs_back_mount_list, vfs_back_type_list
$space %export vfs_back_mount_can_exec, vfs_back_mount_can_exec_id
$space %export vfs_back_mount_ref, vfs_back_mount_unref
$space %export vfs_back_resolve
$space %export vfs_back_create_file, vfs_back_mkdir, vfs_back_rmdir
$space %export vfs_back_unlink, vfs_back_rename, vfs_back_truncate
$space %export vfs_back_symlink, vfs_back_link, vfs_back_readlink
$space %export vfs_back_fsinfo
$space %export vfs_back_chdir, vfs_back_getcwd, vfs_back_write_file

*/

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

#include <kernel/api/errno.h>
#include <kernel/drivers/fs/chainFS/chainfs.h>
#include <kernel/drivers/fs/posix/devfs.h>
#include <kernel/drivers/fs/vfs/back/vfs_back.h>
#include <kernel/process.h>
#include <kernel/smp/smp.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>

#define	VFS_BACK_MAX_MOUNTS	8
#define	VFS_BACK_MAX_OPS	16
#define	VFS_BACK_MAX_PATH	VFS_PATH_MAX
#define	VFS_BACK_LISTDIR_BATCH	32

typedef struct vfs_mount {
	char			path[VFS_BACK_MAX_PATH];
	const vfs_back_ops_t	*ops;
	u64			flags;
	u32			id;
	u32			refs;
} vfs_mount_t;

static vfs_mount_t	vfs_mounts[VFS_BACK_MAX_MOUNTS];
static int		vfs_mount_count;
static u32		vfs_next_mount_id;
static const vfs_back_ops_t *vfs_back_ops_registry[VFS_BACK_MAX_OPS];
static int		vfs_back_ops_count;
static char		vfs_back_cwd[VFS_BACK_MAX_PATH] = "/";

static int	chainfs_vnode_listdir(vnode_t *vn, u32 start,
		    vfs_dirent_t *entries, u32 max_entries, u32 *count);
static int	vfs_back_lookup(const char *path, vnode_t **out);
static int	vfs_root_listdir(vnode_t *vn, u32 start,
		    vfs_dirent_t *entries, u32 max_entries, u32 *count);
static int	vfs_root_chain_name_exists(const char *name);
static int	chainfs_back_init(void);
static vnode_t	*chainfs_back_lookup(const char *path);
static int	chainfs_back_create_file(const char *path);
static int	chainfs_back_mkdir(const char *path);
static int	chainfs_back_rmdir(const char *path);
static int	chainfs_back_unlink(const char *path);
static int	chainfs_back_rename(const char *oldpath,
		    const char *newpath);
static int	chainfs_back_truncate(const char *path, u64 length);
static int	chainfs_back_symlink(const char *target,
		    const char *linkpath);
static int	chainfs_back_link(const char *oldpath,
		    const char *newpath);
static int	chainfs_back_write_file(const char *path, const u8 *data,
		    u32 size);
static int	devfs_back_init(void);
static vnode_t	*devfs_back_lookup(const char *path);

static const vfs_back_ops_t	chainfs_back_ops = {
	.name = "chainfs",
	.requires_device = 1,
	.init = chainfs_back_init,
	.lookup = chainfs_back_lookup,
	.create_file = chainfs_back_create_file,
	.mkdir = chainfs_back_mkdir,
	.rmdir = chainfs_back_rmdir,
	.unlink = chainfs_back_unlink,
	.rename = chainfs_back_rename,
	.truncate = chainfs_back_truncate,
	.symlink = chainfs_back_symlink,
	.link = chainfs_back_link,
	.write_file = chainfs_back_write_file,
	.umount = NULL,
};

static const vfs_back_ops_t	devfs_back_ops = {
	.name = "devfs",
	.init = devfs_back_init,
	.lookup = devfs_back_lookup,
	.create_file = NULL,
	.mkdir = NULL,
	.rmdir = NULL,
	.unlink = NULL,
	.rename = NULL,
	.truncate = NULL,
	.symlink = NULL,
	.link = NULL,
	.write_file = NULL,
	.umount = NULL,
};

static int
vfs_path_starts_with(const char *path, const char *prefix)
{
	int	i;

	if (!path || !prefix) {
		return (0);
	}
	if (strcmp(prefix, "/") == 0) {
		return (path[0] == '/');
	}
	for (i = 0; prefix[i] != '\0'; i++) {
		if (path[i] != prefix[i]) {
			return (0);
		}
	}
	if (path[i] == '\0' || path[i] == '/') {
		return (1);
	}
	return (0);
}

static int
vfs_mount_path_copy(const char *src, char *dst, int size)
{
	int	len;

	if (!src || !dst || size <= 1 || src[0] != '/') {
		return (-API_ERR_BAD_VALUE);
	}

	len = strlen(src);
	while (len > 1 && src[len - 1] == '/') {
		len--;
	}
	if (len <= 0 || len >= size) {
		return (-API_ERR_TOO_BIG);
	}

	memset(dst, 0, (size_t)size);
	memcpy(dst, src, len);
	dst[len] = '\0';
	return (0);
}

static int
vfs_path_expand_link(const char *path, size_t prefix_len,
    const char *target, const char *suffix, char *out)
{
	size_t	parent_len, suffix_len, target_len, total;
	int	i;

	if (!path || !target || !suffix || !out || target[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	parent_len = 0;
	if (target[0] != '/') {
		for (i = 0; i < (int)prefix_len; i++) {
			if (path[i] == '/') {
				parent_len = (size_t)i + 1;
			}
		}
	}
	target_len = strlen(target);
	suffix_len = strlen(suffix);
	if (parent_len > VFS_BACK_MAX_PATH - target_len ||
	    parent_len + target_len > VFS_BACK_MAX_PATH - suffix_len) {
		return (-API_ERR_TOO_BIG);
	}
	total = parent_len + target_len + suffix_len;
	if (total >= VFS_BACK_MAX_PATH) {
		return (-API_ERR_TOO_BIG);
	}
	memcpy(out, path, parent_len);
	memcpy(out + parent_len, target, target_len);
	memcpy(out + parent_len + target_len, suffix, suffix_len);
	out[total] = '\0';
	return (0);
}

static int
vfs_back_resolve_path(const char *path, char **out, int follow_final,
    int allow_missing_final)
{
	char		*current, *expanded, *link_target, *resolved, *storage;
	vnode_t		*vn;
	size_t		component_len, current_len, prefix_len;
	int		 end, last, link_count, next, pos, restart, ret;
	int		 result, start, trailing;
	char		 saved;

	if (!path || !out || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	*out = NULL;
	current_len = strlen(path);
	if (current_len >= VFS_BACK_MAX_PATH) {
		return (-API_ERR_TOO_BIG);
	}
	storage = kmem_alloc(3 * VFS_BACK_MAX_PATH);
	if (storage == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	current = storage;
	expanded = storage + VFS_BACK_MAX_PATH;
	link_target = storage + 2 * VFS_BACK_MAX_PATH;
	if (path[0] == '/') {
		memcpy(current, path, current_len + 1);
	} else {
		ret = snprintf(current, VFS_BACK_MAX_PATH, "%s%s%s", vfs_back_cwd,
		    strcmp(vfs_back_cwd, "/") == 0 ? "" : "/", path);
		if (ret < 0 || ret >= VFS_BACK_MAX_PATH) {
			kmem_free(storage);
			return (-API_ERR_TOO_BIG);
		}
	}

	link_count = 0;
	result = -API_ERR_NOT_FOUND;
	for (;;) {
		current_len = strlen(current);
		pos = 0;
		while (current[pos] == '/') {
			pos++;
		}
		if (current[pos] == '\0') {
			result = vfs_back_lookup(current, &vn);
			if (result != 0) {
				break;
			}
			vnode_release(vn);
			result = 0;
			break;
		}

		restart = 0;
		while (current[pos] != '\0') {
			start = pos;
			while (current[pos] != '/' && current[pos] != '\0') {
				pos++;
			}
			end = pos;
			component_len = (size_t)(end - start);
			if (component_len == 0) {
				while (current[pos] == '/') {
					pos++;
				}
				continue;
			}
			next = end;
			while (current[next] == '/') {
				next++;
			}
			last = current[next] == '\0';
			trailing = last && end < (int)current_len;
			/* Resolve dot components after preceding symlinks, so
			 * link/.. walks the target's parent, not the link's parent. */
			if (current[0] == '/' && current[start] == '.' &&
			    (component_len == 1 || (component_len == 2 &&
			    current[start + 1] == '.'))) {
				size_t parent_len;

				parent_len = start;
				if (component_len == 2) {
					while (parent_len > 1 && current[parent_len - 1] == '/')
						parent_len--;
					while (parent_len > 1 && current[parent_len - 1] != '/')
						parent_len--;
				}
				if (parent_len == 0)
					parent_len = 1;
				memmove(current + parent_len, current + next,
				    strlen(current + next) + 1);
				restart = 1;
				break;
			}
			prefix_len = (size_t)end;
			saved = current[end];
			current[end] = '\0';
			ret = vfs_back_lookup(current, &vn);
			current[end] = saved;
			if (ret != 0) {
				if (last && allow_missing_final &&
				    ret == -API_ERR_NOT_FOUND) {
					result = 0;
				} else {
					result = ret;
				}
				goto done;
			}

			if (vn->type == VLNK &&
			    (!last || follow_final || trailing)) {
				if (!vn->readlink_fn || link_count >= 40) {
					vnode_release(vn);
					result = -API_ERR_TOO_BIG;
					goto done;
				}
				ret = vn->readlink_fn(vn, link_target,
				    VFS_BACK_MAX_PATH);
				vnode_release(vn);
				if (ret < 0) {
					result = ret;
					goto done;
				}
				if (ret >= VFS_BACK_MAX_PATH) {
					result = -API_ERR_TOO_BIG;
					goto done;
				}
				link_target[ret] = '\0';
				ret = vfs_path_expand_link(current, prefix_len,
				    link_target, current + end, expanded);
				if (ret != 0) {
					result = ret;
					goto done;
				}
				strcpy(current, expanded);
				link_count++;
				restart = 1;
				break;
			}
			if (!last && vn->type != VDIR) {
				vnode_release(vn);
				result = -API_ERR_NOT_DIR;
				goto done;
			}
			if (last && trailing && vn->type != VDIR) {
				vnode_release(vn);
				result = -API_ERR_NOT_DIR;
				goto done;
			}
			vnode_release(vn);
			if (last) {
				result = 0;
				goto done;
			}
			pos = next;
		}
		if (!restart) {
			break;
		}
	}

done:
	if (result == 0) {
		current_len = strlen(current);
		resolved = kmem_alloc(current_len + 1);
		if (resolved == NULL) {
			result = -API_ERR_NO_MEMORY;
		} else {
			memcpy(resolved, current, current_len + 1);
			*out = resolved;
		}
	}
	kmem_free(storage);
	return (result);
}

static vfs_mount_t *
vfs_back_root_mount(void)
{
	int	i;

	for (i = 0; i < vfs_mount_count; i++) {
		if (strcmp(vfs_mounts[i].path, "/") == 0) {
			return (&vfs_mounts[i]);
		}
	}
	return (NULL);
}

static const vfs_back_ops_t *
vfs_back_find_ops(const char *fstype)
{
	int	i;

	if (!fstype) {
		return (NULL);
	}
	for (i = 0; i < vfs_back_ops_count; i++) {
		if (vfs_back_ops_registry[i] != NULL &&
		    vfs_back_ops_registry[i]->name != NULL &&
		    strcmp(vfs_back_ops_registry[i]->name, fstype) == 0) {
			return (vfs_back_ops_registry[i]);
		}
	}
	return (NULL);
}

static vfs_mount_t *
vfs_back_find_mount(const char *path)
{
	vfs_mount_t	*best_mount;
	int		best_len, len, i;

	if (!path) {
		return (NULL);
	}

	best_mount = NULL;
	best_len = -1;
	for (i = 0; i < vfs_mount_count; i++) {
		if (!vfs_path_starts_with(path, vfs_mounts[i].path)) {
			continue;
		}
		len = strlen(vfs_mounts[i].path);
		if (len > best_len) {
			best_mount = &vfs_mounts[i];
			best_len = len;
		}
	}
	if (best_mount) {
		return (best_mount);
	}
	return (vfs_back_root_mount());
}

static vfs_mount_t *
vfs_back_find_mount_id(u32 mount_id)
{
	int	i;

	if (mount_id == 0) {
		return (NULL);
	}
	for (i = 0; i < vfs_mount_count; i++) {
		if (vfs_mounts[i].id == mount_id) {
			return (&vfs_mounts[i]);
		}
	}
	return (NULL);
}

static int
vfs_back_mount_access_ok(vfs_mount_t *mnt, int write, int exec)
{
	process_t	*proc;

	if (!mnt) {
		return (0);
	}
	if (write && (mnt->flags & VFS_MNT_RDONLY)) {
		return (0);
	}
	if (exec && (mnt->flags & VFS_MNT_NOEXEC)) {
		return (0);
	}
	if ((mnt->flags & VFS_MNT_KUSR_ONLY) == 0) {
		return (1);
	}

	proc = process_current();
	if (!proc) {
		return (1);
	}
	return (proc_has_privilege(proc));
}

static int
vfs_back_lookup(const char *path, vnode_t **out)
{
	vfs_mount_t	*mnt;
	vnode_t		*vn;
	const char	*relative;
	int		ret;

	*out = NULL;
	mnt = vfs_back_find_mount(path);
	if (!mnt || !mnt->ops ||
	    (!mnt->ops->lookup && !mnt->ops->lookup_relative &&
	    !mnt->ops->lookup_relative_checked)) {
		return (-API_ERR_NOT_FOUND);
	}
	if (!vfs_back_mount_access_ok(mnt, 0, 0)) {
		return (-API_ERR_ACCESS);
	}
	vn = NULL;
	if (mnt->ops->lookup_relative_checked != NULL ||
	    mnt->ops->lookup_relative != NULL) {
		relative = path + strlen(mnt->path);
		if (strcmp(mnt->path, "/") == 0) {
			relative = path;
		}
		if (*relative == '\0') {
			relative = "/";
		}
		if (mnt->ops->lookup_relative_checked != NULL) {
			ret = mnt->ops->lookup_relative_checked(relative, &vn);
			if (ret != 0) {
				vnode_release(vn);
				return (ret);
			}
		} else {
			vn = mnt->ops->lookup_relative(relative);
		}
	} else {
		vn = mnt->ops->lookup(path);
	}
	if (!vn) {
		return (-API_ERR_NOT_FOUND);
	}
	if ((mnt->flags & VFS_MNT_NODEV) && vn->type == VCHR) {
		vnode_release(vn);
		return (-API_ERR_NODEV);
	}
	vn->path = kmem_alloc(strlen(path) + 1);
	if (vn->path == NULL) {
		vnode_release(vn);
		return (-API_ERR_NO_MEMORY);
	}
	strcpy(vn->path, path);

	vn->mount_id = mnt->id;
	mnt->refs++;
	*out = vn;
	return (0);
}

static int
vfs_mount_root_name(const char *path, char *out, int size)
{
	int	i;

	if (!path || !out || size <= 1) {
		return (-API_ERR_BAD_VALUE);
	}
	if (path[0] != '/' || path[1] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}

	i = 1;
	while (path[i] != '\0' && path[i] != '/' && i < size) {
		out[i - 1] = path[i];
		i++;
	}
	if (i == 1 || i >= size) {
		return (-API_ERR_TOO_BIG);
	}
	out[i - 1] = '\0';
	return (0);
}

static int
chainfs_back_ready(void)
{
	return (g_chainfs.superblock.magic == CHAINFS_MAGIC);
}

static int
chainfs_entry_vtype(u8 type)
{
	if (type == CHAINFS_TYPE_DIR) {
		return (VDIR);
	}
	if (type == CHAINFS_TYPE_SYMLINK) {
		return (VLNK);
	}
	if (type == CHAINFS_TYPE_SOCK) {
		return (VSOCK);
	}
	return (VREG);
}

static int
chainfs_entry_dtype(u8 type)
{
	if (type == CHAINFS_TYPE_DIR) {
		return (VDIR);
	}
	if (type == CHAINFS_TYPE_SYMLINK) {
		return (VLNK);
	}
	if (type == CHAINFS_TYPE_SOCK) {
		return (VSOCK);
	}
	return (VREG);
}

static void
chainfs_copy_name(const char *src, char *dst)
{
	int	j;

	for (j = 0; j < VFS_NAME_MAX - 1 && src[j] != '\0'; j++) {
		dst[j] = src[j];
	}
	dst[j] = '\0';
}

static int
chainfs_vnode_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	chainfs_file_entry_t	entry;
	u32			bytes_read, to_read;
	int			ret;

	if (!buf || !vn->data) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = chainfs_read_entry_at(vn->fs_entry_block, vn->fs_entry_offset,
	    &entry);
	if (ret != 0) {
		return (ret);
	}
	if (entry.type == CHAINFS_TYPE_DIR) {
		return (-API_ERR_IS_DIR);
	}
	if (offset >= entry.size) {
		return (0);
	}

	to_read = (count > 0xFFFFFFFFULL) ? 0xFFFFFFFFU : (u32)count;
	if (to_read > entry.size - (u32)offset) {
		to_read = entry.size - (u32)offset;
	}

	bytes_read = 0;
	ret = chainfs_read_file_range((const char *)vn->data, (u8 *)buf,
	    to_read, (u32)offset, &bytes_read);
	if (ret != 0) {
		return (ret);
	}

	vn->size = entry.size;
	return ((int)bytes_read);
}

static int
chainfs_vnode_write(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	chainfs_file_entry_t	entry;
	u32			end_pos, new_size, old_size, write_off;
	int			ret;

	if (!vn->data || !buf || offset > 0xFFFFFFFFULL ||
	    count > 0x7FFFFFFFULL) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = chainfs_read_entry_at(vn->fs_entry_block, vn->fs_entry_offset,
	    &entry);
	if (ret != 0) {
		return (ret);
	}
	if (entry.type == CHAINFS_TYPE_DIR) {
		return (-API_ERR_IS_DIR);
	}

	write_off = (u32)offset;
	if ((u32)count > 0xFFFFFFFFU - write_off) {
		return (-API_ERR_FILE_TOO_BIG);
	}

	old_size = entry.size;
	end_pos = write_off + (u32)count;
	new_size = (end_pos > old_size) ? end_pos : old_size;

	if (new_size != old_size) {
		ret = chainfs_truncate((const char *)vn->data, new_size);
		if (ret != 0) {
			return (ret);
		}
	}
	if (count != 0) {
		ret = chainfs_write_file_range((const char *)vn->data,
		    (const u8 *)buf, (u32)count, write_off);
		if (ret != 0) {
			return (ret);
		}
	}

	vn->size = new_size;
	return ((int)count);
}

static int
chainfs_vnode_readlink(vnode_t *vn, char *buf, size_t bufsize)
{
	chainfs_file_entry_t	entry;
	int			ret;

	if (!vn->data || !buf || bufsize == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = chainfs_read_entry_at(vn->fs_entry_block, vn->fs_entry_offset,
	    &entry);
	if (ret != 0) {
		return (ret);
	}
	if (entry.type != CHAINFS_TYPE_SYMLINK) {
		return (-API_ERR_BAD_VALUE);
	}
	return (chainfs_readlink((const char *)vn->data, buf,
	    (u32)bufsize));
}

static int
chainfs_vnode_stat(vnode_t *vn, posix_stat_t *st)
{
	chainfs_file_entry_t	entry;
	int			ret;

	if (!vn->data || !st) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = chainfs_read_entry_at(vn->fs_entry_block, vn->fs_entry_offset,
	    &entry);
	if (ret != 0) {
		return (ret);
	}

	memset(st, 0, sizeof(posix_stat_t));
	st->st_mode = entry.mode;
	st->st_size = (s64)entry.size;
	st->st_blksize = CHAINFS_CLUSTER_SIZE;
	st->st_blocks = (s64)((entry.size + CHAINFS_CLUSTER_SIZE - 1) /
	    CHAINFS_CLUSTER_SIZE);
	st->st_nlink = entry.nlink;
	st->st_uid = entry.uid;
	st->st_gid = entry.gid;
	st->st_ino = entry.inode;
	st->st_atime = entry.atime;
	st->st_atime_nsec = entry.atime_nsec;
	st->st_mtime = entry.mtime;
	st->st_mtime_nsec = entry.mtime_nsec;
	st->st_ctime = entry.ctime;
	st->st_ctime_nsec = entry.ctime_nsec;
	vn->size = entry.size;
	vn->mode = entry.mode;
	vn->uid = entry.uid;
	vn->gid = entry.gid;
	return (0);
}

static int
chainfs_vnode_setattr(vnode_t *vn, const vfs_attr_t *attr)
{
	if (vn == NULL || vn->data == NULL || attr == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	return (chainfs_setattr((const char *)vn->data, attr->mask,
	    attr->mode, attr->uid, attr->gid, attr->atime,
	    attr->atime_nsec, attr->mtime, attr->mtime_nsec));
}

static int
chainfs_vnode_readdir(vnode_t *vn, u32 index, char *name, int *type)
{
	vfs_dirent_t		entry;
	u32			count;
	int			ret;

	count = 0;
	ret = chainfs_vnode_listdir(vn, index, &entry, 1, &count);
	if (ret != 0) {
		return (ret);
	}
	if (count == 0) {
		return (0);
	}
	chainfs_copy_name(entry.name, name);
	if (type) {
		*type = entry.type;
	}
	return (1);
}

static int
chainfs_vnode_listdir(vnode_t *vn, u32 start, vfs_dirent_t *entries,
    u32 max_entries, u32 *count)
{
	chainfs_file_entry_t	*files;
	char			*path;
	u32			fs_count, i, limit;
	int			ret;

	path = (char *)vn->data;
	if (!path || !entries || !count) {
		return (-API_ERR_BAD_VALUE);
	}

	*count = 0;
	if (max_entries == 0) {
		return (0);
	}
	limit = max_entries;
	if (limit > VFS_BACK_LISTDIR_BATCH) {
		limit = VFS_BACK_LISTDIR_BATCH;
	}
	files = kmem_alloc(VFS_BACK_LISTDIR_BATCH * sizeof(*files));
	if (files == NULL) {
		return (-API_ERR_NO_MEMORY);
	}

	fs_count = 0;
	ret = chainfs_list_dir_range(path, start, files, limit,
	    &fs_count, NULL);
	if (ret != 0) {
		kmem_free(files);
		return (ret);
	}

	for (i = 0; i < fs_count; i++) {
		memset(&entries[i], 0, sizeof(entries[i]));
		chainfs_copy_name(files[i].name, entries[i].name);
		entries[i].type = chainfs_entry_dtype(files[i].type);
	}
	*count = fs_count;
	kmem_free(files);
	return (0);
}

static int
vfs_root_readdir(vnode_t *vn, u32 index, char *name, int *type)
{
	vfs_dirent_t	entry;
	u32		count;
	int		ret;

	if (!name) {
		return (-API_ERR_BAD_VALUE);
	}
	count = 0;
	ret = vfs_root_listdir(vn, index, &entry, 1, &count);
	if (ret != 0) {
		return (ret);
	}
	if (count == 0) {
		return (0);
	}
	chainfs_copy_name(entry.name, name);
	if (type) {
		*type = entry.type;
	}
	return (1);
}

static int
vfs_root_chain_name_exists(const char *name)
{
	chainfs_file_entry_t	entry;
	char			path[VFS_BACK_MAX_PATH];
	u32			entry_block, entry_offset;
	int			len, i;

	if (!name || name[0] == '\0') {
		return (0);
	}
	len = strlen(name);
	if (len + 2 > VFS_BACK_MAX_PATH) {
		return (0);
	}

	path[0] = '/';
	for (i = 0; i < len; i++) {
		path[i + 1] = name[i];
	}
	path[len + 1] = '\0';

	return (chainfs_resolve_path(path, &entry, &entry_block,
	    &entry_offset) == 0);
}

static int
vfs_root_listdir(vnode_t *vn, u32 start, vfs_dirent_t *entries,
    u32 max_entries, u32 *count)
{
	chainfs_file_entry_t	*files;
	char			mount_name[VFS_NAME_MAX];
	u32			chain_count, fs_count, copied, mount_index;
	u32			seen, i, limit;
	int			ret;

	(void)vn;

	if (!entries || !count) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}

	*count = 0;
	if (max_entries == 0) {
		return (0);
	}

	limit = max_entries;
	if (limit > VFS_BACK_LISTDIR_BATCH) {
		limit = VFS_BACK_LISTDIR_BATCH;
	}
	files = kmem_alloc(VFS_BACK_LISTDIR_BATCH * sizeof(*files));
	if (files == NULL) {
		return (-API_ERR_NO_MEMORY);
	}

	chain_count = 0;
	fs_count = 0;
	ret = chainfs_list_dir_range("/", start, files, limit,
	    &fs_count, &chain_count);
	if (ret != 0) {
		kmem_free(files);
		return (ret);
	}

	copied = 0;
	for (i = 0; i < fs_count; i++) {
		memset(&entries[copied], 0, sizeof(entries[copied]));
		chainfs_copy_name(files[i].name, entries[copied].name);
		entries[copied].type = chainfs_entry_dtype(files[i].type);
		copied++;
	}
	if (copied >= max_entries ||
	    (start < chain_count && start + copied < chain_count)) {
		*count = copied;
		kmem_free(files);
		return (0);
	}

	mount_index = (start > chain_count) ? start - chain_count : 0;
	seen = 0;
	for (i = 0; i < (u32)vfs_mount_count && copied < max_entries; i++) {
		if (strcmp(vfs_mounts[i].path, "/") == 0) {
			continue;
		}
		if (vfs_mount_root_name(vfs_mounts[i].path, mount_name,
		    sizeof(mount_name)) != 0) {
			continue;
		}
		if (vfs_root_chain_name_exists(mount_name)) {
			continue;
		}
		if (seen < mount_index) {
			seen++;
			continue;
		}

		memset(&entries[copied], 0, sizeof(entries[copied]));
		chainfs_copy_name(mount_name, entries[copied].name);
		entries[copied].type = VDIR;
		copied++;
		seen++;
	}

	*count = copied;
	kmem_free(files);
	return (0);
}

static vnode_t *
chainfs_back_lookup(const char *path)
{
	chainfs_file_entry_t	entry;
	char			*path_copy;
	vnode_t			*vn;
	u32			entry_block, entry_offset;
	int			len, vtype;

	if (!chainfs_back_ready()) {
		return (NULL);
	}
	if (chainfs_resolve_path(path, &entry, &entry_block,
	    &entry_offset) != 0) {
		return (NULL);
	}

	vtype = chainfs_entry_vtype(entry.type);
	vn = vnode_alloc(vtype, entry.name);
	if (!vn) {
		return (NULL);
	}

	vn->size = entry.size;
	vn->mode = entry.mode;
	vn->uid = entry.uid;
	vn->gid = entry.gid;
	if (vtype == VSOCK) {
		return (vn);
	}

	path_copy = (char *)kmem_calloc(VFS_BACK_MAX_PATH, 1);
	if (!path_copy) {
		vnode_release(vn);
		return (NULL);
	}

	len = strlen(path);
	if (len >= VFS_BACK_MAX_PATH) {
		len = VFS_BACK_MAX_PATH - 1;
	}
	memcpy(path_copy, path, len);
	path_copy[len] = '\0';

	vn->data = path_copy;
	vn->data_owned = 1;
	vn->fs_entry_block = entry_block;
	vn->fs_entry_offset = entry_offset;
	vn->read_fn = chainfs_vnode_read;
	vn->write_fn = chainfs_vnode_write;
	vn->stat_fn = chainfs_vnode_stat;
	vn->setattr_fn = chainfs_vnode_setattr;
	vn->readdir_fn = chainfs_vnode_readdir;
	vn->listdir_fn = chainfs_vnode_listdir;
	vn->readlink_fn = chainfs_vnode_readlink;

	if (strcmp(path, "/") == 0) {
		vn->readdir_fn = vfs_root_readdir;
		vn->listdir_fn = vfs_root_listdir;
	}
	return (vn);
}

static int
chainfs_back_init(void)
{
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}
	return (0);
}

static int
chainfs_back_create_file(const char *path)
{
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}
	return (chainfs_write_file(path, (const u8 *)"", 0, 0));
}

static int
chainfs_back_mkdir(const char *path)
{
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}
	return (chainfs_mkdir(path));
}

static int
chainfs_back_rmdir(const char *path)
{
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}
	return (chainfs_rmdir(path));
}

static int
chainfs_back_unlink(const char *path)
{
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}
	return (chainfs_delete_file(path));
}

static int
chainfs_back_rename(const char *oldpath, const char *newpath)
{
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}
	return (chainfs_rename(oldpath, newpath));
}

static int
chainfs_back_truncate(const char *path, u64 length)
{
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}
	return (chainfs_truncate(path, length));
}

static int
chainfs_back_symlink(const char *target, const char *linkpath)
{
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}
	return (chainfs_symlink(target, linkpath));
}

static int
chainfs_back_link(const char *oldpath, const char *newpath)
{
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}
	return (chainfs_link(oldpath, newpath));
}

static int
chainfs_back_write_file(const char *path, const u8 *data, u32 size)
{
	if (!chainfs_back_ready()) {
		return (-API_ERR_IO);
	}
	return (chainfs_write_file(path, data, size, size));
}

static int
devfs_back_init(void)
{
	devfs_init();
	return (0);
}

static vnode_t *
devfs_back_lookup(const char *path)
{
	vnode_t	*vn;

	vn = devfs_lookup(path);
	if (vn) {
		return (vn);
	}
	if (strcmp(path, "/dev") == 0 || strcmp(path, "/dev/") == 0) {
		vn = vnode_alloc(VDIR, "dev");
		if (vn) {
			vn->readdir_fn = devfs_root_readdir;
			vn->listdir_fn = devfs_root_listdir;
			vn->data = NULL;
		}
		return (vn);
	}
	return (NULL);
}

int
vfs_back_init(void)
{
	vfs_mount_count = 0;
	vfs_next_mount_id = 1;
	vfs_back_ops_count = 0;
	memset(vfs_back_ops_registry, 0, sizeof(vfs_back_ops_registry));
	strcpy(vfs_back_cwd, "/");
	return (0);
}

int
vfs_back_register_ops(const vfs_back_ops_t *ops)
{
	int	i;

	if (ops == NULL || ops->name == NULL ||
	    strlen(ops->name) >= VFS_FSTYPE_MAX ||
	    (ops->lookup == NULL && ops->lookup_relative == NULL &&
	    ops->lookup_relative_checked == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	for (i = 0; i < vfs_back_ops_count; i++) {
		if (vfs_back_ops_registry[i] == ops ||
		    strcmp(vfs_back_ops_registry[i]->name, ops->name) == 0) {
			return (0);
		}
	}
	if (vfs_back_ops_count >= VFS_BACK_MAX_OPS) {
		return (-API_ERR_OBJECTS_FULL);
	}
	vfs_back_ops_registry[vfs_back_ops_count++] = ops;
	drivers_log("[VFS] backend registered: %s\n", ops->name);
	return (0);
}

const vfs_back_ops_t *
vfs_chainfs_back_ops(void)
{
	return (&chainfs_back_ops);
}

const vfs_back_ops_t *
vfs_devfs_back_ops(void)
{
	return (&devfs_back_ops);
}

int
vfs_back_mount(const char *path, const vfs_back_ops_t *ops)
{
	return (vfs_back_mount_flags(path, ops, 0));
}

int
vfs_back_mount_flags(const char *path, const vfs_back_ops_t *ops, u64 flags)
{
	char	mount_path[VFS_BACK_MAX_PATH];
	int	i, len, ret;

	if (!path || !ops || (!ops->lookup && !ops->lookup_relative &&
	    !ops->lookup_relative_checked)) {
		return (-API_ERR_BAD_VALUE);
	}
	flags |= ops->required_flags;
	if ((flags & ~VFS_MNT_SUPPORTED) != 0) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if (vfs_mount_count >= VFS_BACK_MAX_MOUNTS) {
		return (-API_ERR_OBJECTS_FULL);
	}

	ret = vfs_mount_path_copy(path, mount_path,
	    sizeof(mount_path));
	if (ret != 0) {
		return (ret);
	}
	len = strlen(mount_path);

	for (i = 0; i < vfs_mount_count; i++) {
		if (strcmp(vfs_mounts[i].path, mount_path) == 0) {
			return (-API_ERR_EXISTS);
		}
	}

	memset(vfs_mounts[vfs_mount_count].path, 0, VFS_BACK_MAX_PATH);
	memcpy(vfs_mounts[vfs_mount_count].path, mount_path, len);
	vfs_mounts[vfs_mount_count].path[len] = '\0';
	vfs_mounts[vfs_mount_count].ops = ops;
	vfs_mounts[vfs_mount_count].flags = flags;
	vfs_mounts[vfs_mount_count].id = vfs_next_mount_id++;
	vfs_mounts[vfs_mount_count].refs = 0;
	if (vfs_next_mount_id == 0) {
		vfs_next_mount_id = 1;
	}
	vfs_mount_count++;
	return (0);
}

int
vfs_back_mount_named(const char *path, const char *fstype, u64 flags)
{
	const vfs_back_ops_t	*ops;

	ops = vfs_back_find_ops(fstype);
	if (!ops) {
		return (-API_ERR_NODEV);
	}
	return (vfs_back_mount_flags(path, ops, flags));
}

int
vfs_back_umount(const char *path)
{
	char	mount_path[VFS_BACK_MAX_PATH];
	int	i, j;
	int	ret;

	ret = vfs_mount_path_copy(path, mount_path,
	    sizeof(mount_path));
	if (ret != 0) {
		return (ret);
	}
	if (strcmp(mount_path, "/") == 0) {
		return (-API_ERR_BUSY);
	}

	for (i = 0; i < vfs_mount_count; i++) {
		if (strcmp(vfs_mounts[i].path, mount_path) != 0) {
			continue;
		}
		if (vfs_mounts[i].refs != 0) {
			return (-API_ERR_BUSY);
		}
		for (j = 0; j < vfs_mount_count; j++) {
			if (j == i) {
				continue;
			}
			if (vfs_path_starts_with(vfs_mounts[j].path,
			    mount_path)) {
				return (-API_ERR_BUSY);
			}
		}
		if (vfs_mounts[i].ops && vfs_mounts[i].ops->umount) {
			ret = vfs_mounts[i].ops->umount(mount_path);
			if (ret != 0) {
				return (ret);
			}
		}
		for (j = i; j < vfs_mount_count - 1; j++) {
			vfs_mounts[j] = vfs_mounts[j + 1];
		}
		memset(&vfs_mounts[vfs_mount_count - 1], 0,
		    sizeof(vfs_mount_t));
		vfs_mount_count--;
		return (0);
	}

	return (-API_ERR_NOT_FOUND);
}

int
vfs_back_mount_can_read(u32 mount_id)
{
	vfs_mount_t	*mnt;

	if (mount_id == 0) {
		return (1);
	}
	mnt = vfs_back_find_mount_id(mount_id);
	return (vfs_back_mount_access_ok(mnt, 0, 0));
}

int
vfs_back_mount_can_write(u32 mount_id)
{
	vfs_mount_t	*mnt;

	if (mount_id == 0) {
		return (1);
	}
	mnt = vfs_back_find_mount_id(mount_id);
	return (vfs_back_mount_access_ok(mnt, 1, 0));
}

int
vfs_back_mount_can_exec(const char *path)
{
	vfs_mount_t	*mnt;

	mnt = vfs_back_find_mount(path);
	return (vfs_back_mount_access_ok(mnt, 0, 1));
}

int
vfs_back_mount_check_write(u32 mount_id)
{
	vfs_mount_t	*mnt;

	if (mount_id == 0) {
		return (0);
	}
	mnt = vfs_back_find_mount_id(mount_id);
	if (mnt == NULL) {
		return (-API_ERR_NOT_FOUND);
	}
	if ((mnt->flags & VFS_MNT_RDONLY) != 0) {
		return (-API_ERR_READ_ONLY);
	}
	return (vfs_back_mount_access_ok(mnt, 1, 0) ? 0 : -API_ERR_ACCESS);
}

int
vfs_back_mount_list(u32 start, vfs_mount_info_t *entries, u32 maximum,
    u32 *count)
{
	vfs_mount_info_t	*info;
	vfs_mount_t	*mnt;
	u32		index;

	if (count == NULL || (maximum != 0 && entries == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	*count = 0;
	smp_lock();
	for (index = start; index < (u32)vfs_mount_count &&
	    *count < maximum; index++) {
		mnt = &vfs_mounts[index];
		info = &entries[*count];
		memset(info, 0, sizeof(*info));
		info->mount_id = mnt->id;
		info->flags = mnt->flags;
		memcpy(info->path, mnt->path, strlen(mnt->path) + 1);
		strncpy(info->fstype, mnt->ops->name,
		    sizeof(info->fstype) - 1);
		(*count)++;
	}
	smp_unlock();
	return (0);
}

int
vfs_back_type_list(u32 start, vfs_type_info_t *entries, u32 maximum,
    u32 *count)
{
	const vfs_back_ops_t	*ops;
	vfs_type_info_t		*info;
	u32			index;

	if (count == NULL || (maximum != 0 && entries == NULL)) {
		return (-API_ERR_BAD_VALUE);
	}
	*count = 0;
	smp_lock();
	for (index = start; index < (u32)vfs_back_ops_count &&
	    *count < maximum; index++) {
		ops = vfs_back_ops_registry[index];
		info = &entries[*count];
		memset(info, 0, sizeof(*info));
		strncpy(info->name, ops->name, sizeof(info->name) - 1);
		info->requires_device = ops->requires_device;
		(*count)++;
	}
	smp_unlock();
	return (0);
}

int
vfs_back_mount_can_exec_id(u32 mount_id)
{
	vfs_mount_t	*mnt;
	if (mount_id == 0) {
		return (1);
	}
	mnt = vfs_back_find_mount_id(mount_id);
	return (vfs_back_mount_access_ok(mnt, 0, 1));
}

int
vfs_back_mount_ref(u32 mount_id)
{
	int	i;

	if (mount_id == 0) {
		return (0);
	}
	for (i = 0; i < vfs_mount_count; i++) {
		if (vfs_mounts[i].id == mount_id) {
			vfs_mounts[i].refs++;
			return (0);
		}
	}
	return (-API_ERR_BAD_VALUE);
}

int
vfs_back_mount_unref(u32 mount_id)
{
	int	i;

	if (mount_id == 0) {
		return (0);
	}
	for (i = 0; i < vfs_mount_count; i++) {
		if (vfs_mounts[i].id != mount_id) {
			continue;
		}
		if (vfs_mounts[i].refs > 0) {
			vfs_mounts[i].refs--;
		}
		return (0);
	}
	return (-API_ERR_BAD_VALUE);
}

int
vfs_back_resolve(const char *path, vnode_t **out, int follow)
{
	char	*resolved;
	vnode_t	*vn;
	int	ret;

	if (!path || !out || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(path, &resolved, follow, 0);
	if (ret != 0) {
		return (ret);
	}
	ret = vfs_back_lookup(resolved, &vn);
	kmem_free(resolved);
	if (ret != 0) {
		return (ret);
	}
	*out = vn;
	return (0);
}

int
vfs_back_create_file(const char *path)
{
	char		*resolved;
	vfs_mount_t	*mnt;
	int		 ret;

	if (!path || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(path, &resolved, 1, 1);
	if (ret != 0) {
		return (ret);
	}
	mnt = vfs_back_find_mount(resolved);
	if (!mnt || !mnt->ops) {
		ret = -API_ERR_NOT_FOUND;
		goto out;
	}
	if (!mnt->ops->create_file) {
		ret = -API_ERR_NOT_SUPPORTED;
		goto out;
	}
	if ((mnt->flags & VFS_MNT_RDONLY) != 0) {
		ret = -API_ERR_READ_ONLY;
		goto out;
	}
	if (!vfs_back_mount_access_ok(mnt, 1, 0)) {
		ret = -API_ERR_ACCESS;
		goto out;
	}
	ret = mnt->ops->create_file(resolved);
out:
	kmem_free(resolved);
	return (ret);
}

int
vfs_back_mkdir(const char *path)
{
	char		*resolved;
	vfs_mount_t	*mnt;
	vnode_t		*existing;
	int		 ret;

	if (!path || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(path, &resolved, 0, 1);
	if (ret != 0) {
		return (ret);
	}
	ret = vfs_back_lookup(resolved, &existing);
	if (ret == 0) {
		vnode_release(existing);
		kmem_free(resolved);
		return (-API_ERR_EXISTS);
	}
	if (ret != -API_ERR_NOT_FOUND) {
		kmem_free(resolved);
		return (ret);
	}
	mnt = vfs_back_find_mount(resolved);
	if (!mnt || !mnt->ops) {
		ret = -API_ERR_NOT_FOUND;
		goto out;
	}
	if (!mnt->ops->mkdir) {
		ret = -API_ERR_NOT_SUPPORTED;
		goto out;
	}
	if ((mnt->flags & VFS_MNT_RDONLY) != 0) {
		ret = -API_ERR_READ_ONLY;
		goto out;
	}
	if (!vfs_back_mount_access_ok(mnt, 1, 0)) {
		ret = -API_ERR_ACCESS;
		goto out;
	}
	ret = mnt->ops->mkdir(resolved);
out:
	kmem_free(resolved);
	return (ret);
}

int
vfs_back_rmdir(const char *path)
{
	char		*resolved;
	vfs_mount_t	*mnt;
	int		 ret;

	if (!path || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(path, &resolved, 0, 0);
	if (ret != 0) {
		return (ret);
	}
	mnt = vfs_back_find_mount(resolved);
	if (!mnt || !mnt->ops) {
		ret = -API_ERR_NOT_FOUND;
		goto out;
	}
	if (!mnt->ops->rmdir) {
		ret = -API_ERR_NOT_SUPPORTED;
		goto out;
	}
	if ((mnt->flags & VFS_MNT_RDONLY) != 0) {
		ret = -API_ERR_READ_ONLY;
		goto out;
	}
	if (!vfs_back_mount_access_ok(mnt, 1, 0)) {
		ret = -API_ERR_ACCESS;
		goto out;
	}
	ret = mnt->ops->rmdir(resolved);
out:
	kmem_free(resolved);
	return (ret);
}

int
vfs_back_unlink(const char *path)
{
	char		*resolved;
	vfs_mount_t	*mnt;
	int		 ret;

	if (!path || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(path, &resolved, 0, 0);
	if (ret != 0) {
		return (ret);
	}
	mnt = vfs_back_find_mount(resolved);
	if (!mnt || !mnt->ops) {
		ret = -API_ERR_NOT_FOUND;
		goto out;
	}
	if (!mnt->ops->unlink) {
		ret = -API_ERR_NOT_SUPPORTED;
		goto out;
	}
	if ((mnt->flags & VFS_MNT_RDONLY) != 0) {
		ret = -API_ERR_READ_ONLY;
		goto out;
	}
	if (!vfs_back_mount_access_ok(mnt, 1, 0)) {
		ret = -API_ERR_ACCESS;
		goto out;
	}
	ret = mnt->ops->unlink(resolved);
out:
	kmem_free(resolved);
	return (ret);
}

int
vfs_back_rename(const char *oldpath, const char *newpath)
{
	char		*old_resolved, *new_resolved;
	vfs_mount_t	*old_mnt, *new_mnt;
	int		 ret;

	if (!oldpath || !newpath || oldpath[0] == '\0' ||
	    newpath[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(oldpath, &old_resolved, 0, 0);
	if (ret != 0) {
		return (ret);
	}
	ret = vfs_back_resolve_path(newpath, &new_resolved, 0, 1);
	if (ret != 0) {
		kmem_free(old_resolved);
		return (ret);
	}
	old_mnt = vfs_back_find_mount(old_resolved);
	new_mnt = vfs_back_find_mount(new_resolved);
	if (!old_mnt || !new_mnt) {
		ret = -API_ERR_NOT_FOUND;
		goto out;
	}
	if (old_mnt != new_mnt) {
		ret = -API_ERR_CROSS_DEVICE;
		goto out;
	}
	if (!old_mnt->ops || !old_mnt->ops->rename) {
		ret = -API_ERR_NOT_SUPPORTED;
		goto out;
	}
	if ((old_mnt->flags & VFS_MNT_RDONLY) != 0) {
		ret = -API_ERR_READ_ONLY;
		goto out;
	}
	if (!vfs_back_mount_access_ok(old_mnt, 1, 0)) {
		ret = -API_ERR_ACCESS;
		goto out;
	}
	ret = old_mnt->ops->rename(old_resolved, new_resolved);
out:
	kmem_free(old_resolved);
	kmem_free(new_resolved);
	return (ret);
}

int
vfs_back_truncate(const char *path, u64 length)
{
	char		*resolved;
	vfs_mount_t	*mnt;
	int		 ret;

	if (!path || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(path, &resolved, 1, 0);
	if (ret != 0) {
		return (ret);
	}
	mnt = vfs_back_find_mount(resolved);
	if (!mnt || !mnt->ops) {
		ret = -API_ERR_NOT_FOUND;
		goto out;
	}
	if (!mnt->ops->truncate) {
		ret = -API_ERR_NOT_SUPPORTED;
		goto out;
	}
	if ((mnt->flags & VFS_MNT_RDONLY) != 0) {
		ret = -API_ERR_READ_ONLY;
		goto out;
	}
	if (!vfs_back_mount_access_ok(mnt, 1, 0)) {
		ret = -API_ERR_ACCESS;
		goto out;
	}
	ret = mnt->ops->truncate(resolved, length);
out:
	kmem_free(resolved);
	return (ret);
}

int
vfs_back_symlink(const char *target, const char *linkpath)
{
	char		*resolved;
	vfs_mount_t	*mnt;
	int		 ret;

	if (!target || !linkpath || target[0] == '\0' ||
	    linkpath[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(linkpath, &resolved, 0, 1);
	if (ret != 0) {
		return (ret);
	}
	mnt = vfs_back_find_mount(resolved);
	if (!mnt || !mnt->ops) {
		ret = -API_ERR_NOT_FOUND;
		goto out;
	}
	if (!mnt->ops->symlink) {
		ret = -API_ERR_NOT_SUPPORTED;
		goto out;
	}
	if ((mnt->flags & VFS_MNT_RDONLY) != 0) {
		ret = -API_ERR_READ_ONLY;
		goto out;
	}
	if (!vfs_back_mount_access_ok(mnt, 1, 0)) {
		ret = -API_ERR_ACCESS;
		goto out;
	}
	ret = mnt->ops->symlink(target, resolved);
out:
	kmem_free(resolved);
	return (ret);
}

int
vfs_back_link(const char *oldpath, const char *newpath)
{
	char		*old_resolved, *new_resolved;
	vfs_mount_t	*old_mnt, *new_mnt;
	int		 ret;

	if (!oldpath || !newpath || oldpath[0] == '\0' ||
	    newpath[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(oldpath, &old_resolved, 0, 0);
	if (ret != 0) {
		return (ret);
	}
	ret = vfs_back_resolve_path(newpath, &new_resolved, 0, 1);
	if (ret != 0) {
		kmem_free(old_resolved);
		return (ret);
	}
	old_mnt = vfs_back_find_mount(old_resolved);
	new_mnt = vfs_back_find_mount(new_resolved);
	if (!old_mnt || !new_mnt) {
		ret = -API_ERR_NOT_FOUND;
		goto out;
	}
	if (old_mnt != new_mnt) {
		ret = -API_ERR_CROSS_DEVICE;
		goto out;
	}
	if (!old_mnt->ops || !old_mnt->ops->link) {
		ret = -API_ERR_NOT_SUPPORTED;
		goto out;
	}
	if ((old_mnt->flags & VFS_MNT_RDONLY) != 0) {
		ret = -API_ERR_READ_ONLY;
		goto out;
	}
	if (!vfs_back_mount_access_ok(old_mnt, 1, 0)) {
		ret = -API_ERR_ACCESS;
		goto out;
	}
	ret = old_mnt->ops->link(old_resolved, new_resolved);
out:
	kmem_free(old_resolved);
	kmem_free(new_resolved);
	return (ret);
}

int
vfs_back_fsinfo(u32 mount_id, vfs_fsinfo_t *info)
{
	vfs_mount_t *mount;
	int i, result;

	if (info == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	for (i = 0; i < vfs_mount_count; i++) {
		mount = &vfs_mounts[i];
		if (mount->id != mount_id) {
			continue;
		}
		if (mount->ops->fsinfo == NULL) {
			return (-API_ERR_NOT_SUPPORTED);
		}
		memset(info, 0, sizeof(*info));
		result = mount->ops->fsinfo(info);
		info->mount_id = mount_id;
		info->flags = mount->flags;
		return (result);
	}
	return (-API_ERR_NOT_FOUND);
}

int
vfs_back_readlink(const char *path, char *buf, size_t bufsize)
{
	vnode_t	*vn;
	int	ret;

	if (!path || !buf || bufsize == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve(path, &vn, 0);
	if (ret != 0) {
		return (ret);
	}
	if (!vn) {
		return (-API_ERR_NOT_FOUND);
	}

	ret = vnode_readlink(vn, buf, bufsize);
	vnode_release(vn);
	return (ret);
}

int
vfs_back_chdir(const char *path)
{
	char		*resolved;
	vnode_t		*vn;
	int		 ret;

	if (!path || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(path, &resolved, 1, 0);
	if (ret != 0) {
		return (ret);
	}
	ret = vfs_back_lookup(resolved, &vn);
	if (ret != 0) {
		goto out;
	}
	ret = vn->type == VDIR ? 0 : -API_ERR_NOT_DIR;
	vnode_release(vn);
	if (ret == 0) {
		strcpy(vfs_back_cwd, resolved);
	}
out:
	kmem_free(resolved);
	return (ret);
}

int
vfs_back_getcwd(char *buf, u32 size)
{
	size_t		length;

	if (!buf || size == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	length = strlen(vfs_back_cwd) + 1;
	if (length > size) {
		return (-API_ERR_TOO_BIG);
	}
	memcpy(buf, vfs_back_cwd, length);
	return (0);
}

int
vfs_back_write_file(const char *path, const u8 *data, u32 size)
{
	char		*resolved;
	vfs_mount_t	*mnt;
	int		 ret;

	if (!path || path[0] == '\0' || (!data && size != 0)) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = vfs_back_resolve_path(path, &resolved, 1, 1);
	if (ret != 0) {
		return (ret);
	}
	mnt = vfs_back_find_mount(resolved);
	if (!mnt || !mnt->ops) {
		ret = -API_ERR_NOT_FOUND;
		goto out;
	}
	if (!mnt->ops->write_file) {
		ret = -API_ERR_NOT_SUPPORTED;
		goto out;
	}
	if ((mnt->flags & VFS_MNT_RDONLY) != 0) {
		ret = -API_ERR_READ_ONLY;
		goto out;
	}
	if (!vfs_back_mount_access_ok(mnt, 1, 0)) {
		ret = -API_ERR_ACCESS;
		goto out;
	}
	ret = mnt->ops->write_file(resolved, data, size);
out:
	kmem_free(resolved);
	return (ret);
}
