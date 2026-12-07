/* !DEFINES!

$define %type struct cm_consumer as fields used, id, update, name
$define %type cm_consumer_t as struct cm_consumer
$define %func cm_str_copy as procedure with args char *dst, u32 size, const char
	*src
$define %func cm_read_exact as function with args u32 which, const char *hive,
	const char *key, const char *value, u8 *buf, u32 size
$define %func cm_access_get as function with args u32 flags, u32 op
$define %func cm_access_allowed as function with args u32 level, int is_kusr
$define %func cm_load_system_store as function with args void
$define %func cm_load_user_store as function with args void
$define %func cm_init as function with args void
$define %func cm_is_initialized as function with args void
$define %func cm_key_exists as function with args u32 which, const char *hive,
	const char *key
$define %func cm_value_info as function with args u32 which, const char *hive,
	const char *key, const char *value, u32 *type, u32 *size
$define %func cm_enum_entry as function with args u32 which, const char *hive,
	const char *key, u32 index, cm_entry_t *entry
$define %func cm_enum_hive as function with args u32 which, u32 index, cm_hive_t
	*hive, int is_kusr
$define %func cm_check_access as function with args u32 which, const char *hive,
	const char *key, const char *value, u32 op, int is_kusr
$define %func cm_register_consumer as function with args u32 id, const char
	*name, cm_consumer_update_t update
$define %func cm_update_consumer as function with args u32 id, u32 flags
$define %func cm_update_consumer_user as function with args u32 id, u32 flags,
	int is_kusr
$define %func cm_foreach_key as function with args u32 which, const char *hive,
	const char *key, cm_key_cb cb, void *ctx
$define %func cm_read_value as function with args u32 which, const char *hive,
	const char *key, const char *value, void *buf, u32 bufsize, u32
	*bytes_read
$define %func cm_get_bool as function with args u32 which, const char *hive,
	const char *key, const char *value, int *out
$define %func cm_get_i32 as function with args u32 which, const char *hive,
	const char *key, const char *value, s32 *out
$define %func cm_get_u32 as function with args u32 which, const char *hive,
	const char *key, const char *value, u32 *out
$define %func cm_get_u64 as function with args u32 which, const char *hive,
	const char *key, const char *value, u64 *out
$define %func cm_get_ipv4 as function with args u32 which, const char *hive,
	const char *key, const char *value, u32 *out
$define %func cm_get_string as function with args u32 which, const char *hive,
	const char *key, const char *value, char *out, u32 out_size
$define %func cm_create_key as function with args u32 which, const char *hive,
	const char *key
$define %func cm_delete_key as function with args u32 which, const char *hive,
	const char *key
$define %func cm_set_value as function with args u32 which, const char *hive,
	const char *key, const char *value, u32 type, const void *data, u32 size
$define %func cm_delete_value as function with args u32 which, const char *hive,
	const char *key, const char *value
$define %func cm_set_bool as function with args u32 which, const char *hive,
	const char *key, const char *value, int val
$define %func cm_set_i32 as function with args u32 which, const char *hive,
	const char *key, const char *value, s32 val
$define %func cm_set_u32 as function with args u32 which, const char *hive,
	const char *key, const char *value, u32 val
$define %func cm_set_u64 as function with args u32 which, const char *hive,
	const char *key, const char *value, u64 val
$define %func cm_set_ipv4 as function with args u32 which, const char *hive,
	const char *key, const char *value, u32 val
$define %func cm_set_string as function with args u32 which, const char *hive,
	const char *key, const char *value, const char *val
$define %func cm_get_bool_default as function with args u32 which, const char
	*hive, const char *key, const char *value, int default_val
$define %func cm_get_i32_default as function with args u32 which, const char
	*hive, const char *key, const char *value, s32 default_val
$define %func cm_get_u32_default as function with args u32 which, const char
	*hive, const char *key, const char *value, u32 default_val
$define %func cm_get_ipv4_default as function with args u32 which, const char
	*hive, const char *key, const char *value, u32 default_val
$define %func cm_get_string_default as function with args u32 which, const char
	*hive, const char *key, const char *value, char *out, u32 out_size,
	const char *default_val
$define %func cm_generation as function with args u32 which, const char *hive,
	u64 *generation
$define %func cm_set_values as function with args u32 which, const char *hive,
	const char *key, const cm_update_t *updates, u32 count
$define %func cm_create_values as function with args u32 which, const char
	*hive, const char *key, const cm_update_t *updates, u32 count

*/

