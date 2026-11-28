/* !DEFINES!

$define %type nsfs_ref as a checksummed reference to an allocation unit
$define %type nsfs_super as one durable filesystem checkpoint
$define %type nsfs_bitmap_page as one indexed allocation map page
$define %type nsfs_key as the ordered address of a filesystem record
$define %type nsfs_node as the header of a packed metadata tree page
$define %type nsfs_branch as a child reference and its inclusive lower bound
$define %type nsfs_leaf as a key and the length of its inline record
$define %type nsfs_inode as the persistent metadata for one filesystem object
$define %type nsfs_name as a directory edge and its exact spelling
$define %type nsfs_time as seconds and nanoseconds since the epoch

*/

/* !SPACE!

$space %internal nsfs_ref, nsfs_super, nsfs_bitmap_page, nsfs_key
$space %internal nsfs_node, nsfs_branch, nsfs_leaf, nsfs_inode, nsfs_name
$space %internal nsfs_time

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

#ifndef KERNEL_DRIVERS_FS_NSFS_FORMAT_H
#define KERNEL_DRIVERS_FS_NSFS_FORMAT_H

#include <mlibc/mlibc.h>

#define NSFS_MAGIC	0x3153464e534f544fULL
#define NSFS_NODE_MAGIC	0x444f4e4eU
#define NSFS_VERSION	1U
#define NSFS_SHIFT	12
#define NSFS_UNIT	(1U << NSFS_SHIFT)
#define NSFS_MAP_BYTES	(NSFS_UNIT - 16)
#define NSFS_MAP_BITS	(NSFS_MAP_BYTES * 8U)
#define NSFS_MIN_UNITS	64U
#define NSFS_TREE_DEPTH	12U
#define NSFS_ROOT	1ULL
#define NSFS_NAME_MAX	255U
#define NSFS_MAX_SIZE	0x7fffffffffffffffULL

#define NSFS_INODE	1ULL
#define NSFS_NAME	2ULL
#define NSFS_DATA	3ULL
#define NSFS_ORPHAN	4ULL

#define NSFS_REGULAR	1U
#define NSFS_DIRECTORY	2U
#define NSFS_SYMLINK	3U
#define NSFS_SOCKET	4U

struct nsfs_ref {
	u64	block;
	u32	crc;
	u32	reserved;
};

struct nsfs_super {
	u64	magic;
	u32	version;
	u32	unit_size;
	u64	features;
	u64	generation;
	u64	blocks;
	u64	used;
	u64	next_inode;
	struct nsfs_ref root;
	u32	map_pages;
	u32	map_digest;
	u32	slot;
	u32	crc;
	u8	uuid[16];
	u64	inodes;
	u8	reserved[NSFS_UNIT - 112];
};

struct nsfs_bitmap_page {
	u64	generation;
	u32	index;
	u32	crc;
	u8	bits[NSFS_MAP_BYTES];
};

struct nsfs_key {
	u64	object;
	u64	kind;
	u64	index;
};

struct nsfs_node {
	u32	magic;
	u16	level;
	u16	count;
	u16	used;
	u16	flags;
	u32	reserved;
};

struct nsfs_branch {
	struct nsfs_key first;
	struct nsfs_ref child;
};

struct nsfs_leaf {
	struct nsfs_key key;
	u16	length;
	u16	reserved;
	u32	padding;
};

struct nsfs_time {
	s64	seconds;
	u32	nanoseconds;
	u32	reserved;
};

struct nsfs_inode {
	u64	size;
	u64	allocated;
	u64	parent;
	u64	revision;
	u64	links;
	struct nsfs_time created;
	struct nsfs_time changed;
	struct nsfs_time modified;
	struct nsfs_time accessed;
	u32	mode;
	u32	uid;
	u32	gid;
	u8	type;
	u8	reserved[3];
};

struct nsfs_name {
	u64	inode;
	u16	length;
	u8	type;
	u8	reserved;
	char	name[NSFS_NAME_MAX];
	u8	padding[5];
};

#define NSFS_RECORD_MAX	sizeof(struct nsfs_name)
#define NSFS_NAME_HEADER	12U

_Static_assert(sizeof(struct nsfs_super) == NSFS_UNIT, "NSFS checkpoint");
_Static_assert(sizeof(struct nsfs_bitmap_page) == NSFS_UNIT, "NSFS map");
_Static_assert(sizeof(struct nsfs_node) == 16, "NSFS page header");
_Static_assert(sizeof(struct nsfs_branch) == 40, "NSFS branch");
_Static_assert(sizeof(struct nsfs_leaf) == 32, "NSFS record header");
_Static_assert(sizeof(struct nsfs_inode) == 120, "NSFS inode");
_Static_assert(__builtin_offsetof(struct nsfs_name, name) == NSFS_NAME_HEADER,
    "NSFS directory record");

#endif
