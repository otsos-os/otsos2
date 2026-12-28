/* !DEFINES!

$define %type vfs_mount_t as a mount point and its pinned backend instance
$define %type vfs_transaction as a thread-owned transaction on one mount
$define %func vfs_path_starts_with as function with args const char *,
	const char *
$define %func vfs_mount_path_copy as function with args const char *,
	char *, int
$define %func vfs_collapse_slashes as procedure with args char *
$define %func vfs_stat_view as function with args vnode_t *, posix_stat_t *,
	const struct vfs_transaction *
$define %func vfs_access_view as function with args vnode_t *, u32,
	const struct vfs_transaction *
$define %func vfs_readlink_view as function with args vnode_t *, char *,
	size_t, const struct vfs_transaction *
$define %func vfs_path_from_dir as function with args vnode_t *, const char *,
	const struct vfs_transaction *, char *
$define %func vfs_change_paths as function with args const struct vfs_change *,
	const struct vfs_transaction *, char **, char **
$define %func vfs_path_has_mount as function with args const char *
$define %func vfs_mount_visible as function with args const vfs_mount_t *,
	const process_t *
$define %func vfs_detach_mount as function with args int
$define %func vfs_cleanup_process_mounts as function with args
	const struct process *
$define %func vfs_mount_requires_device as function with args const char *
$define %func vfs_tx_begin as function with args vfs_mount_t *,
	struct vfs_transaction *, int
$define %func vfs_tx_finish as function with args struct vfs_transaction *, int
$define %func vfs_back_tx_pin as function with args struct vfs_transaction **
$define %func vfs_back_tx_view as function with args
	const struct vfs_transaction *, u32
$define %func vfs_back_tx_check_mount as function with args u32
$define %func vfs_transaction_open as function with args const char *,
	struct vfs_transaction **
$define %func vfs_transaction_complete as function with args
	struct vfs_transaction *, int
$define %func vfs_transaction_destroy as procedure with args
	struct vfs_transaction *
$define %func vfs_resolve_at as function with args vnode_t *, const char *,
	vnode_t **, int
$define %func vfs_path_expand_link as function with args const char *, size_t,
	const char *, const char *, char *
$define %func vfs_back_resolve_path as function with args const char *, char **,
    int, int, const struct vfs_transaction *, const char *, int
$define %func vfs_walk_at as function with args vnode_t *, const char *,
    vnode_t **, int, const char *
$define %func vfs_resolve_alt as function with args const char *,
    const char *, vnode_t **
$define %func vfs_back_root_mount as function with args void
$define %func vfs_back_find_ops as function with args const char *
$define %func vfs_back_find_mount as function with args const char *
$define %func vfs_back_find_mount_id as function with args u32
$define %func vfs_back_mount_access_ok as function with args vfs_mount_t *,
	int, int
$define %func vfs_mount_relative as function with args const vfs_mount_t *,
	const char *
$define %func vfs_backend_lookup as function with args vfs_mount_t *, void *,
	const char *, vnode_t **
$define %func vfs_backend_change as function with args vfs_mount_t *, void *,
	const struct vfs_change *
$define %func vfs_back_lookup as function with args const char *, vnode_t **,
	const struct vfs_transaction *
$define %func vfs_mount_root_name as function with args const char *,
	char *, int
$define %func vfs_back_list_root as function with args vnode_t *, u32,
	vfs_dirent_t *, u32, u32 *
$define %func devfs_back_init as function with args void
$define %func devfs_back_lookup as function with args const char *
$define %func vfs_back_init as function with args void
$define %func vfs_back_register_ops as function with args const vfs_back_ops_t *
$define %func vfs_devfs_back_ops as function with args void
$define %func vfs_back_mount as function with args const char *,
	const vfs_back_ops_t *
$define %func vfs_publish_mount as function with args const char *,
	const vfs_back_ops_t *, u64, disk_t *, void *
$define %func vfs_back_mount_flags as function with args const char *,
	const vfs_back_ops_t *, u64
$define %func vfs_back_mount_disk as function with args const char *,
	const vfs_back_ops_t *, disk_t *, u64
$define %func vfs_back_mount_named as function with args const char *,
	const char *, const char *, u64
$define %func vfs_back_umount as function with args const char *
$define %func vfs_back_mount_can_read as function with args u32
$define %func vfs_back_mount_can_write as function with args u32
$define %func vfs_back_mount_can_exec as function with args const char *
$define %func vfs_back_mount_check_write as function with args u32
$define %func vfs_back_mount_list as function with args u32,
	vfs_mount_info_t *, u32, u32 *
$define %func vfs_back_type_list as function with args u32,
	vfs_type_info_t *, u32, u32 *
$define %func vfs_back_mount_can_exec_id as function with args u32
$define %func vfs_back_mount_ref as function with args u32
$define %func vfs_back_vnode_unpin as procedure with args vnode_t *
$define %func vfs_back_mount_unref as function with args u32
$define %func vfs_back_resolve as function with args const char *,
	vnode_t **, int
$define %func vfs_parent_access as function with args char *, int,
	const struct vfs_transaction *
$define %func vfs_change_access as function with args const struct vfs_change *,
	char *, char *, const struct vfs_transaction *
$define %func vfs_creation_attributes as function with args struct vfs_change *,
	vfs_attr_t *, const struct vfs_transaction *
$define %func vfs_back_change as function with args const vfs_change *
$define %func vfs_back_create_file as function with args const char *
$define %func vfs_back_mkdir as function with args const char *
$define %func vfs_back_rmdir as function with args const char *
$define %func vfs_back_unlink as function with args const char *
$define %func vfs_back_rename as function with args const char *, const char *
$define %func vfs_back_truncate as function with args const char *, u64
$define %func vfs_back_symlink as function with args const char *, const char *
$define %func vfs_back_link as function with args const char *, const char *
$define %func vfs_back_write_file as function with args const char *,
	const u8 *, u32
$define %func vfs_back_fsinfo as function with args u32, vfs_fsinfo_t *
$define %func vfs_back_readlink as function with args const char *,
	char *, size_t
$define %func vfs_back_chdir as function with args const char *
$define %func vfs_back_getcwd as function with args char *, u32
$define %func vfs_root_disk as function with args void
$define %func vfs_root_volatile as function with args void

*/

