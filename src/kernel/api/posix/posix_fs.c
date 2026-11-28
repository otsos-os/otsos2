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
#include <kernel/api/api.h>
#include <kernel/other/restrict.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

char *
posix_copy_user_string(const char *user, int capacity)
{
	char	*buffer;
	int	length;

	if (user == NULL || capacity <= 0) {
		return (NULL);
	}
	buffer = kmem_alloc((size_t)capacity);
	if (buffer == NULL) {
		return (NULL);
	}
	for (length = 0; length < capacity; length++) {
		if (!user_range_fault_in(user + length, 1, 0)) {
			break;
		}
		buffer[length] = user[length];
		if (buffer[length] == '\0') {
			return (buffer);
		}
	}
	kmem_free(buffer);
	return (NULL);
}

static s64
posix_api_ret(int ret)
{
	int	err;

	if (ret >= 0) {
		return ((s64)ret);
	}

	err = -ret;
	switch (err) {
	case API_ERR_PERM:
		return (-POSIX_EPERM);
	case API_ERR_ACCESS:
		return (-POSIX_EACCES);
	case API_ERR_NOT_FOUND:
		return (-POSIX_ENOENT);
	case API_ERR_BAD_ADDR:
		return (-POSIX_EFAULT);
	case API_ERR_NO_MEMORY:
	case API_ERR_NOMEM:
		return (-POSIX_ENOMEM);
	case API_ERR_BUSY:
		return (-POSIX_EBUSY);
	case API_ERR_EXISTS:
		return (-POSIX_EEXIST);
	case API_ERR_NODEV:
		return (-POSIX_ENODEV);
	case API_ERR_NOT_DIR:
		return (-POSIX_ENOTDIR);
	case API_ERR_IS_DIR:
		return (-POSIX_EISDIR);
	case API_ERR_NOT_SUPPORTED:
		return (-POSIX_ENOSYS);
	case API_ERR_TOO_BIG:
		return (-POSIX_ENAMETOOLONG);
	case API_ERR_FILE_TOO_BIG:
		return (-POSIX_EFBIG);
	case API_ERR_HANDLES_FULL:
		return (-POSIX_EMFILE);
	case API_ERR_OBJECTS_FULL:
		return (-POSIX_ENOSPC);
	case API_ERR_READ_ONLY:
		return (-POSIX_EROFS);
	case API_ERR_NO_SPACE:
		return (-POSIX_ENOSPC);
	case API_ERR_IO:
		return (-POSIX_EIO);
	case API_ERR_CROSS_DEVICE:
		return (-POSIX_EXDEV);
	case API_ERR_NOT_EMPTY:
		return (-POSIX_ENOTEMPTY);
	case API_ERR_BAD_VALUE:
	case API_ERR_INVAL:
	default:
		return (-POSIX_EINVAL);
	}
}

static s64
posix_copy_fsinfo(vnode_t *vn, u64 buf_u)
{
	vfs_fsinfo_t info;
	posix_statfs_t output;
	int result;

	result = vnode_fsinfo(vn, &info);
	if (result != 0) {
		return (posix_api_ret(result));
	}
	memset(&output, 0, sizeof(output));
	output.type = info.type;
	output.bsize = info.block_size;
	output.blocks = info.blocks;
	output.bfree = info.blocks_free;
	output.bavail = info.blocks_available;
	output.files = info.files;
	output.ffree = info.files_free;
	output.fsid[0] = info.mount_id;
	output.namelen = info.name_max;
	output.frsize = info.block_size;
	output.flags = (info.flags & 0xffffffffULL) | 0x20;
	if (!user_range_fault_in((void *)buf_u, sizeof(output), 1)) {
		return (-POSIX_EFAULT);
	}
	memcpy((void *)buf_u, &output, sizeof(output));
	return (0);
}

