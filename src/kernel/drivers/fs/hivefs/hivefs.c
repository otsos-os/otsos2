/* !DEFINES!

$define %type struct hivefs_pack_header as fields magic, version, header_size,
	hive_count, table_off, data_off, total_size, reserved, crc32
$define %type hivefs_pack_header_t as struct hivefs_pack_header
$define %type struct hivefs_pack_entry as fields name, offset, size, flags,
	crc32
$define %type hivefs_pack_entry_t as struct hivefs_pack_entry
$define %type struct hivefs_hive_header as fields magic, version, header_size,
	flags, node_count, value_count, node_off, value_off, string_off,
	string_size, data_off, data_size, total_size, crc32
$define %type hivefs_hive_header_t as struct hivefs_hive_header
$define %type struct hivefs_node_entry as fields parent, name_off, flags,
	first_child, child_count, first_value, value_count
$define %type hivefs_node_entry_t as struct hivefs_node_entry
$define %type struct hivefs_value_entry as fields node, name_off, type, flags,
	data_off, size
$define %type hivefs_value_entry_t as struct hivefs_value_entry
$define %type struct hivefs_node as fields name, parent, flags, deleted
$define %type hivefs_node_t as struct hivefs_node
$define %type struct hivefs_value as fields name, data, node, type, flags, size,
	deleted
$define %type hivefs_value_t as struct hivefs_value
$define %type struct hivefs_hive_blob as fields data, size
$define %type hivefs_hive_blob_t as struct hivefs_hive_blob
$define %type struct hivefs_hive as fields name, base, size, flags, raw_header,
	raw_nodes, raw_values, raw_strings, raw_data, nodes, values, node_count,
	node_cap, value_count, value_cap, dirty, generation
$define %type hivefs_hive_t as struct hivefs_hive
$define %type struct hivefs_state as fields pack, header, entries, hives, size,
	hive_count, loaded, pack_owned, syncing, store_path
$define %type hivefs_state_t as struct hivefs_state
$define %type struct hivefs_vnode_data as fields kind, hive, node, value
$define %type hivefs_vnode_data_t as struct hivefs_vnode_data
$define %func hivefs_back_init as function with args void
$define %func hivefs_lookup_node as function with args const char *, vnode_t **
$define %func hivefs_back_lookup as function with args void *, void *,
	const char *, vnode_t **
$define %func hivefs_back_change as function with args void *, void *,
	const struct vfs_change *
$define %func hivefs_back_create_file as function with args const char *
$define %func hivefs_back_mkdir as function with args const char *
$define %func hivefs_back_rmdir as function with args const char *
$define %func hivefs_back_unlink as function with args const char *
$define %func hivefs_back_truncate as function with args const char *, u64
$define %func hivefs_back_write_file as function with args const char *, const
	u8 *, u32
$define %func hivefs_vnode_read as function with args vnode_t *, void *, u64,
	u64
$define %func hivefs_vnode_write as function with args vnode_t *, const void *,
	u64, u64
$define %func hivefs_vnode_stat as function with args vnode_t *, posix_stat_t *
$define %func hivefs_vnode_readdir as function with args vnode_t *, u32, char *,
	int *
$define %func hivefs_vnode_listdir as function with args vnode_t *, u32,
	vfs_dirent_t *, u32, u32 *
$define %func hivefs_commit as function with args u32
$define %func hivefs_pack_load as function with args u32, const void *, u32, int
$define %func hivefs_mem_eq as function with args const void *, const void *,
	u32
$define %func hivefs_range_ok as function with args u32, u32, u32
$define %func hivefs_mul_size_ok as function with args u32, u32, u32 *
$define %func hivefs_crc32 as function with args const u8 *, u32
$define %func hivefs_string_ok as function with args hivefs_hive_t *, u32
$define %func hivefs_fixed_name_ok as function with args const char *
$define %func hivefs_string_at as function with args hivefs_hive_t *, u32
$define %func hivefs_name_copy as procedure with args const char *, char *
$define %func hivefs_name_from_part as function with args const char *, u32,
	char *
$define %func hivefs_name_eq as function with args const char *, const char *,
	u32
$define %func hivefs_strip_prefix as function with args const char *
$define %func hivefs_next_component as function with args const char *, const
	char **, u32 *
$define %func hivefs_next_key_component as function with args const char *,
	const char **, u32 *
$define %func hivefs_find_hive as function with args hivefs_state_t *, const
	char *, u32
$define %func hivefs_find_hive_name as function with args hivefs_state_t *,
	const char *
$define %func hivefs_find_child as function with args hivefs_hive_t *, u32,
	const char *, u32
$define %func hivefs_find_value as function with args hivefs_hive_t *, u32,
	const char *, u32
$define %func hivefs_access_get as function with args u32, u32
$define %func hivefs_access_merge_one as procedure with args u32, u32, u32 *
$define %func hivefs_access_merge as procedure with args u32, u32 *, u32 *, u32
	*
$define %func hivefs_access_pack as function with args u32, u32, u32
$define %func hivefs_free_hive as procedure with args hivefs_hive_t *
$define %func hivefs_free_state as procedure with args hivefs_state_t *
$define %func hivefs_reserve_nodes as function with args hivefs_hive_t *, u32
$define %func hivefs_reserve_values as function with args hivefs_hive_t *, u32
$define %func hivefs_import_hive as function with args hivefs_hive_t *
$define %func hivefs_find_node_path as function with args hivefs_hive_t *, const
	char *, int, u32 *
$define %func hivefs_path_append_key as function with args char *, u32, const
	char *, u32
$define %func hivefs_path_split_key as function with args const char *, char *,
	char *
$define %func hivefs_path_split_value as function with args const char *, char
	*, char *, char *
$define %func hivefs_set_value_memory as function with args hivefs_hive_t *,
	u32, u32, const void *, u32
$define %func hivefs_string_store_add as function with args char *, u32 *, u32,
	const char *, u32 *
$define %func hivefs_build_hive_blob as function with args hivefs_hive_t *,
	hivefs_hive_blob_t *
$define %func hivefs_free_hive_blobs as procedure with args hivefs_hive_blob_t
	*, u32
$define %func hivefs_pack_align as function with args u32
$define %func hivefs_build_pack as function with args hivefs_state_t *, u8 **,
	u32 *
$define %func hivefs_validate_hive as function with args const u8 *, u32,
	hivefs_hive_t *
$define %func hivefs_make_vnode as function with args int, u32, u32, u32, const
	char *, u64
$define %func hivefs_vnode_read_locked as function with args vnode_t *, void *,
	u64, u64
$define %func hivefs_vnode_write_locked as function with args vnode_t *, const
	void *, u64, u64
$define %func hivefs_vnode_stat_locked as function with args vnode_t *,
	posix_stat_t *
$define %func hivefs_vnode_listdir_locked as function with args vnode_t *, u32,
	vfs_dirent_t *, u32, u32 *
$define %func hivefs_back_lookup_locked as function with args const char *
$define %func hivefs_create_key_locked as function with args u32, const char *,
	const char *
$define %func hivefs_delete_key_locked as function with args u32, const char *,
	const char *
$define %func hivefs_set_value_locked as function with args u32, const char *,
	const char *, const char *, u32, const void *, u32
$define %func hivefs_delete_value_locked as function with args u32, const char
	*, const char *, const char *
$define %func hivefs_value_info_locked as function with args u32, const char *,
	const char *, const char *, u32 *, u32 *
$define %func hivefs_access_info_locked as function with args u32, const char *,
	const char *, const char *, u32 *
$define %func hivefs_hive_name_locked as function with args u32, u32, char *,
	u32
$define %func hivefs_key_exists_locked as function with args u32, const char *,
	const char *
$define %func hivefs_read_value_locked as function with args u32, const char *,
	const char *, const char *, void *, u32, u32 *
$define %func hivefs_enum_entry_locked as function with args u32, const char *,
	const char *, u32, u32 *, u32 *, u32 *, char *, u32
$define %func hivefs_foreach_key as function with args u32, const char *, const
	char *, int (*)(const char *, void *), void *
$define %func hivefs_back_create_file_locked as function with args const char *
$define %func hivefs_back_truncate_locked as function with args const char *,
	u64
$define %func hivefs_pack_load_into as function with args const void *, u32,
	hivefs_state_t *
$define %func hivefs_seed_missing as function with args hivefs_state_t *,
	hivefs_state_t *
$define %func __atomic_add_fetch as procedure with args void
$define %func hivefs_reset as procedure with args u32
$define %func hivefs_load_pack as function with args u32, const void *, u32
$define %func hivefs_is_loaded as function with args u32
$define %func hivefs_set_store_path as function with args u32, const char *
$define %func hivefs_load_store_locked as function with args u32, const char *
$define %func hivefs_sync_locked as function with args u32
$define %func hivefs_back_ops as function with args void
$define %func hivefs_cmseed_identify as procedure with args driver_t *, device_t
$define %func hivefs_cmseed_probe as function with args device_t
$define %func hivefs_cmseed_attach as function with args device_t
$define %func hivefs_ucmseed_identify as procedure with args driver_t *,
	device_t
$define %func hivefs_ucmseed_probe as function with args device_t
$define %func hivefs_ucmseed_attach as function with args device_t
$define %func hivefs_backend_identify as procedure with args driver_t *,
	device_t
$define %func hivefs_backend_attach as function with args device_t
$define %func hivefs_generation_locked as function with args u32, const char *,
	u64 *
$define %func __atomic_load_n as procedure with args void
$define %func hivefs_set_values_locked as function with args u32, const char *,
	const char *, const struct cm_update *, u32, int
$define %func hivefs_create_key as function with args u32, const char *, const
	char *
$define %func hivefs_delete_key as function with args u32, const char *, const
	char *
$define %func hivefs_set_value as function with args u32, const char *, const
	char *, const char *, u32, const void *, u32
$define %func hivefs_set_values as function with args u32, const char *, const
	char *, const struct cm_update *, u32
$define %func hivefs_create_values as function with args u32, const char *,
	const char *, const struct cm_update *, u32
$define %func hivefs_delete_value as function with args u32, const char *, const
	char *, const char *
$define %func hivefs_value_info as function with args u32, const char *, const
	char *, const char *, u32 *, u32 *
$define %func hivefs_access_info as function with args u32, const char *, const
	char *, const char *, u32 *
$define %func hivefs_hive_name as function with args u32, u32, char *, u32
$define %func hivefs_key_exists as function with args u32, const char *, const
	char *
$define %func hivefs_read_value as function with args u32, const char *, const
	char *, const char *, void *, u32, u32 *
$define %func hivefs_enum_entry as function with args u32, const char *, const
	char *, u32, u32 *, u32 *, u32 *, char *, u32
$define %func hivefs_generation as function with args u32, const char *, u64 *
$define %func hivefs_load_store as function with args u32, const char *
$define %func hivefs_sync as function with args u32

*/

