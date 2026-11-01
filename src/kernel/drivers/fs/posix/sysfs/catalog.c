/* !DEFINES!

$define %func sysfs_format as function with args buffer, size, format, ...
$define %func sysfs_format_path as procedure with args catalog, buffer, format, ...
$define %func sysfs_hash as function with args text, identity
$define %func sysfs_find as function with args catalog, path
$define %func sysfs_directory as function with args catalog, path, identity
$define %func sysfs_attributes as procedure with args catalog, path, identity,
	table, count
$define %func sysfs_relative_target as function with args path, target
$define %func sysfs_symlink as procedure with args catalog, path, target
$define %func sysfs_binary as procedure with args catalog, path, identity,
	length, mode, reader
$define %func sysfs_free_node as procedure with args node
$define %func sysfs_catalog_put as procedure with args catalog
$define %func sysfs_update as function with args void
$define %func sysfs_current_node as function with args vnode
$define %func sysfs_read as function with args vnode, buffer, count, offset
$define %func sysfs_write as function with args vnode, buffer, count, offset
$define %func sysfs_stat as function with args vnode, metadata
$define %func sysfs_listdir as function with args vnode, start, entries, max, count
$define %func sysfs_readlink as function with args vnode, buffer, size
$define %func sysfs_release as procedure with args vnode
$define %func sysfs_lookup as function with args relative path
$define %func sysfs_identify as procedure with args driver, parent
$define %func sysfs_attach as function with args device
$define %func sysfs_deny_path as function with args path
$define %func sysfs_deny_pair as function with args path, path
$define %func sysfs_deny_truncate as function with args path, length
$define %func sysfs_fsinfo as function with args filesystem metadata

*/

/* !SPACE!

$space %export sysfs_format, sysfs_format_path, sysfs_directory
$space %export sysfs_attributes, sysfs_symlink, sysfs_binary
$space %internal sysfs_hash, sysfs_find, sysfs_relative_target
$space %internal sysfs_free_node, sysfs_catalog_put, sysfs_update
$space %internal sysfs_current_node, sysfs_read, sysfs_write, sysfs_stat
$space %internal sysfs_listdir, sysfs_readlink, sysfs_release, sysfs_lookup
$space %internal sysfs_identify, sysfs_attach
$space %internal sysfs_deny_path, sysfs_deny_pair, sysfs_deny_truncate
$space %internal sysfs_fsinfo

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

#include <kernel/drivers/fs/posix/sysfs/internal.h>
#include <kernel/drivers/fs/vfs/back/vfs_back.h>
#include <kernel/api/errno.h>
#include <kernel/smp/smp.h>
#include <kernel/process.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>

static sysfs_catalog_t *sysfs_current;

int
sysfs_format(char *buf, size_t size, const char *fmt, ...)
{
	__builtin_va_list ap;
	int result;

	__builtin_va_start(ap, fmt);
	result = vsnprintf(buf, size, fmt, ap);
	__builtin_va_end(ap);
	if (result < 0 || (size_t)result >= size) {
		return (-API_ERR_TOO_BIG);
	}
	return (result);
}

void
sysfs_format_path(sysfs_catalog_t *catalog, char *buf, const char *fmt, ...)
{
	__builtin_va_list ap;
	int result;

	__builtin_va_start(ap, fmt);
	result = vsnprintf(buf, VFS_PATH_MAX, fmt, ap);
	__builtin_va_end(ap);
	if (result < 0 || result >= VFS_PATH_MAX) {
		catalog->error = -API_ERR_TOO_BIG;
		buf[0] = '\0';
	}
}

static u64
sysfs_hash(const char *text, u64 identity)
{
	u64 hash;

	hash = 14695981039346656037ULL ^ identity;
	while (*text != '\0') {
		hash = (hash ^ (u8)*text++) * 1099511628211ULL;
	}
	return (hash == 0 ? 1 : hash);
}

static sysfs_node_t *
sysfs_find(sysfs_catalog_t *catalog, const char *path)
{
	sysfs_node_t *node, *child;
	const char *part, *end;
	size_t length;

	if (catalog == NULL || path == NULL || path[0] != '/') {
		return (NULL);
	}
	node = catalog->root;
	part = path + 1;
	while (*part != '\0' && node != NULL && node->type == VDIR) {
		end = strchr(part, '/');
		if (end == NULL) {
			end = part + strlen(part);
		}
		length = end - part;
		if (length == 0) {
			part = end + 1;
			continue;
		}
		for (child = node->child; child != NULL; child = child->next) {
			if (strlen(child->name) == length &&
			    memcmp(child->name, part, length) == 0) {
				break;
			}
		}
		node = child;
		part = *end == '/' ? end + 1 : end;
	}
	return (*part == '\0' ? node : NULL);
}

sysfs_node_t *
sysfs_directory(sysfs_catalog_t *catalog, const char *path, u64 identity)
{
	sysfs_node_t *node, *child, **link;
	const char *part, *end;
	size_t length, prefix;

	if (catalog->error != 0) {
		return (NULL);
	}
	if (path == NULL || path[0] != '/' || strlen(path) >= VFS_PATH_MAX) {
		catalog->error = -API_ERR_BAD_VALUE;
		return (NULL);
	}
	node = catalog->root;
	part = path + 1;
	while (*part != '\0') {
		end = strchr(part, '/');
		if (end == NULL) {
			end = part + strlen(part);
		}
		length = end - part;
		if (length == 0 || length >= VFS_NAME_MAX ||
		    (length == 1 && part[0] == '.') ||
		    (length == 2 && part[0] == '.' && part[1] == '.')) {
			catalog->error = -API_ERR_BAD_VALUE;
			return (NULL);
		}
		if (node->type != VDIR) {
			catalog->error = -API_ERR_NOT_DIR;
			return (NULL);
		}
		/* Find just this component, without following catalog symlinks. */
		for (child = node->child; child != NULL; child = child->next) {
			if (strlen(child->name) == length &&
			    memcmp(child->name, part, length) == 0) {
				break;
			}
		}
		if (child == NULL) {
			child = kmem_calloc(1, sizeof(*child));
			if (child == NULL) {
				catalog->error = -API_ERR_NO_MEMORY;
				return (NULL);
			}
			prefix = end - path;
			child->path = kmem_alloc(prefix + 1);
			if (child->path == NULL) {
				kmem_free(child);
				catalog->error = -API_ERR_NO_MEMORY;
				return (NULL);
			}
			memcpy(child->path, path, prefix);
			child->path[prefix] = '\0';
			child->name = child->path + (part - path);
			child->catalog = catalog;
			child->parent = node;
			child->type = VDIR;
			child->mode = POSIX_S_IFDIR | 0555;
			child->inode = sysfs_hash(child->path, 0);
			link = &node->child;
			while (*link != NULL && strcmp((*link)->name, child->name) < 0) {
				link = &(*link)->next;
			}
			child->next = *link;
			*link = child;
		}
		node = child;
		part = *end == '/' ? end + 1 : end;
	}
	if (identity != 0) {
		node->identity = identity;
		node->inode = sysfs_hash(path, identity);
	}
	return (node);
}

