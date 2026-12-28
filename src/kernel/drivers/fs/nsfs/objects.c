/* !DEFINES!

$define %type nsfs_open as a counted runtime reference to one inode
$define %func stamp as function with args void
$define %func touch as procedure with args nsfs_inode *, int
$define %func nsfs_directory_path as function with args nsfs_tx *, u64,
	char *, size_t
$define %func nsfs_get_inode as function with args nsfs_tx *, u64, nsfs_inode *
$define %func put_inode as function with args nsfs_tx *, u64, const nsfs_inode *
$define %func entry_find as function with args nsfs_tx *, u64, const char *,
	size_t, nsfs_key *, nsfs_record *
$define %func walk as function with args nsfs_tx *, const char *, u64 *,
	nsfs_inode *, nsfs_key *, nsfs_record *, const char **, size_t *
$define %func nsfs_lookup as function with args nsfs_tx *, const char *, u64 *,
	nsfs_inode *
$define %func put_name as function with args nsfs_tx *, const nsfs_key *, u64,
	u8, const char *, size_t
$define %func nsfs_create as function with args nsfs_tx *, const char *, u8,
	const char *, u64 *
$define %func directory_empty as function with args nsfs_tx *, u64
$define %func remove_inode_link as function with args nsfs_tx *, u64,
	nsfs_inode *
$define %func nsfs_remove as function with args nsfs_tx *, const char *, int
$define %func check_move as function with args nsfs_tx *, u64, u64
$define %func nsfs_move as function with args nsfs_tx *, const char *,
	const char *, int
$define %func read_unit as function with args nsfs_tx *, const nsfs_key *,
	void *, int *
$define %func write_unit as function with args nsfs_tx *, const nsfs_key *,
	const void *
$define %func nsfs_read as function with args nsfs_tx *, u64, uio_t *, u64
$define %func nsfs_write as function with args nsfs_tx *, u64, uio_t *, u64 *
$define %func discard_from as function with args nsfs_tx *, u64, u64,
	nsfs_inode *, u32, int *
$define %func nsfs_resize as function with args nsfs_tx *, u64, u64
$define %func nsfs_setattr as function with args nsfs_tx *, u64,
	const vfs_attr_t *
$define %func nsfs_list as function with args nsfs_tx *, u64, u32,
	vfs_dirent_t *, u32, u32 *
$define %func open_link as function with args nsfs_volume *, u64
$define %func nsfs_inode_hold as function with args nsfs_volume *, u64
$define %func nsfs_inode_drop as procedure with args nsfs_volume *, u64
$define %func can_collect as function with args nsfs_volume *, u64, u64
$define %func collect_one as function with args nsfs_tx *, const nsfs_key *
$define %func nsfs_collect as procedure with args nsfs_volume *

*/

