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
	hive_count, loaded, pack_owned, store_loaded, store_path
$define %type hivefs_state_t as struct hivefs_state
$define %type struct hivefs_write as execution scope, private state and store
$define %type hivefs_write_t as one serialized registry writer
$define %func hivefs_mem_eq as function with args const void *a, const void *b,
	u32 size
$define %func hivefs_range_ok as function with args u32 off, u32 len, u32 total
$define %func hivefs_mul_size_ok as function with args u32 count, u32 size, u32
	*out
$define %func hivefs_crc32 as function with args const u8 *data, u32 size
$define %func hivefs_string_ok as function with args hivefs_hive_t *hive, u32
	off
$define %func hivefs_fixed_name_ok as function with args const char *name
$define %func hivefs_string_at as function with args hivefs_hive_t *hive, u32
	off
$define %func hivefs_name_copy as procedure with args const char *src, char *dst
$define %func hivefs_name_from_part as function with args const char *part, u32
	part_len, char *out
$define %func hivefs_name_eq as function with args const char *name, const char
	*part, u32 part_len
$define %func hivefs_next_key_component as function with args const char *path,
	const char **next, u32 *len
$define %func hivefs_find_hive as function with args hivefs_state_t *state,
	const char *part, u32 part_len
$define %func hivefs_find_hive_name as function with args hivefs_state_t *state,
	const char *name
$define %func hivefs_find_child as function with args hivefs_hive_t *hive, u32
	parent, const char *part, u32 part_len
$define %func hivefs_find_value as function with args hivefs_hive_t *hive, u32
	node, const char *part, u32 part_len
$define %func hivefs_access_get as function with args u32 flags, u32 shift
$define %func hivefs_access_merge_one as procedure with args u32 flags, u32
	shift, u32 *level
$define %func hivefs_access_merge as procedure with args u32 flags, u32 *read,
	u32 *add, u32 *edit
$define %func hivefs_access_pack as function with args u32 read, u32 add, u32
	edit
$define %func hivefs_free_hive as procedure with args hivefs_hive_t *hive
$define %func hivefs_free_state as procedure with args hivefs_state_t *state
$define %func hivefs_reserve_nodes as function with args hivefs_hive_t *hive,
	u32 needed
$define %func hivefs_reserve_values as function with args hivefs_hive_t *hive,
	u32 needed
$define %func hivefs_import_hive as function with args hivefs_hive_t *hive
$define %func hivefs_find_node_path as function with args hivefs_hive_t *hive,
	const char *key, int create, u32 *out
$define %func hivefs_set_value_memory as function with args hivefs_hive_t *hive,
	u32 idx, u32 type, const void *data, u32 size
$define %func hivefs_string_store_add as function with args char *strings, u32
	*pos, u32 max, const char *name, u32 *out
$define %func hivefs_build_hive_blob as function with args hivefs_hive_t *hive,
	hivefs_hive_blob_t *blob
$define %func hivefs_free_hive_blobs as procedure with args hivefs_hive_blob_t
	*blobs, u32 count
$define %func hivefs_pack_align as function with args u32 value
$define %func hivefs_build_pack as function with args hivefs_state_t *state, u8
	**out, u32 *out_size
$define %func hivefs_validate_hive as function with args const u8 *base, u32
	size, hivefs_hive_t *out
$define %func hivefs_create_key_apply as function with args hivefs_state_t
	*state, const char *hive_name, const char *key
$define %func hivefs_delete_key_apply as function with args hivefs_state_t
	*state, const char *hive_name, const char *key
$define %func hivefs_delete_value_apply as function with args hivefs_state_t
	*state, const char *hive_name, const char *key, const char *value_name
$define %func hivefs_value_info_locked as function with args u32 which, const
	char *hive_name, const char *key, const char *value_name, u32 *type, u32
	*size
$define %func hivefs_access_info_locked as function with args u32 which, const
	char *hive_name, const char *key, const char *value_name, u32 *flags
$define %func hivefs_hive_name_locked as function with args u32 which, u32
	index, char *out, u32 out_size
$define %func hivefs_key_exists_locked as function with args u32 which, const
	char *hive_name, const char *key
$define %func hivefs_read_value_locked as function with args u32 which, const
	char *hive_name, const char *key, const char *value_name, void *buf, u32
	bufsize, u32 *bytes_read
$define %func hivefs_enum_entry_locked as function with args u32 which, const
	char *hive_name, const char *key, u32 index, u32 *kind, u32 *type, u32
	*size, char *name, u32 name_size