void
sysfs_attributes(sysfs_catalog_t *catalog, const char *path, u64 identity,
    const sysfs_attribute_t *attrs, u32 count)
{
	sysfs_node_t *node;
	char *full;
	u32 i;

	if (catalog->error != 0) {
		return;
	}
	full = kmem_alloc(VFS_PATH_MAX);
	if (full == NULL) {
		catalog->error = -API_ERR_NO_MEMORY;
		return;
	}
	for (i = 0; i < count && catalog->error == 0; i++) {
		sysfs_format_path(catalog, full, "%s/%s", path, attrs[i].name);
		node = sysfs_directory(catalog, full, identity);
		if (node == NULL) {
			break;
		}
		if (node->type != VDIR || node->child != NULL) {
			catalog->error = -API_ERR_EXISTS;
			break;
		}
		node->type = VREG;
		node->mode = POSIX_S_IFREG | attrs[i].mode;
		node->size = SYSFS_PAGE_SIZE;
		node->show = attrs[i].show;
		node->store = attrs[i].store;
		node->attr = attrs[i].id;
	}
	kmem_free(full);
}

static char *
sysfs_relative_target(const char *path, const char *target)
{
	char *relative;
	size_t i, common, depth, end, length;

	end = 1;
	for (i = 0; path[i] != '\0'; i++) {
		if (path[i] == '/') {
			end = i + 1;
		}
	}
	common = 1;
	for (i = 1; i < end && path[i] == target[i]; i++) {
		if (path[i] == '/') {
			common = i + 1;
		}
	}
	depth = 0;
	for (i = common; i < end; i++) {
		depth += path[i] == '/';
	}
	length = depth * 3 + strlen(target + common);
	relative = kmem_alloc(length + 2);
	if (relative == NULL) {
		return (NULL);
	}
	for (i = 0; i < depth; i++) {
		memcpy(relative + i * 3, "../", 3);
	}
	strcpy(relative + depth * 3, target + common);
	if (length == 0) {
		strcpy(relative, ".");
	}
	return (relative);
}