s64
posix_statfs(u64 path_u, u64 buf_u, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	vnode_t *vn;
	char *path;
	s64 result;

	(void)a3; (void)a4; (void)a5; (void)a6; (void)regs;
	path = posix_copy_user_string((const char *)path_u, VFS_PATH_MAX);
	if (path == NULL) {
		return (-POSIX_EFAULT);
	}
	result = vfs_resolve(path, &vn);
	kmem_free(path);
	if (result != 0) {
		return (posix_api_ret(result));
	}
	result = posix_copy_fsinfo(vn, buf_u);
	vnode_release(vn);
	return (result);
}

s64
posix_fstatfs(u64 fd_u, u64 buf_u, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	posix_fd_t fd;
	int error;

	(void)a3; (void)a4; (void)a5; (void)a6; (void)regs;
	error = posix_fd_pin(process_current(), (int)fd_u, &fd);
	if (error != 0) {
		return (error);
	}
	error = posix_copy_fsinfo(fd.vnode, buf_u);
	posix_fd_unpin(&fd);
	return (error);
}

s64
posix_fsync(u64 fd, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	posix_fd_t snapshot;
	int error;

	(void)a2;
	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	error = posix_fd_pin(process_current(), (int)fd, &snapshot);
	if (error != 0) {
		return (error);
	}
	error = vnode_sync(snapshot.vnode);
	posix_fd_unpin(&snapshot);
	return (posix_api_ret(error));
}

s64
posix_truncate(u64 path_u, u64 length, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	vnode_t	*vn;
	char	*path;
	int	error;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	if ((s64)length < 0) {
		return (-POSIX_EINVAL);
	}
	path = posix_copy_user_string((const char *)path_u, VFS_PATH_MAX);
	if (path == NULL) {
		return (-POSIX_EFAULT);
	}
	error = restrict_kusr_check(path) ? -API_ERR_ACCESS :
	    vfs_resolve(path, &vn);
	kmem_free(path);
	if (error != 0) {
		return (posix_api_ret(error));
	}
	error = posix_check_perm(vn, 2);
	if (error == 0) {
		error = posix_api_ret(vnode_resize(vn, length));
	}
	vnode_release(vn);
	return (error);
}

s64
posix_ftruncate(u64 fd, u64 length, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	posix_fd_t snapshot;
	int error;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;
	if ((s64)length < 0) {
		return (-POSIX_EINVAL);
	}
	error = posix_fd_pin(process_current(), (int)fd, &snapshot);
	if (error != 0) {
		return (error);
	}
	if ((snapshot.flags & (POSIX_O_WRONLY | POSIX_O_RDWR)) == 0) {
		error = -POSIX_EINVAL;
	} else {
		error = posix_api_ret(vnode_resize(snapshot.vnode, length));
	}
	posix_fd_unpin(&snapshot);
	return (error);
}

s64
posix_mount(u64 source, u64 target, u64 fstype, u64 flags, u64 data,
    u64 a6, registers_t *regs)
{
	int	ret;

	(void)a6;
	(void)regs;

	ret = api_fs_mnt((const char *)source, (const char *)target,
	    (const char *)fstype, flags, (const void *)data);
	return (posix_api_ret(ret));
}

s64
posix_umount2(u64 target, u64 flags, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	int	ret;

	(void)a3;
	(void)a4;
	(void)a5;
	(void)a6;
	(void)regs;

	ret = api_fs_umnt((const char *)target, flags);
	return (posix_api_ret(ret));
}

