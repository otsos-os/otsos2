/* !DEFINES!

$define %type struct cm_update as opaque record
$define %func hivefs_set_values as function with args u32, const char *, const
	char *, const struct cm_update *, u32
$define %func hivefs_create_values as function with args u32, const char *,
	const char *, const struct cm_update *, u32
$define %func hivefs_reset as procedure with args u32
$define %func hivefs_load_pack as function with args u32, const void *, u32
$define %func hivefs_is_loaded as function with args u32
$define %func hivefs_set_store_path as function with args u32, const char *
$define %func hivefs_load_store as function with args u32, const char *
$define %func hivefs_ensure_store as function with args u32, const char *
$define %func hivefs_sync as function with args u32
$define %func hivefs_create_key as function with args u32, const char *, const
	char *
$define %func hivefs_delete_key as function with args u32, const char *, const
	char *
$define %func hivefs_set_value as function with args u32, const char *, const
	char *, const char *, u32, const void *, u32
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
$define %func hivefs_foreach_key as function with args u32, const char *, const
	char *, int (*)(const char *, void *), void *
$define %func hivefs_generation as function with args u32, const char *, u64 *

*/

/* !SPACE!

$space %export hivefs_set_values
$space %export hivefs_create_values
$space %export hivefs_reset
$space %export hivefs_load_pack
$space %export hivefs_is_loaded
$space %export hivefs_set_store_path
$space %export hivefs_load_store
$space %export hivefs_ensure_store
$space %export hivefs_sync
$space %export hivefs_create_key
$space %export hivefs_delete_key
$space %export hivefs_set_value
$space %export hivefs_delete_value
$space %export hivefs_value_info
$space %export hivefs_access_info
$space %export hivefs_hive_name
$space %export hivefs_key_exists
$space %export hivefs_read_value
$space %export hivefs_enum_entry
$space %export hivefs_foreach_key
$space %export hivefs_generation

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

#ifndef KERNEL_DRIVERS_FS_HIVEFS_HIVEFS_H
#define KERNEL_DRIVERS_FS_HIVEFS_HIVEFS_H

#include <mlibc/mlibc.h>

struct cm_update;
int
hivefs_set_values(u32 which, const char *hive, const char *key,
		  const struct cm_update *updates, u32 count);
int
hivefs_create_values(u32 which, const char *hive, const char *key,
		     const struct cm_update *updates, u32 count);

#define HIVEFS_TYPE_STRING 1
#define HIVEFS_TYPE_BOOL 2
#define HIVEFS_TYPE_I32 3
#define HIVEFS_TYPE_U32 4
#define HIVEFS_TYPE_U64 5
#define HIVEFS_TYPE_IPV4 6
#define HIVEFS_TYPE_BYTES 7
#define HIVEFS_TYPE_MULTI_STRING 8

#define HIVEFS_ACCESS_INHERIT 0
#define HIVEFS_ACCESS_USER 1
#define HIVEFS_ACCESS_KUSR 2
#define HIVEFS_ACCESS_MASK 0x3
#define HIVEFS_ACCESS_READ_SHIFT 16
#define HIVEFS_ACCESS_ADD_SHIFT 18
#define HIVEFS_ACCESS_EDIT_SHIFT 20
#define HIVEFS_ACCESS_DEFAULT                               \
	((HIVEFS_ACCESS_USER << HIVEFS_ACCESS_READ_SHIFT) | \
	 (HIVEFS_ACCESS_KUSR << HIVEFS_ACCESS_ADD_SHIFT) |  \
	 (HIVEFS_ACCESS_KUSR << HIVEFS_ACCESS_EDIT_SHIFT))

void
hivefs_reset(u32 which);
int
hivefs_load_pack(u32 which, const void *data, u32 size);
int
hivefs_is_loaded(u32 which);
int
hivefs_set_store_path(u32 which, const char *path);
int
hivefs_load_store(u32 which, const char *path);
/* Load or create once, serialized with every writer of this store. */
int
hivefs_ensure_store(u32 which, const char *path);
int
hivefs_sync(u32 which);
int
hivefs_create_key(u32 which, const char *hive, const char *key);
int
hivefs_delete_key(u32 which, const char *hive, const char *key);
int
hivefs_set_value(u32 which, const char *hive, const char *key,
		 const char *value, u32 type, const void *data, u32 size);
int
hivefs_delete_value(u32 which, const char *hive, const char *key,
		    const char *value);
int
hivefs_value_info(u32 which, const char *hive, const char *key,
		  const char *value, u32 *type, u32 *size);
int
hivefs_access_info(u32 which, const char *hive, const char *key,
		   const char *value, u32 *flags);
int
hivefs_hive_name(u32 which, u32 index, char *out, u32 out_size);
int
hivefs_key_exists(u32 which, const char *hive, const char *key);
int
hivefs_read_value(u32 which, const char *hive, const char *key,
		  const char *value, void *buf, u32 bufsize, u32 *bytes_read);
int
hivefs_enum_entry(u32 which, const char *hive, const char *key, u32 index,
		  u32 *kind, u32 *type, u32 *size, char *name, u32 name_size);
int
hivefs_foreach_key(u32 which, const char *hive, const char *key,
		   int (*cb)(const char *name, void *ctx), void *ctx);
int
hivefs_generation(u32 which, const char *hive, u64 *generation);

#endif