void
sysfs_symlink(sysfs_catalog_t *catalog, const char *path, const char *target)
{
	sysfs_node_t *node;

	if (catalog->error != 0) {
		return;
	}
	if (target == NULL || target[0] != '/') {
		catalog->error = -API_ERR_BAD_VALUE;
		return;
	}
	node = sysfs_directory(catalog, path, 0);
	if (node == NULL) {
		return;
	}
	if (node->type != VDIR || node->child != NULL) {
		catalog->error = -API_ERR_EXISTS;
		return;
	}
	node->target = sysfs_relative_target(path, target);
	if (node->target == NULL) {
		catalog->error = -API_ERR_NO_MEMORY;
		return;
	}
	node->type = VLNK;
	node->mode = POSIX_S_IFLNK | 0777;
	node->size = strlen(node->target);
}

void
sysfs_binary(sysfs_catalog_t *catalog, const char *path, u64 identity,
    u64 length, u32 mode, sysfs_binary_t *reader)
{
	sysfs_node_t *node;

	node = sysfs_directory(catalog, path, identity);
	if (node == NULL) {
		return;
	}
	if (node->type != VDIR || node->child != NULL) {
		catalog->error = -API_ERR_EXISTS;
		return;
	}
	node->type = VREG;
	node->mode = POSIX_S_IFREG | mode;
	node->size = length;
	node->binary = reader;
}

static void
sysfs_free_node(sysfs_node_t *node)
{
	sysfs_node_t *child, *next;

	for (child = node->child; child != NULL; child = next) {
		next = child->next;
		sysfs_free_node(child);
	}
	kmem_free(node->target);
	kmem_free(node->path);
	kmem_free(node);
}

static void
sysfs_catalog_put(sysfs_catalog_t *catalog)
{
	if (catalog != NULL && --catalog->refs == 0) {
		sysfs_free_node(catalog->root);
		kmem_free(catalog);
	}
}

/* A rebuild is prepared off to the side. Open vnodes retain the old catalog
 * until close. Allocation failure never publishes a partial namespace. */