$define %func hivefs_foreach_key as function with args u32 which, const char
	*hive, const char *key, int (*callback)(const char *name, void *ctx),
	void *ctx
$define %func hivefs_pack_load_into as function with args const void *data, u32
	size, hivefs_state_t *state
$define %func hivefs_seed_missing as function with args hivefs_state_t *state,
	hivefs_state_t *seed
$define %func hivefs_init as procedure with args void
$define %func hivefs_writer_enter as function with args u32 which,
	hivefs_write_t *write
$define %func hivefs_writer_leave as function with args hivefs_write_t *write,
	int error
$define %func hivefs_snapshot as function with args u32 which, hivefs_state_t
	**out
$define %func hivefs_begin as function with args u32 which, hivefs_write_t
	*write
$define %func hivefs_prepare as function with args hivefs_state_t *state
$define %func hivefs_publish as procedure with args u32 which, hivefs_state_t
	*next
$define %func hivefs_write_store as function with args hivefs_state_t *state
$define %func hivefs_finish as function with args hivefs_write_t *write, int
	error
$define %func hivefs_store_path as function with args hivefs_state_t *state,
	const char *path
$define %func hivefs_load_prepare as function with args u32 which,
	hivefs_state_t *next, const char *path
$define %func hivefs_reset as procedure with args u32 which
$define %func hivefs_load_pack as function with args u32 which, const void
	*data, u32 size
$define %func hivefs_is_loaded as function with args u32 which
$define %func hivefs_set_store_path as function with args u32 which, const char
	*path
$define %func hivefs_read_store as function with args const char *path,
	hivefs_state_t *next
$define %func hivefs_load_store_locked as function with args hivefs_write_t
	*write, const char *path, int create
$define %func hivefs_cmseed_identify as procedure with args driver_t *driver,
	device_t parent
$define %func hivefs_cmseed_probe as function with args device_t dev
$define %func hivefs_cmseed_attach as function with args device_t dev
$define %func hivefs_ucmseed_identify as procedure with args driver_t *driver,
	device_t parent
$define %func hivefs_ucmseed_probe as function with args device_t dev
$define %func hivefs_ucmseed_attach as function with args device_t dev
$define %func hivefs_generation_locked as function with args u32 which, const
	char *name, u64 *generation
$define %func hivefs_set_values_apply as function with args hivefs_state_t
	*state, const char *hive_name, const char *key, const struct cm_update
	*updates, u32 count, int exclusive
$define %func hivefs_create_key as function with args u32 which, const char
	*hive_name, const char *key
$define %func hivefs_delete_key as function with args u32 which, const char
	*hive_name, const char *key
$define %func hivefs_set_value as function with args u32 which, const char
	*hive_name, const char *key, const char *value_name, u32 type, const
	void *data, u32 size
$define %func hivefs_set_values as function with args u32 which, const char
	*hive_name, const char *key, const struct cm_update *updates, u32 count
$define %func hivefs_create_values as function with args u32 which, const char
	*hive_name, const char *key, const struct cm_update *updates, u32 count
$define %func hivefs_delete_value as function with args u32 which, const char
	*hive_name, const char *key, const char *value_name
$define %func hivefs_value_info as function with args u32 which, const char
	*hive_name, const char *key, const char *value_name, u32 *type, u32
	*size
$define %func hivefs_access_info as function with args u32 which, const char
	*hive_name, const char *key, const char *value_name, u32 *flags
$define %func hivefs_hive_name as function with args u32 which, u32 index, char
	*out, u32 out_size
$define %func hivefs_key_exists as function with args u32 which, const char
	*hive_name, const char *key
$define %func hivefs_read_value as function with args u32 which, const char
	*hive_name, const char *key, const char *value_name, void *buf, u32
	bufsize, u32 *bytes_read
$define %func hivefs_enum_entry as function with args u32 which, const char
	*hive_name, const char *key, u32 index, u32 *kind, u32 *type, u32 *size,
	char *name, u32 name_size
$define %func hivefs_generation as function with args u32 which, const char
	*name, u64 *generation
$define %func hivefs_load_store as function with args u32 which, const char
	*path
$define %func hivefs_ensure_store as function with args u32 which, const char
	*path
$define %func hivefs_sync as function with args u32 which

*/

