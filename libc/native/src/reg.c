/* !DEFINES!

$define %func regGetFixed as function with args int, const char *, uint32_t,
	void *, uint32_t
$define %func regSetFixed as function with args int, const char *, uint32_t,
	const void *, uint32_t
$define %func regOpen as function with args const char *, const char *,
	uint32_t, uint32_t
$define %func regClose as function with args int
$define %func regGet as function with args int, struct api_reg_value *
$define %func regSet as function with args int, const struct api_reg_value *
$define %func regCreateKey as function with args int, const char *
$define %func regDeleteKey as function with args int, const char *
$define %func regDeleteValue as function with args int, const char *
$define %func regEnum as function with args int, struct api_reg_entry *
$define %func regEnumHives as function with args struct api_reg_hive *
$define %func regUpd as function with args uint32_t
$define %func regGetBool as function with args int, const char *, int *
$define %func regSetBool as function with args int, const char *, int
$define %func regGetU32 as function with args int, const char *, uint32_t *
$define %func regSetU32 as function with args int, const char *, uint32_t
$define %func regGetIpv4 as function with args int, const char *, uint32_t *
$define %func regSetIpv4 as function with args int, const char *, uint32_t
$define %func regGetString as function with args int, const char *, char *,
	size_t
$define %func regSetString as function with args int, const char *, const char *
$define %func regGeneration as function with args int, uint64_t *
$define %func regFreeStrings as procedure with args char **, size_t
$define %func regGetStrings as function with args int, const char *, char ***,
	size_t *
$define %func regPackStrings as function with args const char *const *, size_t,
	void **, uint32_t *
$define %func regSetStrings as function with args int, const char *, const char
	*const *, size_t
$define %func reg_remove_tree as function with args const char *, const char *,
	uint32_t, int
$define %func regRemoveTree as function with args const char *, const char *,
	uint32_t
$define %func regSetMany as function with args int, const struct api_reg_value
	*, size_t
$define %func regCreateKeyValues as function with args int, const char *, const
	struct api_reg_value *, size_t

*/