/* !SPACE!

$space %internal hivefs_back_init
$space %internal hivefs_back_lookup, hivefs_back_change
$space %export hivefs_lookup_node
$space %internal hivefs_back_create_file
$space %internal hivefs_back_mkdir
$space %internal hivefs_back_rmdir
$space %internal hivefs_back_unlink
$space %internal hivefs_back_truncate
$space %internal hivefs_back_write_file
$space %internal hivefs_vnode_read
$space %internal hivefs_vnode_write
$space %internal hivefs_vnode_stat
$space %internal hivefs_vnode_readdir
$space %internal hivefs_vnode_listdir
$space %internal hivefs_commit
$space %internal hivefs_pack_load
$space %internal hivefs_mem_eq
$space %internal hivefs_range_ok
$space %internal hivefs_mul_size_ok
$space %internal hivefs_crc32
$space %internal hivefs_string_ok
$space %internal hivefs_fixed_name_ok
$space %internal hivefs_string_at
$space %internal hivefs_name_copy
$space %internal hivefs_name_from_part
$space %internal hivefs_name_eq
$space %internal hivefs_strip_prefix
$space %internal hivefs_next_component
$space %internal hivefs_next_key_component
$space %internal hivefs_find_hive
$space %internal hivefs_find_hive_name
$space %internal hivefs_find_child
$space %internal hivefs_find_value
$space %internal hivefs_access_get
$space %internal hivefs_access_merge_one
$space %internal hivefs_access_merge
$space %internal hivefs_access_pack
$space %internal hivefs_free_hive
$space %internal hivefs_free_state
$space %internal hivefs_reserve_nodes
$space %internal hivefs_reserve_values
$space %internal hivefs_import_hive
$space %internal hivefs_find_node_path
$space %internal hivefs_path_append_key
$space %internal hivefs_path_split_key
$space %internal hivefs_path_split_value
$space %internal hivefs_set_value_memory
$space %internal hivefs_string_store_add
$space %internal hivefs_build_hive_blob
$space %internal hivefs_free_hive_blobs
$space %internal hivefs_pack_align
$space %internal hivefs_build_pack
$space %internal hivefs_validate_hive
$space %internal hivefs_make_vnode
$space %internal hivefs_vnode_read_locked
$space %internal hivefs_vnode_write_locked
$space %internal hivefs_vnode_stat_locked
$space %internal hivefs_vnode_listdir_locked
$space %internal hivefs_back_lookup_locked
$space %internal hivefs_create_key_locked
$space %internal hivefs_delete_key_locked
$space %internal hivefs_set_value_locked
$space %internal hivefs_delete_value_locked
$space %internal hivefs_value_info_locked
$space %internal hivefs_access_info_locked
$space %internal hivefs_hive_name_locked
$space %internal hivefs_key_exists_locked
$space %internal hivefs_read_value_locked
$space %internal hivefs_enum_entry_locked
$space %export hivefs_foreach_key
$space %internal hivefs_back_create_file_locked
$space %internal hivefs_back_truncate_locked
$space %internal hivefs_pack_load_into
$space %internal hivefs_seed_missing
$space %export __atomic_add_fetch
$space %export hivefs_reset
$space %export hivefs_load_pack
$space %export hivefs_is_loaded
$space %export hivefs_set_store_path
$space %internal hivefs_load_store_locked
$space %internal hivefs_sync_locked
$space %export hivefs_back_ops
$space %internal hivefs_cmseed_identify
$space %internal hivefs_cmseed_probe
$space %internal hivefs_cmseed_attach
$space %internal hivefs_ucmseed_identify
$space %internal hivefs_ucmseed_probe
$space %internal hivefs_ucmseed_attach
$space %internal hivefs_backend_identify
$space %internal hivefs_backend_attach
$space %internal hivefs_generation_locked
$space %export __atomic_load_n
$space %internal hivefs_set_values_locked
$space %export hivefs_create_key
$space %export hivefs_delete_key
$space %export hivefs_set_value
$space %export hivefs_set_values
$space %export hivefs_create_values
$space %export hivefs_delete_value
$space %export hivefs_value_info
$space %export hivefs_access_info
$space %export hivefs_hive_name
$space %export hivefs_key_exists
$space %export hivefs_read_value
$space %export hivefs_enum_entry
$space %export hivefs_generation
$space %export hivefs_load_store
$space %export hivefs_sync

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
#include <kernel/cm/cm.h>
#include <kernel/sync/sync.h>
#include <kernel/drivers/fs/hivefs/hivefs.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/multiboot2.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>

#define HIVEFS_FORMAT_VERSION 1
#define HIVEFS_MAX_HIVES 16
#define HIVEFS_NO_INDEX 0xFFFFFFFFU
#define HIVEFS_NAME_SIZE 32
#define HIVEFS_PATH_SIZE 256

#define HIVEFS_KIND_ROOT 1
#define HIVEFS_KIND_HIVE 2
#define HIVEFS_KIND_NODE 3
#define HIVEFS_KIND_VALUE 4

typedef struct hivefs_pack_header {
	u8 magic[8];
	u32 version;
	u32 header_size;
	u32 hive_count;
	u32 table_off;
	u32 data_off;
	u32 total_size;
	u32 reserved;
	u32 crc32;
} __attribute__((packed)) hivefs_pack_header_t;

typedef struct hivefs_pack_entry {
	char name[HIVEFS_NAME_SIZE];
	u32 offset;
	u32 size;
	u32 flags;
	u32 crc32;
} __attribute__((packed)) hivefs_pack_entry_t;

typedef struct hivefs_hive_header {
	u8 magic[8];
	u32 version;
	u32 header_size;
	u32 flags;
	u32 node_count;
	u32 value_count;
	u32 node_off;
	u32 value_off;
	u32 string_off;
	u32 string_size;
	u32 data_off;
	u32 data_size;
	u32 total_size;
	u32 crc32;
} __attribute__((packed)) hivefs_hive_header_t;

typedef struct hivefs_node_entry {
	u32 parent;
	u32 name_off;
	u32 flags;
	u32 first_child;
	u32 child_count;
	u32 first_value;
	u32 value_count;
} __attribute__((packed)) hivefs_node_entry_t;

typedef struct hivefs_value_entry {
	u32 node;
	u32 name_off;
	u32 type;
	u32 flags;
	u32 data_off;
	u32 size;
} __attribute__((packed)) hivefs_value_entry_t;

typedef struct hivefs_node {
	char name[HIVEFS_NAME_SIZE];
	u32 parent;
	u32 flags;
	int deleted;
} hivefs_node_t;

typedef struct hivefs_value {
	char name[HIVEFS_NAME_SIZE];
	u8 *data;
	u32 node;
	u32 type;
	u32 flags;
	u32 size;
	int deleted;
} hivefs_value_t;

typedef struct hivefs_hive_blob {
	u8 *data;
	u32 size;
} hivefs_hive_blob_t;

typedef struct hivefs_hive {
	char name[HIVEFS_NAME_SIZE];
	const u8 *base;
	u32 size;
	u32 flags;
	const hivefs_hive_header_t *raw_header;
	const hivefs_node_entry_t *raw_nodes;
	const hivefs_value_entry_t *raw_values;
	const char *raw_strings;
	const u8 *raw_data;
	hivefs_node_t *nodes;
	hivefs_value_t *values;
	u32 node_count;
	u32 node_cap;
	u32 value_count;
	u32 value_cap;
	int dirty;
	u64 generation;
} hivefs_hive_t;

typedef struct hivefs_state {
	const u8 *pack;
	const hivefs_pack_header_t *header;
	const hivefs_pack_entry_t *entries;
	hivefs_hive_t hives[HIVEFS_MAX_HIVES];
	u32 size;
	u32 hive_count;
	int loaded;
	int pack_owned;
	int syncing;
	char store_path[HIVEFS_PATH_SIZE];
} hivefs_state_t;

typedef struct hivefs_vnode_data {
	int kind;
	u32 hive;
	u32 node;
	u32 value;
} hivefs_vnode_data_t;

static hivefs_state_t g_hivefs[2];
static rw_t g_hivefs_lock;
static int g_hivefs_lock_ready;

#define HIVEFS_SYS (&g_hivefs[0])

static const u8 hivefs_pack_magic[8] = {'O', 'T', 'S', 'H',
					'P', 'K', '1', '\0'};
static const u8 hivefs_hive_magic[8] = {'O', 'T', 'S', 'H',
					'I', 'V', '1', '\0'};

static int
hivefs_back_init(void);
static int
hivefs_back_lookup(void *, void *, const char *, vnode_t **);
static int
hivefs_back_change(void *, void *, const struct vfs_change *);
static int
hivefs_back_create_file(const char *path);
static int
hivefs_back_mkdir(const char *path);
static int
hivefs_back_rmdir(const char *path);
static int
hivefs_back_unlink(const char *path);
static int
hivefs_back_truncate(const char *path, u64 length);
static int
hivefs_back_write_file(const char *path, const u8 *data, u32 size);
static int
hivefs_vnode_read(vnode_t *vn, void *buf, u64 count, u64 offset);
static int
hivefs_vnode_write(vnode_t *vn, const void *buf, u64 count, u64 offset);
static int
hivefs_vnode_stat(vnode_t *vn, posix_stat_t *st);
static int
hivefs_vnode_readdir(vnode_t *vn, u32 index, char *name, int *type);
static int
hivefs_vnode_listdir(vnode_t *vn, u32 start, vfs_dirent_t *entries,
		     u32 max_entries, u32 *count);
static int
hivefs_commit(u32 which);
static int
hivefs_pack_load(u32 which, const void *data, u32 size, int owned);

static const vfs_back_ops_t hivefs_ops = {
    .name = "hivefs",
    .init = hivefs_back_init,
    .lookup = hivefs_back_lookup,
    .change = hivefs_back_change,
};

static int
hivefs_mem_eq(const void *a, const void *b, u32 size)
{
	const u8 *pa, *pb;
	u32 i;

	pa = (const u8 *)a;
	pb = (const u8 *)b;
	for (i = 0; i < size; i++) {
		if (pa[i] != pb[i]) {
			return (0);
		}
	}
	return (1);
}

static int
hivefs_range_ok(u32 off, u32 len, u32 total)
{
	if (off > total) {
		return (0);
	}
	if (len > total - off) {
		return (0);
	}
	return (1);
}

static int
hivefs_mul_size_ok(u32 count, u32 size, u32 *out)
{
	if (!out || size == 0) {
		return (0);
	}
	if (count > 0xFFFFFFFFU / size) {
		return (0);
	}
	*out = count * size;
	return (1);
}

static u32
hivefs_crc32(const u8 *data, u32 size)
{
	u32 crc, i, bit;

	crc = 0xFFFFFFFFU;
	for (i = 0; i < size; i++) {
		crc ^= data[i];
		for (bit = 0; bit < 8; bit++) {
			if ((crc & 1U) != 0) {
				crc = (crc >> 1) ^ 0xEDB88320U;
			} else {
				crc = crc >> 1;
			}
		}
	}
	return (~crc);
}

static int
hivefs_string_ok(hivefs_hive_t *hive, u32 off)
{
	u32 i;

	if (!hive || !hive->raw_header ||
	    off >= hive->raw_header->string_size) {
		return (0);
	}
	for (i = off; i < hive->raw_header->string_size; i++) {
		if (hive->raw_strings[i] == '\0') {
			return (1);
		}
	}
	return (0);
}

static int
hivefs_fixed_name_ok(const char *name)
{
	int i;

	if (!name) {
		return (0);
	}
	for (i = 0; i < HIVEFS_NAME_SIZE; i++) {
		if (name[i] == '\0') {
			return (1);
		}
	}
	return (0);
}

static const char *
hivefs_string_at(hivefs_hive_t *hive, u32 off)
{
	if (!hivefs_string_ok(hive, off)) {
		return ("");
	}
	return (hive->raw_strings + off);
}

static void
hivefs_name_copy(const char *src, char *dst)
{
	int i;

	if (!dst) {
		return;
	}
	if (!src) {
		dst[0] = '\0';
		return;
	}
	for (i = 0; i < HIVEFS_NAME_SIZE - 1 && src[i] != '\0'; i++) {
		dst[i] = src[i];
	}
	dst[i] = '\0';
}

static int
hivefs_name_from_part(const char *part, u32 part_len, char *out)
{
	u32 i;

	if (!part || !out || part_len == 0 || part_len >= HIVEFS_NAME_SIZE) {
		return (-API_ERR_BAD_VALUE);
	}
	for (i = 0; i < part_len; i++) {
		if (part[i] == '/' || part[i] == '\\' || part[i] == '.') {
			return (-API_ERR_BAD_VALUE);
		}
		out[i] = part[i];
	}
	out[part_len] = '\0';
	return (0);
}

static int
hivefs_name_eq(const char *name, const char *part, u32 part_len)
{
	u32 i;

	if (!name || !part) {
		return (0);
	}
	for (i = 0; i < part_len; i++) {
		if (name[i] == '\0' || name[i] != part[i]) {
			return (0);
		}
	}
	return (name[part_len] == '\0');
}

static const char *
hivefs_strip_prefix(const char *path)
{
	const char *p, *start;
	u32 len, i;

	if (!path || path[0] == '\0') {
		return ("");
	}
	if (path[0] != '/') {
		return (path);
	}

	p = path + 1;
	while (*p != '\0') {
		while (*p == '/') {
			p++;
		}
		start = p;
		while (*p != '\0' && *p != '/') {
			p++;
		}
		len = (u32)(p - start);
		for (i = 0; i < HIVEFS_SYS->hive_count; i++) {
			if (hivefs_name_eq(HIVEFS_SYS->hives[i].name, start,
					   len)) {
				return (start);
			}
		}
	}
	return ("");
}

static const char *
hivefs_next_component(const char *path, const char **next, u32 *len)
{
	const char *start;

	if (!path) {
		if (next) {
			*next = "";
		}
		if (len) {
			*len = 0;
		}
		return ("");
	}

	while (*path == '/') {
		path++;
	}
	start = path;
	while (*path != '\0' && *path != '/') {
		path++;
	}
	if (len) {
		*len = (u32)(path - start);
	}
	while (*path == '/') {
		path++;
	}
	if (next) {
		*next = path;
	}
	return (start);
}

static const char *
hivefs_next_key_component(const char *path, const char **next, u32 *len)
{
	const char *start;

	if (!path) {
		if (next) {
			*next = "";
		}
		if (len) {
			*len = 0;
		}
		return ("");
	}

	while (*path == '.' || *path == '/' || *path == '\\') {
		path++;
	}
	start = path;
	while (*path != '\0' && *path != '.' && *path != '/' && *path != '\\') {
		path++;
	}
	if (len) {
		*len = (u32)(path - start);
	}
	while (*path == '.' || *path == '/' || *path == '\\') {
		path++;
	}
	if (next) {
		*next = path;
	}
	return (start);
}

static int
hivefs_find_hive(hivefs_state_t *state, const char *part, u32 part_len)
{
	u32 i;

	for (i = 0; i < state->hive_count; i++) {
		if (hivefs_name_eq(state->hives[i].name, part, part_len)) {
			return ((int)i);
		}
	}
	return (-1);
}

static int
hivefs_find_hive_name(hivefs_state_t *state, const char *name)
{
	u32 len;

	if (!name || name[0] == '\0') {
		return (-1);
	}
	len = (u32)strlen(name);
	return (hivefs_find_hive(state, name, len));
}

static int
hivefs_find_child(hivefs_hive_t *hive, u32 parent, const char *part,
		  u32 part_len)
{
	const char *name;
	u32 i;

	if (!hive || parent >= hive->node_count ||
	    hive->nodes[parent].deleted) {
		return (-1);
	}
	for (i = 0; i < hive->node_count; i++) {
		if (hive->nodes[i].deleted) {
			continue;
		}
		if (hive->nodes[i].parent != parent) {
			continue;
		}
		name = hive->nodes[i].name;
		if (hivefs_name_eq(name, part, part_len)) {
			return ((int)i);
		}
	}
	return (-1);
}

static int
hivefs_find_value(hivefs_hive_t *hive, u32 node, const char *part, u32 part_len)
{
	const char *name;
	u32 i;

	if (!hive || node >= hive->node_count || hive->nodes[node].deleted) {
		return (-1);
	}
	for (i = 0; i < hive->value_count; i++) {
		if (hive->values[i].deleted) {
			continue;
		}
		if (hive->values[i].node != node) {
			continue;
		}
		name = hive->values[i].name;
		if (hivefs_name_eq(name, part, part_len)) {
			return ((int)i);
		}
	}
	return (-1);
}

static u32
hivefs_access_get(u32 flags, u32 shift)
{
	return ((flags >> shift) & HIVEFS_ACCESS_MASK);
}

static void
hivefs_access_merge_one(u32 flags, u32 shift, u32 *level)
{
	u32 got;

	if (!level || *level != HIVEFS_ACCESS_INHERIT) {
		return;
	}
	got = hivefs_access_get(flags, shift);
	if (got != HIVEFS_ACCESS_INHERIT) {
		*level = got;
	}
}

static void
hivefs_access_merge(u32 flags, u32 *read, u32 *add, u32 *edit)
{
	hivefs_access_merge_one(flags, HIVEFS_ACCESS_READ_SHIFT, read);
	hivefs_access_merge_one(flags, HIVEFS_ACCESS_ADD_SHIFT, add);
	hivefs_access_merge_one(flags, HIVEFS_ACCESS_EDIT_SHIFT, edit);
}

static u32
hivefs_access_pack(u32 read, u32 add, u32 edit)
{
	return ((read << HIVEFS_ACCESS_READ_SHIFT) |
		(add << HIVEFS_ACCESS_ADD_SHIFT) |
		(edit << HIVEFS_ACCESS_EDIT_SHIFT));
}

static void
hivefs_free_hive(hivefs_hive_t *hive)
{
	u32 i;

	if (!hive) {
		return;
	}
	if (hive->values) {
		for (i = 0; i < hive->value_count; i++) {
			if (hive->values[i].data) {
				kmem_free(hive->values[i].data);
			}
		}
		kmem_free(hive->values);
	}
	if (hive->nodes) {
		kmem_free(hive->nodes);
	}
	hive->nodes = NULL;
	hive->values = NULL;
	hive->node_count = 0;
	hive->node_cap = 0;
	hive->value_count = 0;
	hive->value_cap = 0;
}

static void
hivefs_free_state(hivefs_state_t *state)
{
	u32 i;

	if (!state) {
		return;
	}
	for (i = 0; i < state->hive_count && i < HIVEFS_MAX_HIVES; i++) {
		hivefs_free_hive(&state->hives[i]);
	}
	if (state->pack_owned && state->pack) {
		kmem_free((void *)state->pack);
	}
	memset(state, 0, sizeof(hivefs_state_t));
}

static int
hivefs_reserve_nodes(hivefs_hive_t *hive, u32 needed)
{
	hivefs_node_t *nodes;
	u32 old_cap, new_cap;

	if (!hive) {
		return (-API_ERR_BAD_VALUE);
	}
	if (needed <= hive->node_cap) {
		return (0);
	}
	old_cap = hive->node_cap;
	new_cap = old_cap ? old_cap * 2 : 8;
	while (new_cap < needed) {
		if (new_cap > 0x80000000U) {
			return (-API_ERR_TOO_BIG);
		}
		new_cap *= 2;
	}
	nodes = (hivefs_node_t *)kmem_realloc(hive->nodes,
					      sizeof(hivefs_node_t) * new_cap);
	if (!nodes) {
		return (-API_ERR_NO_MEMORY);
	}
	memset(nodes + old_cap, 0, sizeof(hivefs_node_t) * (new_cap - old_cap));
	hive->nodes = nodes;
	hive->node_cap = new_cap;
	return (0);
}

static int
hivefs_reserve_values(hivefs_hive_t *hive, u32 needed)
{
	hivefs_value_t *values;
	u32 old_cap, new_cap;

	if (!hive) {
		return (-API_ERR_BAD_VALUE);
	}
	if (needed <= hive->value_cap) {
		return (0);
	}
	old_cap = hive->value_cap;
	new_cap = old_cap ? old_cap * 2 : 8;
	while (new_cap < needed) {
		if (new_cap > 0x80000000U) {
			return (-API_ERR_TOO_BIG);
		}
		new_cap *= 2;
	}
	values = (hivefs_value_t *)kmem_realloc(
	    hive->values, sizeof(hivefs_value_t) * new_cap);
	if (!values) {
		return (-API_ERR_NO_MEMORY);
	}
	memset(values + old_cap, 0,
	       sizeof(hivefs_value_t) * (new_cap - old_cap));
	hive->values = values;
	hive->value_cap = new_cap;
	return (0);
}

static int
hivefs_import_hive(hivefs_hive_t *hive)
{
	const hivefs_node_entry_t *node;
	const hivefs_value_entry_t *value;
	u8 *buf;
	u32 i;
	int ret;

	if (!hive || !hive->raw_header) {
		return (-API_ERR_BAD_VALUE);
	}

	ret = hivefs_reserve_nodes(hive, hive->raw_header->node_count + 8);
	if (ret != 0) {
		return (ret);
	}
	ret = hivefs_reserve_values(hive, hive->raw_header->value_count + 8);
	if (ret != 0) {
		return (ret);
	}

	hive->node_count = hive->raw_header->node_count;
	for (i = 0; i < hive->raw_header->node_count; i++) {
		node = &hive->raw_nodes[i];
		hivefs_name_copy(hivefs_string_at(hive, node->name_off),
				 hive->nodes[i].name);
		hive->nodes[i].parent = node->parent;
		hive->nodes[i].flags = node->flags;
		hive->nodes[i].deleted = 0;
	}

	hive->value_count = hive->raw_header->value_count;
	for (i = 0; i < hive->raw_header->value_count; i++) {
		value = &hive->raw_values[i];
		hivefs_name_copy(hivefs_string_at(hive, value->name_off),
				 hive->values[i].name);
		hive->values[i].node = value->node;
		hive->values[i].type = value->type;
		hive->values[i].flags = value->flags;
		hive->values[i].size = value->size;
		hive->values[i].deleted = 0;
		hive->values[i].data = NULL;
		if (value->size == 0) {
			continue;
		}
		buf = (u8 *)kmem_alloc(value->size);
		if (!buf) {
			return (-API_ERR_NO_MEMORY);
		}
		memcpy(buf, hive->raw_data + value->data_off, value->size);
		hive->values[i].data = buf;
	}

	return (0);
}

static int
hivefs_find_node_path(hivefs_hive_t *hive, const char *key, int create,
		      u32 *out)
{
	char name[32];
	const char *part, *next;
	u32 part_len, node, idx;
	int found, ret;

	if (!hive || !out || hive->node_count == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!key || key[0] == '\0') {
		*out = 0;
		return (0);
	}

	node = 0;
	next = key;
	while (next[0] != '\0') {
		part = hivefs_next_key_component(next, &next, &part_len);
		if (part_len == 0) {
			return (-API_ERR_BAD_VALUE);
		}
		found = hivefs_find_child(hive, node, part, part_len);
		if (found >= 0) {
			node = (u32)found;
			continue;
		}
		if (!create) {
			return (-API_ERR_NOT_FOUND);
		}
		if (hivefs_find_value(hive, node, part, part_len) >= 0) {
			return (-API_ERR_EXISTS);
		}
		ret = hivefs_name_from_part(part, part_len, name);
		if (ret != 0) {
			return (ret);
		}
		ret = hivefs_reserve_nodes(hive, hive->node_count + 1);
		if (ret != 0) {
			return (ret);
		}
		idx = hive->node_count++;
		hivefs_name_copy(name, hive->nodes[idx].name);
		hive->nodes[idx].parent = node;
		hive->nodes[idx].flags = 0;
		hive->nodes[idx].deleted = 0;
		hive->dirty = 1;
		node = idx;
	}

	*out = node;
	return (0);
}

static int
hivefs_path_append_key(char *key, u32 size, const char *part, u32 part_len)
{
	u32 pos;

	if (!key || !part || part_len == 0 || size == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	pos = (u32)strlen(key);
	if (pos != 0) {
		if (pos + 1 >= size) {
			return (-API_ERR_TOO_BIG);
		}
		key[pos++] = '.';
		key[pos] = '\0';
	}
	if (pos + part_len >= size) {
		return (-API_ERR_TOO_BIG);
	}
	memcpy(key + pos, part, part_len);
	key[pos + part_len] = '\0';
	return (0);
}

static int
hivefs_path_split_key(const char *path, char *hive_name, char *key)
{
	const char *inner, *part, *next;
	u32 part_len;
	int ret;

	if (!hive_name || !key) {
		return (-API_ERR_BAD_VALUE);
	}
	hive_name[0] = '\0';
	key[0] = '\0';
	inner = hivefs_strip_prefix(path);
	part = hivefs_next_component(inner, &next, &part_len);
	if (hivefs_name_from_part(part, part_len, hive_name) != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	while (next[0] != '\0') {
		part = hivefs_next_component(next, &next, &part_len);
		if (part_len == 0) {
			return (-API_ERR_BAD_VALUE);
		}
		ret = hivefs_path_append_key(key, HIVEFS_PATH_SIZE, part,
					     part_len);
		if (ret != 0) {
			return (ret);
		}
	}
	return (0);
}

static int
hivefs_path_split_value(const char *path, char *hive_name, char *key,
			char *value_name)
{
	char last[32];
	const char *inner, *part, *next;
	u32 part_len;
	int ret, have_last;

	if (!hive_name || !key || !value_name) {
		return (-API_ERR_BAD_VALUE);
	}
	hive_name[0] = '\0';
	key[0] = '\0';
	value_name[0] = '\0';
	last[0] = '\0';
	have_last = 0;

	inner = hivefs_strip_prefix(path);
	part = hivefs_next_component(inner, &next, &part_len);
	if (hivefs_name_from_part(part, part_len, hive_name) != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	while (next[0] != '\0') {
		part = hivefs_next_component(next, &next, &part_len);
		if (part_len == 0) {
			return (-API_ERR_BAD_VALUE);
		}
		if (have_last) {
			ret = hivefs_path_append_key(key, HIVEFS_PATH_SIZE,
						     last, (u32)strlen(last));
			if (ret != 0) {
				return (ret);
			}
		}
		ret = hivefs_name_from_part(part, part_len, last);
		if (ret != 0) {
			return (ret);
		}
		have_last = 1;
	}
	if (!have_last) {
		return (-API_ERR_BAD_VALUE);
	}
	hivefs_name_copy(last, value_name);
	return (0);
}

static int
hivefs_set_value_memory(hivefs_hive_t *hive, u32 idx, u32 type,
			const void *data, u32 size)
{
	u8 *buf;

	if (!hive || idx >= hive->value_count || (!data && size != 0) ||
	    type < HIVEFS_TYPE_STRING || type > HIVEFS_TYPE_MULTI_STRING) {
		return (-API_ERR_BAD_VALUE);
	}

	buf = NULL;
	if (size != 0) {
		buf = (u8 *)kmem_alloc(size);
		if (!buf) {
			return (-API_ERR_NO_MEMORY);
		}
		memcpy(buf, data, size);
	}
	if (hive->values[idx].data) {
		kmem_free(hive->values[idx].data);
	}
	hive->values[idx].data = buf;
	hive->values[idx].size = size;
	hive->values[idx].type = type;
	hive->values[idx].deleted = 0;
	hive->dirty = 1;
	return (0);
}

static int
hivefs_string_store_add(char *strings, u32 *pos, u32 max, const char *name,
			u32 *out)
{
	u32 len;

	if (!strings || !pos || !name || !out) {
		return (-API_ERR_BAD_VALUE);
	}
	len = (u32)strlen(name);
	if (*pos > max || len + 1 > max - *pos) {
		return (-API_ERR_TOO_BIG);
	}
	*out = *pos;
	memcpy(strings + *pos, name, len);
	strings[*pos + len] = '\0';
	*pos = *pos + len + 1;
	return (0);
}

static int
hivefs_build_hive_blob(hivefs_hive_t *hive, hivefs_hive_blob_t *blob)
{
	hivefs_hive_header_t *hdr;
	hivefs_node_entry_t *nodes;
	hivefs_value_entry_t *values;
	hivefs_node_t *node;
	hivefs_value_t *value;
	char *strings;
	u8 *data_area;
	u32 *node_map;
	u64 total64;
	u32 node_bytes, value_bytes, node_count, value_count, string_size,
	    string_pos, data_size, data_pos, node_off, value_off, string_off,
	    data_off, total_size, idx, nidx, pidx, i;
	int ret;

	if (!hive || !blob || hive->node_count == 0) {
		return (-API_ERR_BAD_VALUE);
	}

	memset(blob, 0, sizeof(*blob));
	node_map = (u32 *)kmem_alloc(sizeof(u32) * hive->node_count);
	if (!node_map) {
		return (-API_ERR_NO_MEMORY);
	}
	for (i = 0; i < hive->node_count; i++) {
		node_map[i] = HIVEFS_NO_INDEX;
	}

	node_count = 0;
	value_count = 0;
	string_size = 0;
	data_size = 0;
	for (i = 0; i < hive->node_count; i++) {
		node = &hive->nodes[i];
		if (node->deleted) {
			continue;
		}
		if (i != 0 && (node->parent >= hive->node_count ||
			       hive->nodes[node->parent].deleted)) {
			continue;
		}
		node_map[i] = node_count++;
		string_size += (u32)strlen(node->name) + 1;
	}
	if (node_count == 0 || node_map[0] == HIVEFS_NO_INDEX) {
		kmem_free(node_map);
		return (-API_ERR_BAD_VALUE);
	}
	for (i = 0; i < hive->value_count; i++) {
		value = &hive->values[i];
		if (value->deleted || value->node >= hive->node_count ||
		    node_map[value->node] == HIVEFS_NO_INDEX) {
			continue;
		}
		value_count++;
		string_size += (u32)strlen(value->name) + 1;
		if (value->size > 0xFFFFFFFFU - data_size) {
			kmem_free(node_map);
			return (-API_ERR_TOO_BIG);
		}
		data_size += value->size;
	}

	if (!hivefs_mul_size_ok(node_count, (u32)sizeof(hivefs_node_entry_t),
				&node_bytes) ||
	    !hivefs_mul_size_ok(value_count, (u32)sizeof(hivefs_value_entry_t),
				&value_bytes)) {
		kmem_free(node_map);
		return (-API_ERR_TOO_BIG);
	}

	node_off = (u32)sizeof(hivefs_hive_header_t);
	value_off = node_off + node_bytes;
	string_off = value_off + value_bytes;
	data_off = string_off + string_size;
	total64 = (u64)data_off + data_size;
	if (total64 > 0xFFFFFFFFULL) {
		kmem_free(node_map);
		return (-API_ERR_TOO_BIG);
	}
	total_size = (u32)total64;

	blob->data = (u8 *)kmem_calloc(total_size, 1);
	if (!blob->data) {
		kmem_free(node_map);
		return (-API_ERR_NO_MEMORY);
	}
	blob->size = total_size;

	hdr = (hivefs_hive_header_t *)blob->data;
	nodes = (hivefs_node_entry_t *)(blob->data + node_off);
	values = (hivefs_value_entry_t *)(blob->data + value_off);
	strings = (char *)(blob->data + string_off);
	data_area = blob->data + data_off;
	string_pos = 0;
	data_pos = 0;

	for (i = 0; i < hive->node_count; i++) {
		if (node_map[i] == HIVEFS_NO_INDEX) {
			continue;
		}
		node = &hive->nodes[i];
		idx = node_map[i];
		nodes[idx].parent =
		    (i == 0) ? HIVEFS_NO_INDEX : node_map[node->parent];
		nodes[idx].flags = node->flags;
		nodes[idx].first_child = HIVEFS_NO_INDEX;
		nodes[idx].first_value = HIVEFS_NO_INDEX;
		ret = hivefs_string_store_add(strings, &string_pos, string_size,
					      node->name, &nodes[idx].name_off);
		if (ret != 0) {
			kmem_free(node_map);
			kmem_free(blob->data);
			memset(blob, 0, sizeof(*blob));
			return (ret);
		}
	}

	for (i = 1; i < hive->node_count; i++) {
		if (node_map[i] == HIVEFS_NO_INDEX) {
			continue;
		}
		pidx = node_map[hive->nodes[i].parent];
		nidx = node_map[i];
		if (nodes[pidx].child_count == 0) {
			nodes[pidx].first_child = nidx;
		}
		nodes[pidx].child_count++;
	}

	idx = 0;
	for (i = 0; i < hive->value_count; i++) {
		value = &hive->values[i];
		if (value->deleted || value->node >= hive->node_count ||
		    node_map[value->node] == HIVEFS_NO_INDEX) {
			continue;
		}
		nidx = node_map[value->node];
		values[idx].node = nidx;
		values[idx].type = value->type;
		values[idx].flags = value->flags;
		values[idx].data_off = data_pos;
		values[idx].size = value->size;
		ret =
		    hivefs_string_store_add(strings, &string_pos, string_size,
					    value->name, &values[idx].name_off);
		if (ret != 0) {
			kmem_free(node_map);
			kmem_free(blob->data);
			memset(blob, 0, sizeof(*blob));
			return (ret);
		}
		if (value->data && value->size != 0) {
			memcpy(data_area + data_pos, value->data, value->size);
		}
		data_pos += value->size;
		if (nodes[nidx].value_count == 0) {
			nodes[nidx].first_value = idx;
		}
		nodes[nidx].value_count++;
		idx++;
	}

	memcpy(hdr->magic, hivefs_hive_magic, 8);
	hdr->version = HIVEFS_FORMAT_VERSION;
	hdr->header_size = (u32)sizeof(hivefs_hive_header_t);
	hdr->flags = hive->flags;
	hdr->node_count = node_count;
	hdr->value_count = value_count;
	hdr->node_off = node_off;
	hdr->value_off = value_off;
	hdr->string_off = string_off;
	hdr->string_size = string_size;
	hdr->data_off = data_off;
	hdr->data_size = data_size;
	hdr->total_size = total_size;
	hdr->crc32 = hivefs_crc32(blob->data + node_off, total_size - node_off);

	kmem_free(node_map);
	return (0);
}

static void
hivefs_free_hive_blobs(hivefs_hive_blob_t *blobs, u32 count)
{
	u32 i;

	if (!blobs) {
		return;
	}
	for (i = 0; i < count; i++) {
		if (blobs[i].data) {
			kmem_free(blobs[i].data);
		}
	}
}

static u32
hivefs_pack_align(u32 value)
{
	return ((value + 7U) & ~7U);
}

static int
hivefs_build_pack(hivefs_state_t *state, u8 **out, u32 *out_size)
{
	hivefs_hive_blob_t blobs[16];
	hivefs_pack_header_t *hdr;
	hivefs_pack_entry_t *entries;
	u8 *pack;
	u64 total64;
	u32 table_bytes, body_size, total_size, data_off, body_pos, offset, i;
	int ret;

	if (!out || !out_size || !state->loaded || state->hive_count == 0) {
		return (-API_ERR_BAD_VALUE);
	}

	memset(blobs, 0, sizeof(blobs));
	body_size = 0;
	for (i = 0; i < state->hive_count; i++) {
		ret = hivefs_build_hive_blob(&state->hives[i], &blobs[i]);
		if (ret != 0) {
			hivefs_free_hive_blobs(blobs, state->hive_count);
			return (ret);
		}
		body_size = hivefs_pack_align(body_size);
		if (blobs[i].size > 0xFFFFFFFFU - body_size) {
			hivefs_free_hive_blobs(blobs, state->hive_count);
			return (-API_ERR_TOO_BIG);
		}
		body_size += blobs[i].size;
	}

	if (!hivefs_mul_size_ok(state->hive_count,
				(u32)sizeof(hivefs_pack_entry_t),
				&table_bytes)) {
		hivefs_free_hive_blobs(blobs, state->hive_count);
		return (-API_ERR_TOO_BIG);
	}
	data_off = (u32)sizeof(hivefs_pack_header_t) + table_bytes;
	total64 = (u64)data_off + body_size;
	if (total64 > 0xFFFFFFFFULL) {
		hivefs_free_hive_blobs(blobs, state->hive_count);
		return (-API_ERR_TOO_BIG);
	}
	total_size = (u32)total64;

	pack = (u8 *)kmem_calloc(total_size, 1);
	if (!pack) {
		hivefs_free_hive_blobs(blobs, state->hive_count);
		return (-API_ERR_NO_MEMORY);
	}

	hdr = (hivefs_pack_header_t *)pack;
	entries = (hivefs_pack_entry_t *)(pack + sizeof(hivefs_pack_header_t));
	body_pos = 0;
	for (i = 0; i < state->hive_count; i++) {
		body_pos = hivefs_pack_align(body_pos);
		offset = data_off + body_pos;
		hivefs_name_copy(state->hives[i].name, entries[i].name);
		entries[i].offset = offset;
		entries[i].size = blobs[i].size;
		entries[i].flags = state->hives[i].flags;
		entries[i].crc32 = hivefs_crc32(blobs[i].data, blobs[i].size);
		memcpy(pack + offset, blobs[i].data, blobs[i].size);
		body_pos += blobs[i].size;
	}

	memcpy(hdr->magic, hivefs_pack_magic, 8);
	hdr->version = HIVEFS_FORMAT_VERSION;
	hdr->header_size = (u32)sizeof(hivefs_pack_header_t);
	hdr->hive_count = state->hive_count;
	hdr->table_off = (u32)sizeof(hivefs_pack_header_t);
	hdr->data_off = data_off;
	hdr->total_size = total_size;
	hdr->reserved = 0;
	hdr->crc32 =
	    hivefs_crc32(pack + hdr->table_off, total_size - hdr->table_off);

	hivefs_free_hive_blobs(blobs, state->hive_count);
	*out = pack;
	*out_size = total_size;
	return (0);
}

static int
hivefs_validate_hive(const u8 *base, u32 size, hivefs_hive_t *out)
{
	const hivefs_hive_header_t *hdr;
	const hivefs_node_entry_t *nodes;
	const hivefs_value_entry_t *values;
	u32 node_bytes, value_bytes, i;

	if (!base || !out || size < sizeof(hivefs_hive_header_t)) {
		return (-API_ERR_BAD_IMAGE);
	}

	hdr = (const hivefs_hive_header_t *)base;
	if (!hivefs_mem_eq(hdr->magic, hivefs_hive_magic, 8)) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (hdr->version != HIVEFS_FORMAT_VERSION ||
	    hdr->header_size != sizeof(hivefs_hive_header_t) ||
	    hdr->total_size != size || hdr->node_count == 0) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (!hivefs_mul_size_ok(hdr->node_count,
				(u32)sizeof(hivefs_node_entry_t),
				&node_bytes)) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (!hivefs_mul_size_ok(hdr->value_count,
				(u32)sizeof(hivefs_value_entry_t),
				&value_bytes)) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (hdr->node_off != hdr->header_size ||
	    hdr->value_off != hdr->node_off + node_bytes ||
	    hdr->string_off != hdr->value_off + value_bytes ||
	    hdr->data_off != hdr->string_off + hdr->string_size) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (!hivefs_range_ok(hdr->node_off, node_bytes, size) ||
	    !hivefs_range_ok(hdr->value_off, value_bytes, size) ||
	    !hivefs_range_ok(hdr->string_off, hdr->string_size, size) ||
	    !hivefs_range_ok(hdr->data_off, hdr->data_size, size)) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (hdr->data_off + hdr->data_size != hdr->total_size) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (hivefs_crc32(base + hdr->node_off, size - hdr->node_off) !=
	    hdr->crc32) {
		return (-API_ERR_BAD_IMAGE);
	}

	out->base = base;
	out->size = size;
	out->flags = hdr->flags;
	out->raw_header = hdr;
	out->raw_nodes = (const hivefs_node_entry_t *)(base + hdr->node_off);
	out->raw_values = (const hivefs_value_entry_t *)(base + hdr->value_off);
	out->raw_strings = (const char *)(base + hdr->string_off);
	out->raw_data = base + hdr->data_off;

	nodes = out->raw_nodes;
	values = out->raw_values;
	for (i = 0; i < hdr->node_count; i++) {
		if (i == 0 && nodes[i].parent != HIVEFS_NO_INDEX) {
			return (-API_ERR_BAD_IMAGE);
		}
		if (i != 0 && nodes[i].parent >= hdr->node_count) {
			return (-API_ERR_BAD_IMAGE);
		}
		if (!hivefs_string_ok(out, nodes[i].name_off)) {
			return (-API_ERR_BAD_IMAGE);
		}
		if (nodes[i].child_count != 0 &&
		    nodes[i].first_child >= hdr->node_count) {
			return (-API_ERR_BAD_IMAGE);
		}
		if (nodes[i].value_count != 0 &&
		    nodes[i].first_value >= hdr->value_count) {
			return (-API_ERR_BAD_IMAGE);
		}
	}
	for (i = 0; i < hdr->value_count; i++) {
		if (values[i].node >= hdr->node_count ||
		    !hivefs_string_ok(out, values[i].name_off) ||
		    values[i].type < HIVEFS_TYPE_STRING ||
		    values[i].type > HIVEFS_TYPE_MULTI_STRING) {
			return (-API_ERR_BAD_IMAGE);
		}
		if (!hivefs_range_ok(values[i].data_off, values[i].size,
				     hdr->data_size)) {
			return (-API_ERR_BAD_IMAGE);
		}
	}

	return (0);
}

static vnode_t *
hivefs_make_vnode(int kind, u32 hive, u32 node, u32 value, const char *name,
		  u64 size)
{
	hivefs_vnode_data_t *data;
	vnode_t *vn;
	int type;

	type = (kind == HIVEFS_KIND_VALUE) ? VREG : VDIR;
	vn = vnode_alloc(type, name);
	if (!vn) {
		return (NULL);
	}

	data =
	    (hivefs_vnode_data_t *)kmem_calloc(1, sizeof(hivefs_vnode_data_t));
	if (!data) {
		vnode_release(vn);
		return (NULL);
	}
	data->kind = kind;
	data->hive = hive;
	data->node = node;
	data->value = value;

	vn->data = data;
	vn->data_owned = 1;
	vn->size = size;
	vn->mode =
	    (type == VDIR) ? (POSIX_S_IFDIR | 0755) : (POSIX_S_IFREG | 0644);
	vn->read_fn = (type == VREG) ? hivefs_vnode_read : NULL;
	vn->write_fn = (type == VREG) ? hivefs_vnode_write : NULL;
	vn->stat_fn = hivefs_vnode_stat;
	vn->readdir_fn = (type == VDIR) ? hivefs_vnode_readdir : NULL;
	vn->listdir_fn = (type == VDIR) ? hivefs_vnode_listdir : NULL;
	return (vn);
}

static int
hivefs_vnode_read_locked(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	hivefs_vnode_data_t *data;
	hivefs_hive_t *hive;
	hivefs_value_t *value;
	u32 available, to_read;

	if (!vn || !buf || !vn->data) {
		return (-API_ERR_BAD_VALUE);
	}
	data = (hivefs_vnode_data_t *)vn->data;
	if (data->kind != HIVEFS_KIND_VALUE ||
	    data->hive >= HIVEFS_SYS->hive_count) {
		return (-API_ERR_IS_DIR);
	}

	hive = &HIVEFS_SYS->hives[data->hive];
	if (data->value >= hive->value_count) {
		return (-API_ERR_BAD_VALUE);
	}
	value = &hive->values[data->value];
	if (value->deleted) {
		return (-API_ERR_NOT_FOUND);
	}
	if (offset >= value->size) {
		return (0);
	}

	available = value->size - (u32)offset;
	to_read = (count > 0x7FFFFFFFULL) ? 0x7FFFFFFFU : (u32)count;
	if (to_read > available) {
		to_read = available;
	}
	if (to_read != 0) {
		memcpy(buf, value->data + (u32)offset, to_read);
	}
	return ((int)to_read);
}

static int
hivefs_vnode_write_locked(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	hivefs_value_t old_value;
	hivefs_vnode_data_t *data;
	hivefs_hive_t *hive;
	u8 *new_data;
	u32 old_size, new_size, write_off;
	int ret;

	if (!vn || !buf || !vn->data || offset > 0xFFFFFFFFULL ||
	    count > 0x7FFFFFFFULL) {
		return (-API_ERR_BAD_VALUE);
	}
	data = (hivefs_vnode_data_t *)vn->data;
	if (data->kind != HIVEFS_KIND_VALUE ||
	    data->hive >= HIVEFS_SYS->hive_count) {
		return (-API_ERR_IS_DIR);
	}
	hive = &HIVEFS_SYS->hives[data->hive];
	if (data->value >= hive->value_count ||
	    hive->values[data->value].deleted) {
		return (-API_ERR_NOT_FOUND);
	}

	write_off = (u32)offset;
	if ((u32)count > 0xFFFFFFFFU - write_off) {
		return (-API_ERR_FILE_TOO_BIG);
	}
	old_value = hive->values[data->value];
	old_size = old_value.size;
	new_size = write_off + (u32)count;
	if (new_size < old_size) {
		new_size = old_size;
	}

	new_data = NULL;
	if (new_size != 0) {
		new_data = (u8 *)kmem_calloc(new_size, 1);
		if (!new_data) {
			return (-API_ERR_NO_MEMORY);
		}
		if (old_value.data && old_size != 0) {
			memcpy(new_data, old_value.data, old_size);
		}
		memcpy(new_data + write_off, buf, (u32)count);
	}

	hive->values[data->value].data = new_data;
	hive->values[data->value].size = new_size;
	hive->values[data->value].type = HIVEFS_TYPE_BYTES;
	hive->values[data->value].deleted = 0;
	hive->dirty = 1;
	ret = hivefs_commit(0);
	if (ret != 0) {
		if (new_data) {
			kmem_free(new_data);
		}
		hive->values[data->value] = old_value;
		return (ret);
	}

	if (old_value.data) {
		kmem_free(old_value.data);
	}
	vn->size = new_size;
	return ((int)count);
}

static int
hivefs_vnode_stat_locked(vnode_t *vn, posix_stat_t *st)
{
	hivefs_vnode_data_t *data;
	hivefs_hive_t *hive;
	u64 size, ino;

	if (!vn || !st || !vn->data) {
		return (-API_ERR_BAD_VALUE);
	}

	data = (hivefs_vnode_data_t *)vn->data;
	size = vn->size;
	if (data->kind == HIVEFS_KIND_VALUE &&
	    data->hive < HIVEFS_SYS->hive_count) {
		hive = &HIVEFS_SYS->hives[data->hive];
		if (data->value >= hive->value_count ||
		    hive->values[data->value].deleted) {
			return (-API_ERR_NOT_FOUND);
		}
		size = hive->values[data->value].size;
		vn->size = size;
	}
	ino = ((u64)data->kind << 56) | ((u64)data->hive << 40) |
	      ((u64)data->node << 16) | data->value;

	memset(st, 0, sizeof(posix_stat_t));
	st->st_mode = vn->mode;
	st->st_size = (s64)size;
	st->st_blksize = 512;
	st->st_blocks = (s64)((size + 511) / 512);
	st->st_nlink = 1;
	st->st_uid = 0;
	st->st_gid = 0;
	st->st_ino = ino;
	return (0);
}

static int
hivefs_vnode_readdir(vnode_t *vn, u32 index, char *name, int *type)
{
	vfs_dirent_t entry;
	u32 count;
	int ret;

	count = 0;
	ret = hivefs_vnode_listdir(vn, index, &entry, 1, &count);
	if (ret != 0) {
		return (ret);
	}
	if (count == 0) {
		return (0);
	}
	hivefs_name_copy(entry.name, name);
	if (type) {
		*type = entry.type;
	}
	return (1);
}

static int
hivefs_vnode_listdir_locked(vnode_t *vn, u32 start, vfs_dirent_t *entries,
			    u32 max_entries, u32 *count)
{
	hivefs_vnode_data_t *data;
	hivefs_hive_t *hive;
	u32 node, seen, copied, value_start, i;

	if (!vn || !entries || !count || !vn->data) {
		return (-API_ERR_BAD_VALUE);
	}

	*count = 0;
	if (max_entries == 0) {
		return (0);
	}

	data = (hivefs_vnode_data_t *)vn->data;
	if (data->kind == HIVEFS_KIND_ROOT) {
		copied = 0;
		for (i = start;
		     i < HIVEFS_SYS->hive_count && copied < max_entries; i++) {
			memset(&entries[copied], 0, sizeof(entries[copied]));
			hivefs_name_copy(HIVEFS_SYS->hives[i].name,
					 entries[copied].name);
			entries[copied].type = VDIR;
			copied++;
		}
		*count = copied;
		return (0);
	}
	if (data->hive >= HIVEFS_SYS->hive_count ||
	    (data->kind != HIVEFS_KIND_HIVE &&
	     data->kind != HIVEFS_KIND_NODE)) {
		return (-API_ERR_BAD_VALUE);
	}

	hive = &HIVEFS_SYS->hives[data->hive];
	node = data->node;
	if (node >= hive->node_count || hive->nodes[node].deleted) {
		return (-API_ERR_BAD_VALUE);
	}

	seen = 0;
	copied = 0;
	for (i = 0; i < hive->node_count; i++) {
		if (hive->nodes[i].deleted || hive->nodes[i].parent != node) {
			continue;
		}
		if (seen >= start && copied < max_entries) {
			memset(&entries[copied], 0, sizeof(entries[copied]));
			hivefs_name_copy(hive->nodes[i].name,
					 entries[copied].name);
			entries[copied].type = VDIR;
			copied++;
		}
		seen++;
	}

	if (copied >= max_entries) {
		*count = copied;
		return (0);
	}

	value_start = (start > seen) ? start - seen : 0;
	seen = 0;
	for (i = 0; i < hive->value_count; i++) {
		if (hive->values[i].deleted || hive->values[i].node != node) {
			continue;
		}
		if (seen >= value_start && copied < max_entries) {
			memset(&entries[copied], 0, sizeof(entries[copied]));
			hivefs_name_copy(hive->values[i].name,
					 entries[copied].name);
			entries[copied].type = VREG;
			copied++;
		}
		seen++;
	}

	*count = copied;
	return (0);
}

static int
hivefs_back_init(void)
{
	return (0);
}

static vnode_t *
hivefs_back_lookup_locked(const char *path)
{
	hivefs_hive_t *hive;
	hivefs_value_t *value;
	const char *inner, *part, *next, *name;
	u32 part_len, hive_idx, node_idx;
	int idx;

	if (!HIVEFS_SYS->loaded) {
		return (NULL);
	}

	inner = hivefs_strip_prefix(path);
	part = hivefs_next_component(inner, &next, &part_len);
	if (part_len == 0) {
		return (
		    hivefs_make_vnode(HIVEFS_KIND_ROOT, 0, 0, 0, "hivefs", 0));
	}

	idx = hivefs_find_hive(HIVEFS_SYS, part, part_len);
	if (idx < 0) {
		return (NULL);
	}
	hive_idx = (u32)idx;
	hive = &HIVEFS_SYS->hives[hive_idx];
	if (next[0] == '\0') {
		return (hivefs_make_vnode(HIVEFS_KIND_HIVE, hive_idx, 0, 0,
					  hive->name, 0));
	}

	node_idx = 0;
	while (next[0] != '\0') {
		part = hivefs_next_component(next, &next, &part_len);
		if (part_len == 0) {
			break;
		}

		idx = hivefs_find_child(hive, node_idx, part, part_len);
		if (idx >= 0) {
			node_idx = (u32)idx;
			if (next[0] == '\0') {
				name = hive->nodes[node_idx].name;
				return (hivefs_make_vnode(HIVEFS_KIND_NODE,
							  hive_idx, node_idx, 0,
							  name, 0));
			}
			continue;
		}

		idx = hivefs_find_value(hive, node_idx, part, part_len);
		if (idx < 0 || next[0] != '\0') {
			return (NULL);
		}
		value = &hive->values[idx];
		name = value->name;
		return (hivefs_make_vnode(HIVEFS_KIND_VALUE, hive_idx, node_idx,
					  (u32)idx, name, value->size));
	}

	return (hivefs_make_vnode(HIVEFS_KIND_NODE, hive_idx, node_idx, 0,
				  hive->nodes[node_idx].name, 0));
}

static int
hivefs_create_key_locked(u32 which, const char *hive_name, const char *key)
{
	hivefs_state_t *state;
	hivefs_hive_t *hive;
	u32 old_node_count, node_idx;
	int idx, old_dirty, ret;

	state = &g_hivefs[which];
	if (!state->loaded || !key || key[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	idx = hivefs_find_hive_name(state, hive_name);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	hive = &state->hives[idx];
	ret = hivefs_find_node_path(hive, key, 0, &node_idx);
	if (ret == 0) {
		return (-API_ERR_EXISTS);
	}
	if (ret != -API_ERR_NOT_FOUND) {
		return (ret);
	}

	old_dirty = hive->dirty;
	old_node_count = hive->node_count;
	ret = hivefs_find_node_path(hive, key, 1, &node_idx);
	if (ret != 0) {
		hive->node_count = old_node_count;
		hive->dirty = old_dirty;
		return (ret);
	}
	ret = hivefs_commit(which);
	if (ret != 0) {
		hive->node_count = old_node_count;
		hive->dirty = old_dirty;
		return (ret);
	}
	return (0);
}

static int
hivefs_delete_key_locked(u32 which, const char *hive_name, const char *key)
{
	hivefs_state_t *state;
	hivefs_hive_t *hive;
	u32 *values;
	u32 node_idx, i, count;
	int idx, old_dirty, ret;

	state = &g_hivefs[which];
	if (!state->loaded || !key || key[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	idx = hivefs_find_hive_name(state, hive_name);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	hive = &state->hives[idx];
	ret = hivefs_find_node_path(hive, key, 0, &node_idx);
	if (ret != 0) {
		return (ret);
	}
	if (node_idx == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	for (i = 0; i < hive->node_count; i++) {
		if (!hive->nodes[i].deleted &&
		    hive->nodes[i].parent == node_idx) {
			return (-API_ERR_NOT_EMPTY);
		}
	}
	count = 0;
	for (i = 0; i < hive->value_count; i++) {
		if (!hive->values[i].deleted &&
		    hive->values[i].node == node_idx) {
			count++;
		}
	}
	values = count != 0 ? kmem_calloc(count, sizeof(*values)) : NULL;
	if (count != 0 && values == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	count = 0;
	for (i = 0; i < hive->value_count; i++) {
		if (!hive->values[i].deleted &&
		    hive->values[i].node == node_idx) {
			values[count++] = i;
			hive->values[i].deleted = 1;
		}
	}

	old_dirty = hive->dirty;
	hive->nodes[node_idx].deleted = 1;
	hive->dirty = 1;
	ret = hivefs_commit(which);
	if (ret != 0) {
		hive->nodes[node_idx].deleted = 0;
		hive->dirty = old_dirty;
	}
	for (i = 0; i < count; i++) {
		if (ret != 0) {
			hive->values[values[i]].deleted = 0;
		} else {
			kmem_free(hive->values[values[i]].data);
			hive->values[values[i]].data = NULL;
			hive->values[values[i]].size = 0;
		}
	}
	kmem_free(values);
	return (ret);
}

static int
hivefs_set_value_locked(u32 which, const char *hive_name, const char *key,
			const char *value_name, u32 type, const void *data,
			u32 size)
{
	hivefs_value_t old_value;
	char value_tmp[32];
	hivefs_state_t *state;
	hivefs_hive_t *hive;
	u8 *buf;
	u32 old_node_count, old_value_count, node_idx, value_idx, name_len;
	int idx, value_found, old_dirty, ret;

	state = &g_hivefs[which];
	if (!state->loaded || !value_name || value_name[0] == '\0' ||
	    (!data && size != 0) || type < HIVEFS_TYPE_STRING ||
	    type > HIVEFS_TYPE_MULTI_STRING) {
		return (-API_ERR_BAD_VALUE);
	}
	idx = hivefs_find_hive_name(state, hive_name);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	name_len = (u32)strlen(value_name);
	if (hivefs_name_from_part(value_name, name_len, value_tmp) != 0) {
		return (-API_ERR_BAD_VALUE);
	}

	hive = &state->hives[idx];
	old_dirty = hive->dirty;
	old_node_count = hive->node_count;
	old_value_count = hive->value_count;
	ret = hivefs_find_node_path(hive, key, 1, &node_idx);
	if (ret != 0) {
		hive->node_count = old_node_count;
		hive->dirty = old_dirty;
		return (ret);
	}
	if (hivefs_find_child(hive, node_idx, value_name, name_len) >= 0) {
		hive->node_count = old_node_count;
		hive->dirty = old_dirty;
		return (-API_ERR_EXISTS);
	}

	buf = NULL;
	if (size != 0) {
		buf = (u8 *)kmem_alloc(size);
		if (!buf) {
			hive->node_count = old_node_count;
			hive->dirty = old_dirty;
			return (-API_ERR_NO_MEMORY);
		}
		memcpy(buf, data, size);
	}

	value_found = hivefs_find_value(hive, node_idx, value_name, name_len);
	if (value_found >= 0) {
		value_idx = (u32)value_found;
		old_value = hive->values[value_idx];
		hive->values[value_idx].data = buf;
		hive->values[value_idx].type = type;
		hive->values[value_idx].size = size;
		hive->values[value_idx].deleted = 0;
		hive->dirty = 1;
		ret = hivefs_commit(which);
		if (ret != 0) {
			if (buf) {
				kmem_free(buf);
			}
			hive->values[value_idx] = old_value;
			hive->node_count = old_node_count;
			hive->dirty = old_dirty;
			return (ret);
		}
		if (old_value.data) {
			kmem_free(old_value.data);
		}
		return (0);
	}

	ret = hivefs_reserve_values(hive, hive->value_count + 1);
	if (ret != 0) {
		if (buf) {
			kmem_free(buf);
		}
		hive->node_count = old_node_count;
		hive->dirty = old_dirty;
		return (ret);
	}
	value_idx = hive->value_count++;
	memset(&hive->values[value_idx], 0, sizeof(hive->values[value_idx]));
	hivefs_name_copy(value_name, hive->values[value_idx].name);
	hive->values[value_idx].data = buf;
	hive->values[value_idx].node = node_idx;
	hive->values[value_idx].type = type;
	hive->values[value_idx].flags = 0;
	hive->values[value_idx].size = size;
	hive->values[value_idx].deleted = 0;
	hive->dirty = 1;
	ret = hivefs_commit(which);
	if (ret != 0) {
		if (buf) {
			kmem_free(buf);
		}
		hive->node_count = old_node_count;
		hive->value_count = old_value_count;
		hive->dirty = old_dirty;
		return (ret);
	}
	return (0);
}

static int
hivefs_delete_value_locked(u32 which, const char *hive_name, const char *key,
			   const char *value_name)
{
	hivefs_state_t *state;
	hivefs_hive_t *hive;
	u32 node_idx, value_idx, name_len;
	int idx, old_dirty, ret;

	state = &g_hivefs[which];
	if (!state->loaded || !value_name || value_name[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	idx = hivefs_find_hive_name(state, hive_name);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	name_len = (u32)strlen(value_name);
	hive = &state->hives[idx];
	ret = hivefs_find_node_path(hive, key, 0, &node_idx);
	if (ret != 0) {
		return (ret);
	}
	idx = hivefs_find_value(hive, node_idx, value_name, name_len);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}

	value_idx = (u32)idx;
	old_dirty = hive->dirty;
	hive->values[value_idx].deleted = 1;
	hive->dirty = 1;
	ret = hivefs_commit(which);
	if (ret != 0) {
		hive->values[value_idx].deleted = 0;
		hive->dirty = old_dirty;
		return (ret);
	}
	if (hive->values[value_idx].data) {
		kmem_free(hive->values[value_idx].data);
		hive->values[value_idx].data = NULL;
	}
	hive->values[value_idx].size = 0;
	return (0);
}

static int
hivefs_value_info_locked(u32 which, const char *hive_name, const char *key,
			 const char *value_name, u32 *type, u32 *size)
{
	hivefs_state_t *state;
	hivefs_hive_t *hive;
	hivefs_value_t *value;
	u32 node_idx, name_len;
	int idx, ret;

	state = &g_hivefs[which];
	if (!state->loaded || !value_name || value_name[0] == '\0' ||
	    (!type && !size)) {
		return (-API_ERR_BAD_VALUE);
	}
	idx = hivefs_find_hive_name(state, hive_name);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	name_len = (u32)strlen(value_name);
	hive = &state->hives[idx];
	ret = hivefs_find_node_path(hive, key, 0, &node_idx);
	if (ret != 0) {
		return (ret);
	}
	idx = hivefs_find_value(hive, node_idx, value_name, name_len);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}

	value = &hive->values[idx];
	if (value->deleted) {
		return (-API_ERR_NOT_FOUND);
	}
	if (type) {
		*type = value->type;
	}
	if (size) {
		*size = value->size;
	}
	return (0);
}

static int
hivefs_access_info_locked(u32 which, const char *hive_name, const char *key,
			  const char *value_name, u32 *flags)
{
	hivefs_state_t *state;
	hivefs_hive_t *hive;
	hivefs_value_t *value;
	u32 node_idx, name_len, read, add, edit;
	int idx, ret;

	state = &g_hivefs[which];
	if (!state->loaded || !flags) {
		return (-API_ERR_BAD_VALUE);
	}
	idx = hivefs_find_hive_name(state, hive_name);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}

	hive = &state->hives[idx];
	ret = hivefs_find_node_path(hive, key, 0, &node_idx);
	if (ret != 0) {
		return (ret);
	}

	read = HIVEFS_ACCESS_INHERIT;
	add = HIVEFS_ACCESS_INHERIT;
	edit = HIVEFS_ACCESS_INHERIT;

	if (value_name && value_name[0] != '\0') {
		name_len = (u32)strlen(value_name);
		idx = hivefs_find_value(hive, node_idx, value_name, name_len);
		if (idx < 0) {
			return (-API_ERR_NOT_FOUND);
		}
		value = &hive->values[idx];
		if (value->deleted) {
			return (-API_ERR_NOT_FOUND);
		}
		hivefs_access_merge(value->flags, &read, &add, &edit);
	}

	while (1) {
		if (node_idx >= hive->node_count ||
		    hive->nodes[node_idx].deleted) {
			return (-API_ERR_NOT_FOUND);
		}
		hivefs_access_merge(hive->nodes[node_idx].flags, &read, &add,
				    &edit);
		if (node_idx == 0) {
			break;
		}
		node_idx = hive->nodes[node_idx].parent;
	}

	hivefs_access_merge(hive->flags, &read, &add, &edit);
	hivefs_access_merge(HIVEFS_ACCESS_DEFAULT, &read, &add, &edit);
	*flags = hivefs_access_pack(read, add, edit);
	return (0);
}

static int
hivefs_hive_name_locked(u32 which, u32 index, char *out, u32 out_size)
{
	if (!g_hivefs[which].loaded || !out || out_size == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if (out_size < HIVEFS_NAME_SIZE) {
		return (-API_ERR_TOO_BIG);
	}
	if (index >= g_hivefs[which].hive_count) {
		return (0);
	}
	memset(out, 0, out_size);
	hivefs_name_copy(g_hivefs[which].hives[index].name, out);
	return (1);
}

static int
hivefs_key_exists_locked(u32 which, const char *hive_name, const char *key)
{
	hivefs_state_t *state;
	u32 node_idx;
	int idx, ret;

	state = &g_hivefs[which];
	if (!state->loaded) {
		return (-API_ERR_NOT_FOUND);
	}
	idx = hivefs_find_hive_name(state, hive_name);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	ret = hivefs_find_node_path(&state->hives[idx], key, 0, &node_idx);
	if (ret != 0) {
		return (ret);
	}
	return (0);
}

static int
hivefs_read_value_locked(u32 which, const char *hive_name, const char *key,
			 const char *value_name, void *buf, u32 bufsize,
			 u32 *bytes_read)
{
	hivefs_state_t *state;
	hivefs_hive_t *hive;
	hivefs_value_t *value;
	u32 node_idx, name_len;
	int idx, ret;

	if (!bytes_read) {
		return (-API_ERR_BAD_VALUE);
	}
	*bytes_read = 0;
	state = &g_hivefs[which];
	if (!state->loaded || !value_name || value_name[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	idx = hivefs_find_hive_name(state, hive_name);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	name_len = (u32)strlen(value_name);
	hive = &state->hives[idx];
	ret = hivefs_find_node_path(hive, key, 0, &node_idx);
	if (ret != 0) {
		return (ret);
	}
	idx = hivefs_find_value(hive, node_idx, value_name, name_len);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	value = &hive->values[idx];
	if (value->deleted) {
		return (-API_ERR_NOT_FOUND);
	}
	*bytes_read = value->size;
	if (!buf && bufsize == 0) {
		return (0);
	}
	if (value->size > bufsize) {
		return (-API_ERR_TOO_BIG);
	}
	if (value->size != 0) {
		memcpy(buf, value->data, value->size);
	}
	return (0);
}

static int
hivefs_enum_entry_locked(u32 which, const char *hive_name, const char *key,
			 u32 index, u32 *kind, u32 *type, u32 *size, char *name,
			 u32 name_size)
{
	hivefs_state_t *state;
	hivefs_hive_t *hive;
	hivefs_value_t *value;
	u32 node_idx, seen, value_start, i;
	int idx, ret;

	if (!kind || !type || !size || !name || name_size == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	state = &g_hivefs[which];
	if (!state->loaded) {
		return (-API_ERR_NOT_FOUND);
	}
	idx = hivefs_find_hive_name(state, hive_name);
	if (idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	hive = &state->hives[idx];
	ret = hivefs_find_node_path(hive, key, 0, &node_idx);
	if (ret != 0) {
		return (ret);
	}

	seen = 0;
	for (i = 0; i < hive->node_count; i++) {
		if (hive->nodes[i].deleted ||
		    hive->nodes[i].parent != node_idx) {
			continue;
		}
		if (seen == index) {
			memset(name, 0, name_size);
			hivefs_name_copy(hive->nodes[i].name, name);
			*kind = 1;
			*type = 0;
			*size = 0;
			return (1);
		}
		seen++;
	}

	value_start = (index > seen) ? index - seen : 0;
	seen = 0;
	for (i = 0; i < hive->value_count; i++) {
		if (hive->values[i].deleted ||
		    hive->values[i].node != node_idx) {
			continue;
		}
		if (seen == value_start) {
			value = &hive->values[i];
			memset(name, 0, name_size);
			hivefs_name_copy(value->name, name);
			*kind = 2;
			*type = value->type;
			*size = value->size;
			return (1);
		}
		seen++;
	}
	return (0);
}

int
hivefs_foreach_key(u32 which, const char *hive, const char *key,
		   int (*callback)(const char *name, void *ctx), void *ctx)
{
	char name[32];
	u32 index, kind, type, size;
	int result;

	if (callback == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	for (index = 0;; index++) {
		result = hivefs_enum_entry(which, hive, key, index, &kind,
					   &type, &size, name, sizeof(name));
		if (result <= 0) {
			return (result);
		}
		if (kind == 1) {
			result = callback(name, ctx);
			if (result != 0) {
				return (result);
			}
		}
	}
}

static int
hivefs_back_create_file_locked(const char *path)
{
	char key[256];
	char hive_name[32], value_name[32];
	u32 node_idx, value_len;
	int hive_idx, ret;

	ret = hivefs_path_split_value(path, hive_name, key, value_name);
	if (ret != 0) {
		return (ret);
	}
	hive_idx = hivefs_find_hive_name(HIVEFS_SYS, hive_name);
	if (hive_idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	ret = hivefs_find_node_path(&HIVEFS_SYS->hives[hive_idx], key, 0,
				    &node_idx);
	if (ret != 0) {
		return (ret);
	}
	value_len = (u32)strlen(value_name);
	if (hivefs_find_child(&HIVEFS_SYS->hives[hive_idx], node_idx,
			      value_name, value_len) >= 0 ||
	    hivefs_find_value(&HIVEFS_SYS->hives[hive_idx], node_idx,
			      value_name, value_len) >= 0) {
		return (-API_ERR_EXISTS);
	}
	return (hivefs_set_value_locked(0, hive_name, key, value_name,
					HIVEFS_TYPE_BYTES, NULL, 0));
}

static int
hivefs_back_mkdir(const char *path)
{
	char key[256];
	char hive_name[32];
	int ret;

	ret = hivefs_path_split_key(path, hive_name, key);
	if (ret != 0) {
		return (ret);
	}
	return (hivefs_create_key(0, hive_name, key));
}

static int
hivefs_back_rmdir(const char *path)
{
	char key[256];
	char hive_name[32];
	int ret;

	ret = hivefs_path_split_key(path, hive_name, key);
	if (ret != 0) {
		return (ret);
	}
	return (hivefs_delete_key(0, hive_name, key));
}

static int
hivefs_back_unlink(const char *path)
{
	char key[256];
	char hive_name[32], value_name[32];
	int ret;

	ret = hivefs_path_split_value(path, hive_name, key, value_name);
	if (ret != 0) {
		return (ret);
	}
	return (hivefs_delete_value(0, hive_name, key, value_name));
}

static int
hivefs_back_truncate_locked(const char *path, u64 length)
{
	char key[256];
	char hive_name[32], value_name[32];
	hivefs_hive_t *hive;
	hivefs_value_t *value;
	u8 *buf;
	u32 node_idx, value_idx, copy_size;
	int hive_idx, ret;

	if (length > 0xFFFFFFFFULL) {
		return (-API_ERR_FILE_TOO_BIG);
	}
	ret = hivefs_path_split_value(path, hive_name, key, value_name);
	if (ret != 0) {
		return (ret);
	}
	hive_idx = hivefs_find_hive_name(HIVEFS_SYS, hive_name);
	if (hive_idx < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	hive = &HIVEFS_SYS->hives[hive_idx];
	ret = hivefs_find_node_path(hive, key, 0, &node_idx);
	if (ret != 0) {
		return (ret);
	}
	ret = hivefs_find_value(hive, node_idx, value_name,
				(u32)strlen(value_name));
	if (ret < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	value_idx = (u32)ret;
	value = &hive->values[value_idx];

	buf = NULL;
	if (length != 0) {
		buf = (u8 *)kmem_calloc((u32)length, 1);
		if (!buf) {
			return (-API_ERR_NO_MEMORY);
		}
		copy_size =
		    value->size < (u32)length ? value->size : (u32)length;
		if (copy_size != 0 && value->data) {
			memcpy(buf, value->data, copy_size);
		}
	}
	ret = hivefs_set_value_locked(0, hive_name, key, value_name,
				      value->type, buf, (u32)length);
	if (buf) {
		kmem_free(buf);
	}
	return (ret);
}

static int
hivefs_back_write_file(const char *path, const u8 *data, u32 size)
{
	char key[256];
	char hive_name[32], value_name[32];
	int ret;

	ret = hivefs_path_split_value(path, hive_name, key, value_name);
	if (ret != 0) {
		return (ret);
	}
	return (hivefs_set_value(0, hive_name, key, value_name,
				 HIVEFS_TYPE_BYTES, data, size));
}

static int
hivefs_pack_load_into(const void *data, u32 size, hivefs_state_t *state)
{
	const hivefs_pack_header_t *hdr;
	const hivefs_pack_entry_t *entries;
	hivefs_hive_t *hive;
	u32 table_bytes, i, j;
	int ret;

	if (!data || !state || size < sizeof(hivefs_pack_header_t)) {
		return (-API_ERR_BAD_IMAGE);
	}
	memset(state, 0, sizeof(*state));

	hdr = (const hivefs_pack_header_t *)data;
	if (!hivefs_mem_eq(hdr->magic, hivefs_pack_magic, 8)) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (hdr->version != HIVEFS_FORMAT_VERSION ||
	    hdr->header_size != sizeof(hivefs_pack_header_t) ||
	    hdr->hive_count == 0 || hdr->hive_count > HIVEFS_MAX_HIVES ||
	    hdr->total_size > size || hdr->table_off != hdr->header_size) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (!hivefs_mul_size_ok(hdr->hive_count,
				(u32)sizeof(hivefs_pack_entry_t),
				&table_bytes)) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (hdr->data_off != hdr->table_off + table_bytes ||
	    !hivefs_range_ok(hdr->table_off, table_bytes, hdr->total_size)) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (hdr->data_off > hdr->total_size) {
		return (-API_ERR_BAD_IMAGE);
	}
	if (hivefs_crc32((const u8 *)data + hdr->table_off,
			 hdr->total_size - hdr->table_off) != hdr->crc32) {
		return (-API_ERR_BAD_IMAGE);
	}

	entries =
	    (const hivefs_pack_entry_t *)((const u8 *)data + hdr->table_off);
	for (i = 0; i < hdr->hive_count; i++) {
		if (!hivefs_fixed_name_ok(entries[i].name) ||
		    entries[i].offset < hdr->data_off ||
		    !hivefs_range_ok(entries[i].offset, entries[i].size,
				     hdr->total_size)) {
			hivefs_free_state(state);
			return (-API_ERR_BAD_IMAGE);
		}
		if (hivefs_crc32((const u8 *)data + entries[i].offset,
				 entries[i].size) != entries[i].crc32) {
			hivefs_free_state(state);
			return (-API_ERR_BAD_IMAGE);
		}

		state->hive_count = i;
		for (j = 0; j < i; j++) {
			if (strcmp(entries[i].name, entries[j].name) == 0) {
				hivefs_free_state(state);
				return (-API_ERR_BAD_IMAGE);
			}
		}

		hive = &state->hives[i];
		ret = hivefs_validate_hive((const u8 *)data + entries[i].offset,
					   entries[i].size, hive);
		if (ret != 0) {
			hivefs_free_state(state);
			return (ret);
		}
		ret = hivefs_import_hive(hive);
		if (ret != 0) {
			state->hive_count = i + 1;
			hivefs_free_state(state);
			return (ret);
		}
		hivefs_name_copy(entries[i].name, hive->name);
		hive->flags = entries[i].flags;
		state->hive_count = i + 1;
	}

	state->pack = (const u8 *)data;
	state->header = hdr;
	state->entries = entries;
	state->size = hdr->total_size;
	state->hive_count = hdr->hive_count;
	state->loaded = 1;
	return (0);
}

/*
 * Seed whole hives only. Missing records inside an existing hive may be
 * intentional user deletions and must never be recreated during an upgrade.
 * Imported nodes and value data are owned by the destination; raw views stay
 * valid until the merged pack is built while the seed is still alive.
 */