/* !SPACE!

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
$space %internal hivefs_set_value_memory
$space %internal hivefs_string_store_add
$space %internal hivefs_build_hive_blob
$space %internal hivefs_free_hive_blobs
$space %internal hivefs_pack_align
$space %internal hivefs_build_pack
$space %internal hivefs_validate_hive
$space %internal hivefs_create_key_apply
$space %internal hivefs_delete_key_apply
$space %internal hivefs_delete_value_apply
$space %internal hivefs_value_info_locked
$space %internal hivefs_access_info_locked
$space %internal hivefs_hive_name_locked
$space %internal hivefs_key_exists_locked
$space %internal hivefs_read_value_locked
$space %internal hivefs_enum_entry_locked
$space %export hivefs_foreach_key
$space %internal hivefs_pack_load_into
$space %internal hivefs_seed_missing
$space %internal hivefs_init
$space %internal hivefs_writer_enter
$space %internal hivefs_writer_leave
$space %internal hivefs_snapshot
$space %internal hivefs_begin
$space %internal hivefs_prepare
$space %internal hivefs_publish
$space %internal hivefs_write_store
$space %internal hivefs_finish
$space %internal hivefs_store_path
$space %internal hivefs_load_prepare
$space %export hivefs_reset
$space %export hivefs_load_pack
$space %export hivefs_is_loaded
$space %export hivefs_set_store_path
$space %internal hivefs_read_store
$space %internal hivefs_load_store_locked
$space %internal hivefs_cmseed_identify
$space %internal hivefs_cmseed_probe
$space %internal hivefs_cmseed_attach
$space %internal hivefs_ucmseed_identify
$space %internal hivefs_ucmseed_probe
$space %internal hivefs_ucmseed_attach
$space %internal hivefs_generation_locked
$space %internal hivefs_set_values_apply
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
$space %export hivefs_ensure_store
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
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/drivers/fs/vfs/back/vfs_back.h>
#include <kernel/io/io.h>
#include <kernel/smp/smp.h>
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
	int store_loaded;
	char store_path[HIVEFS_PATH_SIZE];
} hivefs_state_t;

static hivefs_state_t g_hivefs[2];
/* Writer ownership pins a published state even without its reader lock. */
typedef struct hivefs_write {
	struct io_execution execution;
	hivefs_state_t *next;
	u32 which;
} hivefs_write_t;

static rw_t g_hivefs_lock[2];
static mtx_t g_hivefs_writer[2];
static int g_hivefs_lock_ready;

static const u8 hivefs_pack_magic[8] = {'O', 'T', 'S', 'H',
					'P', 'K', '1', '\0'};
static const u8 hivefs_hive_magic[8] = {'O', 'T', 'S', 'H',
					'I', 'V', '1', '\0'};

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