static int
sysfs_update(void)
{
	sysfs_catalog_t *catalog, *old;
	u64 topology;
	int error;

	topology = sysfs_topology();
	if (sysfs_current != NULL && sysfs_current->topology == topology) {
		return (0);
	}
	catalog = kmem_calloc(1, sizeof(*catalog));
	if (catalog == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	catalog->root = kmem_calloc(1, sizeof(*catalog->root));
	if (catalog->root == NULL) {
		kmem_free(catalog);
		return (-API_ERR_NO_MEMORY);
	}
	catalog->root->path = kmem_alloc(2);
	if (catalog->root->path == NULL) {
		kmem_free(catalog->root);
		kmem_free(catalog);
		return (-API_ERR_NO_MEMORY);
	}
	strcpy(catalog->root->path, "/");
	catalog->root->name = catalog->root->path;
	catalog->root->catalog = catalog;
	catalog->root->type = VDIR;
	catalog->root->mode = POSIX_S_IFDIR | 0555;
	catalog->root->inode = 1;
	catalog->refs = 1;
	catalog->topology = topology;
	sysfs_directory(catalog, "/devices", 0);
	sysfs_directory(catalog, "/devices/virtual", 0);
	sysfs_directory(catalog, "/bus", 0);
	sysfs_directory(catalog, "/class", 0);
	sysfs_directory(catalog, "/block", 0);
	sysfs_directory(catalog, "/dev/char", 0);
	sysfs_directory(catalog, "/dev/block", 0);
	sysfs_directory(catalog, "/firmware", 0);
	sysfs_directory(catalog, "/kernel", 0);
	sysfs_directory(catalog, "/fs", 0);
	sysfs_directory(catalog, "/power", 0);
	sysfs_build_devices(catalog);
	sysfs_build_cpu(catalog);
	sysfs_build_network(catalog);
	sysfs_build_block(catalog);
	sysfs_build_graphics(catalog);
	sysfs_build_firmware(catalog);
	sysfs_build_usb(catalog);
	sysfs_build_memory(catalog);
	error = catalog->error;
	if (error != 0) {
		sysfs_catalog_put(catalog);
		return (error);
	}
	old = sysfs_current;
	sysfs_current = catalog;
	sysfs_catalog_put(old);
	return (0);
}

static sysfs_node_t *
sysfs_current_node(vnode_t *vn)
{
	sysfs_node_t *old, *node;
	sysfs_open_t *open;

	if (sysfs_update() != 0) {
		return (NULL);
	}
	open = vn->data;
	old = open->node;
	node = sysfs_find(sysfs_current, old->path);
	return (node != NULL && node->identity == old->identity ? node : NULL);
}

static int
sysfs_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	sysfs_node_t *node;
	sysfs_open_t *open;
	process_t *proc;
	int result;

	if (count == 0) {
		return (0);
	}
	smp_lock();
	open = vn->data;
	node = sysfs_current_node(vn);
	result = -API_ERR_NODEV;
	proc = process_current();
	if (node != NULL && (node->mode & 0444) == 0400 &&
	    proc != NULL && !proc_has_privilege(proc)) {
		smp_unlock();
		return (-API_ERR_ACCESS);
	}
	if (node != NULL && node->binary != NULL) {
		if (offset >= node->size) {
			result = 0;
		} else {
			if (count > node->size - offset) {
				count = node->size - offset;
			}
			if (count > 0x7fffffffU) {
				count = 0x7fffffffU;
			}
			result = node->binary(node->identity, buf, count, offset);
		}
	} else if (node != NULL && node->show != NULL) {
		if (open->text == NULL) {
			open->text = kmem_alloc(SYSFS_PAGE_SIZE);
		}
		if (open->text == NULL) {
			smp_unlock();
			return (-API_ERR_NO_MEMORY);
		}
		/* As with Linux text attributes, a short read continues the same
		 * show result. A seek/read at offset zero refreshes the value. */
		if (offset == 0 || open->length < 0) {
			open->length = node->show(node->identity, node->attr,
			    open->text, SYSFS_PAGE_SIZE);
		}
		result = open->length;
		if (result >= SYSFS_PAGE_SIZE) {
			result = -API_ERR_TOO_BIG;
		}
		if (result >= 0) {
			if (offset >= (u64)result) {
				result = 0;
			} else {
				if (count > (u64)result - offset) {
					count = (u64)result - offset;
				}
				memcpy(buf, open->text + offset, count);
				result = (int)count;
			}
		}
	}
	smp_unlock();
	return (result);
}