static int
hivefs_seed_missing(hivefs_state_t *state, hivefs_state_t *seed)
{
	hivefs_hive_t *source, *destination;
	u32 i;
	int ret, added;

	added = 0;
	for (i = 0; i < seed->hive_count; i++) {
		source = &seed->hives[i];
		if (hivefs_find_hive_name(state, source->name) >= 0) {
			continue;
		}
		if (state->hive_count == HIVEFS_MAX_HIVES) {
			return (-API_ERR_TOO_BIG);
		}
		destination = &state->hives[state->hive_count++];
		ret = hivefs_validate_hive(source->base, source->size,
					   destination);
		if (ret == 0) {
			ret = hivefs_import_hive(destination);
		}
		if (ret != 0) {
			return (ret);
		}
		hivefs_name_copy(source->name, destination->name);
		destination->flags = source->flags;
		added++;
	}
	return (added);
}

static int
hivefs_pack_load(u32 which, const void *data, u32 size, int owned)
{
	hivefs_state_t next;
	char store_path[256];
	hivefs_state_t *state;
	u8 *merged;
	u32 merged_size;
	int syncing, added, ret;

	state = &g_hivefs[which];
	memset(store_path, 0, sizeof(store_path));
	memcpy(store_path, state->store_path, sizeof(store_path));
	syncing = state->syncing;

	ret = hivefs_pack_load_into(data, size, &next);
	if (ret != 0) {
		if (owned && data) {
			kmem_free((void *)data);
		}
		return (ret);
	}
	next.pack_owned = owned ? 1 : 0;
	if (which == 1 && state->loaded) {
		added = hivefs_seed_missing(&next, state);
		if (added < 0) {
			hivefs_free_state(&next);
			return (added);
		}
		if (added != 0) {
			ret = hivefs_build_pack(&next, &merged, &merged_size);
			hivefs_free_state(&next);
			if (ret != 0) {
				return (ret);
			}
			ret = hivefs_pack_load_into(merged, merged_size, &next);
			if (ret != 0) {
				kmem_free(merged);
				return (ret);
			}
			next.pack_owned = 1;
			ret = vfs_write_file(store_path, merged, merged_size);
			if (ret != 0) {
				hivefs_free_state(&next);
				return (ret);
			}
			drivers_log("[HIVEFS] added %d new user hives\n",
				    added);
		}
	}
	memcpy(next.store_path, store_path, sizeof(next.store_path));
	next.syncing = syncing;

	hivefs_free_state(state);
	*state = next;

	drivers_log("[HIVEFS] loaded cmseed: %u hives, %u bytes\n",
		    state->hive_count, state->size);
	return (0);
}