/* !SPACE!

$space %internal stamp, touch, put_inode, entry_find, walk, put_name
$space %internal directory_empty, remove_inode_link, check_move
$space %internal read_unit, write_unit, discard_from, open_link
$space %internal can_collect, collect_one
$space %export nsfs_directory_path, nsfs_get_inode, nsfs_lookup, nsfs_create
$space %export nsfs_remove, nsfs_move
$space %export nsfs_read, nsfs_write, nsfs_resize, nsfs_setattr, nsfs_list
$space %export nsfs_inode_hold, nsfs_inode_drop, nsfs_collect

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
#include <kernel/time.h>
#include <mm/kmem.h>

#include "nsfs.h"

struct nsfs_open {
	struct nsfs_open *next;
	u64 inode, count;
};

static struct nsfs_time
stamp(void)
{
	struct timespec now;
	struct nsfs_time value;

	nanotime(&now);
	value.seconds = now.tv_sec;
	value.nanoseconds = now.tv_nsec;
	value.reserved = 0;
	return (value);
}

static void
touch(struct nsfs_inode *inode, int modify)
{
	inode->revision++;
	inode->changed = stamp();
	if (modify) {
		inode->modified = inode->changed;
	}
}

int
nsfs_get_inode(struct nsfs_tx *tx, u64 id, struct nsfs_inode *inode)
{
	struct nsfs_record record;
	struct nsfs_key key;
	int error;

	key = (struct nsfs_key){ id, NSFS_INODE, 0 };
	error = nsfs_get(tx, &key, &record);
	if (error == 0) {
		*inode = record.value.inode;
	}
	return (error);
}

static int
put_inode(struct nsfs_tx *tx, u64 id, const struct nsfs_inode *inode)
{
	struct nsfs_record record;
	struct nsfs_key key;

	key = (struct nsfs_key){ id, NSFS_INODE, 0 };
	record.value.inode = *inode;
	record.length = sizeof(*inode);
	return (nsfs_put(tx, &key, &record, 0));
}

static int
entry_find(struct nsfs_tx *tx, u64 directory, const char *name, size_t length,
    struct nsfs_key *key, struct nsfs_record *record)
{
	struct nsfs_key scan;
	u64 hash, first, hole;
	size_t i;
	int error;

	if (length == 0 || length > NSFS_NAME_MAX) {
		return (-API_ERR_TOO_BIG);
	}
	if (name[0] == '.' && (length == 1 ||
	    (length == 2 && name[1] == '.'))) {
		return (-API_ERR_BAD_VALUE);
	}
	hash = 14695981039346656037ULL;
	for (i = 0; i < length; i++) {
		hash = (hash ^ (u8)name[i]) * 1099511628211ULL;
	}
	first = hash & ~0xffffULL;
	hole = first;
	scan = (struct nsfs_key){ directory, NSFS_NAME, first };
	for (;;) {
		error = nsfs_next(tx, &scan, record);
		if (error == -API_ERR_NOT_FOUND || (error == 0 &&
		    (scan.object != directory || scan.kind != NSFS_NAME ||
		    (scan.index & ~0xffffULL) != first))) {
			break;
		}
		if (error != 0) {
			return (error);
		}
		if (record->value.name.length == length &&
		    memcmp(record->value.name.name, name, length) == 0) {
			*key = scan;
			return (0);
		}
		if (scan.index == hole && hole != ~0ULL) {
			hole++;
		}
		if ((scan.index & 0xffff) == 0xffff) {
			if (hole == ~0ULL || (hole & ~0xffffULL) != first) {
				return (-API_ERR_NO_SPACE);
			}
			break;
		}
		scan.index++;
	}
	*key = (struct nsfs_key){ directory, NSFS_NAME, hole };
	return (-API_ERR_NOT_FOUND);
}

/* The VFS expands symlinks and dot components before a mutation. */
static int
walk(struct nsfs_tx *tx, const char *path, u64 *id, struct nsfs_inode *inode,
    struct nsfs_key *entry, struct nsfs_record *value, const char **name,
    size_t *length)
{
	struct nsfs_record record;
	struct nsfs_key key;
	const char *start;
	size_t size;
	int error;

	if (path == NULL || *path != '/') {
		return (-API_ERR_BAD_VALUE);
	}
	*id = NSFS_ROOT;
	error = nsfs_get_inode(tx, *id, inode);
	while (error == 0) {
		while (*path == '/') {
			path++;
		}
		if (*path == '\0') {
			return (entry == NULL ? 0 : -API_ERR_BUSY);
		}
		if (inode->type != NSFS_DIRECTORY) {
			return (-API_ERR_NOT_DIR);
		}
		start = path;
		while (*path != '/' && *path != '\0') {
			path++;
		}
		size = path - start;
		while (*path == '/') {
			path++;
		}
		error = entry_find(tx, *id, start, size, &key, &record);
		if (*path == '\0' && entry != NULL &&
		    (error == 0 || error == -API_ERR_NOT_FOUND)) {
			*entry = key;
			if (error == 0) {
				*value = record;
			} else {
				/* A parent can exist without this leaf. */
				value->length = 0;
			}
			*name = start;
			*length = size;
			return (0);
		}
		if (error == 0) {
			*id = record.value.name.inode;
			error = nsfs_get_inode(tx, *id, inode);
			if (error == -API_ERR_NOT_FOUND || (error == 0 &&
			    (inode->type != record.value.name.type ||
			    inode->links == 0))) {
				error = -API_ERR_IO;
			}
		}
	}
	return (error);
}

int
nsfs_lookup(struct nsfs_tx *tx, const char *path, u64 *id,
    struct nsfs_inode *inode)
{
	return (walk(tx, path, id, inode, NULL, NULL, NULL, NULL));
}

