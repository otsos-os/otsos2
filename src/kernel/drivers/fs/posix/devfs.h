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

#ifndef KERNEL_DRIVERS_FS_POSIX_DEVFS_H
#define KERNEL_DRIVERS_FS_POSIX_DEVFS_H

#include <kernel/drivers/fs/vfs/vfs.h>

#define	DEVFS_DEV_NULL		1
#define	DEVFS_DEV_ZERO		2
#define	DEVFS_DEV_TTY		3
#define	DEVFS_DEV_CONSOLE	4
#define	DEVFS_DEV_FB0		5
#define	DEVFS_DEV_RANDOM	6
#define	DEVFS_DEV_URANDOM	7
#define	DEVFS_DEV_PTMX		8
#define	DEVFS_DEV_PTS		9

int
devfs_register_directory(const char *name);
void
devfs_init(void);
vnode_t *
devfs_lookup(const char *path);
int
devfs_root_readdir(vnode_t *vn, u32 index, char *name, int *type);
int
devfs_root_listdir(vnode_t *vn, u32 start, vfs_dirent_t *entries,
	u32 max_entries, u32 *count);
int
devfs_register(const char *name, int device_id,
	int (*read_fn)(vnode_t *, void *, u64, u64),
	int (*write_fn)(vnode_t *, const void *, u64, u64),
	int (*ioctl_fn)(vnode_t *, u64, void *),
	int (*stat_fn)(vnode_t *, posix_stat_t *),
	u32 (*poll_fn)(vnode_t *, event_watch_t *), void *data);
int
devfs_unregister(const char *name);
int
devfs_register_open_type(const char *name, int device_id, int type,
	vnode_t *(*open_fn)(void *), void *data);
int
devfs_register_open(const char *name, int device_id,
	vnode_t *(*open_fn)(void *), void *data);

#endif