static int
hivefs_commit(u32 which)
{
	hivefs_state_t verify;
	hivefs_state_t *state;
	const u8 *old_pack;
	u8 *pack;
	u32 size, i;
	int old_owned, ret;

	state = &g_hivefs[which];
	if (!state->loaded) {
		return (-API_ERR_NOT_FOUND);
	}
	if (state->syncing) {
		return (0);
	}
	if (state->store_path[0] == '\0' || !vfs_is_initialized()) {
		return (-API_ERR_IO);
	}

	pack = NULL;
	size = 0;
	ret = hivefs_build_pack(state, &pack, &size);
	if (ret != 0) {
		return (ret);
	}
	ret = hivefs_pack_load_into(pack, size, &verify);
	if (ret != 0) {
		kmem_free(pack);
		return (ret);
	}
	hivefs_free_state(&verify);

	state->syncing = 1;
	ret = vfs_write_file(state->store_path, pack, size);
	state->syncing = 0;
	if (ret != 0) {
		kmem_free(pack);
		return (ret);
	}

	old_pack = state->pack;
	old_owned = state->pack_owned;
	state->pack = pack;
	state->header = (const hivefs_pack_header_t *)pack;
	state->entries =
	    (const hivefs_pack_entry_t *)(pack + sizeof(hivefs_pack_header_t));
	state->size = size;
	state->pack_owned = 1;
	for (i = 0; i < state->hive_count; i++) {
		hivefs_validate_hive(pack + state->entries[i].offset,
				     state->entries[i].size, &state->hives[i]);
		if (state->hives[i].dirty) {
			__atomic_add_fetch(&state->hives[i].generation, 1,
					   __ATOMIC_RELEASE);
		}
		state->hives[i].dirty = 0;
	}
	if (old_owned && old_pack) {
		kmem_free((void *)old_pack);
	}
	return (0);
}