static int
put_name(struct nsfs_tx *tx, const struct nsfs_key *key, u64 id, u8 type,
    const char *name, size_t length)
{
	struct nsfs_record record;

	record.value.name.inode = id;
	record.value.name.type = type;
	record.value.name.reserved = 0;
	record.value.name.length = length;
	memcpy(record.value.name.name, name, length);
	record.length = NSFS_NAME_HEADER + length;
	return (nsfs_put(tx, key, &record, 0));
}

int
nsfs_create(struct nsfs_tx *tx, const char *path, u8 type, const char *target,
    u64 *created)
{
	struct nsfs_record entry;
	struct nsfs_inode parent, inode;
	struct nsfs_key key;
	uio_t uio;
	const char *name;
	size_t length, target_length;
	u64 directory, id, offset;
	int error;

	error = walk(tx, path, &directory, &parent, &key, &entry, &name,
	    &length);
	if (error != 0) {
		return (error);
	}
	if (entry.length != 0) {
		return (-API_ERR_EXISTS);
	}
	target_length = 0;
	if (type == NSFS_SYMLINK) {
		target_length = strlen(target);
		if (target_length == 0 || target_length >= VFS_PATH_MAX) {
			return (-API_ERR_TOO_BIG);
		}
	}
	mtx_lock(&tx->volume->state_lock);
	id = tx->volume->next_inode;
	if (id != ~0ULL) {
		tx->volume->next_inode++;
	}
	mtx_unlock(&tx->volume->state_lock);
	if (id == ~0ULL) {
		return (-API_ERR_NO_SPACE);
	}

	memset(&inode, 0, sizeof(inode));
	inode.links = 1;
	inode.revision = 1;
	inode.type = type;
	inode.mode = 0644;
	inode.created = stamp();
	inode.changed = inode.created;
	inode.modified = inode.created;
	inode.accessed = inode.created;
	if (type == NSFS_DIRECTORY) {
		inode.parent = directory;
		inode.links = 2;
		inode.mode = 0755;
		parent.links++;
	} else if (type == NSFS_SYMLINK || type == NSFS_SOCKET) {
		inode.mode = 0777;
	}
	error = put_inode(tx, id, &inode);
	if (error == 0 && target_length != 0) {
		offset = 0;
		uio_kernel(&uio, (void *)target, target_length);
		error = nsfs_write(tx, id, &uio, &offset);
		if (error >= 0) {
			error = 0;
		}
	}
	if (error == 0) {
		touch(&parent, 1);
		error = put_inode(tx, directory, &parent);
	}
	if (error == 0) {
		error = put_name(tx, &key, id, type, name, length);
	}
	if (error == 0 && created != NULL) {
		*created = id;
	}
	return (error);
}

static int
directory_empty(struct nsfs_tx *tx, u64 id)
{
	struct nsfs_record record;
	struct nsfs_key key;
	int error;

	key = (struct nsfs_key){ id, NSFS_NAME, 0 };
	error = nsfs_next(tx, &key, &record);
	if (error == -API_ERR_NOT_FOUND) {
		return (0);
	}
	if (error != 0) {
		return (error);
	}
	return (key.object == id && key.kind == NSFS_NAME ?
	    -API_ERR_NOT_EMPTY : 0);
}

static int
remove_inode_link(struct nsfs_tx *tx, u64 id, struct nsfs_inode *inode)
{
	struct nsfs_record record;
	struct nsfs_key key;
	int error;

	if (inode->links == 0) {
		return (-API_ERR_IO);
	}
	inode->links = inode->type == NSFS_DIRECTORY ? 0 : inode->links - 1;
	touch(inode, 0);
	if (inode->links == 0) {
		key = (struct nsfs_key){ 0, NSFS_ORPHAN, id };
		record.value.orphan = ~0ULL;
		record.length = sizeof(record.value.orphan);
		error = nsfs_put(tx, &key, &record, 0);
		if (error != 0) {
			return (error);
		}
	}
	return (put_inode(tx, id, inode));
}

