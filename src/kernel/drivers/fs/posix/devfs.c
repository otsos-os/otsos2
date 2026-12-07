/* !DEFINES!

$define %type devfs_node_t as device I/O, readiness callbacks and backing data

$define %func vnode_simple_read as function with args vnode_t *vn, void *buf,
	u64 count, u64 offset, int (*fn)(void *, u64)
$define %func vnode_simple_write as function with args vnode_t *vn, const void
	*buf, u64 count, u64 offset, int (*fn)(const void *, u64)
$define %func vnode_simple_ioctl as function with args vnode_t *vn, u64 cmd,
	void *arg
$define %func vnode_simple_stat as function with args vnode_t *vn, posix_stat_t
	*st
$define %func dev_null_read as function with args vnode_t *vn, void *buf, u64
	count, u64 offset
$define %func dev_null_write as function with args vnode_t *vn, const void *buf,
	u64 count, u64 offset
$define %func dev_zero_read as function with args vnode_t *vn, void *buf, u64
	count, u64 offset
$define %func dev_zero_write as function with args vnode_t *vn, const void *buf,
	u64 count, u64 offset
$define %func dev_random_read as function with args vnode_t *vn, void *buf, u64
	count, u64 offset
$define %func dev_random_write as function with args vnode_t *vn, const void
	*buf, u64 count, u64 offset
$define %func dev_urandom_read as function with args vnode_t *vn, void *buf, u64
	count, u64 offset
$define %func dev_urandom_write as function with args vnode_t *vn, const void
	*buf, u64 count, u64 offset
$define %func devfs_find as function with args const char *name
$define %func devfs_strip_prefix as function with args const char *path
$define %func devfs_node_release as procedure with args devfs_node_t *node
$define %func devfs_insert as function with args devfs_node_t *node, const char
	*name
$define %func devfs_register as function with args const char *name, int
	device_id, int (*read_fn)(vnode_t *, void *, u64, u64), int
	(*write_fn)(vnode_t *, const void *, u64, u64), int (*ioctl_fn)(vnode_t
	*, u64, void *), int (*stat_fn)(vnode_t *, posix_stat_t *), u32
	(*poll_fn)(vnode_t *, event_watch_t *), void *data
$define %func devfs_register_open as function with args const char *name, int
	device_id, vnode_t *(*open_fn)(void *), void *data
$define %func devfs_unregister as function with args const char *name
$define %func devfs_init as procedure with args void
$define %func devfs_lookup as function with args const char *path
$define %func devfs_root_readdir as function with args vnode_t *vnode, u32
	index, char *name, int *type
$define %func devfs_root_listdir as function with args vnode_t *vnode, u32
	start, vfs_dirent_t *entries, u32 maximum, u32 *count
$define %func devfs_builtin_identify as procedure with args driver_t *driver,
	device_t parent
$define %func devfs_builtin_attach as function with args device_t dev
$define %func devfs_mount_identify as procedure with args driver_t *driver,
	device_t parent
$define %func devfs_mount_attach as function with args device_t dev

$define %func devfs_directory_release as procedure with args vnode_t *
$define %func devfs_directory_open as function with args const char *
$define %func devfs_register_directory as function with args const char *

*/