void
hivefs_reset(u32 which)
{
	hivefs_free_state(&g_hivefs[which]);
}

int
hivefs_load_pack(u32 which, const void *data, u32 size)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!g_hivefs_lock_ready) {
		rw_init(&g_hivefs_lock, "hivefs", LO_HIVEFS);
		g_hivefs_lock_ready = 1;
	}
	rw_wlock(&g_hivefs_lock);
	result = hivefs_pack_load(which, data, size, 0);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_is_loaded(u32 which)
{
	return (g_hivefs[which].loaded);
}

int
hivefs_set_store_path(u32 which, const char *path)
{
	hivefs_state_t *state;
	u32 len;

	if (which > 1 || !path || path[0] != '/') {
		return (-API_ERR_BAD_VALUE);
	}
	state = &g_hivefs[which];
	len = (u32)strlen(path);
	if (len == 0 || len >= HIVEFS_PATH_SIZE) {
		return (-API_ERR_TOO_BIG);
	}
	memset(state->store_path, 0, sizeof(state->store_path));
	memcpy(state->store_path, path, len);
	state->store_path[len] = '\0';
	return (0);
}

static int
hivefs_load_store_locked(u32 which, const char *path)
{
	posix_stat_t st;
	hivefs_state_t *state;
	vnode_t *vn;
	u8 *buf;
	u32 size;
	int n, ret;

	state = &g_hivefs[which];
	if (!path) {
		path = state->store_path;
	}
	if (!path || path[0] == '\0' || !vfs_is_initialized()) {
		return (-API_ERR_BAD_VALUE);
	}

	ret = vfs_resolve(path, &vn);
	if (ret != 0) {
		return (ret);
	}
	if (!vn) {
		return (-API_ERR_NOT_FOUND);
	}
	ret = vnode_stat(vn, &st);
	if (ret != 0) {
		vnode_release(vn);
		return (ret);
	}
	if (st.st_size <= 0 || st.st_size > 0xFFFFFFFFLL) {
		vnode_release(vn);
		return (-API_ERR_BAD_IMAGE);
	}

	size = (u32)st.st_size;
	buf = (u8 *)kmem_alloc(size);
	if (!buf) {
		vnode_release(vn);
		return (-API_ERR_NO_MEMORY);
	}
	n = vnode_read(vn, buf, size, 0);
	vnode_release(vn);
	if (n < 0) {
		kmem_free(buf);
		return (n);
	}
	if ((u32)n != size) {
		kmem_free(buf);
		return (-API_ERR_IO);
	}

	ret = hivefs_pack_load(which, buf, size, 1);
	if (ret != 0) {
		return (ret);
	}
	hivefs_set_store_path(which, path);
	drivers_log("[HIVEFS] loaded persistent store %s\n", path);
	return (0);
}

