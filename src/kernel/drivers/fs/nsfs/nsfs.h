/* !DEFINES!

$define %type nsfs_volume as a mounted instance of NSFS
$define %type nsfs_tx as a pinned view with optional changes
$define %type nsfs_change as an observed record and its optional replacement
$define %type nsfs_edit as the private metadata pages of one commit
$define %type nsfs_blocks as a growable retirement list
$define %type nsfs_record as a typed variable-length tree value
$define %func nsfs_mount_disk as function with args disk_t *, const u8 *,
	u64, int, nsfs_volume **
$define %func nsfs_unmount_disk as procedure with args nsfs_volume *
$define %func nsfs_format_disk as function with args disk_t *, u64
$define %func nsfs_probe_disk as function with args disk_t *
$define %func nsfs_crc as function with args const void *, size_t
$define %func nsfs_block_read as function with args disk_t *, u64, void *
$define %func nsfs_block_write as function with args disk_t *, u64, const void *
$define %func nsfs_record_check as function with args nsfs_volume *,
	const nsfs_key *, const nsfs_record *
$define %func nsfs_key_cmp as function with args const nsfs_key *,
	const nsfs_key *
$define %func nsfs_tree_find as function with args nsfs_volume *, nsfs_ref,
	const nsfs_key *, nsfs_key *, nsfs_record *, int
$define %func nsfs_tree_change as function with args nsfs_edit *, nsfs_ref *,
	const nsfs_key *, const nsfs_record *
$define %func nsfs_tree_write as function with args nsfs_edit *, nsfs_ref *,
	nsfs_blocks *, u16
$define %func nsfs_tree_discard as procedure with args nsfs_edit *, int
$define %func nsfs_blocks_add as function with args nsfs_blocks *, u64
$define %func nsfs_reserve as function with args nsfs_volume *, int, u64 *
$define %func nsfs_unreserve as procedure with args nsfs_volume *, u64
$define %func nsfs_publish as function with args nsfs_volume *, nsfs_ref,
	nsfs_blocks *, nsfs_blocks *, s64
$define %func nsfs_pin_view as procedure with args nsfs_volume *, nsfs_tx *
$define %func nsfs_unpin_view as procedure with args nsfs_tx *
$define %func nsfs_tx_end as procedure with args nsfs_tx *
$define %func nsfs_tx_commit as function with args nsfs_tx *
$define %func nsfs_get as function with args nsfs_tx *, const nsfs_key *,
	nsfs_record *
$define %func nsfs_put as function with args nsfs_tx *, const nsfs_key *,
	const nsfs_record *, u64
$define %func nsfs_next as function with args nsfs_tx *, nsfs_key *,
	nsfs_record *
$define %func nsfs_directory_path as function with args nsfs_tx *, u64,
	char *, size_t
$define %func nsfs_get_inode as function with args nsfs_tx *, u64, nsfs_inode *
$define %func nsfs_lookup as function with args nsfs_tx *, const char *, u64 *,
	nsfs_inode *
$define %func nsfs_create as function with args nsfs_tx *, const char *, u8,
	const char *, u64 *
$define %func nsfs_remove as function with args nsfs_tx *, const char *, int
$define %func nsfs_move as function with args nsfs_tx *, const char *,
	const char *, int
$define %func nsfs_read as function with args nsfs_tx *, u64, void *, u64, u64
$define %func nsfs_write as function with args nsfs_tx *, u64, const void *,
	u64, u64 *
$define %func nsfs_resize as function with args nsfs_tx *, u64, u64
$define %func nsfs_setattr as function with args nsfs_tx *, u64,
	const vfs_attr_t *
$define %func nsfs_list as function with args nsfs_tx *, u64, u32,
	vfs_dirent_t *, u32, u32 *
$define %func nsfs_inode_hold as function with args nsfs_volume *, u64
$define %func nsfs_inode_drop as procedure with args nsfs_volume *, u64
$define %func nsfs_collect as procedure with args nsfs_volume *

*/