s64
posix_chdir(u64 path_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	char	*path;
	int	ret;

	(void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	path = posix_copy_user_string((const char *)path_u, VFS_PATH_MAX);
	if (!path) {
		return (-POSIX_EFAULT);
	}

	ret = vfs_chdir(path);
	kmem_free(path);

	if (ret != 0) {
		return (posix_api_ret(ret));
	}

	return (0);
}

s64
posix_getcwd(u64 buf_u, u64 size_u, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	char	kbuf[VFS_PATH_MAX];
	char	*path;
	u32	path_len;
	char	*buf;
	u32	size;
	int	ret;

	(void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	buf = (char *)buf_u;
	size = (u32)size_u;

	if (!buf || size == 0) {
		return (-POSIX_EINVAL);
	}

	if (!is_user_address(buf, size)) {
		return (-POSIX_EFAULT);
	}
	if (!user_range_fault_in(buf, size, 1)) {
		return (-POSIX_EFAULT);
	}

	memset(kbuf, 0, sizeof(kbuf));
	ret = vfs_getcwd(kbuf, sizeof(kbuf));
	if (ret != 0) {
		return (posix_api_ret(ret));
	}

	path = kbuf;

	path_len = strlen(path);
	if (path_len >= size) {
		return (-POSIX_ERANGE);
	}

	memcpy(buf, path, path_len);
	buf[path_len] = '\0';

	return ((s64)(path_len + 1));
}

s64
posix_mkdir(u64 path_u, u64 mode, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	vfs_attr_t	attr;
	process_t	*proc;
	char		*path;
	int		ret;

	 (void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	path = posix_copy_user_string((const char *)path_u, VFS_PATH_MAX);
	if (!path) {
		return (-POSIX_EFAULT);
	}

	proc = process_current();
	memset(&attr, 0, sizeof(attr));
	attr.mask = VFS_ATTR_MODE | VFS_ATTR_UID | VFS_ATTR_GID;
	attr.mode = (u32)mode & 07777U;
	attr.uid = proc->euid;
	attr.gid = proc->egid;
	ret = vfs_create(path, VDIR, &attr, 1);
	kmem_free(path);

	if (ret != 0) {
		return (posix_api_ret(ret));
	}

	return (0);
}

s64
posix_rmdir(u64 path_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	char	*path;
	int	ret;

	(void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	path = posix_copy_user_string((const char *)path_u, VFS_PATH_MAX);
	if (!path) {
		return (-POSIX_EFAULT);
	}

	ret = vfs_rmdir(path);
	kmem_free(path);

	if (ret != 0) {
		return (posix_api_ret(ret));
	}

	return (0);
}

s64
posix_unlink(u64 path_u, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	char	*path;
	int	ret;

	(void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	path = posix_copy_user_string((const char *)path_u, VFS_PATH_MAX);
	if (!path) {
		return (-POSIX_EFAULT);
	}

	ret = vfs_unlink(path);
	kmem_free(path);

	if (ret != 0) {
		return (posix_api_ret(ret));
	}

	return (0);
}

s64
posix_rename(u64 oldpath_u, u64 newpath_u, u64 a3, u64 a4, u64 a5,
    u64 a6, registers_t *regs)
{
	char	*oldpath, *newpath;
	int	ret;

	(void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	oldpath = posix_copy_user_string((const char *)oldpath_u, VFS_PATH_MAX);
	if (!oldpath) {
		return (-POSIX_EFAULT);
	}

	newpath = posix_copy_user_string((const char *)newpath_u, VFS_PATH_MAX);
	if (!newpath) {
		kmem_free(oldpath);
		return (-POSIX_EFAULT);
	}

	ret = vfs_rename(oldpath, newpath);
	kmem_free(oldpath);
	kmem_free(newpath);

	if (ret != 0) {
		return (posix_api_ret(ret));
	}

	return (0);
}

s64
posix_readlink(u64 path_u, u64 buf_u, u64 bufsize, u64 a4, u64 a5,
    u64 a6, registers_t *regs)
{
	char	*path;
	char	*kbuf;
	int	ret;
	(void)a4; (void)a5; (void)a6; (void)regs;
	path = posix_copy_user_string((const char *)path_u, VFS_PATH_MAX);
	if (!path) {
		return (-POSIX_EFAULT);
	}
	if (!buf_u || bufsize == 0) {
		kmem_free(path);
		return (-POSIX_EINVAL);
	}

	if (!is_user_address((void *)buf_u, bufsize)) {
		kmem_free(path);
		return (-POSIX_EFAULT);
	}

	kbuf = (char *)kmem_calloc(bufsize, 1);
	if (!kbuf) {
		kmem_free(path);
		return (-POSIX_ENOMEM);
	}

	ret = vfs_readlink(path, kbuf, bufsize);
	kmem_free(path);

	if (ret < 0) {
		kmem_free(kbuf);
		return (posix_api_ret(ret));
	}

	memcpy((void *)buf_u, kbuf, ret);
	kmem_free(kbuf);
	return ((s64)ret);
}
s64
posix_symlink(u64 target_u, u64 linkpath_u, u64 a3, u64 a4, u64 a5,
    u64 a6, registers_t *regs)
{
	char	*target;
	char	*linkpath;
	int	ret;

	(void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	target = posix_copy_user_string((const char *)target_u, VFS_PATH_MAX);
	if (!target) {
		return (-POSIX_EFAULT);
	}

	linkpath = posix_copy_user_string((const char *)linkpath_u,
	    VFS_PATH_MAX);
	if (!linkpath) {
		kmem_free(target);
		return (-POSIX_EFAULT);
	}

	ret = vfs_symlink(target, linkpath);
	kmem_free(target);
	kmem_free(linkpath);

	if (ret != 0) {
		return (posix_api_ret(ret));
	}

	return (0);
}

s64
posix_chmod(u64 path_u, u64 mode, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	vfs_attr_t	attr;
	vnode_t		*vn;
	char		*path;
	int		ret;

	(void)a3; (void)a4; (void)a5; (void)a6; (void)regs;
	path = posix_copy_user_string((const char *)path_u, API_FS_PATH_MAX);
	if (path == NULL) {
		return (-POSIX_EFAULT);
	}
	ret = vfs_resolve(path, &vn);
	kmem_free(path);
	if (ret != 0) {
		return (posix_api_ret(ret));
	}
	memset(&attr, 0, sizeof(attr));
	attr.mask = VFS_ATTR_MODE;
	attr.mode = (u32)mode & 07777U;
	ret = vnode_setattr(vn, &attr);
	vnode_release(vn);
	return (ret == 0 ? 0 : posix_api_ret(ret));
}

s64
posix_fchmod(u64 fd_u, u64 mode, u64 a3, u64 a4, u64 a5, u64 a6,
    registers_t *regs)
{
	posix_fd_t	pfd;
	vfs_attr_t	attr;
	int		ret;

	(void)a3; (void)a4; (void)a5; (void)a6; (void)regs;
	ret = posix_fd_pin(process_current(), (int)fd_u, &pfd);
	if (ret != 0) {
		return (ret);
	}
	memset(&attr, 0, sizeof(attr));
	attr.mask = VFS_ATTR_MODE;
	attr.mode = (u32)mode & 07777U;
	ret = vnode_setattr(pfd.vnode, &attr);
	posix_fd_unpin(&pfd);
	return (ret == 0 ? 0 : posix_api_ret(ret));
}

s64
posix_link(u64 oldpath_u, u64 newpath_u, u64 a3, u64 a4, u64 a5,
    u64 a6, registers_t *regs)
{
	char	*oldpath;
	char	*newpath;
	int	ret;

	(void)a3; (void)a4; (void)a5; (void)a6; (void)regs;

	oldpath = posix_copy_user_string((const char *)oldpath_u, VFS_PATH_MAX);
	if (!oldpath) {
		return (-POSIX_EFAULT);
	}

	newpath = posix_copy_user_string((const char *)newpath_u, VFS_PATH_MAX);
	if (!newpath) {
		kmem_free(oldpath);
		return (-POSIX_EFAULT);
	}

	ret = vfs_link(oldpath, newpath);
	kmem_free(oldpath);
	kmem_free(newpath);

	if (ret != 0) {
		return (posix_api_ret(ret));
	}
	return (0);
}