static int
hivefs_sync_locked(u32 which)
{
	return (hivefs_commit(which));
}

const vfs_back_ops_t *
hivefs_back_ops(void)
{
	return (&hivefs_ops);
}

static void
hivefs_cmseed_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "hivefs_cmseed", 0) == NULL) {
		device_add_child(parent, "hivefs_cmseed", 0);
	}
}

static int
hivefs_cmseed_probe(device_t dev)
{
	const newbus_bootinfo_t *boot;

	(void)dev;
	boot = newbus_get_bootinfo();
	if (boot == NULL || boot->mb2 == NULL) {
		return (-1);
	}
	return (multiboot2_find_module((multiboot2_info_t *)boot->mb2, "cmseed",
				       NULL, NULL) == 0
		    ? 0
		    : -1);
}

static int
hivefs_cmseed_attach(device_t dev)
{
	const newbus_bootinfo_t *boot;
	void *mod;
	u32 size;

	(void)dev;
	boot = newbus_get_bootinfo();
	if (boot == NULL || boot->mb2 == NULL ||
	    multiboot2_find_module((multiboot2_info_t *)boot->mb2, "cmseed",
				   &mod, &size) != 0 ||
	    mod == NULL || size == 0) {
		return (-1);
	}
	if (hivefs_load_pack(0, mod, size) != 0) {
		printk("[HIVEFS] failed to load cmseed\n");
		return (-1);
	}
	if (cm_init() != 0) {
		printk("[CM] failed to initialize seed\n");
		return (-1);
	}
	return (0);
}