/* !SPACE!

$space %internal vnode_simple_read
$space %internal vnode_simple_write
$space %internal vnode_simple_ioctl
$space %internal vnode_simple_stat
$space %internal dev_null_read
$space %internal dev_null_write
$space %internal dev_zero_read
$space %internal dev_zero_write
$space %internal dev_random_read
$space %internal dev_random_write
$space %internal dev_urandom_read
$space %internal dev_urandom_write
$space %internal devfs_find
$space %internal devfs_strip_prefix
$space %internal devfs_node_release
$space %internal devfs_insert
$space %export devfs_register
$space %export devfs_register_open
$space %export devfs_unregister
$space %export devfs_init
$space %export devfs_lookup
$space %export devfs_root_readdir
$space %export devfs_root_listdir
$space %internal devfs_builtin_identify
$space %internal devfs_builtin_attach
$space %internal devfs_mount_identify
$space %internal devfs_mount_attach

$space %internal devfs_directory_release
$space %internal devfs_directory_open
$space %export devfs_register_directory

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
#include <kernel/api/posix/posix.h>
#include <kernel/drivers/fs/posix/devfs.h>
#include <kernel/drivers/fs/vfs/back/vfs_back.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/crypto/rng/rng.h>
#include <kernel/sync/sync.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

typedef struct devfs_node {
	char			name[32];
	int			device_id, type;
	u32 refs;
	vnode_t *(*open_fn)(void *);
	int			(*read_fn)(vnode_t *, void *, u64, u64);
	int			(*write_fn)(vnode_t *, const void *, u64, u64);
	int			(*ioctl_fn)(vnode_t *, u64, void *);
	int			(*stat_fn)(vnode_t *, posix_stat_t *);
	u32			(*poll_fn)(vnode_t *, event_watch_t *);
	void			*data;
	struct devfs_node	*next;
} devfs_node_t;

static devfs_node_t	*devfs_list = NULL;
static int		devfs_count = 0;
static int devfs_initialized;
static spin_t devfs_lock = SPIN_INITIALIZER("devfs_registry", LO_ENTITY_NS);

static int
vnode_simple_read(vnode_t *vn, void *buf, u64 count, u64 offset,
	int (*fn)(void *, u64))
{
	(void)vn;
	(void)offset;
	if (!fn) {
		return (-1);
	}
	return (fn(buf, count));
}

static int
vnode_simple_write(vnode_t *vn, const void *buf, u64 count, u64 offset,
	int (*fn)(const void *, u64))
{
	(void)vn;
	(void)offset;
	if (!fn) {
		return (-1);
	}
	return (fn(buf, count));
}

static int
vnode_simple_ioctl(vnode_t *vn, u64 cmd, void *arg)
{
	(void)vn;
	(void)cmd;
	(void)arg;
	return (-POSIX_ENOTTY);
}

static int
vnode_simple_stat(vnode_t *vn, posix_stat_t *st)
{
	(void)vn;
	memset(st, 0, sizeof(posix_stat_t));
	st->st_mode = POSIX_S_IFCHR | 0666;
	st->st_size = 0;
	st->st_blksize = 0;
	st->st_blocks = 0;
	st->st_nlink = 1;
	st->st_uid = 0;
	st->st_gid = 0;
	return (0);
}

static int
dev_null_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	(void)buf;
	(void)count;
	(void)vn;
	(void)offset;
	return (0);
}

static int
dev_null_write(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	(void)vn;
	(void)buf;
	(void)offset;
	return ((int)count);
}

static int
dev_zero_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	(void)vn;
	(void)offset;
	memset(buf, 0, (unsigned long)count);
	return ((int)count);
}

static int
dev_zero_write(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	(void)vn;
	(void)buf;
	(void)offset;
	return ((int)count);
}

static int
dev_random_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	(void)vn;
	(void)offset;
	if (count == 0) {
		return (0);
	}
	if (crypto_rng_bytes((u8 *)buf, (u32)count) != 0) {
		return (-1);
	}
	return ((int)count);
}

static int
dev_random_write(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	(void)vn;
	(void)offset;
	crypto_rng_add_entropy((const u8 *)buf, (u32)count);
	return ((int)count);
}

static int
dev_urandom_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	(void)vn;
	(void)offset;
	if (count == 0) {
		return (0);
	}
	if (crypto_rng_bytes((u8 *)buf, (u32)count) != 0) {
		return (-1);
	}
	return ((int)count);
}

static int
dev_urandom_write(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	(void)vn;
	(void)buf;
	(void)offset;
	return ((int)count);
}

static devfs_node_t *
devfs_find(const char *name)
{
	devfs_node_t	*cur;

	cur = devfs_list;
	while (cur) {
		if (strcmp(cur->name, name) == 0) {
			return (cur);
		}
		cur = cur->next;
	}
	return (NULL);
}

static const char *
devfs_strip_prefix(const char *path)
{
	const char	*p;

	if (!path || path[0] == '\0') {
		return ("");
	}
	if (path[0] != '/') {
		return (path);
	}

	p = path + 1;
	while (*p != '\0' && *p != '/') {
		p++;
	}
	if (*p == '\0') {
		return ("");
	}
	if (p[1] == '\0') {
		return ("");
	}
	return (p + 1);
}

static void
devfs_node_release(devfs_node_t *node)
{
	if (__atomic_sub_fetch(&node->refs, 1, __ATOMIC_ACQ_REL) == 0) {
		kmem_free(node);
	}
}

static int
devfs_insert(devfs_node_t *node, const char *name)
{
	size_t length;

	length = strlen(name);
	if (length == 0 || length >= sizeof(node->name)) {
		return (-API_ERR_BAD_VALUE);
	}
	memcpy(node->name, name, length + 1);
	node->refs = 1;
	spin_lock(&devfs_lock);
	if (devfs_find(name) != NULL) {
		spin_unlock(&devfs_lock);
		return (-API_ERR_EXISTS);
	}
	node->next = devfs_list;
	devfs_list = node;
	devfs_count++;
	spin_unlock(&devfs_lock);
	return (0);
}

int
devfs_register(const char *name, int device_id,
	int (*read_fn)(vnode_t *, void *, u64, u64),
	int (*write_fn)(vnode_t *, const void *, u64, u64),
	int (*ioctl_fn)(vnode_t *, u64, void *),
	int (*stat_fn)(vnode_t *, posix_stat_t *),
	u32 (*poll_fn)(vnode_t *, event_watch_t *), void *data)
{
	devfs_node_t *node;
	int error;

	if (name == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	node = kmem_calloc(1, sizeof(*node));
	if (node == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	node->device_id = device_id;
	node->type = VCHR;
	node->read_fn = read_fn;
	node->write_fn = write_fn;
	node->ioctl_fn = ioctl_fn;
	node->stat_fn = stat_fn;
	node->poll_fn = poll_fn;
	node->data = data;
	error = devfs_insert(node, name);
	if (error != 0) {
		kmem_free(node);
	}
	return (error);
}

int
devfs_register_open_type(const char *name, int device_id, int type,
    vnode_t *(*open_fn)(void *), void *data)
{
	devfs_node_t *node;
	int error;

	if (name == NULL || open_fn == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	node = kmem_calloc(1, sizeof(*node));
	if (node == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	node->device_id = device_id;
	node->type = type;
	node->open_fn = open_fn;
	node->data = data;
	error = devfs_insert(node, name);
	if (error != 0) {
		kmem_free(node);
	}
	return (error);
}

int
devfs_register_open(const char *name, int device_id,
    vnode_t *(*open_fn)(void *), void *data)
{
	return (devfs_register_open_type(name, device_id, VCHR, open_fn,
	    data));
}

int
devfs_unregister(const char *name)
{
	devfs_node_t *node, *previous;

	if (name == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	previous = NULL;
	spin_lock(&devfs_lock);
	for (node = devfs_list; node != NULL; node = node->next) {
		if (strcmp(node->name, name) == 0) {
			if (previous != NULL) {
				previous->next = node->next;
			} else {
				devfs_list = node->next;
			}
			devfs_count--;
			spin_unlock(&devfs_lock);
			devfs_node_release(node);
			return (0);
		}
		previous = node;
	}
	spin_unlock(&devfs_lock);
	return (-API_ERR_NOT_FOUND);
}

void
devfs_init(void)
{
	if (devfs_initialized) {
		return;
	}
	devfs_initialized = 1;
	drivers_log("[DEVFS] registry initialized\n");
}

static void
devfs_directory_release(vnode_t *vnode)
{
	kmem_free(vnode->data);
}

static vnode_t *
devfs_directory_open(const char *prefix)
{
	vnode_t *vnode;
	char *path;
	size_t length;

	length = strlen(prefix) + 1;
	path = kmem_alloc(length);
	if (path == NULL) {
		return (NULL);
	}
	memcpy(path, prefix, length);
	vnode = vnode_alloc(VDIR, length == 1 ? "dev" : prefix);
	if (vnode == NULL) {
		kmem_free(path);
		return (NULL);
	}
	vnode->data = path;
	vnode->mode = POSIX_S_IFDIR | 0555;
	vnode->readdir_fn = devfs_root_readdir;
	vnode->listdir_fn = devfs_root_listdir;
	vnode->release_fn = devfs_directory_release;
	return (vnode);
}

int
devfs_register_directory(const char *name)
{
	devfs_node_t *node;
	int error;

	if (name == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	node = kmem_calloc(1, sizeof(*node));
	if (node == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	node->type = VDIR;
	error = devfs_insert(node, name);
	if (error != 0) {
		kmem_free(node);
	}
	return (error);
}

vnode_t *
devfs_lookup(const char *path)
{
	const char *name;
	devfs_node_t *node;
	vnode_t *vnode;

	name = devfs_strip_prefix(path);
	if (name[0] == '\0') {
		return (devfs_directory_open(""));
	}
	spin_lock(&devfs_lock);
	node = devfs_find(name);
	if (node != NULL) {
		__atomic_add_fetch(&node->refs, 1, __ATOMIC_RELAXED);
	}
	spin_unlock(&devfs_lock);
	if (node == NULL) {
		return (NULL);
	}
	/* Constructor and allocation run after dropping
	 * the registry interlock.
	 */
	if (node->type == VDIR) {
		vnode = devfs_directory_open(node->name);
		devfs_node_release(node);
		return (vnode);
	}
	if (node->open_fn != NULL) {
		vnode = node->open_fn(node->data);
	} else {
		vnode = vnode_alloc(VCHR, node->name);
		if (vnode != NULL) {
			vnode->data = node->data;
			vnode->read_fn = node->read_fn;
			vnode->write_fn = node->write_fn;
			vnode->ioctl_fn = node->ioctl_fn;
			vnode->stat_fn = node->stat_fn != NULL
						 ? node->stat_fn
						 : vnode_simple_stat;
			vnode->poll_fn = node->poll_fn;
			if (node->device_id == DEVFS_DEV_FB0) {
				vnode->mode = POSIX_S_IFCHR | 0600;
				vnode->uid = vnode->gid = 0;
			}
		}
	}
	devfs_node_release(node);
	return (vnode);
}