/* !SPACE!

$space %internal vfs_path_starts_with, vfs_mount_path_copy
$space %internal vfs_path_expand_link, vfs_back_resolve_path
$space %internal vfs_back_root_mount, vfs_back_find_ops, vfs_back_find_mount
$space %internal vfs_back_find_mount_id, vfs_back_mount_access_ok
$space %internal vfs_mount_relative, vfs_back_lookup, vfs_mount_root_name
$space %internal devfs_back_init, devfs_back_lookup, vfs_publish_mount
$space %internal vfs_backend_lookup, vfs_backend_change, vfs_tx_begin
$space %internal vfs_stat_view, vfs_access_view
$space %internal vfs_tx_finish, vfs_collapse_slashes, vfs_readlink_view
$space %internal vfs_path_from_dir, vfs_change_paths, vfs_path_has_mount
$space %internal vfs_mount_visible, vfs_detach_mount
$space %internal vfs_walk_at
$space %export vfs_resolve_alt
$space %export vfs_resolve_at, vfs_mount_requires_device
$space %export vfs_cleanup_process_mounts
$space %export vfs_back_init, vfs_back_register_ops, vfs_devfs_back_ops
$space %export vfs_back_mount, vfs_back_mount_flags, vfs_back_mount_disk
$space %export vfs_back_mount_named, vfs_back_umount, vfs_back_list_root
$space %export vfs_back_mount_can_read, vfs_back_mount_can_write
$space %export vfs_back_mount_can_exec, vfs_back_mount_check_write
$space %export vfs_back_mount_list, vfs_back_type_list
$space %export vfs_back_mount_can_exec_id
$space %export vfs_back_mount_ref, vfs_back_mount_unref
$space %export vfs_back_vnode_unpin
$space %internal vfs_parent_access, vfs_change_access
$space %internal vfs_creation_attributes
$space %export vfs_back_resolve, vfs_back_change
$space %export vfs_back_create_file, vfs_back_mkdir, vfs_back_rmdir
$space %export vfs_back_unlink, vfs_back_rename, vfs_back_truncate
$space %export vfs_back_symlink, vfs_back_link, vfs_back_write_file
$space %export vfs_back_readlink, vfs_back_chdir, vfs_back_getcwd
$space %export vfs_back_fsinfo, vfs_root_disk, vfs_root_volatile
$space %export vfs_back_tx_pin, vfs_back_tx_view, vfs_back_tx_check_mount
$space %export vfs_transaction_open, vfs_transaction_complete
$space %export vfs_transaction_destroy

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
#include <kernel/api/api.h>
#include <kernel/drivers/disk/disk.h>
#include <kernel/drivers/fs/posix/devfs.h>
#include <kernel/drivers/fs/vfs/back/vfs_back.h>
#include <kernel/process.h>
#include <kernel/smp/smp.h>
#include <kernel/sync/sync.h>
#include <kernel/thread.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>
#include <kernel/io/io.h>
#include <kernel/other/restrict.h>

#define	VFS_BACK_MAX_MOUNTS	8
#define	VFS_BACK_MAX_OPS	16
#define	VFS_BACK_MAX_PATH	VFS_PATH_MAX

typedef struct vfs_mount {
	char			path[VFS_BACK_MAX_PATH];
	const vfs_back_ops_t	*ops;
	disk_t			*disk;
	void			*context;
	u64			flags;
	entity_id_t		owner;
	u32			id;
	u32			refs;
} vfs_mount_t;

struct vfs_transaction {
	vfs_mount_t	*mount;
	void		*data;
	u64		generation;
};

static vfs_mount_t	*vfs_mounts[VFS_BACK_MAX_MOUNTS];
static int		vfs_mount_count;
static u32		vfs_next_mount_id;
static u64		vfs_mount_generation;
static rw_t		vfs_namespace_lock;
static const vfs_back_ops_t *vfs_back_ops_registry[VFS_BACK_MAX_OPS];
static int		vfs_back_ops_count;
static char		vfs_back_cwd[VFS_BACK_MAX_PATH] = "/";

static int	vfs_back_lookup(const char *, vnode_t **,
		    const struct vfs_transaction *);
static int	vfs_tx_begin(vfs_mount_t *, struct vfs_transaction *, int);
static int	vfs_tx_finish(struct vfs_transaction *, int);
static int	devfs_back_init(void);
static int	devfs_back_lookup(void *, void *, const char *, vnode_t **);

static int
vfs_stat_view(vnode_t *vn, posix_stat_t *stat,
    const struct vfs_transaction *view)
{
	struct vnode_request request;

	if (vn->submit == NULL) {
		return (vnode_stat(vn, stat));
	}
	request = (struct vnode_request){ .output = stat,
	    .operation = VNODE_STAT };
	return (vnode_submit_view(vn, &request,
	    vfs_back_tx_view(view, vn->mount_id)));
}

static int
vfs_access_view(vnode_t *vn, u32 access,
    const struct vfs_transaction *view)
{
	posix_stat_t stat;
	int error;

	error = vfs_stat_view(vn, &stat, view);
	return (error != 0 ? error : vfs_stat_access(&stat, access));
}

static int
vfs_readlink_view(vnode_t *vn, char *buf, size_t length,
    const struct vfs_transaction *view)
{
	struct vnode_request	request;

	if (vn->submit == NULL) {
		return (vnode_readlink(vn, buf, length));
	}
	request = (struct vnode_request){ .output = buf, .length = length,
	    .operation = VNODE_READLINK };
	return (vnode_submit_view(vn, &request,
	    vfs_back_tx_view(view, vn->mount_id)));
}

static const vfs_back_ops_t	devfs_back_ops = {
	.name = "devfs",
	.init = devfs_back_init,
	.lookup = devfs_back_lookup,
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

static void
vfs_collapse_slashes(char *path)
{
	char	*src, *dst;

	dst = path;
	for (src = path; *src != '\0'; src++) {
		if (*src == '/' && dst != path && dst[-1] == '/') {
			continue;
		}
		*dst++ = *src;
	}
	*dst = '\0';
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
    int allow_missing_final, const struct vfs_transaction *view,
    const char *altroot, int anchored)
{
	char		*current, *expanded, *link_target, *resolved, *storage;
	char		*saved_link, *physical;
	const char	*root;
	size_t		root_len, suffix_len;
	vnode_t		*vn;
	size_t		component_len, current_len, prefix_len, parent_len;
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
	root_len = altroot ? strlen(altroot) : 0;
	storage = kmem_alloc((altroot ? 4 : 3) * VFS_BACK_MAX_PATH + root_len);
	if (storage == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	/* Walk logical components. Keep the alternate root outside the
	 * working name so that ".." stops there and links stay relative
	 * to their containing directory. */
	current = storage + root_len;
	expanded = current + VFS_BACK_MAX_PATH;
	link_target = expanded + VFS_BACK_MAX_PATH;
	saved_link = link_target + VFS_BACK_MAX_PATH;
	suffix_len = 0;
	if (altroot) {
		memcpy(storage, altroot, root_len);
	}