static devclass_t hivefs_cmseed_devclass = {
    .name = "hivefs_cmseed",
    .maxunit = 1,
};

static driver_t hivefs_cmseed_driver = {
    .name = "hivefs_cmseed",
    .identify = hivefs_cmseed_identify,
    .probe = hivefs_cmseed_probe,
    .attach = hivefs_cmseed_attach,
};

FIRMWARE_DRIVER_MODULE(hivefs_cmseed, hivefs_cmseed_driver,
		       hivefs_cmseed_devclass, NEWBUS_PASS_FIRMWARE,
		       NEWBUS_ORDER_EARLY);

static void
hivefs_ucmseed_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "hivefs_ucmseed", 0) == NULL) {
		device_add_child(parent, "hivefs_ucmseed", 0);
	}
}

static int
hivefs_ucmseed_probe(device_t dev)
{
	const newbus_bootinfo_t *boot;

	(void)dev;
	boot = newbus_get_bootinfo();
	if (boot == NULL || boot->mb2 == NULL) {
		return (-1);
	}
	return (multiboot2_find_module((multiboot2_info_t *)boot->mb2,
				       "ucmseed", NULL, NULL) == 0
		    ? 0
		    : -1);
}

static int
hivefs_ucmseed_attach(device_t dev)
{
	const newbus_bootinfo_t *boot;
	void *mod;
	u32 size;

	(void)dev;
	boot = newbus_get_bootinfo();
	if (boot == NULL || boot->mb2 == NULL ||
	    multiboot2_find_module((multiboot2_info_t *)boot->mb2, "ucmseed",
				   &mod, &size) != 0 ||
	    mod == NULL || size == 0) {
		return (-1);
	}
	if (hivefs_load_pack(1, mod, size) != 0) {
		printk("[HIVEFS] failed to load ucmseed\n");
		return (-1);
	}
	if (hivefs_set_store_path(1, "/usr/conf/registry.hpk") != 0) {
		printk("[HIVEFS] failed to set userspace store path\n");
		return (-1);
	}
	return (0);
}