int
devfs_root_readdir(vnode_t *vn, u32 index, char *name, int *type)
{
	vfs_dirent_t entry;
	u32 count;
	int error;

	error = devfs_root_listdir(vn, index, &entry, 1, &count);
	if (error != 0) {
		return (error);
	}
	if (count == 0) {
		return (0);
	}
	strncpy(name, entry.name, VFS_NAME_MAX - 1);
	name[VFS_NAME_MAX - 1] = '\0';
	if (type != NULL) {
		*type = entry.type;
	}
	return (1);
}

int
devfs_root_listdir(vnode_t *vn, u32 start, vfs_dirent_t *entries,
    u32 max_entries, u32 *count)
{
	devfs_node_t *cur;
	const char *prefix, *name, *component;
	size_t length;
	u32 i, n;

	if (entries == NULL || count == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	prefix = vn != NULL && vn->data != NULL ? vn->data : "";
	length = strlen(prefix);
	i = n = 0;
	spin_lock(&devfs_lock);
	for (cur = devfs_list; cur != NULL && n < max_entries; cur = cur->next) {
		name = cur->name;
		if (length != 0) {
			if (strncmp(name, prefix, length) != 0 || name[length] != '/') {
				continue;
			}
			name += length + 1;
		}
		for (component = name; *component != '\0' && *component != '/';
		    component++) {
		}
		if (*name == '\0' || *component == '/') {
			continue;
		}
		if (i++ < start) {
			continue;
		}
		memset(&entries[n], 0, sizeof(entries[n]));
		strncpy(entries[n].name, name, VFS_NAME_MAX - 1);
		entries[n].type = cur->type;
		n++;
	}
	spin_unlock(&devfs_lock);
	*count = n;
	return (0);
}

static void
devfs_builtin_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "devfs_builtin", 0) == NULL) {
		device_add_child(parent, "devfs_builtin", 0);
	}
}