int
nsfs_remove(struct nsfs_tx *tx, const char *path, int directory)
{
	struct nsfs_record entry;
	struct nsfs_inode parent, inode;
	struct nsfs_key key;
	const char *name;
	size_t length;
	u64 id, child;
	int error;

	error = walk(tx, path, &id, &parent, &key, &entry, &name, &length);
	if (error != 0 || entry.length == 0) {
		return (error != 0 ? error : -API_ERR_NOT_FOUND);
	}
	child = entry.value.name.inode;
	error = nsfs_get_inode(tx, child, &inode);
	if (error != 0) {
		return (error);
	}
	if (directory != (inode.type == NSFS_DIRECTORY)) {
		return (directory ? -API_ERR_NOT_DIR : -API_ERR_IS_DIR);
	}
	if (directory) {
		error = directory_empty(tx, child);
		if (error != 0) {
			return (error);
		}
		parent.links--;
	}
	error = remove_inode_link(tx, child, &inode);
	if (error == 0) {
		entry.length = 0;
		error = nsfs_put(tx, &key, &entry, 0);
	}
	if (error == 0) {
		touch(&parent, 1);
		error = put_inode(tx, id, &parent);
	}
	return (error);
}

static int
check_move(struct nsfs_tx *tx, u64 moved, u64 parent)
{
	struct nsfs_inode inode;
	u32 depth;
	int error;

	for (depth = 0; parent != NSFS_ROOT && depth < VFS_PATH_MAX; depth++) {
		if (parent == moved) {
			return (-API_ERR_BAD_VALUE);
		}
		error = nsfs_get_inode(tx, parent, &inode);
		if (error != 0 || inode.type != NSFS_DIRECTORY ||
		    inode.parent == parent) {
			return (error != 0 ? error : -API_ERR_IO);
		}
		parent = inode.parent;
	}
	return (parent == NSFS_ROOT ? 0 : -API_ERR_TOO_BIG);
}

int
nsfs_move(struct nsfs_tx *tx, const char *from, const char *to, int link)
{
	struct nsfs_record source, target;
	struct nsfs_inode previous, next, inode, replaced;
	struct nsfs_key oldkey, newkey;
	struct nsfs_inode *destination;
	const char *name;
	size_t length;
	u64 olddir, newdir, id, discard;
	int directory, error;

	error = walk(tx, from, &olddir, &previous, &oldkey, &source,
	    &name, &length);
	if (error != 0 || source.length == 0) {
		return (error != 0 ? error : -API_ERR_NOT_FOUND);
	}
	id = source.value.name.inode;
	error = nsfs_get_inode(tx, id, &inode);
	if (error != 0) {
		return (error);
	}
	directory = inode.type == NSFS_DIRECTORY;
	if (link && directory) {
		return (-API_ERR_PERM);
	}
	error = walk(tx, to, &newdir, &next, &newkey, &target, &name, &length);
	if (error != 0) {
		return (error);
	}
	destination = olddir == newdir ? &previous : &next;
	if (target.length != 0) {
		if (link) {
			return (-API_ERR_EXISTS);
		}
		discard = target.value.name.inode;
		if (discard == id) {
			return (0);
		}
		error = nsfs_get_inode(tx, discard, &replaced);
		if (error != 0) {
			return (error);
		}
		if (directory != (replaced.type == NSFS_DIRECTORY)) {
			return (directory ? -API_ERR_NOT_DIR : -API_ERR_IS_DIR);
		}
		if (directory) {
			error = directory_empty(tx, discard);
			if (error != 0) {
				return (error);
			}
			destination->links--;
		}
	}
	if (directory && newdir != olddir) {
		error = check_move(tx, id, newdir);
		if (error != 0) {
			return (error);
		}
		inode.parent = newdir;
		previous.links--;
		destination->links++;
	}
	if (target.length != 0) {
		error = remove_inode_link(tx, discard, &replaced);
		if (error != 0) {
			return (error);
		}
	}
	if (link) {
		inode.links++;
	} else {
		source.length = 0;
		error = nsfs_put(tx, &oldkey, &source, 0);
		if (error != 0) {
			return (error);
		}
	}
	error = put_name(tx, &newkey, id, inode.type, name, length);
	if (error == 0) {
		touch(&inode, 0);
		error = put_inode(tx, id, &inode);
	}
	if (error == 0) {
		touch(destination, 1);
		error = put_inode(tx, newdir, destination);
	}
	if (error == 0 && !link && newdir != olddir) {
		touch(&previous, 1);
		error = put_inode(tx, olddir, &previous);
	}
	return (error);
}