static devclass_t hivefs_ucmseed_devclass = {
    .name = "hivefs_ucmseed",
    .maxunit = 1,
};

static driver_t hivefs_ucmseed_driver = {
    .name = "hivefs_ucmseed",
    .identify = hivefs_ucmseed_identify,
    .probe = hivefs_ucmseed_probe,
    .attach = hivefs_ucmseed_attach,
};

FIRMWARE_DRIVER_MODULE(hivefs_ucmseed, hivefs_ucmseed_driver,
		       hivefs_ucmseed_devclass, NEWBUS_PASS_FIRMWARE,
		       NEWBUS_ORDER_EARLY);

static void
hivefs_backend_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "hivefs_backend", 0) == NULL) {
		device_add_child(parent, "hivefs_backend", 0);
	}
}

static int
hivefs_backend_attach(device_t dev)
{
	(void)dev;
	return (vfs_back_register_ops(&hivefs_ops));
}

static devclass_t hivefs_backend_devclass = {
    .name = "hivefs",
    .maxunit = 1,
};

static driver_t hivefs_backend_driver = {
    .name = "hivefs_backend",
    .identify = hivefs_backend_identify,
    .probe = NULL,
    .attach = hivefs_backend_attach,
};

PSEUDO_DRIVER_MODULE(hivefs_backend, hivefs_backend_driver,
		     hivefs_backend_devclass, NEWBUS_PASS_FILESYSTEM,
		     NEWBUS_ORDER_MIDDLE);

static int
hivefs_generation_locked(u32 which, const char *name, u64 *generation)
{
	hivefs_state_t *state;
	int index;

	if (which > 1 || name == NULL || generation == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	state = &g_hivefs[which];
	index = hivefs_find_hive(state, name, (u32)strlen(name));
	if (!state->loaded || index < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	*generation =
	    __atomic_load_n(&state->hives[index].generation, __ATOMIC_ACQUIRE);
	return (0);
}

/* A record is committed once, with all old value ownership kept for rollback. */
static int
hivefs_set_values_locked(u32 which, const char *hive_name, const char *key,
			 const struct cm_update *updates, u32 count,
			 int exclusive)
{
	hivefs_value_t *backup, *value;
	hivefs_state_t *state;
	hivefs_hive_t *hive;
	u32 *indices;
	u8 *data;
	u32 old_nodes, old_values, node, i, j, done, length;
	int index, found, old_dirty, ret;

	if (which > 1 || updates == NULL || count == 0 || count > 32) {
		return (-API_ERR_BAD_VALUE);
	}
	state = &g_hivefs[which];
	index = hivefs_find_hive_name(state, hive_name);
	if (!state->loaded || index < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	hive = &state->hives[index];
	if (exclusive) {
		ret = hivefs_find_node_path(hive, key, 0, &node);
		if (ret == 0) {
			return (-API_ERR_EXISTS);
		}
		if (ret != -API_ERR_NOT_FOUND) {
			return (ret);
		}
	}
	for (i = 0; i < count; i++) {
		if (updates[i].name == NULL || updates[i].name[0] == '\0' ||
		    strlen(updates[i].name) >= HIVEFS_NAME_SIZE ||
		    updates[i].type < HIVEFS_TYPE_STRING ||
		    updates[i].type > HIVEFS_TYPE_MULTI_STRING ||
		    (updates[i].size != 0 && updates[i].data == NULL)) {
			return (-API_ERR_BAD_VALUE);
		}
		for (j = 0; j < i; j++) {
			if (strcmp(updates[i].name, updates[j].name) == 0) {
				return (-API_ERR_BAD_VALUE);
			}
		}
	}
	backup = kmem_calloc(count, sizeof(*backup));
	indices = kmem_calloc(count, sizeof(*indices));
	if (backup == NULL || indices == NULL) {
		kmem_free(backup);
		kmem_free(indices);
		return (-API_ERR_NO_MEMORY);
	}
	old_nodes = hive->node_count;
	old_values = hive->value_count;
	old_dirty = hive->dirty;
	done = 0;
	ret = hivefs_find_node_path(hive, key, 1, &node);
	if (ret == 0) {
		ret = hivefs_reserve_values(hive, old_values + count);
	}
	for (i = 0; ret == 0 && i < count; i++) {
		length = (u32)strlen(updates[i].name);
		if (hivefs_find_child(hive, node, updates[i].name, length) >=
		    0) {
			ret = -API_ERR_EXISTS;
			break;
		}
		data = NULL;
		if (updates[i].size != 0) {
			data = kmem_alloc(updates[i].size);
			if (data == NULL) {
				ret = -API_ERR_NO_MEMORY;
				break;
			}
			memcpy(data, updates[i].data, updates[i].size);
		}
		found = hivefs_find_value(hive, node, updates[i].name, length);
		indices[i] = found < 0 ? hive->value_count++ : (u32)found;
		value = &hive->values[indices[i]];
		if (found >= 0) {
			backup[i] = *value;
		} else {
			memset(value, 0, sizeof(*value));
			hivefs_name_copy(updates[i].name, value->name);
			value->node = node;
		}
		value->data = data;
		value->size = updates[i].size;
		value->type = updates[i].type;
		value->deleted = 0;
		done++;
	}
	if (ret == 0) {
		hive->dirty = 1;
		ret = hivefs_commit(which);
	}
	for (i = 0; i < done; i++) {
		if (ret == 0) {
			kmem_free(backup[i].data);
		} else {
			value = &hive->values[indices[i]];
			kmem_free(value->data);
			*value = backup[i];
		}
	}
	if (ret != 0) {
		hive->node_count = old_nodes;
		hive->value_count = old_values;
		hive->dirty = old_dirty;
	}
	kmem_free(backup);
	kmem_free(indices);
	return (ret);
}

int
hivefs_create_key(u32 which, const char *hive_name, const char *key)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_wlock(&g_hivefs_lock);
	result = hivefs_create_key_locked(which, hive_name, key);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_delete_key(u32 which, const char *hive_name, const char *key)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_wlock(&g_hivefs_lock);
	result = hivefs_delete_key_locked(which, hive_name, key);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_set_value(u32 which, const char *hive_name, const char *key,
		 const char *value_name, u32 type, const void *data, u32 size)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_wlock(&g_hivefs_lock);
	result = hivefs_set_value_locked(which, hive_name, key, value_name,
					 type, data, size);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_set_values(u32 which, const char *hive_name, const char *key,
		  const struct cm_update *updates, u32 count)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_wlock(&g_hivefs_lock);
	result =
	    hivefs_set_values_locked(which, hive_name, key, updates, count, 0);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_create_values(u32 which, const char *hive_name, const char *key,
		     const struct cm_update *updates, u32 count)
{
	int result;

	if (which > 1 || key == NULL || key[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	rw_wlock(&g_hivefs_lock);
	result =
	    hivefs_set_values_locked(which, hive_name, key, updates, count, 1);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_delete_value(u32 which, const char *hive_name, const char *key,
		    const char *value_name)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_wlock(&g_hivefs_lock);
	result = hivefs_delete_value_locked(which, hive_name, key, value_name);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_value_info(u32 which, const char *hive_name, const char *key,
		  const char *value_name, u32 *type, u32 *size)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock);
	result = hivefs_value_info_locked(which, hive_name, key, value_name,
					  type, size);
	rw_runlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_access_info(u32 which, const char *hive_name, const char *key,
		   const char *value_name, u32 *flags)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock);
	result =
	    hivefs_access_info_locked(which, hive_name, key, value_name, flags);
	rw_runlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_hive_name(u32 which, u32 index, char *out, u32 out_size)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock);
	result = hivefs_hive_name_locked(which, index, out, out_size);
	rw_runlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_key_exists(u32 which, const char *hive_name, const char *key)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock);
	result = hivefs_key_exists_locked(which, hive_name, key);
	rw_runlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_read_value(u32 which, const char *hive_name, const char *key,
		  const char *value_name, void *buf, u32 bufsize,
		  u32 *bytes_read)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock);
	result = hivefs_read_value_locked(which, hive_name, key, value_name,
					  buf, bufsize, bytes_read);
	rw_runlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_enum_entry(u32 which, const char *hive_name, const char *key, u32 index,
		  u32 *kind, u32 *type, u32 *size, char *name, u32 name_size)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock);
	result = hivefs_enum_entry_locked(which, hive_name, key, index, kind,
					  type, size, name, name_size);
	rw_runlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_generation(u32 which, const char *name, u64 *generation)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock);
	result = hivefs_generation_locked(which, name, generation);
	rw_runlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_load_store(u32 which, const char *path)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_wlock(&g_hivefs_lock);
	result = hivefs_load_store_locked(which, path);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

int
hivefs_sync(u32 which)
{
	int result;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_wlock(&g_hivefs_lock);
	result = hivefs_sync_locked(which);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

static int
hivefs_vnode_read(vnode_t *vn, void *buf, u64 count, u64 offset)
{
	int result;

	rw_rlock(&g_hivefs_lock);
	result = hivefs_vnode_read_locked(vn, buf, count, offset);
	rw_runlock(&g_hivefs_lock);
	return (result);
}

static int
hivefs_vnode_write(vnode_t *vn, const void *buf, u64 count, u64 offset)
{
	int result;

	rw_wlock(&g_hivefs_lock);
	result = hivefs_vnode_write_locked(vn, buf, count, offset);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

static int
hivefs_vnode_stat(vnode_t *vn, posix_stat_t *st)
{
	int result;

	rw_rlock(&g_hivefs_lock);
	result = hivefs_vnode_stat_locked(vn, st);
	rw_runlock(&g_hivefs_lock);
	return (result);
}

static int
hivefs_vnode_listdir(vnode_t *vn, u32 start, vfs_dirent_t *entries,
		     u32 max_entries, u32 *count)
{
	int result;

	rw_rlock(&g_hivefs_lock);
	result =
	    hivefs_vnode_listdir_locked(vn, start, entries, max_entries, count);
	rw_runlock(&g_hivefs_lock);
	return (result);
}

static int
hivefs_back_lookup(void *context, void *view, const char *path, vnode_t **out)
{
	(void)context;
	(void)view;
	return (hivefs_lookup_node(path, out));
}

int
hivefs_lookup_node(const char *path, vnode_t **out)
{
	rw_rlock(&g_hivefs_lock);
	*out = hivefs_back_lookup_locked(path);
	rw_runlock(&g_hivefs_lock);
	return (*out != NULL ? 0 : -API_ERR_NOT_FOUND);
}

static int
hivefs_back_change(void *context, void *view, const struct vfs_change *change)
{
	(void)context;
	(void)view;
	switch (change->kind) {
	case VFS_CREATE:
		return (hivefs_back_create_file(change->path));
	case VFS_MKDIR:
		return (hivefs_back_mkdir(change->path));
	case VFS_RMDIR:
		return (hivefs_back_rmdir(change->path));
	case VFS_UNLINK:
		return (hivefs_back_unlink(change->path));
	case VFS_TRUNCATE:
		return (hivefs_back_truncate(change->path, change->length));
	case VFS_REPLACE:
		return (hivefs_back_write_file(change->path, change->data,
		    change->length));
	default:
		return (-API_ERR_NOT_SUPPORTED);
	}
}

static int
hivefs_back_create_file(const char *path)
{
	int result;

	rw_wlock(&g_hivefs_lock);
	result = hivefs_back_create_file_locked(path);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}

static int
hivefs_back_truncate(const char *path, u64 length)
{
	int result;

	rw_wlock(&g_hivefs_lock);
	result = hivefs_back_truncate_locked(path, length);
	rw_wunlock(&g_hivefs_lock);
	return (result);
}