static int
devfs_builtin_attach(device_t dev)
{
	(void)dev;
	devfs_register("null", DEVFS_DEV_NULL, dev_null_read, dev_null_write,
		NULL, NULL, NULL, NULL);
	devfs_register("zero", DEVFS_DEV_ZERO, dev_zero_read, dev_zero_write,
		NULL, NULL, NULL, NULL);
	devfs_register("random", DEVFS_DEV_RANDOM, dev_random_read,
		dev_random_write, NULL, NULL, NULL, NULL);
	devfs_register("urandom", DEVFS_DEV_URANDOM, dev_urandom_read,
		dev_urandom_write, NULL, NULL, NULL, NULL);
	drivers_log("[DEVFS] builtins registered (%d devices)\n", devfs_count);
	return (0);
}

static devclass_t devfs_builtin_devclass = {
	.name		= "devfs",
	.maxunit	= 1,
};

static driver_t devfs_builtin_driver = {
	.name		= "devfs_builtin",
	.identify	= devfs_builtin_identify,
	.probe		= NULL,
	.attach		= devfs_builtin_attach,
};

PSEUDO_DRIVER_MODULE(devfs_builtin, devfs_builtin_driver,
	devfs_builtin_devclass, NEWBUS_PASS_FILESYSTEM, NEWBUS_ORDER_LATE + 1);

static void
devfs_mount_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "devfs_mount", 0) == NULL) {
		device_add_child(parent, "devfs_mount", 0);
	}
}

static int
devfs_mount_attach(device_t dev)
{
	const vfs_back_ops_t	*ops;
	int			ret;

	(void)dev;
	ops = vfs_devfs_back_ops();
	if (ops == NULL) {
		return (-1);
	}
	(void)vfs_back_register_ops(ops);
	if (ops->init != NULL && ops->init() != 0) {
		return (-1);
	}
	ret = vfs_back_mount("/dev", ops);
	if (ret == -API_ERR_EXISTS) {
		return (0);
	}
	return (ret);
}

static devclass_t devfs_mount_devclass = {
	.name		= "devfs",
	.maxunit	= 1,
};

static driver_t devfs_mount_driver = {
	.name		= "devfs_mount",
	.identify	= devfs_mount_identify,
	.probe		= NULL,
	.attach		= devfs_mount_attach,
};

PSEUDO_DRIVER_MODULE(devfs_mount, devfs_mount_driver, devfs_mount_devclass,
	NEWBUS_PASS_FILESYSTEM, NEWBUS_ORDER_LATE);