static int
read_unit(struct nsfs_tx *tx, const struct nsfs_key *key, void *page, int *used)
{
	struct nsfs_record record;
	int error;

	error = nsfs_get(tx, key, &record);
	*used = error == 0;
	if (error == -API_ERR_NOT_FOUND) {
		memset(page, 0, NSFS_UNIT);
		return (0);
	}
	if (error != 0) {
		return (error);
	}
	error = nsfs_block_read(tx->volume->disk,
	    record.value.extent.block, page);
	if (error == 0 &&
	    nsfs_crc(page, NSFS_UNIT) != record.value.extent.crc) {
		error = -API_ERR_IO;
	}
	return (error);
}

static int
write_unit(struct nsfs_tx *tx, const struct nsfs_key *key, const void *page)
{
	struct nsfs_record record;
	u64 block;
	int error;

	error = nsfs_reserve(tx->volume, 1, &block);
	if (error != 0) {
		return (error);
	}
	error = nsfs_block_write(tx->volume->disk, block, page);
	if (error == 0) {
		record.length = sizeof(record.value.extent);
		record.value.extent.block = block;
		record.value.extent.crc = nsfs_crc(page, NSFS_UNIT);
		record.value.extent.reserved = 0;
		error = nsfs_put(tx, key, &record, block);
	}
	if (error != 0) {
		nsfs_unreserve(tx->volume, block);
	}
	return (error);
}