/* !SPACE!

$space %internal regGetFixed
$space %internal regSetFixed
$space %export regOpen
$space %export regClose
$space %export regGet
$space %export regSet
$space %export regCreateKey
$space %export regDeleteKey
$space %export regDeleteValue
$space %export regEnum
$space %export regEnumHives
$space %export regUpd
$space %export regGetBool
$space %export regSetBool
$space %export regGetU32
$space %export regSetU32
$space %export regGetIpv4
$space %export regSetIpv4
$space %export regGetString
$space %export regSetString
$space %export regGeneration
$space %export regFreeStrings
$space %export regGetStrings
$space %export regPackStrings
$space %export regSetStrings
$space %internal reg_remove_tree
$space %export regRemoveTree
$space %export regSetMany
$space %export regCreateKeyValues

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

#include <errno.h>
#include <native.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "private.h"

static int
regGetFixed(int reg, const char *name, uint32_t type, void *data, uint32_t size)
{
	struct api_reg_value value;
	ssize_t ret;

	memset(&value, 0, sizeof(value));
	value.name = name;
	value.data = data;
	value.size = size;

	ret = regGet(reg, &value);
	if (ret < 0) {
		return (-1);
	}
	if (value.type != type || value.bytes != size || ret != (ssize_t)size) {
		errno = EINVAL;
		return (-1);
	}
	return (0);
}

static int
regSetFixed(int reg, const char *name, uint32_t type, const void *data,
	    uint32_t size)
{
	struct api_reg_value value;

	memset(&value, 0, sizeof(value));
	value.name = name;
	value.data = (void *)data;
	value.size = size;
	value.type = type;
	return (regSet(reg, &value));
}

int
regOpen(const char *hive, const char *key, uint32_t flags, uint32_t which)
{
	return (__sysret_int(__syscall4(CALL_REG_OPEN, (long)hive, (long)key,
					(long)flags, (long)which)));
}

int
regClose(int reg)
{
	return (__sysret_int(__syscall1(CALL_REG_CLOSE, (long)reg)));
}

ssize_t
regGet(int reg, struct api_reg_value *value)
{
	return (__sysret(__syscall2(CALL_REG_GET, (long)reg, (long)value)));
}

int
regSet(int reg, const struct api_reg_value *value)
{
	return (__sysret_int(__syscall2(CALL_REG_SET, (long)reg, (long)value)));
}

int
regCreateKey(int reg, const char *name)
{
	return (__sysret_int(
	    __syscall2(CALL_REG_CREATE_KEY, (long)reg, (long)name)));
}

int
regDeleteKey(int reg, const char *name)
{
	return (__sysret_int(
	    __syscall2(CALL_REG_DELETE_KEY, (long)reg, (long)name)));
}

int
regDeleteValue(int reg, const char *name)
{
	return (__sysret_int(
	    __syscall2(CALL_REG_DELETE_VALUE, (long)reg, (long)name)));
}

int
regEnum(int reg, struct api_reg_entry *entry)
{
	return (
	    __sysret_int(__syscall2(CALL_REG_ENUM, (long)reg, (long)entry)));
}

int
regEnumHives(struct api_reg_hive *hive)
{
	return (__sysret_int(__syscall1(CALL_REG_ENUM_HIVES, (long)hive)));
}

int
regUpd(uint32_t consumer)
{
	return (__sysret_int(__syscall1(CALL_REG_UPD, (long)consumer)));
}

int
regGetBool(int reg, const char *name, int *out)
{
	uint8_t buf[1];
	int ret;

	if (!out) {
		errno = EINVAL;
		return (-1);
	}
	ret = regGetFixed(reg, name, API_REG_TYPE_BOOL, buf, sizeof(buf));
	if (ret != 0) {
		return (ret);
	}
	*out = buf[0] ? 1 : 0;
	return (0);
}

int
regSetBool(int reg, const char *name, int value)
{
	uint8_t buf[1];

	buf[0] = value ? 1 : 0;
	return (regSetFixed(reg, name, API_REG_TYPE_BOOL, buf, sizeof(buf)));
}

int
regGetU32(int reg, const char *name, uint32_t *out)
{
	uint8_t buf[4];
	int ret;

	if (!out) {
		errno = EINVAL;
		return (-1);
	}
	ret = regGetFixed(reg, name, API_REG_TYPE_U32, buf, sizeof(buf));
	if (ret != 0) {
		return (ret);
	}
	*out = ((uint32_t)buf[0]) | ((uint32_t)buf[1] << 8) |
	       ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
	return (0);
}

int
regSetU32(int reg, const char *name, uint32_t value)
{
	uint8_t buf[4];

	buf[0] = (uint8_t)(value & 0xFF);
	buf[1] = (uint8_t)((value >> 8) & 0xFF);
	buf[2] = (uint8_t)((value >> 16) & 0xFF);
	buf[3] = (uint8_t)((value >> 24) & 0xFF);
	return (regSetFixed(reg, name, API_REG_TYPE_U32, buf, sizeof(buf)));
}

int
regGetIpv4(int reg, const char *name, uint32_t *out)
{
	uint8_t buf[4];
	int ret;

	if (!out) {
		errno = EINVAL;
		return (-1);
	}
	ret = regGetFixed(reg, name, API_REG_TYPE_IPV4, buf, sizeof(buf));
	if (ret != 0) {
		return (ret);
	}
	*out = ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16) |
	       ((uint32_t)buf[2] << 8) | (uint32_t)buf[3];
	return (0);
}

int
regSetIpv4(int reg, const char *name, uint32_t value)
{
	uint8_t buf[4];

	buf[0] = (uint8_t)((value >> 24) & 0xFF);
	buf[1] = (uint8_t)((value >> 16) & 0xFF);
	buf[2] = (uint8_t)((value >> 8) & 0xFF);
	buf[3] = (uint8_t)(value & 0xFF);
	return (regSetFixed(reg, name, API_REG_TYPE_IPV4, buf, sizeof(buf)));
}

int
regGetString(int reg, const char *name, char *buf, size_t size)
{
	struct api_reg_value value;
	ssize_t ret;

	if (!buf || size == 0 || !__count_ok(size)) {
		errno = EINVAL;
		return (-1);
	}

	memset(&value, 0, sizeof(value));
	value.name = name;
	value.data = buf;
	value.size = (uint32_t)(size - 1);

	ret = regGet(reg, &value);
	if (ret < 0) {
		buf[0] = '\0';
		return (-1);
	}
	if (value.type != API_REG_TYPE_STRING ||
	    value.bytes >= (uint32_t)size) {
		buf[0] = '\0';
		errno = EINVAL;
		return (-1);
	}
	buf[value.bytes] = '\0';
	return (0);
}

int
regSetString(int reg, const char *name, const char *value)
{
	if (!value) {
		errno = EINVAL;
		return (-1);
	}
	if (strlen(value) > UINT32_MAX) {
		errno = EINVAL;
		return (-1);
	}
	return (regSetFixed(reg, name, API_REG_TYPE_STRING, value,
			    (uint32_t)strlen(value)));
}

int
regGeneration(int reg, uint64_t *generation)
{
	if (generation == NULL) {
		errno = EINVAL;
		return (-1);
	}
	return (__sysret_int(
	    __syscall2(CALL_REG_GENERATION, (long)reg, (long)generation)));
}

void
regFreeStrings(char **items, size_t count)
{
	size_t i;

	for (i = 0; i < count; i++) {
		free(items[i]);
	}
	free(items);
}

int
regGetStrings(int reg, const char *name, char ***items, size_t *count)
{
	struct api_reg_value value;
	char **list;
	char *data, *end;
	size_t pos, length, n, i;
	ssize_t result;

	if (items == NULL || count == NULL || name == NULL) {
		errno = EINVAL;
		return (-1);
	}
	*items = NULL;
	*count = 0;
	memset(&value, 0, sizeof(value));
	value.name = name;
	result = regGet(reg, &value);
	if (result < 0) {
		return (-1);
	}
	if (value.type != API_REG_TYPE_MULTI_STRING || value.bytes == 0) {
		errno = EINVAL;
		return (-1);
	}
	data = malloc(value.bytes);
	if (data == NULL) {
		errno = ENOMEM;
		return (-1);
	}
	value.data = data;
	value.size = value.bytes;
	result = regGet(reg, &value);
	if (result < 0 || value.type != API_REG_TYPE_MULTI_STRING ||
	    value.bytes == 0 || value.bytes > value.size ||
	    data[value.bytes - 1] != '\0') {
		free(data);
		errno = result < 0 ? errno : EINVAL;
		return (-1);
	}
	n = 0;
	for (pos = 0; pos < value.bytes; pos++) {
		if (data[pos] == '\0' && pos != 0 && data[pos - 1] != '\0') {
			n++;
		}
	}
	list = n != 0 ? calloc(n, sizeof(*list)) : NULL;
	if (n != 0 && list == NULL) {
		free(data);
		errno = ENOMEM;
		return (-1);
	}
	i = 0;
	pos = 0;
	while (pos < value.bytes) {
		end = memchr(data + pos, '\0', value.bytes - pos);
		length = (size_t)(end - (data + pos));
		if (length != 0) {
			list[i] = malloc(length + 1);
			if (list[i] == NULL) {
				regFreeStrings(list, i);
				free(data);
				errno = ENOMEM;
				return (-1);
			}
			memcpy(list[i++], data + pos, length + 1);
		}
		pos += length + 1;
	}
	free(data);
	*items = list;
	*count = n;
	return (0);
}

int
regPackStrings(const char *const *items, size_t count, void **out,
	       uint32_t *out_size)
{
	char *data;
	size_t size, i, length, pos;

	if (out == NULL || out_size == NULL || (count != 0 && items == NULL)) {
		errno = EINVAL;
		return (-1);
	}
	size = count == 0 ? 1 : 0;
	for (i = 0; i < count; i++) {
		if (items[i] == NULL || items[i][0] == '\0') {
			errno = EINVAL;
			return (-1);
		}
		length = strlen(items[i]);
		if (length >= UINT32_MAX || size > UINT32_MAX - length - 1) {
			errno = E2BIG;
			return (-1);
		}
		size += length + 1;
	}
	data = calloc(1, size);
	if (data == NULL) {
		errno = ENOMEM;
		return (-1);
	}
	pos = 0;
	for (i = 0; i < count; i++) {
		length = strlen(items[i]) + 1;
		memcpy(data + pos, items[i], length);
		pos += length;
	}
	*out = data;
	*out_size = (uint32_t)size;
	return (0);
}

int
regSetStrings(int reg, const char *name, const char *const *items, size_t count)
{
	struct api_reg_value value;
	void *data;
	uint32_t size;
	int result;

	if (name == NULL || regPackStrings(items, count, &data, &size) != 0) {
		return (-1);
	}
	memset(&value, 0, sizeof(value));
	value.name = name;
	value.type = API_REG_TYPE_MULTI_STRING;
	value.data = data;
	value.size = size;
	result = regSet(reg, &value);
	free(data);
	return (result);
}

static int
reg_remove_tree(const char *hive, const char *key, uint32_t which, int depth)
{
	struct api_reg_entry entry;
	char *child_key, *parent_key, *leaf;
	size_t length;
	uint32_t index;
	int reg, parent, result, saved_errno;

	if (depth > 64) {
		errno = ELOOP;
		return (-1);
	}
	reg = regOpen(hive, key, API_REG_OPEN_RW, which);
	if (reg < 0) {
		return (-1);
	}
	index = 0;
	for (;;) {
		memset(&entry, 0, sizeof(entry));
		entry.index = index;
		result = regEnum(reg, &entry);
		if (result <= 0) {
			break;
		}
		if (entry.kind == API_REG_KIND_VALUE) {
			index++;
			continue;
		} else {
			length = strlen(key) + strlen(entry.name) + 2;
			child_key = malloc(length);
			if (child_key == NULL) {
				errno = ENOMEM;
				result = -1;
			} else {
				snprintf(child_key, length, "%s.%s", key,
					 entry.name);
				result = reg_remove_tree(hive, child_key, which,
							 depth + 1);
				free(child_key);
			}
		}
		if (result < 0) {
			break;
		}
	}
	saved_errno = errno;
	(void)regClose(reg);
	if (result < 0) {
		errno = saved_errno;
		return (-1);
	}
	length = strlen(key) + 1;
	parent_key = malloc(length);
	if (parent_key == NULL) {
		errno = ENOMEM;
		return (-1);
	}
	memcpy(parent_key, key, length);
	leaf = strrchr(parent_key, '.');
	if (leaf != NULL) {
		*leaf++ = '\0';
		parent = regOpen(hive, parent_key, API_REG_OPEN_WRITE, which);
	} else {
		leaf = parent_key;
		parent = regOpen(hive, "", API_REG_OPEN_WRITE, which);
	}
	result = parent < 0 ? -1 : regDeleteKey(parent, leaf);
	saved_errno = errno;
	if (parent >= 0) {
		(void)regClose(parent);
	}
	free(parent_key);
	errno = saved_errno;
	return (result);
}

int
regRemoveTree(const char *hive, const char *key, uint32_t which)
{
	if (hive == NULL || key == NULL || key[0] == '\0' || which > 1) {
		errno = EINVAL;
		return (-1);
	}
	return (reg_remove_tree(hive, key, which, 0));
}

int
regSetMany(int reg, const struct api_reg_value *values, size_t count)
{
	if (values == NULL || count == 0 || count > 32) {
		errno = EINVAL;
		return (-1);
	}
	return (__sysret_int(
	    __syscall3(CALL_REG_SET_MANY, reg, (long)values, (long)count)));
}

int
regCreateKeyValues(int reg, const char *name,
		   const struct api_reg_value *values, size_t count)
{
	if (name == NULL || values == NULL || count == 0 || count > 32) {
		errno = EINVAL;
		return (-1);
	}
	return (__sysret_int(__syscall4(CALL_REG_CREATE_VALUES, reg, (long)name,
					(long)values, (long)count)));
}
