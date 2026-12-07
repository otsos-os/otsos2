/* !DEFINES!

$define %func api_reg_copy_string as function with args const char *, int
$define %func api_reg_flags_valid as function with args u32
$define %func api_reg_type_valid as function with args u32
$define %func api_reg_is_kusr as function with args void
$define %func api_reg_get_entity as function with args int, entity_id_t *, u32 *
$define %func api_reg_object_hive as function with args entity_id_t
$define %func api_reg_object_key as function with args entity_id_t
$define %func api_reg_object_which as function with args entity_id_t
$define %func api_reg_join_key as function with args const char *, const char *,
	char *, u32
$define %func api_reg_parent_key as function with args const char *, char *, u32
$define %func api_reg_check_write_open as function with args u32, const char *,
	const char *, int
$define %func api_reg_install as function with args const char *, const char *,
	u32, u32
$define %func api_reg_open as function with args const char *, const char *,
	u32, u32
$define %func api_reg_close as function with args int
$define %func api_reg_get as function with args int, struct api_reg_value *
$define %func api_reg_set as function with args int, const struct api_reg_value
	*
$define %func api_reg_create_key as function with args int, const char *
$define %func api_reg_delete_key as function with args int, const char *
$define %func api_reg_delete_value as function with args int, const char *
$define %func api_reg_enum as function with args int, struct api_reg_entry *
$define %func api_reg_enum_hives as function with args struct api_reg_hive *
$define %func api_reg_upd as function with args u32
$define %func api_reg_generation as function with args int, u64 *
$define %func api_reg_write_values as function with args entity_id_t, const char
	*, const struct api_reg_value *, u32, int
$define %func api_reg_set_many as function with args int, const struct
	api_reg_value *, u32
$define %func api_reg_create_values as function with args int, const char *,
	const struct api_reg_value *, u32

*/