int
nsfs_read(struct nsfs_tx *tx, u64 id, uio_t *uio, u64 offset)
{
	struct nsfs_inode inode;
	struct nsfs_key key;
	u8 *page;
	u64 count, read, position, part, amount, initial;
	int error, used;

	count = uio->resid;
	error = nsfs_get_inode(tx, id, &inode);
	if (error != 0) {
		return (error);
	}
	if (inode.type != NSFS_REGULAR && inode.type != NSFS_SYMLINK) {
		return (inode.type == NSFS_DIRECTORY ? -API_ERR_IS_DIR :
		    -API_ERR_NOT_SUPPORTED);
	}
	if (count > 0x7fffffff || offset > NSFS_MAX_SIZE) {
		return (-API_ERR_TOO_BIG);
	}
	if (offset >= inode.size || count == 0) {
		return (0);
	}
	initial = count;
	if (count > inode.size - offset) {
		count = inode.size - offset;
	}
	page = kmem_alloc(NSFS_UNIT);
	if (page == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	for (read = 0; read < count; read += amount) {
		position = offset + read;
		part = position % NSFS_UNIT;
		amount = NSFS_UNIT - part;
		if (amount > count - read) {
			amount = count - read;
		}
		key = (struct nsfs_key){ id, NSFS_DATA,
		    position >> NSFS_SHIFT };
		error = read_unit(tx, &key, page, &used);
		if (error != 0) {
			break;
		}
		error = uio_copy_to(uio, page + part, amount);
		if (error != 0) {
			break;
		}
	}
	kmem_free(page);
	if (error != 0 && (uio->vector == NULL || uio->resid == initial)) {
		return (error);
	}
	return ((int)(initial - uio->resid));
}

int
nsfs_write(struct nsfs_tx *tx, u64 id, uio_t *uio, u64 *offset)
{
	struct nsfs_record original;
	struct nsfs_inode inode;
	struct nsfs_key key;
	u8 *page;
	u64 count, written, position, part, amount;
	int error, used;

	count = uio->resid;
	error = nsfs_get_inode(tx, id, &inode);
	if (error != 0) {
		return (error);
	}
	if (inode.type != NSFS_REGULAR && inode.type != NSFS_SYMLINK) {
		return (inode.type == NSFS_DIRECTORY ? -API_ERR_IS_DIR :
		    -API_ERR_NOT_SUPPORTED);
	}
	if (*offset == ~0ULL) {
		*offset = inode.size;
	}
	if (count > 0x7fffffff || *offset > NSFS_MAX_SIZE ||
	    count > NSFS_MAX_SIZE - *offset) {
		return (-API_ERR_FILE_TOO_BIG);
	}
	if (count == 0) {
		return (0);
	}
	page = kmem_alloc(NSFS_UNIT);
	if (page == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	for (written = 0; written < count; written += amount) {
		position = *offset + written;
		part = position % NSFS_UNIT;
		amount = NSFS_UNIT - part;
		if (amount > count - written) {
			amount = count - written;
		}
		key = (struct nsfs_key){ id, NSFS_DATA,
		    position >> NSFS_SHIFT };
		if (amount == NSFS_UNIT) {
			error = nsfs_get(tx, &key, &original);
			used = error == 0;
			if (error == -API_ERR_NOT_FOUND) {
				error = 0;
			}
		} else {
			error = read_unit(tx, &key, page, &used);
		}
		if (error != 0) {
			break;
		}
		error = uio_copy_from(uio, page + part, amount);
		if (error != 0) {
			break;
		}
		error = write_unit(tx, &key, page);
		if (error != 0) {
			break;
		}
		inode.allocated += !used;
	}
	if (error == 0) {
		if (*offset + written > inode.size) {
			inode.size = *offset + written;
		}
		touch(&inode, 1);
		error = put_inode(tx, id, &inode);
	}
	kmem_free(page);
	return (error != 0 ? error : (int)written);
}

static int
discard_from(struct nsfs_tx *tx, u64 id, u64 index,
    struct nsfs_inode *inode, u32 limit, int *empty)
{
	struct nsfs_record record;
	struct nsfs_key key;
	int error;

	*empty = 0;
	key = (struct nsfs_key){ id, NSFS_DATA, index };
	while (limit-- != 0) {
		error = nsfs_next(tx, &key, &record);
		if (error == -API_ERR_NOT_FOUND || (error == 0 &&
		    (key.object != id || key.kind != NSFS_DATA))) {
			*empty = 1;
			return (0);
		}
		if (error != 0 || inode->allocated == 0) {
			return (error != 0 ? error : -API_ERR_IO);
		}
		record.length = 0;
		error = nsfs_put(tx, &key, &record, 0);
		if (error != 0) {
			return (error);
		}
		inode->allocated--;
		key.index++;
	}
	return (0);
}

int
nsfs_resize(struct nsfs_tx *tx, u64 id, u64 length)
{
	struct nsfs_inode inode;
	struct nsfs_key key;
	u8 *page;
	u64 partial;
	int error, used, empty;

	if (length > NSFS_MAX_SIZE) {
		return (-API_ERR_FILE_TOO_BIG);
	}
	error = nsfs_get_inode(tx, id, &inode);
	if (error != 0) {
		return (error);
	}
	if (inode.type != NSFS_REGULAR) {
		return (inode.type == NSFS_DIRECTORY ? -API_ERR_IS_DIR :
		    -API_ERR_NOT_SUPPORTED);
	}
	if (length < inode.size) {
		partial = length % NSFS_UNIT;
		if (partial != 0) {
			page = kmem_alloc(NSFS_UNIT);
			if (page == NULL) {
				return (-API_ERR_NO_MEMORY);
			}
			key = (struct nsfs_key){ id, NSFS_DATA,
			    length >> NSFS_SHIFT };
			error = read_unit(tx, &key, page, &used);
			if (error == 0 && used) {
				memset(page + partial, 0, NSFS_UNIT - partial);
				error = write_unit(tx, &key, page);
			}
			kmem_free(page);
			if (error != 0) {
				return (error);
			}
		}
		error = discard_from(tx, id,
		    (length + NSFS_UNIT - 1) >> NSFS_SHIFT, &inode, ~0U,
		    &empty);
		if (error != 0 || !empty) {
			return (error != 0 ? error : -API_ERR_TOO_BIG);
		}
	}
	inode.size = length;
	touch(&inode, 1);
	return (put_inode(tx, id, &inode));
}

int
nsfs_setattr(struct nsfs_tx *tx, u64 id, const vfs_attr_t *attr)
{
	struct nsfs_inode inode;
	int error;

	if ((attr->mask & ~VFS_ATTR_ALL) != 0 ||
	    ((attr->mask & VFS_ATTR_ATIME) && attr->atime_nsec >= 1000000000) ||
	    ((attr->mask & VFS_ATTR_MTIME) && attr->mtime_nsec >= 1000000000)) {
		return (-API_ERR_BAD_VALUE);
	}
	error = nsfs_get_inode(tx, id, &inode);
	if (error != 0 || attr->mask == 0) {
		return (error);
	}
	if ((attr->mask & VFS_ATTR_MODE) != 0) {
		inode.mode = attr->mode & 07777U;
	}
	if ((attr->mask & VFS_ATTR_UID) != 0) {
		inode.uid = attr->uid;
	}
	if ((attr->mask & VFS_ATTR_GID) != 0) {
		inode.gid = attr->gid;
	}
	if ((attr->mask & VFS_ATTR_ATIME) != 0) {
		inode.accessed.seconds = attr->atime;
		inode.accessed.nanoseconds = attr->atime_nsec;
	}
	if ((attr->mask & VFS_ATTR_MTIME) != 0) {
		inode.modified.seconds = attr->mtime;
		inode.modified.nanoseconds = attr->mtime_nsec;
	}
	touch(&inode, 0);
	return (put_inode(tx, id, &inode));
}

int
nsfs_list(struct nsfs_tx *tx, u64 id, u32 start, vfs_dirent_t *entries,
    u32 maximum, u32 *count)
{
	static const u8 types[] = { 0, 8, 4, 10, 12 };
	struct nsfs_record record;
	struct nsfs_inode inode;
	struct nsfs_key key;
	u32 seen;
	int error;

	*count = 0;
	error = nsfs_get_inode(tx, id, &inode);
	if (error != 0 || inode.type != NSFS_DIRECTORY) {
		return (error != 0 ? error : -API_ERR_NOT_DIR);
	}
	key = (struct nsfs_key){ id, NSFS_NAME, 0 };
	seen = 0;
	while (*count < maximum) {
		error = nsfs_next(tx, &key, &record);
		if (error == -API_ERR_NOT_FOUND || (error == 0 &&
		    (key.object != id || key.kind != NSFS_NAME))) {
			break;
		}
		if (error != 0) {
			return (error);
		}
		if (seen >= start) {
			entries->inode = record.value.name.inode;
			entries->type = types[record.value.name.type];
			memcpy(entries->name, record.value.name.name,
			    record.value.name.length);
			entries->name[record.value.name.length] = '\0';
			entries++;
			(*count)++;
		}
		seen++;
		if (++key.index == 0) {
			break;
		}
	}
	return (0);
}

int
nsfs_directory_path(struct nsfs_tx *tx, u64 id, char *buffer, size_t space)
{
	struct nsfs_record	record;
	struct nsfs_inode	inode;
	struct nsfs_key		key;
	size_t			position, length;
	int			error;

	if (space < 2) {
		return (-API_ERR_TOO_BIG);
	}
	position = space - 1;
	buffer[position] = '\0';
	while (id != NSFS_ROOT) {
		error = nsfs_get_inode(tx, id, &inode);
		if (error != 0) {
			return (error);
		}
		if (inode.type != NSFS_DIRECTORY) {
			return (-API_ERR_NOT_DIR);
		}
		if (inode.links == 0 || inode.parent == 0) {
			return (-API_ERR_NOT_FOUND);
		}
		error = nsfs_get_inode(tx, inode.parent,
		    &(struct nsfs_inode){ 0 });
		if (error != 0) {
			return (error);
		}

		key = (struct nsfs_key){ inode.parent, NSFS_NAME, 0 };
		for (;;) {
			error = nsfs_next(tx, &key, &record);
			if (error != 0) {
				return (error);
			}
			if (key.object != inode.parent ||
			    key.kind != NSFS_NAME) {
				return (-API_ERR_NOT_FOUND);
			}
			if (record.value.name.inode == id) {
				break;
			}
			if (++key.index == 0) {
				return (-API_ERR_NOT_FOUND);
			}
		}
		length = record.value.name.length;
		if (length >= position) {
			return (-API_ERR_TOO_BIG);
		}
		position -= length;
		memcpy(buffer + position, record.value.name.name, length);
		buffer[--position] = '/';
		id = inode.parent;
	}
	if (position == space - 1) {
		buffer[--position] = '/';
	}
	memmove(buffer, buffer + position, space - position);
	return (0);
}

static struct nsfs_open **
open_link(struct nsfs_volume *v, u64 id)
{
	struct nsfs_open **link;

	link = &v->opens[id % NSFS_OPEN_BUCKETS];
	while (*link != NULL && (*link)->inode != id) {
		link = &(*link)->next;
	}
	return (link);
}

int
nsfs_inode_hold(struct nsfs_volume *v, u64 id)
{
	struct nsfs_open **link, *fresh;

	fresh = kmem_calloc(1, sizeof(*fresh));
	spin_lock(&v->open_lock);
	link = open_link(v, id);
	if (*link == NULL && fresh != NULL) {
		fresh->inode = id;
		*link = fresh;
		fresh = NULL;
	}
	if (*link == NULL) {
		spin_unlock(&v->open_lock);
		return (-API_ERR_NO_MEMORY);
	}
	(*link)->count++;
	spin_unlock(&v->open_lock);
	kmem_free(fresh);
	return (0);
}

void
nsfs_inode_drop(struct nsfs_volume *v, u64 id)
{
	struct nsfs_open **link, *dead;

	dead = NULL;
	spin_lock(&v->open_lock);
	link = open_link(v, id);
	if (*link != NULL && --(*link)->count == 0) {
		dead = *link;
		*link = dead->next;
	}
	spin_unlock(&v->open_lock);
	kmem_free(dead);
}

static int
can_collect(struct nsfs_volume *v, u64 id, u64 unlinked)
{
	struct nsfs_tx *view;
	int eligible;

	mtx_lock(&v->state_lock);
	spin_lock(&v->open_lock);
	eligible = *open_link(v, id) == NULL;
	spin_unlock(&v->open_lock);
	for (view = v->views; eligible && view != NULL; view = view->next) {
		eligible = view->generation >= unlinked;
	}
	mtx_unlock(&v->state_lock);
	return (eligible);
}

static int
collect_one(struct nsfs_tx *tx, const struct nsfs_key *orphan)
{
	struct nsfs_inode inode;
	struct nsfs_record remove;
	struct nsfs_key key;
	u64 id;
	int error, empty;

	id = orphan->index;
	error = nsfs_get_inode(tx, id, &inode);
	if (error != 0 || inode.links != 0) {
		return (error != 0 ? error : -API_ERR_IO);
	}
	error = discard_from(tx, id, 0, &inode, 1024, &empty);
	if (error != 0) {
		return (error);
	}
	if (!empty) {
		touch(&inode, 0);
		return (put_inode(tx, id, &inode));
	}
	key = (struct nsfs_key){ id, NSFS_INODE, 0 };
	remove.length = 0;
	error = nsfs_put(tx, &key, &remove, 0);
	if (error == 0) {
		error = nsfs_put(tx, orphan, &remove, 0);
	}
	return (error);
}

void
nsfs_collect(struct nsfs_volume *v)
{
	struct nsfs_record record;
	struct nsfs_tx tx;
	struct nsfs_key key;
	int error, found, collected;

	if (!__atomic_load_n(&v->has_orphans, __ATOMIC_ACQUIRE) ||
	    !mtx_trylock(&v->collect_lock)) {
		return;
	}
	do {
		nsfs_pin_view(v, &tx);
		tx.writable = 1;
		key = (struct nsfs_key){ 0, NSFS_ORPHAN, 0 };
		collected = 0;
		found = 0;
		for (;;) {
			error = nsfs_next(&tx, &key, &record);
			if (error != 0 || key.object != 0 ||
			    key.kind != NSFS_ORPHAN) {
				break;
			}
			found = 1;
			if (can_collect(v, key.index, record.value.orphan)) {
				error = collect_one(&tx, &key);
				if (error == 0) {
					error = nsfs_tx_commit(&tx);
				}
				collected = error == 0;
				break;
			}
			key.index++;
		}
		if (!found && (error == 0 || error == -API_ERR_NOT_FOUND)) {
			mtx_lock(&v->state_lock);
			if (v->checkpoint.generation == tx.generation) {
				__atomic_store_n(&v->has_orphans, 0,
				    __ATOMIC_RELEASE);
			}
			mtx_unlock(&v->state_lock);
		}
		nsfs_tx_end(&tx);
	} while (collected);
	mtx_unlock(&v->collect_lock);
}