retry:
	root = !anchored && path[0] == '/' ? altroot : NULL;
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
	for (;;) {
		vfs_collapse_slashes(current);
		current_len = strlen(current);
		physical = root ? storage : current;
		if (root && current_len + root_len >= VFS_PATH_MAX) {
			result = -API_ERR_TOO_BIG;
			break;
		}
		pos = 0;
		while (current[pos] == '/') {
			pos++;
		}
		if (current[pos] == '\0') {
			result = vfs_back_lookup(root ? root : "/", &vn, view);
			if (result != 0) {
				break;
			}
			vnode_release(vn);
			result = 0;
			break;
		}

		result = vfs_back_lookup(root ? root : "/", &vn, view);
		if (result != 0) {
			break;
		}
		result = vn->type == VDIR ? vfs_access_view(vn, 1, view) :
		    -API_ERR_NOT_DIR;
		vnode_release(vn);
		if (result != 0) {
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
				parent_len = start;
				if (component_len == 2) {
					while (parent_len > 1 &&
					    current[parent_len - 1] == '/') {
						parent_len--;
					}
					while (parent_len > 1 &&
					    current[parent_len - 1] != '/') {
						parent_len--;
					}
				}
				if (parent_len == 0) {
					parent_len = 1;
				}
				memmove(current + parent_len, current + next,
				    strlen(current + next) + 1);
				restart = 1;
				break;
			}
			prefix_len = (size_t)end;
			saved = current[end];
			current[end] = '\0';
			ret = vfs_back_lookup(physical, &vn, view);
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
			    (!last || follow_final)) {
				if (link_count >= 40) {
					vnode_release(vn);
					result = -API_ERR_TOO_BIG;
					goto done;
				}
				ret = vfs_readlink_view(vn, link_target,
				    VFS_BACK_MAX_PATH, view);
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
				if (altroot && link_target[0] == '/') {
					root = altroot;
					strcpy(saved_link, expanded);
					suffix_len = strlen(current + end) + 1;
				}
				strcpy(current, expanded);
				link_count++;
				restart = 1;
				break;
			}
			if ((!last || trailing) && vn->type == VDIR) {
				ret = vfs_access_view(vn, 1, view);
				if (ret != 0) {
					vnode_release(vn);
					result = ret;
					goto done;
				}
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
			if (suffix_len && strlen(current + end) + 1 <= suffix_len) {
				suffix_len = 0;
			}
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
	if (root && result == -API_ERR_NOT_FOUND) {
		if (suffix_len) {
			path = saved_link;
		}
		current_len = strlen(path);
		altroot = NULL;
		suffix_len = 0;
		goto retry;
	}
	if (result == 0) {
		current = physical;
		current_len = strlen(current);
		while (current_len > 1 && current[current_len - 1] == '/') {
			current[--current_len] = '\0';
		}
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
		if (strcmp(vfs_mounts[i]->path, "/") == 0) {
			return (vfs_mounts[i]);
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

int
vfs_mount_requires_device(const char *fstype)
{
	const vfs_back_ops_t	*ops;
	int			result;

	smp_lock();
	ops = vfs_back_find_ops(fstype);
	result = ops != NULL ? ops->mount != NULL : -API_ERR_NODEV;
	smp_unlock();
	return (result);
}

static int
vfs_mount_visible(const vfs_mount_t *mount, const process_t *process)
{
	return (mount->owner == 0 ||
	    (process != NULL && mount->owner == process->entity));
}

static vfs_mount_t *
vfs_back_find_mount(const char *path)
{
	vfs_mount_t	*best_mount;
	process_t	*process;
	int		best_len, len, i;

	if (!path) {
		return (NULL);
	}

	best_mount = NULL;
	process = process_current();
	best_len = -1;
	for (i = 0; i < vfs_mount_count; i++) {
		if (!vfs_mount_visible(vfs_mounts[i], process) ||
		    !vfs_path_starts_with(path, vfs_mounts[i]->path)) {
			continue;
		}
		len = strlen(vfs_mounts[i]->path);
		if (len > best_len) {
			best_mount = vfs_mounts[i];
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
		if (vfs_mounts[i]->id == mount_id) {
			return (vfs_mounts[i]);
		}
	}
	return (NULL);
}

static int
vfs_back_mount_access_ok(vfs_mount_t *mnt, int write, int exec)
{
	process_t	*proc;

	if (mnt == NULL || !vfs_mount_visible(mnt, process_current())) {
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

static const char *
vfs_mount_relative(const vfs_mount_t *mnt, const char *path)
{
	const char *relative;

	relative = path;
	if (strcmp(mnt->path, "/") != 0) {
		relative += strlen(mnt->path);
	}
	return (*relative == '\0' ? "/" : relative);
}

static int
vfs_backend_lookup(vfs_mount_t *mount, void *view, const char *path,
    vnode_t **out)
{
	struct io_execution	execution;
	int			error;

	if ((mount->ops->flags & VFS_BACK_MPSAFE) == 0) {
		return (mount->ops->lookup(mount->context, view, path, out));
	}
	error = io_execution_enter(&execution);
	if (error == 0) {
		error = mount->ops->lookup(mount->context, view, path, out);
		io_execution_leave(&execution);
	}
	return (error);
}

static int
vfs_backend_change(vfs_mount_t *mount, void *view,
    const struct vfs_change *change)
{
	struct io_execution	execution;
	int			error;

	if (mount->ops->change == NULL) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	if ((mount->ops->flags & VFS_BACK_MPSAFE) == 0) {
		return (mount->ops->change(mount->context, view, change));
	}
	error = io_execution_enter(&execution);
	if (error == 0) {
		error = mount->ops->change(mount->context, view, change);
		io_execution_leave(&execution);
	}
	return (error);
}

static int
vfs_back_lookup(const char *path, vnode_t **out,
    const struct vfs_transaction *view)
{
	vfs_mount_t *mnt;
	vnode_t *vn;
	const char *relative;
	u64 flags;
	u32 id;
	int ret;

	*out = NULL;
	if (restrict_kusr_check(path)) {
		return (-API_ERR_ACCESS);
	}
	smp_lock();
	mnt = vfs_back_find_mount(path);
	if (mnt == NULL || mnt->ops == NULL) {
		ret = -API_ERR_NOT_FOUND;
		goto out;
	}
	if (!vfs_back_mount_access_ok(mnt, 0, 0)) {
		ret = -API_ERR_ACCESS;
		goto out;
	}
	flags = mnt->flags;
	id = mnt->id;
	__atomic_add_fetch(&mnt->refs, 1, __ATOMIC_RELAXED);
	relative = (mnt->ops->flags & VFS_BACK_RELATIVE) != 0 ?
	    vfs_mount_relative(mnt, path) : path;
	vn = NULL;
	ret = vfs_backend_lookup(mnt, vfs_back_tx_view(view, id), relative,
	    &vn);
	if (ret == 0) {
		if (vn == NULL) {
			ret = -API_ERR_NOT_FOUND;
		} else if ((flags & VFS_MNT_NODEV) != 0 &&
		    (vn->type == VCHR || vn->type == VBLK)) {
			ret = -API_ERR_NODEV;
		} else {
			vn->path = kmem_alloc(strlen(path) + 1);
			if (vn->path == NULL) {
				ret = -API_ERR_NO_MEMORY;
			}
		}
	}
	if (ret != 0) {
		vnode_release(vn);
		vfs_back_mount_unref(id);
	} else {
		strcpy(vn->path, path);
		vn->mount_id = id;
		vn->mount = mnt;
		*out = vn;
	}
out:
	smp_unlock();
	return (ret);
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

int
vfs_back_list_root(vnode_t *vn, u32 start, vfs_dirent_t *entries,
    u32 maximum, u32 *count)
{
	char path[VFS_NAME_MAX + 1];
	char name[VFS_NAME_MAX];
	char (*names)[VFS_NAME_MAX];
	vfs_mount_t *root;
	vnode_t *existing;
	u32 i, j, candidates, synthetic, read;
	int error;

	names = kmem_alloc(VFS_BACK_MAX_MOUNTS * sizeof(*names));
	if (names == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	smp_lock();
	root = vfs_back_root_mount();
	if (root == NULL) {
		smp_unlock();
		kmem_free(names);
		return (vnode_listdir_chunk(vn, start, entries, maximum,
		    count));
	}
	candidates = 0;
	for (i = 0; i < (u32)vfs_mount_count; i++) {
		if (vfs_back_mount_access_ok(vfs_mounts[i], 0, 0) &&
		    vfs_mount_root_name(vfs_mounts[i]->path, name,
		    sizeof(name)) == 0) {
			for (j = 0; j < candidates; j++) {
				if (strcmp(name, names[j]) == 0) {
					break;
				}
			}
			if (j == candidates) {
				strcpy(names[candidates++], name);
			}
		}
	}
	path[0] = '/';
	synthetic = 0;
	error = 0;
	for (i = 0; i < candidates && *count < maximum; i++) {
		root = vfs_back_root_mount();
		strcpy(path + 1, names[i]);
		existing = NULL;
		error = vfs_backend_lookup(root, NULL, path, &existing);
		vnode_release(existing);
		if (error == 0) {
			continue;
		}
		if (error != -API_ERR_NOT_FOUND) {
			goto out;
		}
		error = 0;
		if (synthetic++ >= start) {
			strcpy(entries[*count].name, names[i]);
			entries[*count].type = 4;
			(*count)++;
		}
	}
	if (*count < maximum) {
		read = 0;
		error = vnode_listdir_chunk(vn, start > synthetic ?
		    start - synthetic : 0, entries + *count, maximum - *count,
		    &read);
		*count += read;
	}
out:
	smp_unlock();
	kmem_free(names);
	return (error);
}

static int
devfs_back_init(void)
{
	devfs_init();
	return (0);
}

static int
devfs_back_lookup(void *context, void *view, const char *path, vnode_t **out)
{
	vnode_t	*vn;

	(void)context;
	(void)view;
	*out = NULL;
	vn = devfs_lookup(path);
	if (vn != NULL) {
		*out = vn;
		return (0);
	}
	if (strcmp(path, "/dev") == 0 || strcmp(path, "/dev/") == 0) {
		vn = vnode_alloc(VDIR, "dev");
		if (vn) {
			vn->readdir_fn = devfs_root_readdir;
			vn->listdir_fn = devfs_root_listdir;
			vn->data = NULL;
		}
		*out = vn;
		return (vn != NULL ? 0 : -API_ERR_NO_MEMORY);
	}
	return (-API_ERR_NOT_FOUND);
}

int
vfs_back_init(void)
{
	rw_init(&vfs_namespace_lock, "VFS mount topology", LO_VFS_NAMESPACE);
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
	    ops->lookup == NULL ||
	    (ops->mount == NULL) != (ops->unmount == NULL) ||
	    (ops->begin == NULL) != (ops->finish == NULL) ||
	    (ops->begin != NULL && ops->change == NULL)) {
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
vfs_devfs_back_ops(void)
{
	return (&devfs_back_ops);
}

int
vfs_back_mount(const char *path, const vfs_back_ops_t *ops)
{
	return (vfs_back_mount_flags(path, ops, 0));
}

static int
vfs_publish_mount(const char *path, const vfs_back_ops_t *ops, u64 flags,
    disk_t *disk, void *context)
{
	vfs_mount_t	*mount;
	process_t	*process;
	int		i, ret, locked;

	if (path == NULL || ops == NULL ||
	    (flags & ~VFS_MNT_SUPPORTED) != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	mount = kmem_calloc(1, sizeof(*mount));
	if (mount == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	ret = vfs_mount_path_copy(path, mount->path, sizeof(mount->path));
	if (ret != 0) {
		kmem_free(mount);
		return (ret);
	}
	locked = rw_wowned(&vfs_namespace_lock);
	if (!locked) {
		rw_wlock(&vfs_namespace_lock);
	}
	smp_lock();
	if (vfs_mount_count == VFS_BACK_MAX_MOUNTS) {
		ret = -API_ERR_OBJECTS_FULL;
		goto out;
	}
	for (i = 0; i < vfs_mount_count; i++) {
		if (strcmp(vfs_mounts[i]->path, mount->path) == 0) {
			ret = -API_ERR_EXISTS;
			goto out;
		}
	}
	mount->ops = ops;
	mount->flags = flags | ops->required_flags;
	if ((mount->flags & VFS_MNT_PROCESS) != 0) {
		process = process_current();
		if (process == NULL || process->entity == 0 ||
		    process->resources_closing) {
			ret = -API_ERR_BAD_HANDLE;
			goto out;
		}
		mount->owner = process->entity;
	}
	mount->disk = disk;
	mount->context = context;
	mount->id = vfs_next_mount_id++;
	if (vfs_next_mount_id == 0) {
		vfs_next_mount_id = 1;
	}
	vfs_mounts[vfs_mount_count++] = mount;
	vfs_mount_generation++;
	mount = NULL;
out:
	smp_unlock();
	if (!locked) {
		rw_wunlock(&vfs_namespace_lock);
	}
	kmem_free(mount);
	return (ret);
}

int
vfs_back_mount_flags(const char *path, const vfs_back_ops_t *ops, u64 flags)
{
	if (ops == NULL || ops->mount != NULL || ops->lookup == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	return (vfs_publish_mount(path, ops, flags, NULL, NULL));
}

int
vfs_back_mount_disk(const char *path, const vfs_back_ops_t *ops,
    const struct vfs_mount_args *args)
{
	struct io_execution	execution;
	struct vfs_mount_args	mount;
	void			*context;
	int			error, unlocked;

	if (ops == NULL || ops->mount == NULL || args->disk == NULL) {
		return (-API_ERR_NODEV);
	}
	mount = *args;
	mount.flags |= ops->required_flags;
	if ((mount.disk->flags & DISK_F_READONLY) != 0) {
		mount.flags |= VFS_MNT_RDONLY;
	}
	error = disk_claim(mount.disk, DISK_CLAIM_MOUNT);
	if (error != 0) {
		return (error);
	}
	unlocked = (ops->flags & VFS_BACK_MPSAFE) != 0;
	if (unlocked) {
		error = io_execution_enter(&execution);
	}
	if (error == 0) {
		error = ops->mount(&mount, &context);
		if (unlocked) {
			io_execution_leave(&execution);
		}
	}
	if (error == 0) {
		error = vfs_publish_mount(path, ops, mount.flags, mount.disk,
		    context);
		if (error == 0) {
			return (0);
		}
		ops->unmount(context);
	}
	disk_unclaim(mount.disk);
	return (error);
}

int
vfs_back_mount_named(disk_t *disk, const char *path, const char *fstype,
    u64 flags)
{
	struct vfs_mount_args	mount;
	const vfs_back_ops_t	*ops;
	vnode_t			*vn;
	int			error;

	vn = NULL;
	rw_wlock(&vfs_namespace_lock);
	ops = vfs_back_find_ops(fstype);
	if (ops == NULL) {
		error = -API_ERR_NODEV;
		goto out;
	}
	error = vfs_back_resolve(path, &vn, 1);
	if (error != 0) {
		goto out;
	}
	if (vn->type != VDIR) {
		error = -API_ERR_NOT_DIR;
		goto out;
	}
	if (strcmp(vn->path, "/") == 0) {
		error = -API_ERR_BUSY;
		goto out;
	}
	if (ops->mount == NULL) {
		error = vfs_back_mount_flags(vn->path, ops, flags);
	} else {
		mount.disk = disk;
		mount.options = NULL;
		mount.flags = flags;
		error = vfs_back_mount_disk(vn->path, ops, &mount);
	}
out:
	vnode_release(vn);
	rw_wunlock(&vfs_namespace_lock);
	return (error);
}

static int
vfs_detach_mount(int index)
{
	vfs_mount_t	*mount;
	int		i;

	mount = vfs_mounts[index];
	if (__atomic_load_n(&mount->refs, __ATOMIC_ACQUIRE) != 0) {
		return (-API_ERR_BUSY);
	}
	for (i = 0; i < vfs_mount_count; i++) {
		if (i != index && vfs_path_starts_with(vfs_mounts[i]->path,
		    mount->path)) {
			return (-API_ERR_BUSY);
		}
	}
	for (i = index; i < vfs_mount_count - 1; i++) {
		vfs_mounts[i] = vfs_mounts[i + 1];
	}
	vfs_mounts[--vfs_mount_count] = NULL;
	vfs_mount_generation++;
	if (mount->ops->unmount != NULL) {
		mount->ops->unmount(mount->context);
		disk_unclaim(mount->disk);
	}
	kmem_free(mount);
	return (0);
}

int
vfs_back_umount(const char *path)
{
	char	*mount_path;
	int	i, error;

	mount_path = NULL;
	rw_wlock(&vfs_namespace_lock);
	smp_lock();
	if (process_altroot() != NULL) {
		error = vfs_back_resolve_path(path, &mount_path, 1, 0,
		    NULL, process_altroot(), 0);
	} else {
		mount_path = kmem_alloc(VFS_BACK_MAX_PATH);
		error = mount_path ? vfs_mount_path_copy(path, mount_path,
		    VFS_BACK_MAX_PATH) : -API_ERR_NO_MEMORY;
	}
	if (error != 0 || strcmp(mount_path, "/") == 0) {
		if (error == 0) {
			error = -API_ERR_BUSY;
		}
		goto out;
	}
	error = -API_ERR_NOT_FOUND;
	for (i = 0; i < vfs_mount_count; i++) {
		if (vfs_mount_visible(vfs_mounts[i], process_current()) &&
		    strcmp(vfs_mounts[i]->path, mount_path) == 0) {
			error = vfs_detach_mount(i);
			break;
		}
	}
out:
	smp_unlock();
	rw_wunlock(&vfs_namespace_lock);
	kmem_free(mount_path);
	return (error);
}

int
vfs_cleanup_process_mounts(const struct process *process)
{
	int	i, error;

	if (process == NULL || process->entity == 0) {
		return (0);
	}
	smp_lock();
	for (i = 0; i < vfs_mount_count; i++) {
		if (vfs_mounts[i]->owner == process->entity) {
			break;
		}
	}
	if (i == vfs_mount_count) {
		smp_unlock();
		return (0);
	}
	smp_unlock();
	error = 0;
	if (!rw_try_wlock(&vfs_namespace_lock)) {
		return (-API_ERR_BUSY);
	}
	smp_lock();
	for (i = vfs_mount_count - 1; i >= 0; i--) {
		if (vfs_mounts[i]->owner == process->entity &&
		    vfs_detach_mount(i) != 0) {
			error = -API_ERR_BUSY;
		}
	}
	smp_unlock();
	rw_wunlock(&vfs_namespace_lock);
	return (error);
}

int
vfs_back_mount_can_read(u32 mount_id)
{
	vfs_mount_t	*mnt;

	int allowed;

	if (mount_id == 0) {
		return (1);
	}
	smp_lock();
	mnt = vfs_back_find_mount_id(mount_id);
	allowed = vfs_back_mount_access_ok(mnt, 0, 0);
	smp_unlock();
	return (allowed);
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
		mnt = vfs_mounts[index];
		if (!vfs_mount_visible(mnt, process_current())) {
			continue;
		}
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
		info->requires_device = ops->mount != NULL;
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
	vfs_mount_t *mnt;

	if (mount_id == 0) {
		return (0);
	}
	smp_lock();
	mnt = vfs_back_find_mount_id(mount_id);
	if (mnt != NULL) {
		__atomic_add_fetch(&mnt->refs, 1, __ATOMIC_RELAXED);
	}
	smp_unlock();
	return (mnt != NULL ? 0 : -API_ERR_BAD_VALUE);
}

int
vfs_back_mount_unref(u32 mount_id)
{
	vfs_mount_t *mnt;
	int error;

	if (mount_id == 0) {
		return (0);
	}
	smp_lock();
	mnt = vfs_back_find_mount_id(mount_id);
	error = -API_ERR_BAD_VALUE;
	if (mnt != NULL) {
		__atomic_sub_fetch(&mnt->refs, 1, __ATOMIC_RELEASE);
		error = 0;
	}
	smp_unlock();
	return (error);
}

void
vfs_back_vnode_unpin(vnode_t *vn)
{
	if (vn->mount != NULL) {
		__atomic_sub_fetch(&vn->mount->refs, 1, __ATOMIC_RELEASE);
	}
}

static int
vfs_path_from_dir(vnode_t *directory, const char *name,
    const struct vfs_transaction *view, char *buffer)
{
	struct vnode_request	request;
	const char		*mount;
	size_t			prefix, length;
	int			error;

	if (directory->type != VDIR) {
		return (-API_ERR_NOT_DIR);
	}
	prefix = 0;
	if (directory->submit != NULL && directory->mount != NULL) {
		mount = directory->mount->path;
		if (strcmp(mount, "/") != 0) {
			prefix = strlen(mount);
			memcpy(buffer, mount, prefix);
		}
		request = (struct vnode_request){
		    .operation = VNODE_DIRECTORY_PATH,
		    .output = buffer + prefix,
		    .length = VFS_PATH_MAX - prefix };
		error = vnode_submit_view(directory, &request,
		    vfs_back_tx_view(view, directory->mount_id));
		if (error != 0) {
			return (error);
		}
	} else {
		if (directory->path == NULL) {
			return (-API_ERR_NOT_FOUND);
		}
		strcpy(buffer, directory->path);
	}
	prefix = strlen(buffer);
	length = strlen(name);
	if (prefix + length + 2 > VFS_PATH_MAX) {
		return (-API_ERR_TOO_BIG);
	}
	if (prefix != 0 && buffer[prefix - 1] != '/') {
		buffer[prefix++] = '/';
	}
	memcpy(buffer + prefix, name, length + 1);
	return (0);
}

static int
vfs_walk_at(vnode_t *directory, const char *path, vnode_t **out, int follow,
    const char *altroot)
{
	struct vfs_transaction	local, *view;
	char			*resolved, *joined;
	entity_id_t		pin;
	int			error;

	if (path == NULL || out == NULL || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	*out = NULL;
	resolved = NULL;
	joined = NULL;
	memset(&local, 0, sizeof(local));
	smp_lock();
	pin = vfs_back_tx_pin(&view);
	error = 0;
	if (directory != NULL && path[0] != '/') {
		joined = kmem_alloc(VFS_PATH_MAX);
		if (joined == NULL) {
			error = -API_ERR_NO_MEMORY;
			goto done;
		}
		if (view == NULL && directory->mount != NULL &&
		    directory->mount->ops->begin != NULL) {
			error = vfs_tx_begin(directory->mount, &local, 0);
			if (error != 0) {
				goto done;
			}
			view = &local;
		}
		error = vfs_path_from_dir(directory, path, view, joined);
		path = joined;
	}
	if (error == 0) {
		error = vfs_back_resolve_path(path, &resolved, follow, 0, view,
		    altroot, joined != NULL);
	}
	if (error == 0) {
		error = vfs_back_lookup(resolved, out, view);
	}
done:
	if (local.mount != NULL) {
		(void)vfs_transaction_complete(&local, 0);
	}
	if (pin != 0) {
		entity_release(pin);
	}
	smp_unlock();
	kmem_free(resolved);
	kmem_free(joined);
	return (error);
}

int
vfs_resolve_alt(const char *root, const char *path, vnode_t **out)
{
	return (vfs_walk_at(NULL, path, out, 1, root));
}

int
vfs_resolve_at(vnode_t *directory, const char *path, vnode_t **out, int follow)
{
	return (vfs_walk_at(directory, path, out, follow, process_altroot()));
}

int
vfs_back_resolve(const char *path, vnode_t **out, int follow)
{
	return (vfs_resolve_at(NULL, path, out, follow));
}

static int
vfs_change_paths(const struct vfs_change *request,
    const struct vfs_transaction *view, char **path, char **peer)
{
	vnode_t		*existing;
	const char	*name;
	char		*joined;
	int		error, follow, missing;

	missing = request->kind == VFS_CREATE || request->kind == VFS_MKDIR ||
	    request->kind == VFS_SYMLINK || request->kind == VFS_REPLACE ||
	    request->kind == VFS_MKSOCK;
	follow = request->kind == VFS_TRUNCATE ||
	    request->kind == VFS_REPLACE || (request->kind == VFS_CREATE &&
	    (request->flags & VFS_CHANGE_NOFOLLOW) == 0);
	joined = NULL;
	name = request->path;
	if (name == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	if (request->directory != NULL && name[0] != '/') {
		joined = kmem_alloc(VFS_PATH_MAX);
		if (joined == NULL) {
			return (-API_ERR_NO_MEMORY);
		}
		error = vfs_path_from_dir(request->directory, name, view,
		    joined);
		if (error != 0) {
			kmem_free(joined);
			return (error);
		}
		name = joined;
	}
	error = vfs_back_resolve_path(name, path, follow, missing, view,
	    process_altroot(), joined != NULL);
	kmem_free(joined);
	if (error != 0) {
		return (error);
	}
	if (request->kind == VFS_MKDIR) {
		error = vfs_back_lookup(*path, &existing, view);
		if (error == 0) {
			vnode_release(existing);
			return (-API_ERR_EXISTS);
		}
		if (error != -API_ERR_NOT_FOUND) {
			return (error);
		}
	}
	if (request->kind == VFS_RENAME || request->kind == VFS_LINK) {
		return (vfs_back_resolve_path(request->other, peer, 0, 1,
		    view, process_altroot(), 0));
	}
	return (0);
}

static int
vfs_path_has_mount(const char *path)
{
	int	i;

	for (i = 0; i < vfs_mount_count; i++) {
		if (vfs_path_starts_with(vfs_mounts[i]->path, path)) {
			return (1);
		}
	}
	return (0);
}

/* Checks use the same transaction snapshot as the namespace mutation. */
static int
vfs_parent_access(char *path, int remove,
    const struct vfs_transaction *view)
{
	posix_stat_t parent, target;
	process_t *proc;
	vnode_t *vn;
	char *slash;
	char saved;
	int error;

	slash = path + strlen(path);
	while (slash > path && *slash != '/') {
		slash--;
	}
	if (*slash != '/' || slash[1] == '\0') {
		return (-API_ERR_BUSY);
	}
	/* Retain the leading slash for the root parent. */
	if (slash == path) {
		slash++;
	}
	saved = *slash;
	*slash = '\0';
	error = vfs_back_lookup(path, &vn, view);
	*slash = saved;
	if (error != 0) {
		return (error);
	}
	error = vfs_stat_view(vn, &parent, view);
	vnode_release(vn);
	if (error == 0) {
		error = vfs_stat_access(&parent, 3);
	}
	proc = process_current();
	if (error != 0 || !remove || (parent.st_mode & POSIX_S_ISVTX) == 0 ||
	    proc == NULL || proc_has_privilege(proc) ||
	    proc->euid == parent.st_uid) {
		return (error);
	}
	error = vfs_back_lookup(path, &vn, view);
	if (error == -API_ERR_NOT_FOUND) {
		return (0);
	}
	if (error != 0) {
		return (error);
	}
	error = vfs_stat_view(vn, &target, view);
	vnode_release(vn);
	if (error != 0) {
		return (error);
	}
	return (proc->euid == target.st_uid ? 0 : -API_ERR_PERM);
}

static int
vfs_change_access(const struct vfs_change *change, char *path, char *peer,
    const struct vfs_transaction *view)
{
	vnode_t *vn;
	int error;

	if (change->kind == VFS_CREATE || change->kind == VFS_REPLACE ||
	    change->kind == VFS_TRUNCATE) {
		error = vfs_back_lookup(path, &vn, view);
		if (error == 0) {
			error = change->kind == VFS_CREATE ? 0 :
			    vfs_access_view(vn, 2, view);
			vnode_release(vn);
			return (error);
		}
		if (error != -API_ERR_NOT_FOUND ||
		    change->kind == VFS_TRUNCATE) {
			return (error);
		}
	}
	if (change->kind != VFS_LINK) {
		error = vfs_parent_access(path, change->kind == VFS_UNLINK ||
		    change->kind == VFS_RMDIR || change->kind == VFS_RENAME, view);
		if (error != 0) {
			return (error);
		}
	}
	return (peer != NULL ? vfs_parent_access(peer,
	    change->kind == VFS_RENAME, view) : 0);
}

/* VFS supplies creation credentials once, for every backend and ABI. */
static int
vfs_creation_attributes(struct vfs_change *change, vfs_attr_t *attributes,
    const struct vfs_transaction *view)
{
	process_t *proc;
	vnode_t *vnode;
	int error;

	if (change->kind != VFS_CREATE && change->kind != VFS_MKDIR &&
	    change->kind != VFS_MKSOCK && change->kind != VFS_SYMLINK &&
	    change->kind != VFS_REPLACE) {
		return (0);
	}
	if (change->kind == VFS_REPLACE) {
		error = vfs_back_lookup(change->path, &vnode, view);
		if (error == 0) {
			vnode_release(vnode);
		}
		if (error != -API_ERR_NOT_FOUND) {
			return (error);
		}
	}
	memset(attributes, 0, sizeof(*attributes));
	if (change->attributes != NULL) {
		*attributes = *change->attributes;
	}
	if ((attributes->mask & ~VFS_ATTR_ALL) != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	proc = process_current();
	if (proc != NULL && !proc_has_privilege(proc) &&
	    (((attributes->mask & VFS_ATTR_UID) != 0 &&
	    attributes->uid != proc->euid) ||
	    ((attributes->mask & VFS_ATTR_GID) != 0 &&
	    attributes->gid != proc->egid))) {
		return (-API_ERR_PERM);
	}
	if ((attributes->mask & VFS_ATTR_UID) == 0) {
		attributes->uid = proc != NULL ? proc->euid : 0;
	}
	if ((attributes->mask & VFS_ATTR_GID) == 0) {
		attributes->gid = proc != NULL ? proc->egid : 0;
	}
	attributes->mask |= VFS_ATTR_UID | VFS_ATTR_GID;
	change->attributes = attributes;
	return (0);
}

int
vfs_back_change(const struct vfs_change *request)
{
	struct vfs_change	change;
	vfs_attr_t attributes;
	struct vfs_transaction	local, *bound, *view;
	vfs_mount_t		*mount;
	char			*path, *peer;
	entity_id_t		pin;
	u64			generation;
	u32			mount_id;
	int			error, attempt;

	if (request == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&vfs_namespace_lock);
	smp_lock();
	pin = vfs_back_tx_pin(&bound);
	if (bound != NULL && (request->flags & VFS_CHANGE_IMMEDIATE) != 0) {
		entity_release(pin);
		smp_unlock();
		rw_runlock(&vfs_namespace_lock);
		return (-API_ERR_BUSY);
	}
	for (attempt = 0; attempt < 16; attempt++) {
		view = bound;
		path = NULL;
		peer = NULL;
		memset(&local, 0, sizeof(local));
		generation = vfs_mount_generation;
		error = vfs_change_paths(request, view, &path, &peer);
		if (error != 0) {
			goto done;
		}
		mount = vfs_back_find_mount(path);
		if (mount == NULL) {
			error = -API_ERR_NOT_FOUND;
			goto done;
		}
		if (view == NULL && mount->ops->begin != NULL) {
			error = vfs_tx_begin(mount, &local, 1);
			if (error != 0) {
				goto done;
			}
			view = &local;
			kmem_free(path);
			kmem_free(peer);
			path = NULL;
			peer = NULL;
			error = vfs_change_paths(request, view, &path, &peer);
			if (error != 0) {
				goto done;
			}
			mount = vfs_back_find_mount(path);
		}
		if (generation != vfs_mount_generation || mount == NULL ||
		    (view == &local && mount != local.mount)) {
			error = -API_ERR_RETRY;
			goto done;
		}
		if ((bound != NULL && mount != bound->mount) ||
		    (peer != NULL && vfs_back_find_mount(peer) != mount)) {
			error = -API_ERR_CROSS_DEVICE;
			goto done;
		}
		if (((request->kind == VFS_RENAME ||
		    request->kind == VFS_RMDIR) && vfs_path_has_mount(path)) ||
		    (request->kind == VFS_RENAME && vfs_path_has_mount(peer))) {
			error = -API_ERR_BUSY;
			goto done;
		}
		mount_id = mount->id;
		error = vfs_back_mount_check_write(mount_id);
		if (error != 0) {
			goto done;
		}
		error = vfs_change_access(request, path, peer, view);
		if (error != 0) {
			goto done;
		}
		change = *request;
		change.path = path;
		if (peer != NULL) {
			change.other = peer;
		}
		error = vfs_creation_attributes(&change, &attributes, view);
		if (error != 0) {
			goto done;
		}
		if ((mount->ops->flags & VFS_BACK_RELATIVE) != 0) {
			change.path = vfs_mount_relative(mount, path);
			if (peer != NULL) {
				change.other = vfs_mount_relative(mount, peer);
			}
		}
		__atomic_add_fetch(&mount->refs, 1, __ATOMIC_RELAXED);
		error = vfs_backend_change(mount,
		    vfs_back_tx_view(view, mount_id), &change);
		vfs_back_mount_unref(mount_id);
		if (error == 0 && request->mount_id != NULL) {
			*request->mount_id = mount_id;
		}
done:
		if (local.mount != NULL) {
			if (error == 0) {
				error = vfs_tx_finish(&local, 1);
			} else {
				(void)vfs_transaction_complete(&local, 0);
			}
		}
		kmem_free(peer);
		kmem_free(path);
		if (bound != NULL || error != -API_ERR_RETRY) {
			break;
		}
	}
	if (pin != 0) {
		entity_release(pin);
	}
	smp_unlock();
	rw_runlock(&vfs_namespace_lock);
	return (error);
}

int
vfs_back_create_file(const char *path)
{
	return (vfs_back_change(&(struct vfs_change){ .path = path,
	    .kind = VFS_CREATE }));
}

int
vfs_back_mkdir(const char *path)
{
	return (vfs_back_change(&(struct vfs_change){ .path = path,
	    .kind = VFS_MKDIR }));
}

int
vfs_back_rmdir(const char *path)
{
	return (vfs_back_change(&(struct vfs_change){ .path = path,
	    .kind = VFS_RMDIR }));
}

int
vfs_back_unlink(const char *path)
{
	return (vfs_back_change(&(struct vfs_change){ .path = path,
	    .kind = VFS_UNLINK }));
}

int
vfs_back_rename(const char *oldpath, const char *newpath)
{
	return (vfs_back_change(&(struct vfs_change){ .path = oldpath,
	    .other = newpath, .kind = VFS_RENAME }));
}

int
vfs_back_truncate(const char *path, u64 length)
{
	return (vfs_back_change(&(struct vfs_change){ .path = path,
	    .length = length, .kind = VFS_TRUNCATE }));
}

int
vfs_back_symlink(const char *target, const char *linkpath)
{
	if (target == NULL || *target == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	return (vfs_back_change(&(struct vfs_change){ .path = linkpath,
	    .other = target, .kind = VFS_SYMLINK }));
}

int
vfs_back_link(const char *oldpath, const char *newpath)
{
	return (vfs_back_change(&(struct vfs_change){ .path = oldpath,
	    .other = newpath, .kind = VFS_LINK }));
}

int
vfs_back_fsinfo(u32 mount_id, vfs_fsinfo_t *info)
{
	struct io_execution	execution;
	vfs_mount_t		*mount;
	u64			flags;
	int			result;

	if (info == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	smp_lock();
	mount = vfs_back_find_mount_id(mount_id);
	if (mount == NULL) {
		smp_unlock();
		return (-API_ERR_NOT_FOUND);
	}
	if (!vfs_back_mount_access_ok(mount, 0, 0)) {
		smp_unlock();
		return (-API_ERR_ACCESS);
	}
	flags = mount->flags;
	__atomic_add_fetch(&mount->refs, 1, __ATOMIC_RELAXED);
	memset(info, 0, sizeof(*info));
	if (mount->ops->info == NULL) {
		result = -API_ERR_NOT_SUPPORTED;
	} else if ((mount->ops->flags & VFS_BACK_MPSAFE) != 0) {
		result = io_execution_enter(&execution);
		if (result == 0) {
			result = mount->ops->info(mount->context, info);
			io_execution_leave(&execution);
		}
	} else {
		result = mount->ops->info(mount->context, info);
	}
	info->mount_id = mount_id;
	info->flags |= flags;
	vfs_back_mount_unref(mount_id);
	smp_unlock();
	return (result);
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
	vnode_t	*vn;
	int	error;

	error = vfs_back_resolve(path, &vn, 1);
	if (error != 0) {
		return (error);
	}
	if (vn->type != VDIR) {
		error = -API_ERR_NOT_DIR;
	} else {
		smp_lock();
		strcpy(vfs_back_cwd, vn->path);
		smp_unlock();
	}
	vnode_release(vn);
	return (error);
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
	if (data == NULL && size != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	return (vfs_back_change(&(struct vfs_change){ .path = path,
	    .data = data, .length = size, .kind = VFS_REPLACE }));
}

disk_t *
vfs_root_disk(void)
{
	vfs_mount_t *root;

	root = vfs_back_root_mount();
	return (root != NULL ? root->disk : NULL);
}

int
vfs_root_volatile(void)
{
	disk_t *disk;

	disk = vfs_root_disk();
	return (disk != NULL && disk->type == DISK_TYPE_RAM);
}

static int
vfs_tx_begin(vfs_mount_t *mount, struct vfs_transaction *tx, int write)
{
	struct io_execution	execution;
	int			error, unlock;

	if (mount->ops->begin == NULL) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	error = write ? vfs_back_mount_check_write(mount->id) :
	    (vfs_back_mount_can_read(mount->id) ? 0 : -API_ERR_ACCESS);
	if (error != 0) {
		return (error);
	}
	__atomic_add_fetch(&mount->refs, 1, __ATOMIC_RELAXED);
	unlock = (mount->ops->flags & VFS_BACK_MPSAFE) != 0;
	if (unlock) {
		error = io_execution_enter(&execution);
	}
	if (error == 0) {
		error = mount->ops->begin(mount->context, write, &tx->data);
		if (unlock) {
			io_execution_leave(&execution);
		}
	}
	if (error == 0) {
		tx->mount = mount;
		tx->generation = vfs_mount_generation;
	} else {
		vfs_back_mount_unref(mount->id);
	}
	return (error);
}

int
vfs_transaction_open(const char *path, struct vfs_transaction **out)
{
	struct vfs_transaction	*tx;
	vnode_t			*vn;
	int			error;

	*out = NULL;
	error = vfs_back_resolve(path, &vn, 1);
	if (error != 0) {
		return (error);
	}
	if (vn->mount == NULL) {
		vnode_release(vn);
		return (-API_ERR_NOT_SUPPORTED);
	}
	tx = kmem_calloc(1, sizeof(*tx));
	if (tx == NULL) {
		vnode_release(vn);
		return (-API_ERR_NO_MEMORY);
	}
	error = vfs_tx_begin(vn->mount, tx, 1);
	vnode_release(vn);
	if (error == 0) {
		*out = tx;
	} else {
		kmem_free(tx);
	}
	return (error);
}

static int
vfs_tx_finish(struct vfs_transaction *tx, int commit)
{
	struct io_execution	execution;
	vfs_mount_t		*mount;
	void			*data;
	int			error;

	if (tx == NULL || tx->mount == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	mount = tx->mount;
	data = tx->data;
	tx->mount = NULL;
	tx->data = NULL;

	if (commit && (mount->ops->flags & VFS_BACK_MPSAFE) != 0) {
		error = io_execution_enter(&execution);
		if (error == 0) {
			error = mount->ops->finish(data, 1);
			io_execution_leave(&execution);
		} else {
			(void)mount->ops->finish(data, 0);
		}
	} else {
		error = mount->ops->finish(data, commit);
	}
	vfs_back_mount_unref(mount->id);
	return (error);
}

int
vfs_transaction_complete(struct vfs_transaction *tx, int commit)
{
	int	error;

	if (!commit || tx == NULL || tx->mount == NULL) {
		return (vfs_tx_finish(tx, commit));
	}
	rw_rlock(&vfs_namespace_lock);
	if (tx->generation != vfs_mount_generation) {
		(void)vfs_tx_finish(tx, 0);
		error = -API_ERR_RETRY;
	} else {
		error = vfs_tx_finish(tx, 1);
	}
	rw_runlock(&vfs_namespace_lock);
	return (error);
}

void
vfs_transaction_destroy(struct vfs_transaction *tx)
{
	if (tx != NULL) {
		if (tx->mount != NULL) {
			(void)vfs_transaction_complete(tx, 0);
		}
		kmem_free(tx);
	}
}

entity_id_t
vfs_back_tx_pin(struct vfs_transaction **out)
{
	thread_t	*td;
	entity_id_t	id;

	*out = NULL;
	td = thread_current();
	id = td != NULL ? td->fs_transaction : 0;
	if (id == 0 || entity_pin(id) != 0) {
		return (0);
	}
	*out = entity_io_ptr(id, 0);
	if (*out == NULL || (*out)->mount == NULL) {
		*out = NULL;
		entity_release(id);
		return (0);
	}
	return (id);
}

void *
vfs_back_tx_view(const struct vfs_transaction *tx, u32 mount_id)
{
	if (tx != NULL && tx->mount != NULL && tx->mount->id == mount_id) {
		return (tx->data);
	}
	return (NULL);
}

int
vfs_back_tx_check_mount(u32 mount_id)
{
	struct vfs_transaction	*tx;
	entity_id_t		id;
	int			error;

	id = vfs_back_tx_pin(&tx);
	error = tx != NULL && tx->mount->id != mount_id ?
	    -API_ERR_CROSS_DEVICE : 0;
	if (id != 0) {
		entity_release(id);
	}
	return (error);
}