/* !SPACE!

$space %internal cm_str_copy
$space %internal cm_read_exact
$space %internal cm_access_get
$space %internal cm_access_allowed
$space %internal cm_load_system_store
$space %export cm_load_user_store
$space %export cm_init
$space %export cm_is_initialized
$space %export cm_key_exists
$space %export cm_value_info
$space %export cm_enum_entry
$space %export cm_enum_hive
$space %export cm_check_access
$space %export cm_register_consumer
$space %export cm_update_consumer
$space %export cm_update_consumer_user
$space %export cm_foreach_key
$space %export cm_read_value
$space %export cm_get_bool
$space %export cm_get_i32
$space %export cm_get_u32
$space %export cm_get_u64
$space %export cm_get_ipv4
$space %export cm_get_string
$space %export cm_create_key
$space %export cm_delete_key
$space %export cm_set_value
$space %export cm_delete_value
$space %export cm_set_bool
$space %export cm_set_i32
$space %export cm_set_u32
$space %export cm_set_u64
$space %export cm_set_ipv4
$space %export cm_set_string
$space %export cm_get_bool_default
$space %export cm_get_i32_default
$space %export cm_get_u32_default
$space %export cm_get_ipv4_default
$space %export cm_get_string_default
$space %export cm_generation
$space %export cm_set_values
$space %export cm_create_values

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

/* configuration mananger */
#include <kernel/api/errno.h>
#include <kernel/cm/cm.h>
#include <kernel/drivers/fs/hivefs/hivefs.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

#define CM_STORE_PATH "/conf/registry.hpk"
#define CM_USER_STORE_PATH "/usr/conf/registry.hpk"
#define CM_MAX_CONSUMERS 16

typedef struct cm_consumer {
	int used;
	u32 id;
	cm_consumer_update_t update;
	char name[32];
} cm_consumer_t;

static int g_cm_initialized;
static cm_consumer_t g_cm_consumers[CM_MAX_CONSUMERS];

static void
cm_str_copy(char *dst, u32 size, const char *src)
{
	u32 i;

	if (!dst || size == 0) {
		return;
	}
	if (!src) {
		src = "";
	}
	for (i = 0; i + 1 < size && src[i] != '\0'; i++) {
		dst[i] = src[i];
	}
	dst[i] = '\0';
}

static int
cm_read_exact(u32 which, const char *hive, const char *key, const char *value,
	      u8 *buf, u32 size)
{
	u32 got;
	int ret;

	got = 0;
	ret = cm_read_value(which, hive, key, value, buf, size, &got);
	if (ret != 0) {
		return (ret);
	}
	if (got != size) {
		return (-API_ERR_BAD_VALUE);
	}
	return (0);
}

static u32
cm_access_get(u32 flags, u32 op)
{
	u32 shift;

	switch (op) {
	case CM_ACCESS_READ:
		shift = HIVEFS_ACCESS_READ_SHIFT;
		break;
	case CM_ACCESS_ADD:
		shift = HIVEFS_ACCESS_ADD_SHIFT;
		break;
	case CM_ACCESS_EDIT:
		shift = HIVEFS_ACCESS_EDIT_SHIFT;
		break;
	default:
		return (HIVEFS_ACCESS_INHERIT);
	}
	return ((flags >> shift) & HIVEFS_ACCESS_MASK);
}

static int
cm_access_allowed(u32 level, int is_kusr)
{
	if (level == HIVEFS_ACCESS_USER) {
		return (1);
	}
	if (level == HIVEFS_ACCESS_KUSR && is_kusr) {
		return (1);
	}
	return (0);
}

static int
cm_load_system_store(void)
{
	int error;

	if (!vfs_is_initialized()) {
		return (0);
	}
	error = vfs_mkdir("/conf");
	if (error != 0 && error != -API_ERR_EXISTS) {
		return (error);
	}
	return (hivefs_ensure_store(0, CM_STORE_PATH));
}

int
cm_load_user_store(void)
{
	if (!g_cm_initialized || !vfs_is_initialized()) {
		return (-API_ERR_NOT_FOUND);
	}
	return (hivefs_ensure_store(1, CM_USER_STORE_PATH));
}

int
cm_init(void)
{
	int ret, was_initialized;

	if (!hivefs_is_loaded(0)) {
		return (-API_ERR_NOT_FOUND);
	}

	was_initialized = g_cm_initialized;
	g_cm_initialized = 1;

	ret = cm_load_system_store();
	if (ret != 0) {
		return (ret);
	}

	if (!was_initialized) {
		drivers_log("[CM] registry ready\n");
	}
	return (0);
}

int
cm_is_initialized(void)
{
	return (g_cm_initialized);
}

int
cm_key_exists(u32 which, const char *hive, const char *key)
{
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	return (hivefs_key_exists(which, hive, key));
}