/* !SPACE!

$space %internal nsfs_record_check, nsfs_key_cmp, nsfs_tree_find
$space %internal nsfs_tree_change, nsfs_tree_write, nsfs_tree_discard
$space %internal nsfs_crc, nsfs_block_read, nsfs_block_write
$space %internal nsfs_blocks_add, nsfs_reserve, nsfs_unreserve, nsfs_publish
$space %internal nsfs_pin_view, nsfs_unpin_view, nsfs_tx_end, nsfs_tx_commit
$space %internal nsfs_get, nsfs_put, nsfs_next, nsfs_get_inode, nsfs_lookup
$space %internal nsfs_create, nsfs_remove, nsfs_move, nsfs_read, nsfs_write
$space %internal nsfs_resize, nsfs_setattr, nsfs_list, nsfs_inode_hold
$space %internal nsfs_inode_drop, nsfs_collect
$space %export nsfs_mount_disk, nsfs_unmount_disk, nsfs_format_disk
$space %export nsfs_probe_disk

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

#ifndef KERNEL_DRIVERS_FS_NSFS_NSFS_H
#define KERNEL_DRIVERS_FS_NSFS_NSFS_H

#include <kernel/drivers/disk/disk.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/sync/sync.h>

#include "format.h"

#define NSFS_CACHE_SLOTS	64U
#define NSFS_OPEN_BUCKETS	64U
#define NSFS_EDIT_BUCKETS	128U

struct nsfs_blocks {
	u64	*ids;
	size_t	count;
	size_t	capacity;
};

struct nsfs_record {
	union {
		u8 bytes[NSFS_RECORD_MAX];
		struct nsfs_inode inode;
		struct nsfs_name name;
		struct nsfs_ref extent;
		u64 orphan;
	} value;
	u16 length;
};

struct nsfs_retired {
	struct nsfs_retired *next;
	struct nsfs_blocks blocks;
	u64 generation;
};

struct nsfs_cache_page {
	u64	block;
	u32	crc;
	u8	bytes[NSFS_UNIT];
};

struct nsfs_volume {
	struct nsfs_super checkpoint;
	struct nsfs_cache_page *cache[NSFS_CACHE_SLOTS];
	struct nsfs_open *opens[NSFS_OPEN_BUCKETS];
	struct nsfs_retired *retired;
	struct nsfs_tx *views;
	disk_t	*disk;
	u8	*map, *busy, *stale;
	u64	blocks, first, next_inode, cursor, busy_count, fallback;
	u32	map_pages;
	int	readonly, failed, has_orphans;
	mtx_t	collect_lock;
	mtx_t	commit_lock;
	mtx_t	state_lock;
	mtx_t	cache_lock;
	spin_t	open_lock;
};

struct nsfs_change {
	struct nsfs_key key;
	u8	*original, *replacement;
	u16	original_length, replacement_length;
	int	modified;
	u64	staged;
};

struct nsfs_tx {
	struct nsfs_ref root;
	struct nsfs_volume *volume;
	struct nsfs_tx *next;
	struct nsfs_change **changes;
	u64	generation, mutation;
	size_t	count, capacity;
	int	error;
	int	writable;
};

struct nsfs_edit {
	struct nsfs_volume *volume;
	struct nsfs_dirty *pages;
	struct nsfs_dirty *buckets[NSFS_EDIT_BUCKETS];
	struct nsfs_blocks retired;
};

int	nsfs_mount_disk(disk_t *, const u8 *, u64, int,
	    struct nsfs_volume **);
void	nsfs_unmount_disk(struct nsfs_volume *);
int	nsfs_format_disk(disk_t *, u64);
int	nsfs_probe_disk(disk_t *);
u32	nsfs_crc(const void *, size_t);
int	nsfs_block_read(disk_t *, u64, void *);
int	nsfs_block_write(disk_t *, u64, const void *);
int	nsfs_record_check(struct nsfs_volume *, const struct nsfs_key *,
	    const struct nsfs_record *);
int	nsfs_key_cmp(const struct nsfs_key *, const struct nsfs_key *);
int	nsfs_tree_find(struct nsfs_volume *, struct nsfs_ref,
	    const struct nsfs_key *, struct nsfs_key *,
	    struct nsfs_record *, int);
int	nsfs_tree_change(struct nsfs_edit *, struct nsfs_ref *,
	    const struct nsfs_key *, const struct nsfs_record *);
int	nsfs_tree_write(struct nsfs_edit *, struct nsfs_ref *,
	    struct nsfs_blocks *, u16);
void	nsfs_tree_discard(struct nsfs_edit *, int);
int	nsfs_blocks_add(struct nsfs_blocks *, u64);
int	nsfs_reserve(struct nsfs_volume *, int, u64 *);
void	nsfs_unreserve(struct nsfs_volume *, u64);
int	nsfs_publish(struct nsfs_volume *, struct nsfs_ref,
	    struct nsfs_blocks *, struct nsfs_blocks *, s64);
void	nsfs_pin_view(struct nsfs_volume *, struct nsfs_tx *);
void	nsfs_unpin_view(struct nsfs_tx *);
void	nsfs_tx_end(struct nsfs_tx *);
int	nsfs_tx_commit(struct nsfs_tx *);
int	nsfs_get(struct nsfs_tx *, const struct nsfs_key *,
	    struct nsfs_record *);
int	nsfs_put(struct nsfs_tx *, const struct nsfs_key *,
	    const struct nsfs_record *, u64);
int	nsfs_next(struct nsfs_tx *, struct nsfs_key *, struct nsfs_record *);
int	nsfs_directory_path(struct nsfs_tx *, u64, char *, size_t);
int	nsfs_get_inode(struct nsfs_tx *, u64, struct nsfs_inode *);
int	nsfs_lookup(struct nsfs_tx *, const char *, u64 *, struct nsfs_inode *);
int	nsfs_create(struct nsfs_tx *, const char *, u8, const char *, u64 *);
int	nsfs_remove(struct nsfs_tx *, const char *, int);
int	nsfs_move(struct nsfs_tx *, const char *, const char *, int);
int	nsfs_read(struct nsfs_tx *, u64, void *, u64, u64);
int	nsfs_write(struct nsfs_tx *, u64, const void *, u64, u64 *);
int	nsfs_resize(struct nsfs_tx *, u64, u64);
int	nsfs_setattr(struct nsfs_tx *, u64, const vfs_attr_t *);
int	nsfs_list(struct nsfs_tx *, u64, u32, vfs_dirent_t *, u32, u32 *);
int	nsfs_inode_hold(struct nsfs_volume *, u64);
void	nsfs_inode_drop(struct nsfs_volume *, u64);
void	nsfs_collect(struct nsfs_volume *);

#endif