static int
sysfs_write(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	sysfs_node_t *node;
	process_t *proc;
	char *text;
	int result;

	if (count == 0) {
		return (0);
	}
	if (offset != 0 || count >= SYSFS_PAGE_SIZE) {
		return (-API_ERR_BAD_VALUE);
	}
	proc = process_current();
	if (proc != NULL && !proc_has_privilege(proc)) {
		return (-API_ERR_ACCESS);
	}
	text = kmem_alloc(count + 1);
	if (text == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	memcpy(text, buf, count);
	text[count] = '\0';
	smp_lock();
	node = sysfs_current_node(vn);
	result = -API_ERR_NODEV;
	if (node != NULL) {
		result = node->store != NULL ?
		    node->store(node->identity, node->attr, text, count) :
		    -API_ERR_READ_ONLY;
		if (result == 0) {
			result = (int)count;
		}
	}
	smp_unlock();
	kmem_free(text);
	return (result);
}

static int
sysfs_stat(vnode_t *vn, posix_stat_t *st)
{
	sysfs_node_t *node, *child;
	int result;

	smp_lock();
	node = sysfs_current_node(vn);
	result = -API_ERR_NODEV;
	if (node != NULL) {
		memset(st, 0, sizeof(*st));
		st->st_dev = 0x62656572;
		st->st_ino = node->inode;
		st->st_mode = node->mode;
		st->st_size = node->size;
		st->st_blksize = SYSFS_PAGE_SIZE;
		st->st_nlink = node->type == VDIR ? 2 : 1;
		for (child = node->child; child != NULL; child = child->next) {
			st->st_nlink += child->type == VDIR;
		}
		result = 0;
	}
	smp_unlock();
	return (result);
}

static int
sysfs_listdir(vnode_t *vn, u32 start, vfs_dirent_t *entries, u32 maximum,
    u32 *count)
{
	sysfs_node_t *node, *child;
	u32 index;
	int result;

	if (entries == NULL || count == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	*count = 0;
	smp_lock();
	node = sysfs_current_node(vn);
	result = -API_ERR_NODEV;
	if (node != NULL && node->type == VDIR) {
		index = 0;
		for (child = node->child; child != NULL; child = child->next) {
			if (index++ < start) {
				continue;
			}
			if (*count == maximum) {
				break;
			}
			memset(&entries[*count], 0, sizeof(entries[*count]));
			strcpy(entries[*count].name, child->name);
			entries[*count].type = child->type;
			(*count)++;
		}
		result = 0;
	}
	smp_unlock();
	return (result);
}

static int
sysfs_readlink(vnode_t *vn, char *buf, size_t size)
{
	sysfs_node_t *node;
	size_t length;
	int result;

	smp_lock();
	node = sysfs_current_node(vn);
	result = -API_ERR_NODEV;
	if (node != NULL && node->type == VLNK) {
		length = node->size < size ? node->size : size;
		memcpy(buf, node->target, length);
		result = (int)length;
	}
	smp_unlock();
	return (result);
}

static void
sysfs_release(vnode_t *vn)
{
	sysfs_open_t *open;

	open = vn->data;
	smp_lock();
	sysfs_catalog_put(open->node->catalog);
	kmem_free(open->text);
	kmem_free(open);
	smp_unlock();
}

static vnode_t *
sysfs_lookup(const char *path)
{
	sysfs_node_t *node;
	sysfs_open_t *open;
	vnode_t *vn;

	smp_lock();
	vn = NULL;
	if (sysfs_update() == 0) {
		node = sysfs_find(sysfs_current, path);
		if (node != NULL) {
			open = kmem_calloc(1, sizeof(*open));
			if (open == NULL) {
				smp_unlock();
				return (NULL);
			}
			vn = vnode_alloc(node->type, node == sysfs_current->root ?
			    "sys" : node->name);
			if (vn != NULL) {
				node->catalog->refs++;
				open->node = node;
				open->length = -1;
				vn->data = open;
				vn->mode = node->mode;
				vn->size = node->size;
				vn->release_fn = sysfs_release;
				vn->stat_fn = sysfs_stat;
				if (node->type == VDIR) {
					vn->listdir_fn = sysfs_listdir;
				} else if (node->type == VLNK) {
					vn->readlink_fn = sysfs_readlink;
				} else {
					vn->read_fn = sysfs_read;
					if (node->store != NULL) {
						vn->write_fn = sysfs_write;
					}
				}
			} else {
				kmem_free(open);
			}
		}
	}
	smp_unlock();
	return (vn);
}

static int
sysfs_deny_path(const char *path)
{
	(void)path;
	return (-API_ERR_PERM);
}

static int
sysfs_deny_pair(const char *left, const char *right)
{
	(void)right;
	return (sysfs_deny_path(left));
}

static int
sysfs_deny_truncate(const char *path, u64 length)
{
	(void)length;
	return (sysfs_deny_path(path));
}

static int
sysfs_fsinfo(vfs_fsinfo_t *info)
{
	memset(info, 0, sizeof(*info));
	info->type = 0x62656572;
	info->block_size = SYSFS_PAGE_SIZE;
	info->name_max = VFS_NAME_MAX - 1;
	return (0);
}

static const vfs_back_ops_t sysfs_ops = {
	.name = "sysfs",
	.lookup_relative = sysfs_lookup,
	.fsinfo = sysfs_fsinfo,
	.create_file = sysfs_deny_path,
	.mkdir = sysfs_deny_path,
	.rmdir = sysfs_deny_path,
	.unlink = sysfs_deny_path,
	.rename = sysfs_deny_pair,
	.truncate = sysfs_deny_truncate,
	.symlink = sysfs_deny_pair,
	.link = sysfs_deny_pair,
};

static void
sysfs_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "sysfs", 0) == NULL) {
		device_add_child(parent, "sysfs", 0);
	}
}

static int
sysfs_attach(device_t dev)
{
	int result;

	(void)dev;
	result = vfs_back_register_ops(&sysfs_ops);
	if (result != 0) {
		return (result);
	}
	return (vfs_back_mount_flags("/sys", &sysfs_ops,
	    VFS_MNT_NODEV | VFS_MNT_NOEXEC | VFS_MNT_NOSUID));
}

static devclass_t sysfs_devclass = { .name = "sysfs", .maxunit = 1 };
static driver_t sysfs_driver = {
	.name = "sysfs", .identify = sysfs_identify, .attach = sysfs_attach,
};

PSEUDO_DRIVER_MODULE(sysfs, sysfs_driver, sysfs_devclass,
    NEWBUS_PASS_FILESYSTEM, NEWBUS_ORDER_LAST);