int
cm_value_info(u32 which, const char *hive, const char *key, const char *value,
	      u32 *type, u32 *size)
{
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	return (hivefs_value_info(which, hive, key, value, type, size));
}

int
cm_enum_entry(u32 which, const char *hive, const char *key, u32 index,
	      cm_entry_t *entry)
{
	char name[32];
	u32 kind, type, size;
	int ret;

	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	if (!entry) {
		return (-API_ERR_BAD_VALUE);
	}

	memset(name, 0, sizeof(name));
	kind = 0;
	type = 0;
	size = 0;
	ret = hivefs_enum_entry(which, hive, key, index, &kind, &type, &size,
				name, sizeof(name));
	if (ret <= 0) {
		return (ret);
	}

	memset(entry, 0, sizeof(*entry));
	cm_str_copy(entry->name, sizeof(entry->name), name);
	entry->kind = kind;
	entry->type = type;
	entry->size = size;
	return (1);
}

int
cm_enum_hive(u32 which, u32 index, cm_hive_t *hive, int is_kusr)
{
	char name[32];
	u32 access;
	int ret;
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	if (!hive) {
		return (-API_ERR_BAD_VALUE);
	}

	memset(name, 0, sizeof(name));
	ret = hivefs_hive_name(which, index, name, sizeof(name));
	if (ret <= 0) {
		return (ret);
	}

	access = 0;
	if (cm_check_access(which, name, "", NULL, CM_ACCESS_READ, is_kusr) ==
	    0) {
		access |= CM_HIVE_CAN_READ;
	}
	if (cm_check_access(which, name, "", NULL, CM_ACCESS_ADD, is_kusr) ==
	    0) {
		access |= CM_HIVE_CAN_ADD;
	}
	if (cm_check_access(which, name, "", NULL, CM_ACCESS_EDIT, is_kusr) ==
	    0) {
		access |= CM_HIVE_CAN_EDIT;
	}

	memset(hive, 0, sizeof(*hive));
	hive->access = access;
	cm_str_copy(hive->name, sizeof(hive->name), name);
	return (1);
}

int
cm_check_access(u32 which, const char *hive, const char *key, const char *value,
		u32 op, int is_kusr)
{
	u32 flags, level;
	int ret;

	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	if (op != CM_ACCESS_READ && op != CM_ACCESS_ADD &&
	    op != CM_ACCESS_EDIT) {
		return (-API_ERR_BAD_VALUE);
	}

	flags = 0;
	ret = hivefs_access_info(which, hive, key, value, &flags);
	if (ret != 0) {
		return (ret);
	}
	level = cm_access_get(flags, op);
	if (cm_access_allowed(level, is_kusr)) {
		return (0);
	}
	return (-API_ERR_PERM);
}

int
cm_register_consumer(u32 id, const char *name, cm_consumer_update_t update)
{
	cm_consumer_t *consumer;
	int i;

	if (id == 0 || !update) {
		return (-API_ERR_BAD_VALUE);
	}

	for (i = 0; i < CM_MAX_CONSUMERS; i++) {
		consumer = &g_cm_consumers[i];
		if (consumer->used && consumer->id == id) {
			consumer->update = update;
			cm_str_copy(consumer->name, sizeof(consumer->name),
				    name);
			return (0);
		}
	}

	for (i = 0; i < CM_MAX_CONSUMERS; i++) {
		consumer = &g_cm_consumers[i];
		if (!consumer->used) {
			memset(consumer, 0, sizeof(*consumer));
			consumer->used = 1;
			consumer->id = id;
			consumer->update = update;
			cm_str_copy(consumer->name, sizeof(consumer->name),
				    name);
			return (0);
		}
	}
	return (-API_ERR_NO_SPACE);
}