/* !SPACE!

$space %internal api_reg_copy_string
$space %internal api_reg_flags_valid
$space %internal api_reg_type_valid
$space %internal api_reg_is_kusr
$space %internal api_reg_get_entity
$space %internal api_reg_object_hive
$space %internal api_reg_object_key
$space %internal api_reg_object_which
$space %internal api_reg_join_key
$space %internal api_reg_parent_key
$space %internal api_reg_check_write_open
$space %internal api_reg_install
$space %export api_reg_open
$space %export api_reg_close
$space %export api_reg_get
$space %export api_reg_set
$space %export api_reg_create_key
$space %export api_reg_delete_key
$space %export api_reg_delete_value
$space %export api_reg_enum
$space %export api_reg_enum_hives
$space %export api_reg_upd
$space %export api_reg_generation
$space %internal api_reg_write_values
$space %export api_reg_set_many
$space %export api_reg_create_values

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

#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/cm/cm.h>
#include <kernel/entity/entity.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

#define API_REG_MAX_STRING 256
#define API_REG_MAX_VALUE_SIZE (64 * 1024)

static char *
api_reg_copy_string(const char *src, int allow_null)
{
	char *buf;

	if (src == NULL && !allow_null) {
		return (NULL);
	}
	buf = kmem_calloc(API_REG_MAX_STRING, 1);
	if (buf != NULL && src != NULL &&
	    copyinstr(src, buf, API_REG_MAX_STRING) != 0) {
		kmem_free(buf);
		return (NULL);
	}
	return (buf);
}

static int
api_reg_flags_valid(u32 flags)
{
	u32 known;

	known = API_REG_OPEN_READ | API_REG_OPEN_WRITE | API_REG_OPEN_CREATE;
	if ((flags & ~known) != 0) {
		return (0);
	}
	if ((flags & (API_REG_OPEN_READ | API_REG_OPEN_WRITE)) == 0) {
		return (0);
	}
	if ((flags & API_REG_OPEN_CREATE) &&
	    (flags & API_REG_OPEN_WRITE) == 0) {
		return (0);
	}
	return (1);
}

static int
api_reg_type_valid(u32 type)
{
	return (type >= API_REG_TYPE_STRING &&
		type <= API_REG_TYPE_MULTI_STRING);
}

static int
api_reg_is_kusr(void)
{
	process_t *proc;

	proc = process_current();
	return (proc != NULL && proc->kusr_auth ? 1 : 0);
}

static int
api_reg_get_entity(int handle, entity_id_t *id, u32 *flags)
{
	process_t *proc;
	u32 access;
	int ret;

	if (!id) {
		return (-API_ERR_BAD_VALUE);
	}
	*id = 0;
	if (flags) {
		*flags = 0;
	}
	proc = process_current();
	ret = entity_handle_lookup(proc, handle, id, &access);
	if (ret != 0) {
		return (-API_ERR_BAD_HANDLE);
	}
	if (entity_arch(*id) != ENTITY_ARCH_REG) {
		return (-API_ERR_BAD_HANDLE);
	}
	if (flags) {
		*flags = access;
	}
	return (0);
}

static const char *
api_reg_object_hive(entity_id_t id)
{
	char *buf;

	buf = (char *)entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (!buf) {
		return ("");
	}
	return (buf);
}

static const char *
api_reg_object_key(entity_id_t id)
{
	char *buf;

	buf = (char *)entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (!buf) {
		return ("");
	}
	return (buf + strlen(buf) + 1);
}

static u32
api_reg_object_which(entity_id_t id)
{
	s32 val;

	if (entity_io_i32(id, ENTITY_IO_I32_FLAGS, &val) != 0) {
		return (0);
	}
	return ((u32)val);
}

static int
api_reg_join_key(const char *base, const char *child, char *out, u32 out_size)
{
	u32 base_len, child_len, need;

	if (!base || !child || child[0] == '\0' || !out || out_size == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	base_len = (u32)strlen(base);
	child_len = (u32)strlen(child);
	need = child_len + 1;
	if (base_len != 0) {
		need += base_len + 1;
	}
	if (need > out_size) {
		return (-API_ERR_TOO_BIG);
	}
	out[0] = '\0';
	if (base_len != 0) {
		strcpy(out, base);
		strcat(out, ".");
	}
	strcat(out, child);
	return (0);
}

static int
api_reg_parent_key(const char *key, char *out, u32 out_size)
{
	u32 i, len, parent_len;

	if (!out || out_size == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	out[0] = '\0';
	if (!key || key[0] == '\0') {
		return (0);
	}
	len = (u32)strlen(key);
	parent_len = 0;
	for (i = len; i > 0; i--) {
		if (key[i - 1] == '.' || key[i - 1] == '/' ||
		    key[i - 1] == '\\') {
			parent_len = i - 1;
			break;
		}
	}
	if (parent_len == 0) {
		return (0);
	}
	if (parent_len >= out_size) {
		return (-API_ERR_TOO_BIG);
	}
	memcpy(out, key, parent_len);
	out[parent_len] = '\0';
	return (0);
}

static int
api_reg_check_write_open(u32 which, const char *hive, const char *key,
			 int is_kusr)
{
	int add_ret, edit_ret;

	add_ret =
	    cm_check_access(which, hive, key, NULL, CM_ACCESS_ADD, is_kusr);
	if (add_ret == 0) {
		return (0);
	}
	edit_ret =
	    cm_check_access(which, hive, key, NULL, CM_ACCESS_EDIT, is_kusr);
	if (edit_ret == 0) {
		return (0);
	}
	if (add_ret == -API_ERR_PERM || edit_ret == -API_ERR_PERM) {
		return (-API_ERR_PERM);
	}
	return (edit_ret);
}

static int
api_reg_install(const char *hive, const char *key, u32 flags, u32 which)
{
	entity_id_t id;
	char *buf;
	u32 hive_len, key_len, access;
	int handle;

	hive_len = (u32)strlen(hive);
	key_len = (u32)strlen(key);
	if (hive_len == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if (hive_len + 1 + key_len + 1 > 256) {
		return (-API_ERR_TOO_BIG);
	}
	id = entity_io_create_raw(ENTITY_ARCH_REG, 0);
	if (id == 0) {
		return (-API_ERR_NO_MEMORY);
	}
	buf = (char *)kmem_calloc(hive_len + 1 + key_len + 1, 1);
	if (!buf) {
		entity_destroy(id);
		return (-API_ERR_NO_MEMORY);
	}
	memcpy(buf, hive, hive_len);
	memcpy(buf + hive_len + 1, key, key_len);
	entity_io_set_ptr(id, ENTITY_IO_PTR_BACKING, buf);
	entity_io_set_i32(id, ENTITY_IO_I32_FLAGS, (s32)which);
	access = 0;
	if (flags & API_REG_OPEN_READ) {
		access |= ENTITY_ACCESS_READ;
	}
	if (flags & API_REG_OPEN_WRITE) {
		access |= ENTITY_ACCESS_WRITE;
	}
	handle = entity_io_attach(id, access);
	if (handle < 0) {
		entity_destroy(id);
		return (handle);
	}
	return (handle);
}

int
api_reg_open(const char *uhive, const char *ukey, u32 flags, u32 which)
{
	char parent[256];
	char *hive, *key;
	int is_kusr, ret;

	if (!api_reg_flags_valid(flags)) {
		return (-API_ERR_BAD_VALUE);
	}
	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	if (which == 1) {
		ret = cm_load_user_store();
		if (ret != 0) {
			return (ret);
		}
	}
	hive = api_reg_copy_string(uhive, 0);
	key = api_reg_copy_string(ukey, 1);
	if (!hive || !key) {
		if (hive) {
			kmem_free(hive);
		}
		if (key) {
			kmem_free(key);
		}
		return (-API_ERR_BAD_ADDR);
	}
	is_kusr = api_reg_is_kusr();
	ret = cm_key_exists(which, hive, key);
	if (ret != 0 && (flags & API_REG_OPEN_CREATE) && key[0] != '\0') {
		ret = api_reg_parent_key(key, parent, sizeof(parent));
		if (ret == 0) {
			ret = cm_check_access(which, hive, parent, NULL,
					      CM_ACCESS_ADD, is_kusr);
		}
		if (ret == 0) {
			ret = cm_create_key(which, hive, key);
		}
	}
	if (ret != 0) {
		kmem_free(hive);
		kmem_free(key);
		return (ret);
	}
	if (flags & API_REG_OPEN_READ) {
		ret = cm_check_access(which, hive, key, NULL, CM_ACCESS_READ,
				      is_kusr);
		if (ret != 0) {
			kmem_free(hive);
			kmem_free(key);
			return (ret);
		}
	}
	if (flags & API_REG_OPEN_WRITE) {
		ret = api_reg_check_write_open(which, hive, key, is_kusr);
		if (ret != 0) {
			kmem_free(hive);
			kmem_free(key);
			return (ret);
		}
	}
	ret = api_reg_install(hive, key, flags, which);
	kmem_free(hive);
	kmem_free(key);
	return (ret);
}

int
api_reg_close(int handle)
{
	entity_id_t id;
	int ret;

	ret = api_reg_get_entity(handle, &id, NULL);
	if (ret != 0) {
		return (ret);
	}
	return (api_data_close(handle));
}

int
api_reg_get(int handle, struct api_reg_value *uvalue)
{
	struct api_reg_value value;
	entity_id_t id;
	char *name;
	void *buffer;
	u32 type, need, got, flags, which;
	int is_kusr, ret;

	ret = api_reg_get_entity(handle, &id, &flags);
	if (ret != 0) {
		return (ret);
	}
	if ((flags & ENTITY_ACCESS_READ) == 0) {
		return (-API_ERR_ACCESS);
	}
	if (!uvalue || !is_user_address(uvalue, sizeof(*uvalue)) ||
	    !user_range_fault_in(uvalue, sizeof(*uvalue), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(uvalue, &value, sizeof(value)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	name = api_reg_copy_string(value.name, 0);
	if (!name) {
		return (-API_ERR_BAD_ADDR);
	}
	is_kusr = api_reg_is_kusr();
	which = api_reg_object_which(id);
	ret = cm_check_access(which, api_reg_object_hive(id),
			      api_reg_object_key(id), name, CM_ACCESS_READ,
			      is_kusr);
	if (ret != 0) {
		kmem_free(name);
		return (ret);
	}
	type = 0;
	need = 0;
	ret = cm_value_info(which, api_reg_object_hive(id),
			    api_reg_object_key(id), name, &type, &need);
	if (ret != 0) {
		kmem_free(name);
		return (ret);
	}
	if (need > 0x7FFFFFFFU) {
		kmem_free(name);
		return (-API_ERR_FILE_TOO_BIG);
	}
	value.type = type;
	value.bytes = need;
	if (!value.data || value.size == 0) {
		if (copyout(&value, uvalue, sizeof(value)) != 0) {
			kmem_free(name);
			return (-API_ERR_BAD_ADDR);
		}
		kmem_free(name);
		return ((int)need);
	}
	if (need > value.size) {
		if (copyout(&value, uvalue, sizeof(value)) != 0) {
			kmem_free(name);
			return (-API_ERR_BAD_ADDR);
		}
		kmem_free(name);
		return (-API_ERR_TOO_BIG);
	}
	if (need != 0 && (!is_user_address(value.data, need) ||
			  !user_range_fault_in(value.data, need, 1))) {
		kmem_free(name);
		return (-API_ERR_BAD_ADDR);
	}
	buffer = kmem_alloc(need != 0 ? need : 1);
	if (buffer == NULL) {
		kmem_free(name);
		return (-API_ERR_NO_MEMORY);
	}
	got = 0;
	ret = cm_read_value(which, api_reg_object_hive(id),
			    api_reg_object_key(id), name, buffer,
			    need, &got);
	if (ret == 0) {
		if (copyout(buffer, value.data, got) != 0) {
			kmem_free(buffer);
			kmem_free(name);
			return (-API_ERR_BAD_ADDR);
		}
		value.bytes = got;
		if (copyout(&value, uvalue, sizeof(value)) != 0) {
			kmem_free(buffer);
			kmem_free(name);
			return (-API_ERR_BAD_ADDR);
		}
		ret = (int)got;
	}
	kmem_free(buffer);
	kmem_free(name);
	return (ret);
}

int
api_reg_set(int handle, const struct api_reg_value *uvalue)
{
	struct api_reg_value value;
	entity_id_t id;
	char *name;
	void *buffer;
	u32 old_type, old_size, flags, which;
	int is_kusr, ret;

	ret = api_reg_get_entity(handle, &id, &flags);
	if (ret != 0) {
		return (ret);
	}
	if ((flags & ENTITY_ACCESS_WRITE) == 0) {
		return (-API_ERR_ACCESS);
	}
	if (!uvalue || !is_user_address(uvalue, sizeof(*uvalue)) ||
	    !user_range_fault_in(uvalue, sizeof(*uvalue), 0)) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(uvalue, &value, sizeof(value)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (value.flags != 0 || !api_reg_type_valid(value.type) ||
	    value.size > API_REG_MAX_VALUE_SIZE) {
		return (-API_ERR_BAD_VALUE);
	}
	if (value.size != 0 &&
	    (!value.data || !is_user_address(value.data, value.size) ||
	     !user_range_fault_in(value.data, value.size, 0))) {
		return (-API_ERR_BAD_ADDR);
	}
	name = api_reg_copy_string(value.name, 0);
	if (!name) {
		return (-API_ERR_BAD_ADDR);
	}
	is_kusr = api_reg_is_kusr();
	which = api_reg_object_which(id);
	old_type = 0;
	old_size = 0;
	ret = cm_value_info(which, api_reg_object_hive(id),
			    api_reg_object_key(id), name, &old_type, &old_size);
	if (ret == 0) {
		ret = cm_check_access(which, api_reg_object_hive(id),
				      api_reg_object_key(id), name,
				      CM_ACCESS_EDIT, is_kusr);
	} else if (ret == -API_ERR_NOT_FOUND) {
		ret = cm_check_access(which, api_reg_object_hive(id),
				      api_reg_object_key(id), NULL,
				      CM_ACCESS_ADD, is_kusr);
	}
	if (ret != 0) {
		kmem_free(name);
		return (ret);
	}
	buffer = kmem_alloc(value.size != 0 ? value.size : 1);
	if (buffer == NULL) {
		kmem_free(name);
		return (-API_ERR_NO_MEMORY);
	}
	if (copyin(value.data, buffer, value.size) != 0) {
		kmem_free(buffer);
		kmem_free(name);
		return (-API_ERR_BAD_ADDR);
	}
	ret =
	    cm_set_value(which, api_reg_object_hive(id), api_reg_object_key(id),
			 name, value.type, buffer, value.size);
	kmem_free(buffer);
	kmem_free(name);
	return (ret);
}

int
api_reg_create_key(int handle, const char *uname)
{
	char key[256];
	entity_id_t id;
	char *name;
	u32 flags, which;
	int is_kusr, ret;

	ret = api_reg_get_entity(handle, &id, &flags);
	if (ret != 0) {
		return (ret);
	}
	if ((flags & ENTITY_ACCESS_WRITE) == 0) {
		return (-API_ERR_ACCESS);
	}
	name = api_reg_copy_string(uname, 0);
	if (!name) {
		return (-API_ERR_BAD_ADDR);
	}
	is_kusr = api_reg_is_kusr();
	which = api_reg_object_which(id);
	ret = cm_check_access(which, api_reg_object_hive(id),
			      api_reg_object_key(id), NULL, CM_ACCESS_ADD,
			      is_kusr);
	if (ret != 0) {
		kmem_free(name);
		return (ret);
	}
	ret = api_reg_join_key(api_reg_object_key(id), name, key, sizeof(key));
	if (ret == 0) {
		ret = cm_create_key(which, api_reg_object_hive(id), key);
	}
	kmem_free(name);
	return (ret);
}

int
api_reg_delete_key(int handle, const char *uname)
{
	char key[256];
	cm_entry_t entry;
	entity_id_t id;
	char *name;
	u32 flags, which, index;
	int is_kusr, ret;

	ret = api_reg_get_entity(handle, &id, &flags);
	if (ret != 0) {
		return (ret);
	}
	if ((flags & ENTITY_ACCESS_WRITE) == 0) {
		return (-API_ERR_ACCESS);
	}
	name = api_reg_copy_string(uname, 0);
	if (!name) {
		return (-API_ERR_BAD_ADDR);
	}
	ret = api_reg_join_key(api_reg_object_key(id), name, key, sizeof(key));
	if (ret == 0) {
		is_kusr = api_reg_is_kusr();
		which = api_reg_object_which(id);
		ret = cm_check_access(which, api_reg_object_hive(id), key, NULL,
				      CM_ACCESS_EDIT, is_kusr);
		for (index = 0; ret == 0; index++) {
			ret = cm_enum_entry(which, api_reg_object_hive(id), key,
					    index, &entry);
			if (ret <= 0) {
				break;
			}
			if (entry.kind == CM_ENTRY_KEY) {
				ret = -API_ERR_NOT_EMPTY;
				break;
			}
			ret = cm_check_access(which, api_reg_object_hive(id),
					      key, entry.name, CM_ACCESS_EDIT,
					      is_kusr);
		}
		if (ret == 0) {
			ret =
			    cm_delete_key(which, api_reg_object_hive(id), key);
		}
	}
	kmem_free(name);
	return (ret);
}

int
api_reg_delete_value(int handle, const char *uname)
{
	entity_id_t id;
	char *name;
	u32 flags, which;
	int is_kusr, ret;

	ret = api_reg_get_entity(handle, &id, &flags);
	if (ret != 0) {
		return (ret);
	}
	if ((flags & ENTITY_ACCESS_WRITE) == 0) {
		return (-API_ERR_ACCESS);
	}
	name = api_reg_copy_string(uname, 0);
	if (!name) {
		return (-API_ERR_BAD_ADDR);
	}
	is_kusr = api_reg_is_kusr();
	which = api_reg_object_which(id);
	ret = cm_check_access(which, api_reg_object_hive(id),
			      api_reg_object_key(id), name, CM_ACCESS_EDIT,
			      is_kusr);
	if (ret == 0) {
		ret = cm_delete_value(which, api_reg_object_hive(id),
				      api_reg_object_key(id), name);
	}
	kmem_free(name);
	return (ret);
}

int
api_reg_enum(int handle, struct api_reg_entry *uentry)
{
	struct api_reg_entry entry;
	cm_entry_t cm_entry;
	entity_id_t id;
	u32 index, flags, which;
	int is_kusr, ret;

	ret = api_reg_get_entity(handle, &id, &flags);
	if (ret != 0) {
		return (ret);
	}
	if ((flags & ENTITY_ACCESS_READ) == 0) {
		return (-API_ERR_ACCESS);
	}
	if (!uentry || !is_user_address(uentry, sizeof(*uentry)) ||
	    !user_range_fault_in(uentry, sizeof(*uentry), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(uentry, &entry, sizeof(entry)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	index = entry.index;
	is_kusr = api_reg_is_kusr();
	which = api_reg_object_which(id);
	ret = cm_check_access(which, api_reg_object_hive(id),
			      api_reg_object_key(id), NULL, CM_ACCESS_READ,
			      is_kusr);
	if (ret != 0) {
		return (ret);
	}
	memset(&cm_entry, 0, sizeof(cm_entry));
	ret = cm_enum_entry(which, api_reg_object_hive(id),
			    api_reg_object_key(id), index, &cm_entry);
	if (ret <= 0) {
		return (ret);
	}
	memset(&entry, 0, sizeof(entry));
	entry.index = index;
	entry.kind = cm_entry.kind;
	entry.type = cm_entry.type;
	entry.size = cm_entry.size;
	memcpy(entry.name, cm_entry.name, sizeof(entry.name));
	if (copyout(&entry, uentry, sizeof(entry)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (1);
}

int
api_reg_enum_hives(struct api_reg_hive *uhive)
{
	struct api_reg_hive hive;
	cm_hive_t cm_hive;
	u32 index, which;
	int ret;

	if (!uhive || !is_user_address(uhive, sizeof(*uhive)) ||
	    !user_range_fault_in(uhive, sizeof(*uhive), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	if (copyin(uhive, &hive, sizeof(hive)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	index = hive.index;
	which = hive.which;
	if (which > 1) {
		return (-API_ERR_BAD_VALUE);
	}
	if (which == 1) {
		ret = cm_load_user_store();
		if (ret != 0) {
			return (ret);
		}
	}
	memset(&cm_hive, 0, sizeof(cm_hive));
	ret = cm_enum_hive(which, index, &cm_hive, api_reg_is_kusr());
	if (ret <= 0) {
		return (ret);
	}
	memset(&hive, 0, sizeof(hive));
	hive.index = index;
	hive.access = cm_hive.access;
	hive.which = which;
	memcpy(hive.name, cm_hive.name, sizeof(hive.name));
	if (copyout(&hive, uhive, sizeof(hive)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (1);
}

int
api_reg_upd(u32 consumer)
{
	return (cm_update_consumer_user(consumer, 0, api_reg_is_kusr()));
}

int
api_reg_generation(int handle, u64 *generation)
{
	entity_id_t id;
	u64 value;
	u32 flags, which;
	int result;

	result = api_reg_get_entity(handle, &id, &flags);
	if (result != 0) {
		return (result);
	}
	if ((flags & ENTITY_ACCESS_READ) == 0) {
		return (-API_ERR_ACCESS);
	}
	if (generation == NULL ||
	    !is_user_address(generation, sizeof(*generation)) ||
	    !user_range_fault_in(generation, sizeof(*generation), 1)) {
		return (-API_ERR_BAD_ADDR);
	}
	which = api_reg_object_which(id);
	result = cm_check_access(which, api_reg_object_hive(id),
				 api_reg_object_key(id), NULL, CM_ACCESS_READ,
				 api_reg_is_kusr());
	if (result != 0) {
		return (result);
	}
	result = cm_generation(which, api_reg_object_hive(id), &value);
	if (result == 0) {
		if (copyout(&value, generation, sizeof(value)) != 0) {
			result = -API_ERR_BAD_ADDR;
		}
	}
	return (result);
}

static int
api_reg_write_values(entity_id_t id, const char *key,
		     const struct api_reg_value *uvalues, u32 count,
		     int exclusive)
{
	struct api_reg_value value;
	cm_update_t *updates;
	u32 which, old_type, old_size, i, bytes;
	int is_kusr, ret;

	if (count == 0 || count > 32 || uvalues == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	bytes = count * sizeof(*uvalues);
	if (!is_user_address(uvalues, bytes) ||
	    !user_range_fault_in(uvalues, bytes, 0)) {
		return (-API_ERR_BAD_ADDR);
	}
	updates = kmem_calloc(count, sizeof(*updates));
	if (updates == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	which = api_reg_object_which(id);
	is_kusr = api_reg_is_kusr();
	bytes = 0;
	ret = 0;
	for (i = 0; i < count; i++) {
		if (copyin(&uvalues[i], &value, sizeof(value)) != 0) {
			ret = -API_ERR_BAD_ADDR;
			break;
		}
		if (value.flags != 0 || !api_reg_type_valid(value.type) ||
		    value.size > API_REG_MAX_VALUE_SIZE - bytes) {
			ret = -API_ERR_BAD_VALUE;
			break;
		}
		bytes += value.size;
		updates[i].name = api_reg_copy_string(value.name, 0);
		if (updates[i].name == NULL) {
			ret = -API_ERR_BAD_ADDR;
			break;
		}
		updates[i].type = value.type;
		updates[i].size = value.size;
		if (value.size != 0) {
			if (value.data == NULL ||
			    !is_user_address(value.data, value.size) ||
			    !user_range_fault_in(value.data, value.size, 0)) {
				ret = -API_ERR_BAD_ADDR;
				break;
			}
			updates[i].data = kmem_alloc(value.size);
			if (updates[i].data == NULL) {
				ret = -API_ERR_NO_MEMORY;
				break;
			}
			if (copyin(value.data, (void *)updates[i].data,
			    value.size) != 0) {
				ret = -API_ERR_BAD_ADDR;
				break;
			}
		}
		if (exclusive) {
			continue;
		}
		ret = cm_value_info(which, api_reg_object_hive(id), key,
				    updates[i].name, &old_type, &old_size);
		if (ret == 0) {
			ret = cm_check_access(which, api_reg_object_hive(id),
					      key, updates[i].name,
					      CM_ACCESS_EDIT, is_kusr);
		} else if (ret == -API_ERR_NOT_FOUND) {
			ret =
			    cm_check_access(which, api_reg_object_hive(id), key,
					    NULL, CM_ACCESS_ADD, is_kusr);
		}
		if (ret != 0) {
			break;
		}
	}
	if (ret == 0) {
		ret = exclusive
			  ? cm_create_values(which, api_reg_object_hive(id),
					     key, updates, count)
			  : cm_set_values(which, api_reg_object_hive(id), key,
					  updates, count);
	}
	for (i = 0; i < count; i++) {
		kmem_free((void *)updates[i].name);
		kmem_free((void *)updates[i].data);
	}
	kmem_free(updates);
	return (ret);
}

int
api_reg_set_many(int handle, const struct api_reg_value *uvalues, u32 count)
{
	entity_id_t id;
	u32 access;
	int result;

	result = api_reg_get_entity(handle, &id, &access);
	if (result != 0) {
		return (result);
	}
	if ((access & ENTITY_ACCESS_WRITE) == 0) {
		return (-API_ERR_ACCESS);
	}
	return (api_reg_write_values(id, api_reg_object_key(id), uvalues, count,
				     0));
}

int
api_reg_create_values(int handle, const char *uname,
		      const struct api_reg_value *uvalues, u32 count)
{
	char key[256];
	entity_id_t id;
	char *name;
	u32 access;
	int result;

	result = api_reg_get_entity(handle, &id, &access);
	if (result != 0) {
		return (result);
	}
	if ((access & ENTITY_ACCESS_WRITE) == 0) {
		return (-API_ERR_ACCESS);
	}
	name = api_reg_copy_string(uname, 0);
	if (name == NULL) {
		return (-API_ERR_BAD_ADDR);
	}
	if (strchr(name, '.') != NULL || strchr(name, '/') != NULL ||
	    strchr(name, '\\') != NULL) {
		kmem_free(name);
		return (-API_ERR_BAD_VALUE);
	}
	result = cm_check_access(
	    api_reg_object_which(id), api_reg_object_hive(id),
	    api_reg_object_key(id), NULL, CM_ACCESS_ADD, api_reg_is_kusr());
	if (result == 0) {
		result = api_reg_join_key(api_reg_object_key(id), name, key,
					  sizeof(key));
	}
	if (result == 0) {
		result = api_reg_write_values(id, key, uvalues, count, 1);
	}
	kmem_free(name);
	return (result);
}
