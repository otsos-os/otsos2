/* !DEFINES!

$define %func desktop_root as function with args int
$define %func desktop_read_string as function with args int, const char *, char
	*, size_t
$define %func desktop_record_read as function with args int, const char *,
	uint32_t, desktop_record_t *
$define %func desktop_sort as procedure with args desktop_record_t *, size_t
$define %func desktopStoreRefresh as function with args desktop_store_t *
$define %func desktopStoreOpen as function with args desktop_store_t *, int
$define %func desktopStoreClose as procedure with args desktop_store_t *
$define %func desktopRecordValidate as function with args int, const
	desktop_record_t *
$define %func desktop_create_record as function with args desktop_store_t *,
	desktop_record_t *, const struct api_reg_value *, size_t
$define %func desktop_value as procedure with args struct api_reg_value *, const
	char *, uint32_t, const void *, uint32_t
$define %func desktopStoreSave as function with args desktop_store_t *,
	desktop_record_t *
$define %func desktopStoreRemove as function with args desktop_store_t *, const
	char *
$define %func desktopRecordLaunch as function with args const desktop_record_t
	*, const char *
$define %func desktopAssociation as function with args const desktop_store_t *,
	const char *

*/

/* !SPACE!

$space %internal desktop_root
$space %internal desktop_read_string
$space %internal desktop_record_read
$space %internal desktop_sort
$space %export desktopStoreRefresh
$space %export desktopStoreOpen
$space %export desktopStoreClose
$space %export desktopRecordValidate
$space %internal desktop_create_record
$space %internal desktop_value
$space %export desktopStoreSave
$space %export desktopStoreRemove
$space %export desktopRecordLaunch
$space %export desktopAssociation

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

#include <desktop_config.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const desktop_hives[] = {"desktop", "associations",
					    "autostart"};

static const char *
desktop_root(int kind)
{
	return (kind == DESKTOP_STORE_ASSOCIATIONS ? "" : "programs");
}

static int
desktop_read_string(int reg, const char *key, char *text, size_t capacity)
{
	text[0] = '\0';
	if (regGetString(reg, key, text, capacity) == 0) {
		return (0);
	}
	if (errno == ENOENT) {
		return (0);
	}
	return (-1);
}

static int
desktop_record_read(int kind, const char *id, uint32_t order,
		    desktop_record_t *record)
{
	char key[96];
	int reg, result;

	if (strlen(id) >= sizeof(record->id)) {
		errno = ENAMETOOLONG;
		return (-1);
	}
	memset(record, 0, sizeof(*record));
	snprintf(record->id, sizeof(record->id), "%s", id);
	snprintf(key, sizeof(key), "%s%s%s", desktop_root(kind),
		 kind == DESKTOP_STORE_ASSOCIATIONS ? "" : ".", id);
	reg = regOpen(desktop_hives[kind], key, API_REG_OPEN_READ, 1);
	if (reg < 0) {
		return (-1);
	}
	record->enabled = 1;
	record->abi = API_PROC_SPAWN_ABI_NATIVE;
	record->order = order;
	result = desktop_read_string(reg, "Name", record->name,
				     sizeof(record->name));
	if (result == 0) {
		result = desktop_read_string(reg, "Path", record->path,
					     sizeof(record->path));
	}
	if (result == 0) {
		result =
		    desktop_read_string(reg, "Arguments", record->arguments,
					sizeof(record->arguments));
	}
	if (result == 0) {
		result = desktop_read_string(reg, "Ico", record->icon,
					     sizeof(record->icon));
	}
	if (result == 0) {
		result = desktop_read_string(reg, "Ext", record->extension,
					     sizeof(record->extension));
	}
	(void)regGetBool(reg, "Enabled", &record->enabled);
	(void)regGetU32(reg, "Order", &record->order);
	(void)regGetU32(reg, "Abi", &record->abi);
	(void)regClose(reg);
	if (record->name[0] == '\0') {
		snprintf(record->name, sizeof(record->name), "%s",
			 kind == DESKTOP_STORE_ASSOCIATIONS ? record->extension
							    : id);
	}
	return (result);
}

static void
desktop_sort(desktop_record_t *records, size_t count)
{
	desktop_record_t temporary;
	size_t i, j;

	for (i = 1; i < count; i++) {
		j = i;
		while (j != 0 && records[j - 1].order > records[j].order) {
			temporary = records[j];
			records[j] = records[j - 1];
			records[j - 1] = temporary;
			j--;
		}
	}
}

int
desktopStoreRefresh(desktop_store_t *store)
{
	struct api_reg_entry entry;
	desktop_record_t *records, *grown;
	size_t count, capacity;
	uint64_t before, after;
	uint32_t index;
	int attempt, result;

	if (store == NULL || store->handle < 0) {
		errno = EINVAL;
		return (-1);
	}
	for (attempt = 0; attempt < 3; attempt++) {
		if (regGeneration(store->handle, &before) != 0) {
			return (-1);
		}
		if (store->loaded && before == store->generation) {
			return (0);
		}
		records = NULL;
		count = 0;
		capacity = 0;
		result = 0;
		for (index = 0;; index++) {
			memset(&entry, 0, sizeof(entry));
			entry.index = index;
			result = regEnum(store->handle, &entry);
			if (result <= 0) {
				break;
			}
			if (entry.kind != API_REG_KIND_KEY) {
				continue;
			}
			if (count == capacity) {
				if (capacity >
				    SIZE_MAX / 2 / sizeof(*records)) {
					errno = EOVERFLOW;
					result = -1;
					break;
				}
				capacity = capacity == 0 ? 8 : capacity * 2;
				grown = realloc(records,
						capacity * sizeof(*records));
				if (grown == NULL) {
					result = -1;
					break;
				}
				records = grown;
			}
			if (desktop_record_read(store->kind, entry.name,
						(uint32_t)count,
						&records[count]) != 0) {
				result = -1;
				break;
			}
			count++;
		}
		if (result < 0 || regGeneration(store->handle, &after) != 0) {
			free(records);
			return (-1);
		}
		if (before != after) {
			free(records);
			continue;
		}
		desktop_sort(records, count);
		free(store->records);
		store->records = records;
		store->count = count;
		store->generation = after;
		store->loaded = 1;
		return (1);
	}
	errno = EAGAIN;
	return (-1);
}

int
desktopStoreOpen(desktop_store_t *store, int kind)
{
	if (store == NULL || kind < 0 || kind > DESKTOP_STORE_AUTOSTART) {
		errno = EINVAL;
		return (-1);
	}
	memset(store, 0, sizeof(*store));
	store->kind = kind;
	store->handle = regOpen(desktop_hives[kind], desktop_root(kind),
				API_REG_OPEN_READ, 1);
	if (store->handle < 0) {
		return (-1);
	}
	if (desktopStoreRefresh(store) < 0) {
		desktopStoreClose(store);
		return (-1);
	}
	return (0);
}

void
desktopStoreClose(desktop_store_t *store)
{
	if (store == NULL) {
		return;
	}
	free(store->records);
	if (store->handle >= 0) {
		(void)regClose(store->handle);
	}
	memset(store, 0, sizeof(*store));
	store->handle = -1;
}

int
desktopRecordValidate(int kind, const desktop_record_t *record)
{
	struct api_fs_stat stat;
	char **arguments;
	size_t i;
	int result;

	if (record == NULL || kind < 0 || kind > DESKTOP_STORE_AUTOSTART) {
		errno = EINVAL;
		return (-1);
	}
	if (memchr(record->id, '\0', sizeof(record->id)) == NULL ||
	    memchr(record->name, '\0', sizeof(record->name)) == NULL ||
	    memchr(record->path, '\0', sizeof(record->path)) == NULL ||
	    memchr(record->icon, '\0', sizeof(record->icon)) == NULL ||
	    memchr(record->arguments, '\0', sizeof(record->arguments)) ==
		NULL ||
	    memchr(record->extension, '\0', sizeof(record->extension)) ==
		NULL ||
	    record->path[0] != '/' ||
	    (kind != DESKTOP_STORE_ASSOCIATIONS && record->name[0] == '\0') ||
	    record->abi > API_PROC_SPAWN_ABI_NATIVE) {
		errno = EINVAL;
		return (-1);
	}
	for (i = 0; record->id[i] != '\0'; i++) {
		if (!isalnum((unsigned char)record->id[i]) &&
		    record->id[i] != '_' && record->id[i] != '-') {
			errno = EINVAL;
			return (-1);
		}
	}
	if (kind == DESKTOP_STORE_ASSOCIATIONS) {
		i = record->extension[0] == '.' ? 1 : 0;
		if (record->extension[i] == '\0') {
			errno = EINVAL;
			return (-1);
		}
		for (; record->extension[i] != '\0'; i++) {
			if (!isalnum((unsigned char)record->extension[i]) &&
			    record->extension[i] != '_' &&
			    record->extension[i] != '-') {
				errno = EINVAL;
				return (-1);
			}
		}
	}
	result = procParseArguments(record->arguments, &arguments);
	if (result < 0) {
		return (-1);
	}
	procFreeArguments(arguments);
	if (fsStat(record->path, &stat, 0) != 0) {
		return (-1);
	}
	if (stat.type != API_FS_TYPE_REG && stat.type != API_FS_TYPE_LNK) {
		errno = ENOEXEC;
		return (-1);
	}
	return (0);
}

static int
desktop_create_record(desktop_store_t *store, desktop_record_t *record,
		      const struct api_reg_value *values, size_t count)
{
	char id[32];
	uint32_t number;
	int reg, result, error;

	reg = regOpen(desktop_hives[store->kind], desktop_root(store->kind),
		      API_REG_OPEN_WRITE, 1);
	if (reg < 0) {
		return (-1);
	}
	result = -1;
	for (number = 1; number != UINT32_MAX; number++) {
		snprintf(id, sizeof(id), "entry%u", number);
		result = regCreateKeyValues(reg, id, values, count);
		if (result == 0) {
			snprintf(record->id, sizeof(record->id), "%s", id);
			break;
		}
		if (errno != EEXIST) {
			break;
		}
	}
	error = number == UINT32_MAX ? ENOSPC : errno;
	(void)regClose(reg);
	errno = error;
	return (result);
}

static void
desktop_value(struct api_reg_value *value, const char *name, uint32_t type,
	      const void *data, uint32_t size)
{
	memset(value, 0, sizeof(*value));
	value->name = name;
	value->type = type;
	value->data = (void *)data;
	value->size = size;
}

int
desktopStoreSave(desktop_store_t *store, desktop_record_t *record)
{
	struct api_reg_value values[8];
	char key[96];
	size_t i, count;
	int reg, result;
	uint8_t enabled;

	if (store == NULL || store->handle < 0) {
		errno = EINVAL;
		return (-1);
	}
	if (desktopRecordValidate(store->kind, record) != 0) {
		return (-1);
	}
	if (desktopStoreRefresh(store) < 0) {
		return (-1);
	}
	if (store->kind == DESKTOP_STORE_ASSOCIATIONS) {
		for (i = 0; i < store->count; i++) {
			const char *old_ext, *new_ext;

			old_ext = store->records[i].extension;
			new_ext = record->extension;
			old_ext += *old_ext == '.';
			new_ext += *new_ext == '.';
			if (strcasecmp(old_ext, new_ext) == 0 &&
			    strcmp(store->records[i].id, record->id) != 0) {
				errno = EEXIST;
				return (-1);
			}
		}
	}
	enabled = record->enabled ? 1 : 0;
	count = 0;
	desktop_value(&values[count++], "Name", API_REG_TYPE_STRING,
		      record->name, (uint32_t)strlen(record->name));
	desktop_value(&values[count++], "Path", API_REG_TYPE_STRING,
		      record->path, (uint32_t)strlen(record->path));
	desktop_value(&values[count++], "Arguments", API_REG_TYPE_STRING,
		      record->arguments, (uint32_t)strlen(record->arguments));
	desktop_value(&values[count++], "Enabled", API_REG_TYPE_BOOL, &enabled,
		      sizeof(enabled));
	desktop_value(&values[count++], "Order", API_REG_TYPE_U32,
		      &record->order, sizeof(record->order));
	desktop_value(&values[count++], "Abi", API_REG_TYPE_U32, &record->abi,
		      sizeof(record->abi));
	if (store->kind == DESKTOP_STORE_PROGRAMS) {
		desktop_value(&values[count++], "Ico", API_REG_TYPE_STRING,
			      record->icon, (uint32_t)strlen(record->icon));
	}
	if (store->kind == DESKTOP_STORE_ASSOCIATIONS) {
		desktop_value(&values[count++], "Ext", API_REG_TYPE_STRING,
			      record->extension,
			      (uint32_t)strlen(record->extension));
	}
	if (record->id[0] == '\0') {
		result = desktop_create_record(store, record, values, count);
	} else {
		snprintf(key, sizeof(key), "%s%s%s", desktop_root(store->kind),
			 store->kind == DESKTOP_STORE_ASSOCIATIONS ? "" : ".",
			 record->id);
		reg = regOpen(desktop_hives[store->kind], key,
			      API_REG_OPEN_WRITE, 1);
		if (reg < 0) {
			return (-1);
		}
		result = regSetMany(reg, values, count);
		(void)regClose(reg);
	}
	if (result == 0) {
		(void)desktopStoreRefresh(store);
	}
	return (result);
}

int
desktopStoreRemove(desktop_store_t *store, const char *id)
{
	char key[96];

	if (store == NULL || store->handle < 0 || store->kind < 0 ||
	    store->kind > DESKTOP_STORE_AUTOSTART || id == NULL ||
	    id[0] == '\0' || strnlen(id, DESKTOP_KEY_CAP) == DESKTOP_KEY_CAP ||
	    strchr(id, '.') != NULL || strchr(id, '/') != NULL ||
	    strchr(id, '\\') != NULL) {
		errno = EINVAL;
		return (-1);
	}
	snprintf(key, sizeof(key), "%s%s%s", desktop_root(store->kind),
		 store->kind == DESKTOP_STORE_ASSOCIATIONS ? "" : ".", id);
	if (regRemoveTree(desktop_hives[store->kind], key, 1) != 0) {
		return (-1);
	}
	(void)desktopStoreRefresh(store);
	return (0);
}

int
desktopRecordLaunch(const desktop_record_t *record, const char *file)
{
	if (record == NULL || !record->enabled) {
		errno = EINVAL;
		return (-1);
	}
	if (desktopRecordValidate(DESKTOP_STORE_PROGRAMS, record) != 0) {
		return (-1);
	}
	return (procSpawnArguments(record->path, record->arguments, file,
				   record->abi));
}

const desktop_record_t *
desktopAssociation(const desktop_store_t *store, const char *filename)
{
	const char *extension, *configured;
	size_t i;

	if (store == NULL || store->kind != DESKTOP_STORE_ASSOCIATIONS ||
	    filename == NULL) {
		return (NULL);
	}
	extension = strrchr(filename, '.');
	if (extension == NULL) {
		return (NULL);
	}
	for (i = 0; i < store->count; i++) {
		configured = store->records[i].extension;
		configured += *configured == '.';
		if (store->records[i].enabled &&
		    strcasecmp(extension + 1, configured) == 0) {
			return (&store->records[i]);
		}
	}
	return (NULL);
}