int
cm_update_consumer(u32 id, u32 flags)
{
	cm_consumer_t *consumer;
	int i;

	if (id == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	for (i = 0; i < CM_MAX_CONSUMERS; i++) {
		consumer = &g_cm_consumers[i];
		if (!consumer->used || consumer->id != id) {
			continue;
		}
		if (!consumer->update) {
			return (-API_ERR_BAD_VALUE);
		}
		return (consumer->update(flags));
	}
	return (-API_ERR_NOT_FOUND);
}

int
cm_update_consumer_user(u32 id, u32 flags, int is_kusr)
{
	if (!is_kusr) {
		return (-API_ERR_PERM);
	}
	return (cm_update_consumer(id, flags));
}

int
cm_foreach_key(u32 which, const char *hive, const char *key, cm_key_cb cb,
	       void *ctx)
{
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	if (!cb) {
		return (-API_ERR_BAD_VALUE);
	}
	return (hivefs_foreach_key(which, hive, key, cb, ctx));
}

int
cm_read_value(u32 which, const char *hive, const char *key, const char *value,
	      void *buf, u32 bufsize, u32 *bytes_read)
{
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	if (!bytes_read || (!buf && bufsize != 0)) {
		return (-API_ERR_BAD_VALUE);
	}
	*bytes_read = 0;
	return (hivefs_read_value(which, hive, key, value, buf, bufsize,
				  bytes_read));
}

int
cm_get_bool(u32 which, const char *hive, const char *key, const char *value,
	    int *out)
{
	u8 buf[1];
	int ret;

	if (!out) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = cm_read_exact(which, hive, key, value, buf, sizeof(buf));
	if (ret != 0) {
		return (ret);
	}
	*out = buf[0] ? 1 : 0;
	return (0);
}

int
cm_get_i32(u32 which, const char *hive, const char *key, const char *value,
	   s32 *out)
{
	u32 val;
	int ret;

	if (!out) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = cm_get_u32(which, hive, key, value, &val);
	if (ret != 0) {
		return (ret);
	}
	*out = (s32)val;
	return (0);
}

int
cm_get_u32(u32 which, const char *hive, const char *key, const char *value,
	   u32 *out)
{
	u8 buf[4];
	int ret;

	if (!out) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = cm_read_exact(which, hive, key, value, buf, sizeof(buf));
	if (ret != 0) {
		return (ret);
	}
	*out = ((u32)buf[0]) | ((u32)buf[1] << 8) | ((u32)buf[2] << 16) |
	       ((u32)buf[3] << 24);
	return (0);
}

int
cm_get_u64(u32 which, const char *hive, const char *key, const char *value,
	   u64 *out)
{
	u8 buf[8];
	int ret;

	if (!out) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = cm_read_exact(which, hive, key, value, buf, sizeof(buf));
	if (ret != 0) {
		return (ret);
	}
	*out = ((u64)buf[0]) | ((u64)buf[1] << 8) | ((u64)buf[2] << 16) |
	       ((u64)buf[3] << 24) | ((u64)buf[4] << 32) | ((u64)buf[5] << 40) |
	       ((u64)buf[6] << 48) | ((u64)buf[7] << 56);
	return (0);
}

int
cm_get_ipv4(u32 which, const char *hive, const char *key, const char *value,
	    u32 *out)
{
	u8 buf[4];
	int ret;

	if (!out) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = cm_read_exact(which, hive, key, value, buf, sizeof(buf));
	if (ret != 0) {
		return (ret);
	}
	*out = ((u32)buf[0] << 24) | ((u32)buf[1] << 16) | ((u32)buf[2] << 8) |
	       (u32)buf[3];
	return (0);
}

int
cm_get_string(u32 which, const char *hive, const char *key, const char *value,
	      char *out, u32 out_size)
{
	u32 got;
	int ret;

	if (!out || out_size == 0) {
		return (-API_ERR_BAD_VALUE);
	}

	got = 0;
	ret = cm_read_value(which, hive, key, value, out, out_size - 1, &got);
	if (ret != 0) {
		out[0] = '\0';
		return (ret);
	}
	out[got] = '\0';
	return (0);
}

int
cm_create_key(u32 which, const char *hive, const char *key)
{
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	return (hivefs_create_key(which, hive, key));
}

int
cm_delete_key(u32 which, const char *hive, const char *key)
{
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	return (hivefs_delete_key(which, hive, key));
}

int
cm_set_value(u32 which, const char *hive, const char *key, const char *value,
	     u32 type, const void *data, u32 size)
{
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	return (hivefs_set_value(which, hive, key, value, type, data, size));
}

int
cm_delete_value(u32 which, const char *hive, const char *key, const char *value)
{
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	return (hivefs_delete_value(which, hive, key, value));
}

int
cm_set_bool(u32 which, const char *hive, const char *key, const char *value,
	    int val)
{
	u8 buf[1];

	buf[0] = val ? 1 : 0;
	return (cm_set_value(which, hive, key, value, HIVEFS_TYPE_BOOL, buf,
			     sizeof(buf)));
}

int
cm_set_i32(u32 which, const char *hive, const char *key, const char *value,
	   s32 val)
{
	u8 buf[4];
	u32 uval;

	uval = (u32)val;
	buf[0] = (u8)(uval & 0xFF);
	buf[1] = (u8)((uval >> 8) & 0xFF);
	buf[2] = (u8)((uval >> 16) & 0xFF);
	buf[3] = (u8)((uval >> 24) & 0xFF);
	return (cm_set_value(which, hive, key, value, HIVEFS_TYPE_I32, buf,
			     sizeof(buf)));
}

int
cm_set_u32(u32 which, const char *hive, const char *key, const char *value,
	   u32 val)
{
	u8 buf[4];

	buf[0] = (u8)(val & 0xFF);
	buf[1] = (u8)((val >> 8) & 0xFF);
	buf[2] = (u8)((val >> 16) & 0xFF);
	buf[3] = (u8)((val >> 24) & 0xFF);
	return (cm_set_value(which, hive, key, value, HIVEFS_TYPE_U32, buf,
			     sizeof(buf)));
}

int
cm_set_u64(u32 which, const char *hive, const char *key, const char *value,
	   u64 val)
{
	u8 buf[8];

	buf[0] = (u8)(val & 0xFF);
	buf[1] = (u8)((val >> 8) & 0xFF);
	buf[2] = (u8)((val >> 16) & 0xFF);
	buf[3] = (u8)((val >> 24) & 0xFF);
	buf[4] = (u8)((val >> 32) & 0xFF);
	buf[5] = (u8)((val >> 40) & 0xFF);
	buf[6] = (u8)((val >> 48) & 0xFF);
	buf[7] = (u8)((val >> 56) & 0xFF);
	return (cm_set_value(which, hive, key, value, HIVEFS_TYPE_U64, buf,
			     sizeof(buf)));
}

int
cm_set_ipv4(u32 which, const char *hive, const char *key, const char *value,
	    u32 val)
{
	u8 buf[4];

	buf[0] = (u8)((val >> 24) & 0xFF);
	buf[1] = (u8)((val >> 16) & 0xFF);
	buf[2] = (u8)((val >> 8) & 0xFF);
	buf[3] = (u8)(val & 0xFF);
	return (cm_set_value(which, hive, key, value, HIVEFS_TYPE_IPV4, buf,
			     sizeof(buf)));
}

int
cm_set_string(u32 which, const char *hive, const char *key, const char *value,
	      const char *val)
{
	if (!val) {
		return (-API_ERR_BAD_VALUE);
	}
	return (cm_set_value(which, hive, key, value, HIVEFS_TYPE_STRING, val,
			     (u32)strlen(val)));
}

int
cm_get_bool_default(u32 which, const char *hive, const char *key,
		    const char *value, int default_val)
{
	int ret, out;

	out = default_val;
	ret = cm_get_bool(which, hive, key, value, &out);
	if (ret != 0) {
		return (default_val ? 1 : 0);
	}
	return (out ? 1 : 0);
}

s32
cm_get_i32_default(u32 which, const char *hive, const char *key,
		   const char *value, s32 default_val)
{
	s32 out;
	int ret;

	out = default_val;
	ret = cm_get_i32(which, hive, key, value, &out);
	if (ret != 0) {
		return (default_val);
	}
	return (out);
}

u32
cm_get_u32_default(u32 which, const char *hive, const char *key,
		   const char *value, u32 default_val)
{
	u32 out;
	int ret;

	out = default_val;
	ret = cm_get_u32(which, hive, key, value, &out);
	if (ret != 0) {
		return (default_val);
	}
	return (out);
}

u32
cm_get_ipv4_default(u32 which, const char *hive, const char *key,
		    const char *value, u32 default_val)
{
	u32 out;
	int ret;

	out = default_val;
	ret = cm_get_ipv4(which, hive, key, value, &out);
	if (ret != 0) {
		return (default_val);
	}
	return (out);
}

int
cm_get_string_default(u32 which, const char *hive, const char *key,
		      const char *value, char *out, u32 out_size,
		      const char *default_val)
{
	int ret;

	if (!out || out_size == 0) {
		return (-API_ERR_BAD_VALUE);
	}

	ret = cm_get_string(which, hive, key, value, out, out_size);
	if (ret != 0) {
		cm_str_copy(out, out_size, default_val);
	}
	return (ret);
}

int
cm_generation(u32 which, const char *hive, u64 *generation)
{
	if (!g_cm_initialized || which > 1 || generation == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	return (hivefs_generation(which, hive, generation));
}

int
cm_set_values(u32 which, const char *hive, const char *key,
	      const cm_update_t *updates, u32 count)
{
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	return (hivefs_set_values(which, hive, key, updates, count));
}

int
cm_create_values(u32 which, const char *hive, const char *key,
		 const cm_update_t *updates, u32 count)
{
	if (!g_cm_initialized) {
		return (-API_ERR_NOT_FOUND);
	}
	return (hivefs_create_values(which, hive, key, updates, count));
}
