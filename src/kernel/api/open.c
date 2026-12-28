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
$define %type int as 32 bit signed
$define %type entity_id as 64 bit packed archetype/generation/index
$define %type vnode as VFS vnode

$define %func copy_user_path as function with args const char *
$define %func api_flags_valid as function with args int
$define %func api_flags_to_access as function with args int
$define %func api_data_open as function with args const char *, int

*/

/* !SPACE!

$space %internal copy_user_path, api_flags_valid, api_flags_to_access
$space %export api_data_open

*/

#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/console/pty.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/entity/entity.h>
#include <kernel/other/restrict.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

static char *
copy_user_path(const char *path)
{
	char *buf;

	if (path == NULL) {
		return (NULL);
	}
	buf = kmem_alloc(API_FS_PATH_MAX);
	if (buf == NULL) {
		return (NULL);
	}
	if (copyinstr(path, buf, API_FS_PATH_MAX) == 0) {
		return (buf);
	}
	kmem_free(buf);
	return (NULL);
}

static int
api_flags_valid(int flags)
{
	if ((flags & API_OPEN_EXCL) && !(flags & API_OPEN_CREATE)) {
		return (0);
	}
	if ((flags & API_OPEN_RW) == 0) {
		return (0);
	}
	if ((flags & (API_OPEN_CREATE | API_OPEN_TRUNC | API_OPEN_APPEND)) &&
	    !(flags & API_OPEN_WRITE)) {
		return (0);
	}
	return (1);
}

static u32
api_flags_to_access(int flags)
{
	u32	access;

	access = 0;
	if (flags & API_OPEN_READ) {
		access |= ENTITY_ACCESS_READ;
	}
	if (flags & API_OPEN_WRITE) {
		access |= ENTITY_ACCESS_WRITE;
	}
	return (access);
}

int
api_data_open(const char *path, int flags)
{
	char		*kpath;
	char		*kpath_copy;
	vnode_t		*vn;
	entity_id_t	id;
	posix_stat_t	st;
	size_t		path_len;
	int		handle, ret;

	kpath = copy_user_path(path);
	if (!kpath || kpath[0] == 0) {
		if (kpath) {
			kmem_free(kpath);
		}
		return (-API_ERR_BAD_ADDR);
	}
	if (!api_flags_valid(flags)) {
		kmem_free(kpath);
		return (-API_ERR_BAD_VALUE);
	}
	if (restrict_kusr_check(kpath)) {
		kmem_free(kpath);
		return (-API_ERR_PERM);
	}
	if (flags & API_OPEN_EXCL) {
		ret = vfs_create(kpath, VREG, NULL, 1);
		if (ret != 0) {
			kmem_free(kpath);
			return (ret);
		}
	}
	ret = vfs_resolve(kpath, &vn);
	if (ret != 0 || vn == NULL) {
		if (!(flags & API_OPEN_CREATE) || (flags & API_OPEN_EXCL) ||
		    ret != -API_ERR_NOT_FOUND) {
			kmem_free(kpath);
			return (ret != 0 ? ret : -API_ERR_NOT_FOUND);
		}
		ret = vfs_create_file(kpath);
		if (ret != 0 && ret != -API_ERR_EXISTS) {
			kmem_free(kpath);
			return (ret);
		}
		ret = vfs_resolve(kpath, &vn);
		if (ret != 0 || vn == NULL) {
			kmem_free(kpath);
			return (ret != 0 ? ret : -API_ERR_IO);
		}
	}
	if (vn->type == VDIR) {
		vnode_release(vn);
		kmem_free(kpath);
		return (-API_ERR_IS_DIR);
	}
	ret = vnode_access(vn,
	    ((flags & API_OPEN_READ) != 0 ? 4 : 0) |
	    ((flags & API_OPEN_WRITE) != 0 ? 2 : 0));
	if (ret != 0) {
		vnode_release(vn);
		kmem_free(kpath);
		return (ret);
	}
	if ((flags & (API_OPEN_WRITE | API_OPEN_TRUNC)) != 0) {
		ret = vnode_check_write(vn);
		if (ret != 0) {
			vnode_release(vn);
			kmem_free(kpath);
			return (ret);
		}
	}
	if (vn->type == VCHR && strcmp(vn->name, "ptmx") == 0) {
		vnode_t	*master_vn;

		vnode_release(vn);
		ret = pty_open_master(&master_vn);
		if (ret != 0) {
			kmem_free(kpath);
			return (ret);
		}
		vn = master_vn;
	}
	if (vn->type == VCHR && strcmp(vn->name, "fb0") == 0 &&
	    !proc_has_privilege(process_current())) {
		vnode_release(vn);
		kmem_free(kpath);
		return (-API_ERR_PERM);
	}
	if ((flags & API_OPEN_TRUNC) && vn->type != VCHR) {
		ret = vnode_resize(vn, 0);
		if (ret != 0) {
			vnode_release(vn);
			kmem_free(kpath);
			return (ret);
		}
		vn->size = 0;
	}
	id = entity_io_create_raw(
	    vn->type == VCHR ? ENTITY_ARCH_VNODE : ENTITY_ARCH_FILE,
	    0);
	if (id == 0) {
		vnode_release(vn);
		kmem_free(kpath);
		return (-API_ERR_NO_MEMORY);
	}
	path_len = strlen(kpath) + 1;
	kpath_copy = kmem_alloc(path_len);
	if (!kpath_copy) {
		entity_destroy(id);
		vnode_release(vn);
		kmem_free(kpath);
		return (-API_ERR_NO_MEMORY);
	}
	memcpy(kpath_copy, kpath, path_len);
	entity_io_set_ptr(id, ENTITY_IO_PTR_BACKING, vn);
	entity_io_set_ptr(id, ENTITY_IO_PTR_PATH, kpath_copy);
	entity_io_set_i32(id, ENTITY_IO_I32_FLAGS, (s32)flags);
	if (flags & API_OPEN_APPEND) {
		if (vnode_stat(vn, &st) == 0) {
			entity_set_data(id, ENTITY_IO_DATA_OFFSET,
			    (u64)st.st_size);
		} else {
			entity_set_data(id, ENTITY_IO_DATA_OFFSET, 0);
		}
	} else {
		entity_set_data(id, ENTITY_IO_DATA_OFFSET, 0);
	}
	handle = entity_io_attach(id, api_flags_to_access(flags));
	kmem_free(kpath);
	if (handle < 0) {
		entity_destroy(id);
		return (handle);
	}
	return (handle);
}