/* Mutators operate only on a private state owned by one writer. */
static int
hivefs_create_key_apply(hivefs_state_t *state, const char *hive_name,
    const char *key)
{
	hivefs_hive_t *hive;
	u32 node;
	int index, error;

	if (!state->loaded || key == NULL || key[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	index = hivefs_find_hive_name(state, hive_name);
	if (index < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	hive = &state->hives[index];
	error = hivefs_find_node_path(hive, key, 0, &node);
	if (error == 0) {
		return (-API_ERR_EXISTS);
	}
	if (error != -API_ERR_NOT_FOUND) {
		return (error);
	}
	return (hivefs_find_node_path(hive, key, 1, &node));
}

static int
hivefs_delete_key_apply(hivefs_state_t *state, const char *hive_name,
    const char *key)
{
	hivefs_hive_t *hive;
	u32 node, i;
	int index, error;

	if (!state->loaded || key == NULL || key[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	index = hivefs_find_hive_name(state, hive_name);
	if (index < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	hive = &state->hives[index];
	error = hivefs_find_node_path(hive, key, 0, &node);
	if (error != 0) {
		return (error);
	}
	if (node == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	for (i = 0; i < hive->node_count; i++) {
		if (!hive->nodes[i].deleted && hive->nodes[i].parent == node) {
			return (-API_ERR_NOT_EMPTY);
		}
	}
	for (i = 0; i < hive->value_count; i++) {
		if (!hive->values[i].deleted && hive->values[i].node == node) {
			kmem_free(hive->values[i].data);
			hive->values[i].data = NULL;
			hive->values[i].size = 0;
			hive->values[i].deleted = 1;
		}
	}
	hive->nodes[node].deleted = 1;
	hive->dirty = 1;
	return (0);
}

static int
hivefs_delete_value_apply(hivefs_state_t *state, const char *hive_name,
    const char *key, const char *value_name)
{
	hivefs_hive_t *hive;
	hivefs_value_t *value;
	u32 node;
	int index, error;

	if (!state->loaded || value_name == NULL || value_name[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	index = hivefs_find_hive_name(state, hive_name);
	if (index < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	hive = &state->hives[index];
	error = hivefs_find_node_path(hive, key, 0, &node);
	if (error != 0) {
		return (error);
	}
	index = hivefs_find_value(hive, node, value_name,
	    (u32)strlen(value_name));
	if (index < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	value = &hive->values[index];
	kmem_free(value->data);
	value->data = NULL;
	value->size = 0;
	value->deleted = 1;
	hive->dirty = 1;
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

	if (!bytes_read || (!buf && bufsize != 0)) {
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
	*kind = 0;
	*type = 0;
	*size = 0;
	name[0] = '\0';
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

static void
hivefs_init(void)
{
	if (g_hivefs_lock_ready) {
		return;
	}
	/* Both boot seeds attach before userspace can access these stores. */
	rw_init(&g_hivefs_lock[0], "hivefs system", LO_HIVEFS);
	rw_init(&g_hivefs_lock[1], "hivefs user", LO_HIVEFS);
	mtx_init(&g_hivefs_writer[0], "hivefs system writer", LO_HIVEFS_WRITER);
	mtx_init(&g_hivefs_writer[1], "hivefs user writer", LO_HIVEFS_WRITER);
	g_hivefs_lock_ready = 1;
}

static int
hivefs_writer_enter(u32 which, hivefs_write_t *write)
{
	int error;

	if (which > 1 || !g_hivefs_lock_ready) {
		return (-API_ERR_BAD_VALUE);
	}
	memset(write, 0, sizeof(*write));
	write->which = which;
	/* Keep cancellation from retiring the owner while its mutex is held. */
	error = io_execution_enter(&write->execution);
	if (error != 0) {
		return (error);
	}
	mtx_lock(&g_hivefs_writer[which]);
	return (0);
}

static int
hivefs_writer_leave(hivefs_write_t *write, int error)
{
	if (write->next != NULL) {
		hivefs_free_state(write->next);
		kmem_free(write->next);
	}
	mtx_unlock(&g_hivefs_writer[write->which]);
	io_execution_leave(&write->execution);
	return (error);
}

static int
hivefs_snapshot(u32 which, hivefs_state_t **out)
{
	hivefs_state_t *state, *next;
	u8 *pack;
	u32 i;
	int error;

	mtx_assert_owned(&g_hivefs_writer[which], "hivefs_snapshot");
	state = &g_hivefs[which];
	*out = NULL;
	if (!state->loaded) {
		return (-API_ERR_NOT_FOUND);
	}
	next = kmem_calloc(1, sizeof(*next));
	if (next == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	pack = kmem_alloc(state->size);
	if (pack == NULL) {
		kmem_free(next);
		return (-API_ERR_NO_MEMORY);
	}
	/* The writer pins the pack; copying does not block readers. */
	memcpy(pack, state->pack, state->size);
	error = hivefs_pack_load_into(pack, state->size, next);
	if (error != 0) {
		kmem_free(pack);
		kmem_free(next);
		return (error);
	}
	next->pack_owned = 1;
	next->store_loaded = state->store_loaded;
	memcpy(next->store_path, state->store_path, sizeof(next->store_path));
	for (i = 0; i < next->hive_count; i++) {
		next->hives[i].generation = state->hives[i].generation;
	}
	*out = next;
	return (0);
}

static int
hivefs_begin(u32 which, hivefs_write_t *write)
{
	int error;

	error = hivefs_writer_enter(which, write);
	if (error != 0) {
		return (error);
	}
	error = hivefs_snapshot(which, &write->next);
	if (error != 0) {
		return (hivefs_writer_leave(write, error));
	}
	return (0);
}

/* All allocation, validation and compaction finish before disk publication. */
static int
hivefs_prepare(hivefs_state_t *state)
{
	hivefs_state_t *ready;
	u8 *pack;
	u32 size, i;
	int error;

	ready = kmem_calloc(1, sizeof(*ready));
	if (ready == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	pack = NULL;
	error = hivefs_build_pack(state, &pack, &size);
	if (error == 0) {
		error = hivefs_pack_load_into(pack, size, ready);
	}
	if (error != 0) {
		kmem_free(pack);
		kmem_free(ready);
		return (error);
	}
	ready->pack_owned = 1;
	ready->store_loaded = state->store_loaded;
	memcpy(ready->store_path, state->store_path, sizeof(ready->store_path));
	for (i = 0; i < ready->hive_count; i++) {
		ready->hives[i].generation = state->hives[i].generation +
		    (state->hives[i].dirty != 0);
	}
	hivefs_free_state(state);
	*state = *ready;
	kmem_free(ready);
	return (0);
}

static void
hivefs_publish(u32 which, hivefs_state_t *next)
{
	hivefs_state_t old;

	mtx_assert_owned(&g_hivefs_writer[which], "hivefs_publish");
	rw_wlock(&g_hivefs_lock[which]);
	old = g_hivefs[which];
	g_hivefs[which] = *next;
	memset(next, 0, sizeof(*next));
	rw_wunlock(&g_hivefs_lock[which]);
	/* The exclusive state lock drained every reader of the old state. */
	hivefs_free_state(&old);
}

static int
hivefs_write_store(hivefs_state_t *state)
{
	struct vfs_change change;

	if (state->store_path[0] == '\0' || !vfs_is_initialized()) {
		return (-API_ERR_IO);
	}
	memset(&change, 0, sizeof(change));
	change.path = state->store_path;
	change.data = state->pack;
	change.length = state->size;
	change.kind = VFS_REPLACE;
	/* Registry success must not depend on a later caller-owned commit. */
	change.flags = VFS_CHANGE_IMMEDIATE;
	return (vfs_back_change(&change));
}

static int
hivefs_finish(hivefs_write_t *write, int error)
{
	if (error == 0 && __atomic_load_n(
	    &write->execution.request.cancelled, __ATOMIC_ACQUIRE)) {
		error = -API_ERR_INTR;
	}
	if (error == 0) {
		error = hivefs_prepare(write->next);
	}
	if (error == 0) {
		error = hivefs_write_store(write->next);
	}
	if (error == 0) {
		hivefs_publish(write->which, write->next);
	}
	return (hivefs_writer_leave(write, error));
}

static int
hivefs_store_path(hivefs_state_t *state, const char *path)
{
	u32 length;

	if (path == NULL || path[0] != '/') {
		return (-API_ERR_BAD_VALUE);
	}
	length = (u32)strlen(path);
	if (length >= sizeof(state->store_path)) {
		return (-API_ERR_TOO_BIG);
	}
	memmove(state->store_path, path, length + 1);
	return (0);
}

static int
hivefs_load_prepare(u32 which, hivefs_state_t *next, const char *path)
{
	hivefs_state_t *state;
	u32 i;
	int added, index, error;

	state = &g_hivefs[which];
	added = 0;
	if (which == 1 && state->loaded) {
		added = hivefs_seed_missing(next, state);
		if (added < 0) {
			return (added);
		}
	}
	if (path != NULL && path[0] != '\0') {
		error = hivefs_store_path(next, path);
		if (error != 0) {
			return (error);
		}
	}
	for (i = 0; i < next->hive_count; i++) {
		index = hivefs_find_hive_name(state, next->hives[i].name);
		if (index >= 0) {
			next->hives[i].generation =
			    state->hives[index].generation + 1;
		}
	}
	error = hivefs_prepare(next);
	return (error != 0 ? error : added);
}

void
hivefs_reset(u32 which)
{
	hivefs_state_t empty;
	hivefs_write_t write;

	if (hivefs_writer_enter(which, &write) != 0) {
		return;
	}
	memset(&empty, 0, sizeof(empty));
	hivefs_publish(which, &empty);
	(void)hivefs_writer_leave(&write, 0);
}

int
hivefs_load_pack(u32 which, const void *data, u32 size)
{
	hivefs_write_t write;
	int error;

	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	hivefs_init();
	error = hivefs_writer_enter(which, &write);
	if (error != 0) {
		return (error);
	}
	write.next = kmem_calloc(1, sizeof(*write.next));
	if (write.next == NULL) {
		return (hivefs_writer_leave(&write, -API_ERR_NO_MEMORY));
	}
	error = hivefs_pack_load_into(data, size, write.next);
	if (error == 0) {
		error = hivefs_load_prepare(which, write.next,
		    g_hivefs[which].store_path);
		if (error > 0) {
			error = 0;
		}
	}
	if (error == 0) {
		drivers_log("[HIVEFS] loaded cmseed: %u hives, %u bytes\n",
		    write.next->hive_count, write.next->size);
		hivefs_publish(which, write.next);
	}
	return (hivefs_writer_leave(&write, error));
}

int
hivefs_is_loaded(u32 which)
{
	int loaded;

	if (which > 1 || !g_hivefs_lock_ready) {
		return (0);
	}
	rw_rlock(&g_hivefs_lock[which]);
	loaded = g_hivefs[which].loaded;
	rw_runlock(&g_hivefs_lock[which]);
	return (loaded);
}

int
hivefs_set_store_path(u32 which, const char *path)
{
	hivefs_write_t write;
	int error;

	if (path == NULL || path[0] != '/') {
		return (-API_ERR_BAD_VALUE);
	}
	if (strlen(path) >= HIVEFS_PATH_SIZE) {
		return (-API_ERR_TOO_BIG);
	}
	error = hivefs_writer_enter(which, &write);
	if (error != 0) {
		return (error);
	}
	rw_wlock(&g_hivefs_lock[which]);
	if (strcmp(g_hivefs[which].store_path, path) != 0) {
		(void)hivefs_store_path(&g_hivefs[which], path);
		g_hivefs[which].store_loaded = 0;
	}
	rw_wunlock(&g_hivefs_lock[which]);
	return (hivefs_writer_leave(&write, 0));
}

static int
hivefs_read_store(const char *path, hivefs_state_t *next)
{
	posix_stat_t stat;
	struct vfs_transaction *bound;
	vnode_t *vnode;
	entity_id_t pin;
	u8 *pack;
	u32 size;
	int count, error;

	/* Do not publish a view which the caller can subsequently roll back. */
	smp_lock();
	pin = vfs_back_tx_pin(&bound);
	error = bound != NULL ? -API_ERR_BUSY : 0;
	if (pin != 0) {
		entity_release(pin);
	}
	smp_unlock();
	if (error != 0) {
		return (error);
	}
	error = vfs_resolve(path, &vnode);
	if (error != 0) {
		return (error);
	}
	error = vnode_stat(vnode, &stat);
	if (error != 0 || stat.st_size <= 0 || stat.st_size > 0xFFFFFFFFLL) {
		vnode_release(vnode);
		return (error != 0 ? error : -API_ERR_BAD_IMAGE);
	}
	size = (u32)stat.st_size;
	pack = kmem_alloc(size);
	if (pack == NULL) {
		vnode_release(vnode);
		return (-API_ERR_NO_MEMORY);
	}
	count = vnode_read(vnode, pack, size, 0);
	vnode_release(vnode);
	if (count < 0 || (u32)count != size) {
		kmem_free(pack);
		return (count < 0 ? count : -API_ERR_IO);
	}
	error = hivefs_pack_load_into(pack, size, next);
	if (error != 0) {
		kmem_free(pack);
		return (error);
	}
	next->pack_owned = 1;
	return (0);
}

static int
hivefs_load_store_locked(hivefs_write_t *write, const char *path, int create)
{
	hivefs_state_t *state;
	int error, added;

	state = &g_hivefs[write->which];
	if (path == NULL) {
		path = state->store_path;
	}
	if (path == NULL || path[0] != '/' || !vfs_is_initialized()) {
		return (-API_ERR_BAD_VALUE);
	}
	write->next = kmem_calloc(1, sizeof(*write->next));
	if (write->next == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	error = hivefs_read_store(path, write->next);
	if (__atomic_load_n(&write->execution.request.cancelled,
	    __ATOMIC_ACQUIRE)) {
		return (-API_ERR_INTR);
	}
	if (error == -API_ERR_NOT_FOUND && create && state->loaded) {
		kmem_free(write->next);
		write->next = NULL;
		error = hivefs_snapshot(write->which, &write->next);
		if (error == 0) {
			error = hivefs_store_path(write->next, path);
		}
		if (error == 0) {
			write->next->store_loaded = 1;
			error = hivefs_prepare(write->next);
		}
		if (error == 0) {
			error = hivefs_write_store(write->next);
		}
		if (error == 0) {
			drivers_log("[HIVEFS] registry store created at %s\n",
			    write->next->store_path);
			hivefs_publish(write->which, write->next);
		}
		return (error);
	}
	if (error != 0) {
		return (error);
	}
	added = hivefs_load_prepare(write->which, write->next, path);
	if (added < 0) {
		return (added);
	}
	write->next->store_loaded = 1;
	if (added != 0) {
		error = hivefs_write_store(write->next);
		if (error != 0) {
			return (error);
		}
		drivers_log("[HIVEFS] added %d new user hives\n", added);
	}
	drivers_log("[HIVEFS] loaded persistent store %s\n",
	    write->next->store_path);
	hivefs_publish(write->which, write->next);
	return (0);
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

static int
hivefs_set_values_apply(hivefs_state_t *state, const char *hive_name,
    const char *key, const struct cm_update *updates, u32 count, int exclusive)
{
	char name[HIVEFS_NAME_SIZE];
	hivefs_hive_t *hive;
	hivefs_value_t *value;
	u32 node, i, j, length;
	int index, found, error;

	if (updates == NULL || count == 0 || count > 32) {
		return (-API_ERR_BAD_VALUE);
	}
	index = hivefs_find_hive_name(state, hive_name);
	if (!state->loaded || index < 0) {
		return (-API_ERR_NOT_FOUND);
	}
	hive = &state->hives[index];
	if (exclusive) {
		error = hivefs_find_node_path(hive, key, 0, &node);
		if (error == 0) {
			return (-API_ERR_EXISTS);
		}
		if (error != -API_ERR_NOT_FOUND) {
			return (error);
		}
	}
	for (i = 0; i < count; i++) {
		if (updates[i].name == NULL || updates[i].name[0] == '\0' ||
		    updates[i].type < HIVEFS_TYPE_STRING ||
		    updates[i].type > HIVEFS_TYPE_MULTI_STRING ||
		    (updates[i].size != 0 && updates[i].data == NULL)) {
			return (-API_ERR_BAD_VALUE);
		}
		length = (u32)strlen(updates[i].name);
		error = hivefs_name_from_part(updates[i].name, length, name);
		if (error != 0) {
			return (error);
		}
		for (j = 0; j < i; j++) {
			if (strcmp(updates[i].name, updates[j].name) == 0) {
				return (-API_ERR_BAD_VALUE);
			}
		}
	}
	error = hivefs_find_node_path(hive, key, 1, &node);
	if (error != 0) {
		return (error);
	}
	for (i = 0; i < count; i++) {
		length = (u32)strlen(updates[i].name);
		if (hivefs_find_child(hive, node, updates[i].name,
		    length) >= 0) {
			return (-API_ERR_EXISTS);
		}
		found = hivefs_find_value(hive, node, updates[i].name, length);
		if (found < 0) {
			error = hivefs_reserve_values(hive,
			    hive->value_count + 1);
			if (error != 0) {
				return (error);
			}
			found = (int)hive->value_count++;
			value = &hive->values[found];
			memset(value, 0, sizeof(*value));
			hivefs_name_copy(updates[i].name, value->name);
			value->node = node;
		}
		error = hivefs_set_value_memory(hive, (u32)found,
		    updates[i].type, updates[i].data, updates[i].size);
		if (error != 0) {
			return (error);
		}
	}
	return (0);
}

int
hivefs_create_key(u32 which, const char *hive_name, const char *key)
{
	hivefs_write_t write;
	int error;

	error = hivefs_begin(which, &write);
	if (error != 0) {
		return (error);
	}
	error = hivefs_create_key_apply(write.next, hive_name, key);
	return (hivefs_finish(&write, error));
}

int
hivefs_delete_key(u32 which, const char *hive_name, const char *key)
{
	hivefs_write_t write;
	int error;

	error = hivefs_begin(which, &write);
	if (error != 0) {
		return (error);
	}
	error = hivefs_delete_key_apply(write.next, hive_name, key);
	return (hivefs_finish(&write, error));
}

int
hivefs_set_value(u32 which, const char *hive_name, const char *key,
    const char *value_name, u32 type, const void *data, u32 size)
{
	struct cm_update update;

	update.name = value_name;
	update.data = data;
	update.type = type;
	update.size = size;
	return (hivefs_set_values(which, hive_name, key, &update, 1));
}

int
hivefs_set_values(u32 which, const char *hive_name, const char *key,
    const struct cm_update *updates, u32 count)
{
	hivefs_write_t write;
	int error;

	error = hivefs_begin(which, &write);
	if (error != 0) {
		return (error);
	}
	error = hivefs_set_values_apply(write.next, hive_name, key, updates,
	    count, 0);
	return (hivefs_finish(&write, error));
}

int
hivefs_create_values(u32 which, const char *hive_name, const char *key,
    const struct cm_update *updates, u32 count)
{
	hivefs_write_t write;
	int error;

	if (key == NULL || key[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	error = hivefs_begin(which, &write);
	if (error != 0) {
		return (error);
	}
	error = hivefs_set_values_apply(write.next, hive_name, key, updates,
	    count, 1);
	return (hivefs_finish(&write, error));
}

int
hivefs_delete_value(u32 which, const char *hive_name, const char *key,
    const char *value_name)
{
	hivefs_write_t write;
	int error;

	error = hivefs_begin(which, &write);
	if (error != 0) {
		return (error);
	}
	error = hivefs_delete_value_apply(write.next, hive_name, key,
	    value_name);
	return (hivefs_finish(&write, error));
}

int
hivefs_value_info(u32 which, const char *hive_name, const char *key,
		  const char *value_name, u32 *type, u32 *size)
{
	int result;

	if (which > 1 || !g_hivefs_lock_ready) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock[which]);
	result = hivefs_value_info_locked(which, hive_name, key, value_name,
					  type, size);
	rw_runlock(&g_hivefs_lock[which]);
	return (result);
}

int
hivefs_access_info(u32 which, const char *hive_name, const char *key,
		   const char *value_name, u32 *flags)
{
	int result;

	if (which > 1 || !g_hivefs_lock_ready) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock[which]);
	result =
	    hivefs_access_info_locked(which, hive_name, key, value_name, flags);
	rw_runlock(&g_hivefs_lock[which]);
	return (result);
}

int
hivefs_hive_name(u32 which, u32 index, char *out, u32 out_size)
{
	int result;

	if (which > 1 || !g_hivefs_lock_ready) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock[which]);
	result = hivefs_hive_name_locked(which, index, out, out_size);
	rw_runlock(&g_hivefs_lock[which]);
	return (result);
}

int
hivefs_key_exists(u32 which, const char *hive_name, const char *key)
{
	int result;

	if (which > 1 || !g_hivefs_lock_ready) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock[which]);
	result = hivefs_key_exists_locked(which, hive_name, key);
	rw_runlock(&g_hivefs_lock[which]);
	return (result);
}

int
hivefs_read_value(u32 which, const char *hive_name, const char *key,
		  const char *value_name, void *buf, u32 bufsize,
		  u32 *bytes_read)
{
	int result;

	if (which > 1 || !g_hivefs_lock_ready) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock[which]);
	result = hivefs_read_value_locked(which, hive_name, key, value_name,
					  buf, bufsize, bytes_read);
	rw_runlock(&g_hivefs_lock[which]);
	return (result);
}

int
hivefs_enum_entry(u32 which, const char *hive_name, const char *key, u32 index,
		  u32 *kind, u32 *type, u32 *size, char *name, u32 name_size)
{
	int result;

	if (which > 1 || !g_hivefs_lock_ready) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock[which]);
	result = hivefs_enum_entry_locked(which, hive_name, key, index, kind,
					  type, size, name, name_size);
	rw_runlock(&g_hivefs_lock[which]);
	return (result);
}

int
hivefs_generation(u32 which, const char *name, u64 *generation)
{
	int result;

	if (which > 1 || !g_hivefs_lock_ready) {
		return (-API_ERR_BAD_VALUE);
	}
	rw_rlock(&g_hivefs_lock[which]);
	result = hivefs_generation_locked(which, name, generation);
	rw_runlock(&g_hivefs_lock[which]);
	return (result);
}

int
hivefs_load_store(u32 which, const char *path)
{
	hivefs_write_t write;
	int error;

	error = hivefs_writer_enter(which, &write);
	if (error != 0) {
		return (error);
	}
	error = hivefs_load_store_locked(&write, path, 0);
	return (hivefs_writer_leave(&write, error));
}

int
hivefs_ensure_store(u32 which, const char *path)
{
	hivefs_write_t write;
	int error, loaded;

	if (which > 1 || !g_hivefs_lock_ready ||
	    path == NULL || path[0] != '/') {
		return (-API_ERR_BAD_VALUE);
	}
	/* Opening an initialized store must not wait for a disk writer. */
	rw_rlock(&g_hivefs_lock[which]);
	loaded = g_hivefs[which].store_loaded &&
	    strcmp(g_hivefs[which].store_path, path) == 0;
	rw_runlock(&g_hivefs_lock[which]);
	if (loaded) {
		return (0);
	}
	error = hivefs_writer_enter(which, &write);
	if (error != 0) {
		return (error);
	}
	if (g_hivefs[which].store_loaded &&
	    strcmp(g_hivefs[which].store_path, path) == 0) {
		return (hivefs_writer_leave(&write, 0));
	}
	error = hivefs_load_store_locked(&write, path, 1);
	return (hivefs_writer_leave(&write, error));
}


int
hivefs_sync(u32 which)
{
	hivefs_write_t write;
	int error;

	error = hivefs_begin(which, &write);
	if (error != 0) {
		return (error);
	}
	return (hivefs_finish(&write, 0));
}
