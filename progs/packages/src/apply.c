/* !DEFINES!

$define %type apply_buffer as growable transaction metadata buffer
$define %type apply_path as installed path and archive object type
$define %type apply_entry as staged archive object and filesystem metadata
$define %type apply_package as one planned package and its path manifests
$define %type apply_undo as reversible committed filesystem operation
$define %type apply_context as complete package transaction state
$define %type apply_memory as borrowed in-memory package source
$define %func apply_buffer_write as function with args buffer, data, size
$define %func apply_buffer_text as function with args buffer, text
$define %func apply_join as function with args base, relative, path
$define %func apply_info_path as function with args config, package, path
$define %func apply_normalize as function with args archive path, directory,
	path
$define %func apply_mkdir as function with args path
$define %func apply_write_file as function with args path, data, size
$define %func apply_stage_path as function with args context, prefix, path
$define %func apply_path_add as function with args paths, count, capacity,
	path, kind
$define %func apply_manifest_load as function with args path, paths, count
$define %func apply_manifest_build as function with args package, buffer
$define %func apply_memory_read as function with args context, offset,
	buffer, size
$define %func apply_progress_work as function with args package, work
$define %func apply_progress_columns as function with args void
$define %func apply_progress_write as procedure with args text, length,
	columns, column, rows
$define %func apply_progress_render as procedure with args context, phase, name,
	complete, force
$define %func apply_progress_begin as function with args context, package
$define %func apply_progress_advance as procedure with args context, size
$define %func apply_progress_finish_package as procedure with args context
$define %func apply_progress_end as procedure with args context, success
$define %func apply_package_add as function with args context, change, package
$define %func apply_entry_add as function with args context, package, tar entry
$define %func apply_archive_entry as function with args context, tar entry,
	phase, data, size
$define %func apply_archive_verify as function with args package, archive
$define %func apply_package_stage as function with args context, package,
	transport
$define %func apply_find_new as function with args context, path, kind
$define %func apply_old_owned as function with args context, path
$define %func apply_preflight as function with args context
$define %func apply_undo_add as function with args context, path, backup,
	kind
$define %func apply_backup as function with args context, path, undo kind
$define %func apply_attributes as function with args path, entry
$define %func apply_directory as function with args context, path
$define %func apply_install_entry as function with args context, entry
$define %func apply_remove_path as function with args context, path
$define %func apply_remove_old as function with args context
$define %func apply_commit_files as function with args context
$define %func apply_status_build as function with args context, buffer
$define %func apply_state_stage as function with args context
$define %func apply_state_commit as function with args context
$define %func apply_rollback as procedure with args context
$define %func apply_finish as procedure with args context, success
$define %func apply_prepare as function with args context
$define %func pm_apply_plan as function with args config, catalogue, plan

*/

/* !SPACE!

$space %internal apply_buffer_write, apply_buffer_text, apply_join
$space %internal apply_info_path, apply_normalize, apply_mkdir
$space %internal apply_write_file, apply_stage_path, apply_path_add
$space %internal apply_manifest_load, apply_manifest_build
$space %internal apply_memory_read, apply_progress_work
$space %internal apply_progress_columns, apply_progress_write
$space %internal apply_progress_render, apply_progress_begin
$space %internal apply_progress_advance, apply_progress_finish_package
$space %internal apply_progress_end, apply_package_add, apply_entry_add
$space %internal apply_archive_entry, apply_archive_verify
$space %internal apply_package_stage, apply_find_new, apply_old_owned
$space %internal apply_preflight, apply_undo_add, apply_backup
$space %internal apply_attributes, apply_directory, apply_install_entry
$space %internal apply_remove_path, apply_remove_old, apply_commit_files
$space %internal apply_status_build, apply_state_stage, apply_state_commit
$space %internal apply_rollback, apply_finish, apply_prepare
$space %export pm_apply_plan

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES.
 */

#include <pm_apply.h>
#include <pm_archive.h>
#include <pm_file.h>
#include <pm_release.h>

#include <errno.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define APPLY_ENTRY_FILE	1U
#define APPLY_ENTRY_DIRECTORY	2U
#define APPLY_ENTRY_SYMLINK	3U
#define APPLY_ENTRY_HARDLINK	4U

#define APPLY_UNDO_REPLACE	1U
#define APPLY_UNDO_REMOVE	2U
#define APPLY_UNDO_DIRECTORY	3U

struct apply_buffer {
	char *data;
	size_t size, capacity;
};

struct apply_path {
	char *path;
	unsigned int kind;
};

struct apply_entry {
	char *path;
	char *link;
	char *stage;
	uint64_t size, written;
	int64_t mtime;
	uint32_t mode, uid, gid, mtime_nsec;
	unsigned int kind;
	int handle;
};

struct apply_package {
	const struct pkg_package *package;
	const struct pkg_package *installed;
	struct apply_entry *entries;
	struct apply_path *old_paths;
	char *info_path;
	char *manifest_stage;
	size_t entry_count, entry_capacity;
	size_t old_count, old_capacity;
	enum pm_change_action action;
};

struct apply_undo {
	char *path;
	char *backup;
	unsigned int kind;
};

struct apply_context {
	const struct pm_config *config;
	const struct pm_catalogue *catalogue;
	const struct pm_plan *plan;
	struct apply_package *packages;
	struct apply_package *active;
	struct apply_entry *current;
	struct apply_undo *undo;
	char *transaction;
	char *status_path;
	char *status_stage;
	size_t package_count;
	size_t undo_count, undo_capacity;
	size_t sequence;
	uint64_t progress_total, progress_done;
	uint64_t progress_package_total, progress_package_done;
	unsigned int progress_percent, progress_rows;
	int progress_started;
};

struct apply_memory {
	const unsigned char *data;
	size_t size;
};

static int
apply_buffer_write(struct apply_buffer *buffer, const void *data, size_t size)
{
	char *grown;
	size_t capacity, needed;

	if (size > SIZE_MAX - buffer->size - 1) {
		return (PKG_EOVERFLOW);
	}
	needed = buffer->size + size + 1;
	if (needed > buffer->capacity) {
		capacity = buffer->capacity == 0 ? 4096 : buffer->capacity;
		while (capacity < needed) {
			if (capacity > SIZE_MAX / 2) {
				capacity = needed;
				break;
			}
			capacity *= 2;
		}
		grown = realloc(buffer->data, capacity);
		if (grown == NULL) {
			return (PKG_ENOMEM);
		}
		buffer->data = grown;
		buffer->capacity = capacity;
	}
	if (size != 0) {
		memcpy(buffer->data + buffer->size, data, size);
	}
	buffer->size += size;
	buffer->data[buffer->size] = 0;
	return (PKG_OK);
}

static int
apply_buffer_text(struct apply_buffer *buffer, const char *text)
{
	return (apply_buffer_write(buffer, text, strlen(text)));
}

static int
apply_join(const char *base, const char *relative, char **path)
{
	char *result;
	size_t base_size, relative_size, slash;

	if (base == NULL || base[0] != '/' || relative == NULL || path == NULL) {
		return (PKG_EINVAL);
	}
	base_size = strlen(base);
	while (base_size > 1 && base[base_size - 1] == '/') {
		base_size--;
	}
	while (*relative == '/') {
		relative++;
	}
	relative_size = strlen(relative);
	slash = base_size == 1 ? 0 : 1;
	if (relative_size > SIZE_MAX - base_size - slash - 1 ||
	    base_size + slash + relative_size >= API_FS_PATH_MAX) {
		return (PKG_EOVERFLOW);
	}
	result = malloc(base_size + slash + relative_size + 1);
	if (result == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(result, base, base_size);
	if (slash != 0) {
		result[base_size] = '/';
	}
	memcpy(result + base_size + slash, relative, relative_size + 1);
	*path = result;
	return (PKG_OK);
}

static int
apply_info_path(const struct pm_config *config,
    const struct pkg_package *package, char **path)
{
	struct apply_buffer relative;
	const char *name, *architecture;
	int ret;

	memset(&relative, 0, sizeof(relative));
	name = pkg_package_field(package, PKG_NAME);
	architecture = pkg_package_field(package, PKG_ARCHITECTURE);
	if (!pkg_name_valid(name) ||
	    !pm_repository_path_valid(architecture) ||
	    strchr(architecture, '/') != NULL) {
		return (PKG_EFORMAT);
	}
	ret = apply_buffer_text(&relative, "info/");
	if (ret == PKG_OK) {
		ret = apply_buffer_text(&relative, name);
	}
	if (ret == PKG_OK) {
		ret = apply_buffer_text(&relative, ".");
	}
	if (ret == PKG_OK) {
		ret = apply_buffer_text(&relative, architecture);
	}
	if (ret == PKG_OK) {
		ret = apply_buffer_text(&relative, ".list");
	}
	if (ret == PKG_OK) {
		ret = apply_join(config->state_path, relative.data, path);
	}
	free(relative.data);
	return (ret);
}

static int
apply_normalize(const char *archive_path, int directory, char **path)
{
	char *copy;
	const char *start;
	size_t size;

	if (archive_path == NULL || path == NULL) {
		return (PKG_EINVAL);
	}
	start = archive_path;
	while (start[0] == '.' && start[1] == '/') {
		start += 2;
	}
	size = strlen(start);
	if (directory) {
		while (size != 0 && start[size - 1] == '/') {
			size--;
		}
	}
	if (size == 0 || (size == 1 && start[0] == '.')) {
		*path = NULL;
		return (PKG_OK);
	}
	copy = malloc(size + 1);
	if (copy == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(copy, start, size);
	copy[size] = 0;
	if (!pm_install_path_valid(copy)) {
		free(copy);
		return (PKG_EFORMAT);
	}
	*path = copy;
	return (PKG_OK);
}

static int
apply_mkdir(const char *path)
{
	struct api_fs_stat status;
	char *copy;
	char saved;
	size_t i, size;

	if (path == NULL || path[0] != '/') {
		return (PKG_EINVAL);
	}
	size = strlen(path);
	if (size >= API_FS_PATH_MAX) {
		return (PKG_EOVERFLOW);
	}
	copy = malloc(size + 1);
	if (copy == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(copy, path, size + 1);
	for (i = 1; i <= size; i++) {
		if (copy[i] != '/' && copy[i] != 0) {
			continue;
		}
		saved = copy[i];
		copy[i] = 0;
		memset(&status, 0, sizeof(status));
		if (fsStat(copy, &status, API_FS_STAT_NOFOLLOW) != 0) {
			if (dataDir(API_DATA_DIR_MKDIR, copy, NULL) != 0) {
				free(copy);
				return (PKG_EIO);
			}
		} else if (status.type != API_FS_TYPE_DIR) {
			free(copy);
			return (PKG_ECONFLICT);
		}
		copy[i] = saved;
	}
	free(copy);
	return (PKG_OK);
}

static int
apply_write_file(const char *path, const void *data, size_t size)
{
	int handle, ret;

	handle = dataOpen(path, API_OPEN_WRITE | API_OPEN_CREATE |
	    API_OPEN_TRUNC);
	if (handle < 0) {
		return (PKG_EIO);
	}
	ret = dataWriteFull(handle, data, size) == 0 ? PKG_OK : PKG_EIO;
	if (dataClose(handle) != 0 && ret == PKG_OK) {
		ret = PKG_EIO;
	}
	return (ret);
}

static int
apply_stage_path(struct apply_context *context, const char *prefix,
    char **path)
{
	char name[64];
	int length;

	length = snprintf(name, sizeof(name), "%s-%zu", prefix,
	    context->sequence++);
	if (length < 0 || (size_t)length >= sizeof(name)) {
		return (PKG_EOVERFLOW);
	}
	return (apply_join(context->transaction, name, path));
}

static int
apply_path_add(struct apply_path **paths, size_t *count, size_t *capacity,
    const char *path, unsigned int kind)
{
	struct apply_path *grown;
	char *copy;
	size_t grown_capacity;

	if (*count == *capacity) {
		grown_capacity = *capacity == 0 ? 32 : *capacity * 2;
		if (grown_capacity < *capacity ||
		    grown_capacity > SIZE_MAX / sizeof(*grown)) {
			return (PKG_EOVERFLOW);
		}
		grown = realloc(*paths, grown_capacity * sizeof(*grown));
		if (grown == NULL) {
			return (PKG_ENOMEM);
		}
		*paths = grown;
		*capacity = grown_capacity;
	}
	copy = malloc(strlen(path) + 1);
	if (copy == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(copy, path, strlen(path) + 1);
	(*paths)[*count].path = copy;
	(*paths)[*count].kind = kind;
	(*count)++;
	return (PKG_OK);
}

static int
apply_manifest_load(const char *path, struct apply_path **paths,
    size_t *count)
{
	char *text, *line, *end;
	size_t size, capacity;
	unsigned int kind;
	int ret;

	*paths = NULL;
	*count = 0;
	capacity = 0;
	text = NULL;
	ret = pm_file_read_all(path, &text, &size);
	if (ret != PKG_OK) {
		return (ret);
	}
	line = text;
	while (*line != 0) {
		end = strchr(line, '\n');
		if (end == NULL) {
			ret = PKG_EFORMAT;
			break;
		}
		*end = 0;
		if (line[1] != '\t' || !pm_install_path_valid(line + 2)) {
			ret = PKG_EFORMAT;
			break;
		}
		kind = line[0] == 'f' ? APPLY_ENTRY_FILE :
		    line[0] == 'd' ? APPLY_ENTRY_DIRECTORY :
		    line[0] == 'l' ? APPLY_ENTRY_SYMLINK :
		    line[0] == 'h' ? APPLY_ENTRY_HARDLINK : 0;
		if (kind == 0) {
			ret = PKG_EFORMAT;
			break;
		}
		ret = apply_path_add(paths, count, &capacity, line + 2, kind);
		if (ret != PKG_OK) {
			break;
		}
		line = end + 1;
	}
	free(text);
	if (ret != PKG_OK) {
		while (*count != 0) {
			free((*paths)[--*count].path);
		}
		free(*paths);
		*paths = NULL;
	}
	return (ret);
}

static int
apply_manifest_build(const struct apply_package *package,
    struct apply_buffer *buffer)
{
	const struct apply_entry *entry;
	char kind;
	size_t i;
	int ret;

	for (i = 0; i < package->entry_count; i++) {
		entry = &package->entries[i];
		kind = entry->kind == APPLY_ENTRY_FILE ? 'f' :
		    entry->kind == APPLY_ENTRY_DIRECTORY ? 'd' :
		    entry->kind == APPLY_ENTRY_SYMLINK ? 'l' : 'h';
		ret = apply_buffer_write(buffer, &kind, 1);
		if (ret == PKG_OK) {
			ret = apply_buffer_text(buffer, "\t");
		}
		if (ret == PKG_OK) {
			ret = apply_buffer_text(buffer, entry->path);
		}
		if (ret == PKG_OK) {
			ret = apply_buffer_text(buffer, "\n");
		}
		if (ret != PKG_OK) {
			return (ret);
		}
	}
	return (PKG_OK);
}

static long
apply_memory_read(void *argument, uint64_t offset, void *buffer, size_t size)
{
	struct apply_memory *memory;

	memory = argument;
	if (offset > memory->size) {
		return (-1);
	}
	if (size > memory->size - (size_t)offset) {
		size = memory->size - (size_t)offset;
	}
	if (size != 0) {
		memcpy(buffer, memory->data + (size_t)offset, size);
	}
	return ((long)size);
}

static int
apply_progress_work(const struct apply_package *package, uint64_t *work)
{
	const struct pkg_package *identity;
	uint64_t total;

	identity = package->package != NULL ? package->package :
	    package->installed;
	if (identity == NULL || work == NULL) {
		return (PKG_EINVAL);
	}
	total = identity->installed_size;
	if (package->package != NULL) {
		if (UINT64_MAX - total < identity->archive_size) {
			return (PKG_EOVERFLOW);
		}
		total += identity->archive_size;
	}
	*work = total == 0 ? 1 : total;
	return (PKG_OK);
}

static unsigned int
apply_progress_columns(void)
{
	struct api_con_size size;
	int handle, status, saved_errno;

	saved_errno = errno;
	handle = ioGetStandard(IO_STANDARD_OUTPUT);
	status = handle < 0 ? -1 : conGetSize(handle, &size);
	errno = saved_errno;
	if (status != 0 || size.cols == 0) {
		return (0);
	}
	return (size.cols > 1 ? size.cols - 1 : 1);
}

static void
apply_progress_write(const char *text, size_t length, unsigned int columns,
    unsigned int *column, unsigned int *rows)
{
	size_t chunk;

	if (columns == 0) {
		(void)fwrite(text, 1, length, stdout);
		return;
	}
	while (length != 0) {
		if (*column == columns) {
			(void)fputc('\n', stdout);
			*column = 0;
			(*rows)++;
		}
		chunk = columns - *column;
		if (chunk > length) {
			chunk = length;
		}
		(void)fwrite(text, 1, chunk, stdout);
		*column += (unsigned int)chunk;
		text += chunk;
		length -= chunk;
	}
}

static void
apply_progress_render(struct apply_context *context, const char *phase,
    const char *name, int complete, int force)
{
	char bar[30], suffix[16];
	uint64_t done, total;
	size_t length;
	unsigned int filled, i, percent, columns, column, rows;

	if (context->progress_total == 0) {
		return;
	}
	if (complete) {
		percent = 100;
	} else {
		done = context->progress_done;
		total = context->progress_total;
		while (done > UINT64_MAX / 95) {
			done >>= 1;
			total >>= 1;
		}
		percent = (unsigned int)(done * 95 / total);
		if (percent > 95) {
			percent = 95;
		}
	}
	if (!complete && !force && context->progress_started &&
	    context->progress_percent == percent) {
		return;
	}
	columns = apply_progress_columns();
	if (columns != 0) {
		(void)fputc('\r', stdout);
		if (context->progress_rows > 1) {
			(void)printf("\033[%uA", context->progress_rows - 1);
		}
		(void)fputs("\033[J", stdout);
	}
	column = 0;
	rows = 1;
	filled = percent * 30 / 100;
	for (i = 0; i < 30; i++) {
		bar[i] = i < filled ? '#' : '-';
	}
	apply_progress_write("Progress: [", 11, columns, &column, &rows);
	apply_progress_write(bar, sizeof(bar), columns, &column, &rows);
	length = (size_t)snprintf(suffix, sizeof(suffix), "] %3u%% ", percent);
	apply_progress_write(suffix, length, columns, &column, &rows);
	if (phase != NULL) {
		apply_progress_write(phase, strlen(phase), columns, &column, &rows);
	}
	if (name != NULL && name[0] != 0) {
		apply_progress_write(" ", 1, columns, &column, &rows);
		apply_progress_write(name, strlen(name), columns, &column, &rows);
	}
	if (columns == 0) {
		(void)fputc('\n', stdout);
	}
	(void)fflush(stdout);
	context->progress_percent = percent;
	context->progress_started = 1;
	context->progress_rows = columns != 0 ? rows : 0;
}

static int
apply_progress_begin(struct apply_context *context,
    const struct apply_package *package)
{
	const char *name;
	int ret;

	ret = apply_progress_work(package, &context->progress_package_total);
	if (ret != PKG_OK) {
		return (ret);
	}
	context->progress_package_done = 0;
	name = pkg_package_field(package->package, PKG_NAME);
	apply_progress_render(context, "Downloading", name, 0, 1);
	return (PKG_OK);
}

static void
apply_progress_advance(struct apply_context *context, uint64_t size)
{
	uint64_t remaining;

	remaining = context->progress_package_total -
	    context->progress_package_done;
	if (size > remaining) {
		size = remaining;
	}
	context->progress_package_done += size;
	context->progress_done += size;
}

static void
apply_progress_finish_package(struct apply_context *context)
{
	apply_progress_advance(context, context->progress_package_total -
	    context->progress_package_done);
}

static void
apply_progress_end(struct apply_context *context, int success)
{
	if (success) {
		context->progress_done = context->progress_total;
		apply_progress_render(context, "Done", NULL, 1, 1);
	}
	if (context->progress_rows != 0) {
		(void)fputc('\n', stdout);
		(void)fflush(stdout);
		context->progress_rows = 0;
	}
}

static int
apply_package_add(struct apply_context *context,
    const struct pm_change *change, struct apply_package **package)
{
	struct apply_package *target;
	const struct pkg_package *identity;
	int ret;

	target = &context->packages[context->package_count++];
	memset(target, 0, sizeof(*target));
	target->package = change->package;
	target->installed = change->installed;
	target->action = change->action;
	identity = change->package != NULL ? change->package : change->installed;
	ret = apply_info_path(context->config, identity, &target->info_path);
	if (ret == PKG_OK && change->installed != NULL) {
		ret = apply_manifest_load(target->info_path, &target->old_paths,
		    &target->old_count);
		if (ret == PKG_ENOTFOUND) {
			ret = PKG_EFORMAT;
		}
		target->old_capacity = target->old_count;
	}
	if (ret != PKG_OK) {
		return (ret);
	}
	*package = target;
	return (PKG_OK);
}

static int
apply_entry_add(struct apply_context *context,
    struct apply_package *package, const struct la_tar_entry *tar_entry)
{
	struct apply_entry *entry, *grown;
	char *path, *link;
	size_t capacity, i;
	unsigned int kind;
	int directory, error, ret;

	directory = tar_entry->type == '5';
	ret = apply_normalize(tar_entry->path, directory, &path);
	if (ret != PKG_OK || path == NULL) {
		return (ret);
	}
	kind = tar_entry->type == '0' ? APPLY_ENTRY_FILE :
	    tar_entry->type == '5' ? APPLY_ENTRY_DIRECTORY :
	    tar_entry->type == '2' ? APPLY_ENTRY_SYMLINK :
	    tar_entry->type == '1' ? APPLY_ENTRY_HARDLINK : 0;
	if (kind == 0) {
		free(path);
		return (PKG_EUNSUPPORTED);
	}
	for (i = 0; i < package->entry_count; i++) {
		if (strcmp(package->entries[i].path, path) == 0) {
			free(path);
			return (package->entries[i].kind == APPLY_ENTRY_DIRECTORY &&
			    kind == APPLY_ENTRY_DIRECTORY ? PKG_OK : PKG_EFORMAT);
		}
	}
	link = NULL;
	if (kind == APPLY_ENTRY_SYMLINK) {
		if (tar_entry->link == NULL || tar_entry->link[0] == 0 ||
		    strlen(tar_entry->link) >= API_FS_PATH_MAX) {
			free(path);
			return (PKG_EFORMAT);
		}
		link = malloc(strlen(tar_entry->link) + 1);
		if (link == NULL) {
			free(path);
			return (PKG_ENOMEM);
		}
		memcpy(link, tar_entry->link, strlen(tar_entry->link) + 1);
	} else if (kind == APPLY_ENTRY_HARDLINK) {
		ret = apply_normalize(tar_entry->link, 0, &link);
		if (ret != PKG_OK || link == NULL) {
			free(path);
			return (ret == PKG_OK ? PKG_EFORMAT : ret);
		}
	}
	if (package->entry_count == package->entry_capacity) {
		capacity = package->entry_capacity == 0 ? 32 :
		    package->entry_capacity * 2;
		if (capacity < package->entry_capacity ||
		    capacity > SIZE_MAX / sizeof(*grown)) {
			free(path);
			free(link);
			return (PKG_EOVERFLOW);
		}
		grown = realloc(package->entries, capacity * sizeof(*grown));
		if (grown == NULL) {
			free(path);
			free(link);
			return (PKG_ENOMEM);
		}
		package->entries = grown;
		package->entry_capacity = capacity;
	}
	entry = &package->entries[package->entry_count++];
	memset(entry, 0, sizeof(*entry));
	entry->path = path;
	entry->link = link;
	entry->size = tar_entry->size;
	entry->mtime = tar_entry->mtime;
	entry->mode = tar_entry->mode;
	entry->uid = tar_entry->uid;
	entry->gid = tar_entry->gid;
	entry->mtime_nsec = tar_entry->mtime_nsec;
	entry->kind = kind;
	entry->handle = -1;
	if (kind == APPLY_ENTRY_FILE) {
		ret = apply_stage_path(context, "new", &entry->stage);
		if (ret == PKG_OK) {
			entry->handle = dataOpen(entry->stage, API_OPEN_WRITE |
			    API_OPEN_CREATE | API_OPEN_TRUNC);
			if (entry->handle < 0) {
				error = errno;
				fprintf(stderr, "apt: cannot create staging file for "
				    "%s: %s (errno=%d)\n", entry->path,
				    strerror(error), error);
				ret = PKG_EIO;
			}
		}
		if (ret != PKG_OK) {
			return (ret);
		}
	}
	return (PKG_OK);
}

static int
apply_archive_entry(void *argument, const struct la_tar_entry *tar_entry,
    int phase, const void *data, size_t size)
{
	struct apply_context *context;
	struct apply_entry *entry;
	size_t before;
	int error, ret;

	context = argument;
	if (phase == LA_TAR_BEGIN) {
		context->current = NULL;
		before = context->active->entry_count;
		ret = apply_entry_add(context, context->active, tar_entry);
		if (ret == PKG_OK && context->active->entry_count > before) {
			context->current = &context->active->entries[
			    context->active->entry_count - 1];
		}
		return (ret);
	}
	if (context->current == NULL) {
		return (PKG_OK);
	}
	entry = context->current;
	if (entry->kind != APPLY_ENTRY_FILE) {
		return (PKG_OK);
	}
	if (phase == LA_TAR_DATA) {
		if (size > entry->size - entry->written) {
			fprintf(stderr, "apt: archive entry %s exceeds its "
			    "declared size\n", entry->path);
			return (PKG_EFORMAT);
		}
		if (dataWriteFull(entry->handle, data, size) != 0) {
			error = errno;
			fprintf(stderr, "apt: cannot write staging file for "
			    "%s: %s (errno=%d)\n", entry->path,
			    strerror(error), error);
			return (PKG_EIO);
		}
		entry->written += size;
		apply_progress_advance(context, size);
		apply_progress_render(context, "Unpacking",
		    pkg_package_field(context->active->package, PKG_NAME), 0, 0);
		return (PKG_OK);
	}
	if (phase != LA_TAR_END) {
		return (PKG_EFORMAT);
	}
	ret = entry->written == entry->size ? PKG_OK : PKG_EFORMAT;
	if (dataClose(entry->handle) != 0 && ret == PKG_OK) {
		error = errno;
		fprintf(stderr, "apt: cannot close staging file for %s: "
		    "%s (errno=%d)\n", entry->path, strerror(error), error);
		ret = PKG_EIO;
	}
	entry->handle = -1;
	context->current = NULL;
	return (ret);
}

static int
apply_archive_verify(const struct pkg_package *package,
    struct pkg_deb *archive)
{
	struct pkg_package *inside;
	struct pkg_db database;
	char *control;
	int ret;

	pkg_db_init(&database);
	control = NULL;
	ret = pkg_deb_control(archive, &database, &control);
	if (ret == PKG_OK && database.count != 1) {
		ret = PKG_EFORMAT;
	}
	if (ret == PKG_OK) {
		inside = &database.packages[0];
		if (strcmp(pkg_package_field(package, PKG_NAME),
		    pkg_package_field(inside, PKG_NAME)) != 0 ||
		    strcmp(pkg_package_field(package, PKG_VERSION),
		    pkg_package_field(inside, PKG_VERSION)) != 0 ||
		    strcmp(pkg_package_field(package, PKG_ARCHITECTURE),
		    pkg_package_field(inside, PKG_ARCHITECTURE)) != 0) {
			ret = PKG_EVERIFY;
		}
	}
	free(control);
	pkg_db_free(&database);
	return (ret);
}

static int
apply_package_stage(struct apply_context *context,
    struct apply_package *package, struct pm_transport *transport)
{
	const char *name;
	struct apply_memory memory;
	struct pkg_source source;
	struct pkg_deb archive;
	unsigned char *data;
	size_t size;
	int ret;

	if (package->package == NULL) {
		return (PKG_OK);
	}
	ret = apply_progress_begin(context, package);
	if (ret != PKG_OK) {
		return (ret);
	}
	name = pkg_package_field(package->package, PKG_NAME);
	data = NULL;
	size = 0;
	ret = pm_archive_fetch(context->config, package->package, transport,
	    &data, &size);
	if (ret != PKG_OK) {
		return (ret);
	}
	apply_progress_advance(context, package->package->archive_size);
	apply_progress_render(context, "Unpacking", name, 0, 1);
	memory.data = data;
	memory.size = size;
	source.read = apply_memory_read;
	source.context = &memory;
	source.size = size;
	ret = pkg_deb_open(&source, &archive);
	if (ret == PKG_OK) {
		ret = apply_archive_verify(package->package, &archive);
	}
	if (ret == PKG_OK) {
		context->active = package;
		context->current = NULL;
		ret = pkg_deb_walk(&archive, &archive.data, apply_archive_entry,
		    context);
		context->current = NULL;
		context->active = NULL;
	}
	if (ret == PKG_OK) {
		apply_progress_finish_package(context);
		apply_progress_render(context, "Unpacked", name, 0, 1);
	}
	free(data);
	return (ret);
}

static int
apply_find_new(const struct apply_context *context, const char *path,
    unsigned int kind)
{
	const struct apply_package *package;
	const struct apply_entry *entry;
	size_t i, j;

	for (i = 0; i < context->package_count; i++) {
		package = &context->packages[i];
		for (j = 0; j < package->entry_count; j++) {
			entry = &package->entries[j];
			if (strcmp(entry->path, path) == 0 &&
			    (kind == 0 || entry->kind == kind)) {
				return (1);
			}
		}
	}
	return (0);
}

static int
apply_old_owned(const struct apply_context *context, const char *path)
{
	const struct apply_package *package;
	size_t i, j;

	for (i = 0; i < context->package_count; i++) {
		package = &context->packages[i];
		for (j = 0; j < package->old_count; j++) {
			if (strcmp(package->old_paths[j].path, path) == 0) {
				return (1);
			}
		}
	}
	return (0);
}

static int
apply_preflight(struct apply_context *context)
{
	const struct apply_package *package, *other;
	const struct apply_entry *entry, *candidate;
	struct api_fs_stat status;
	char *target;
	size_t i, j, k, l;
	int ret;

	for (i = 0; i < context->package_count; i++) {
		package = &context->packages[i];
		for (j = 0; j < package->entry_count; j++) {
			entry = &package->entries[j];
			for (k = i; k < context->package_count; k++) {
				other = &context->packages[k];
				l = k == i ? j + 1 : 0;
				for (; l < other->entry_count; l++) {
					candidate = &other->entries[l];
					if (strcmp(entry->path,
					    candidate->path) != 0) {
						continue;
					}
					if (entry->kind == APPLY_ENTRY_DIRECTORY &&
					    candidate->kind ==
					    APPLY_ENTRY_DIRECTORY) {
						continue;
					}
					if (entry->kind == APPLY_ENTRY_DIRECTORY ||
					    candidate->kind ==
					    APPLY_ENTRY_DIRECTORY ||
					    (context->plan->flags &
					    PM_PLAN_FORCE_OVERWRITE) == 0) {
						return (PKG_ECONFLICT);
					}
				}
			}
			ret = apply_join(context->config->root_path, entry->path,
			    &target);
			if (ret != PKG_OK) {
				return (ret);
			}
			memset(&status, 0, sizeof(status));
			if (fsStat(target, &status, API_FS_STAT_NOFOLLOW) == 0) {
				if (entry->kind == APPLY_ENTRY_DIRECTORY &&
				    status.type == API_FS_TYPE_DIR) {
					free(target);
					continue;
				}
				if (entry->kind != APPLY_ENTRY_DIRECTORY &&
				    status.type == API_FS_TYPE_DIR) {
					free(target);
					return (PKG_ECONFLICT);
				}
				if (!apply_old_owned(context, entry->path) &&
				    (context->plan->flags &
				    PM_PLAN_FORCE_OVERWRITE) == 0) {
					free(target);
					return (PKG_ECONFLICT);
				}
			} else if (errno != ENOENT) {
				free(target);
				return (PKG_EIO);
			}
			free(target);
		}
	}
	return (PKG_OK);
}

static int
apply_undo_add(struct apply_context *context, const char *path,
    const char *backup, unsigned int kind)
{
	struct apply_undo *undo, *grown;
	char *path_copy, *backup_copy;
	size_t capacity;

	if (context->undo_count == context->undo_capacity) {
		capacity = context->undo_capacity == 0 ? 64 :
		    context->undo_capacity * 2;
		if (capacity < context->undo_capacity ||
		    capacity > SIZE_MAX / sizeof(*grown)) {
			return (PKG_EOVERFLOW);
		}
		grown = realloc(context->undo, capacity * sizeof(*grown));
		if (grown == NULL) {
			return (PKG_ENOMEM);
		}
		context->undo = grown;
		context->undo_capacity = capacity;
	}
	path_copy = malloc(strlen(path) + 1);
	backup_copy = backup == NULL ? NULL : malloc(strlen(backup) + 1);
	if (path_copy == NULL || (backup != NULL && backup_copy == NULL)) {
		free(path_copy);
		free(backup_copy);
		return (PKG_ENOMEM);
	}
	memcpy(path_copy, path, strlen(path) + 1);
	if (backup != NULL) {
		memcpy(backup_copy, backup, strlen(backup) + 1);
	}
	undo = &context->undo[context->undo_count++];
	undo->path = path_copy;
	undo->backup = backup_copy;
	undo->kind = kind;
	return (PKG_OK);
}

static int
apply_backup(struct apply_context *context, const char *path,
    unsigned int undo_kind)
{
	struct api_fs_stat status;
	char *backup;
	int ret;

	memset(&status, 0, sizeof(status));
	if (fsStat(path, &status, API_FS_STAT_NOFOLLOW) != 0) {
		if (errno != ENOENT) {
			return (PKG_EIO);
		}
		return (apply_undo_add(context, path, NULL, undo_kind));
	}
	if (status.type == API_FS_TYPE_DIR) {
		return (PKG_ECONFLICT);
	}
	ret = apply_stage_path(context, "old", &backup);
	if (ret != PKG_OK) {
		return (ret);
	}
	if (fsRename(path, backup) != 0) {
		free(backup);
		return (PKG_EIO);
	}
	ret = apply_undo_add(context, path, backup, undo_kind);
	if (ret != PKG_OK) {
		(void)fsRename(backup, path);
	}
	free(backup);
	return (ret);
}

static int
apply_attributes(const char *path, const struct apply_entry *entry)
{
	struct api_fs_attr attributes;

	memset(&attributes, 0, sizeof(attributes));
	attributes.mask = API_FS_ATTR_MODE | API_FS_ATTR_UID |
	    API_FS_ATTR_GID | API_FS_ATTR_MTIME;
	attributes.mode = entry->mode;
	attributes.uid = entry->uid;
	attributes.gid = entry->gid;
	attributes.mtime = entry->mtime;
	attributes.mtime_nsec = entry->mtime_nsec;
	return (fsSetAttr(path, &attributes) == 0 ? PKG_OK : PKG_EIO);
}

static int
apply_directory(struct apply_context *context, const char *path)
{
	struct api_fs_stat status;
	char *copy;
	char saved;
	size_t i, size;
	int ret;

	size = strlen(path);
	if (path[0] != '/' || size >= API_FS_PATH_MAX) {
		return (PKG_EFORMAT);
	}
	copy = malloc(size + 1);
	if (copy == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(copy, path, size + 1);
	ret = PKG_OK;
	for (i = 1; ret == PKG_OK && i <= size; i++) {
		if (copy[i] != '/' && copy[i] != 0) {
			continue;
		}
		saved = copy[i];
		copy[i] = 0;
		memset(&status, 0, sizeof(status));
		if (fsStat(copy, &status, API_FS_STAT_NOFOLLOW) == 0) {
			if (status.type != API_FS_TYPE_DIR) {
				ret = PKG_ECONFLICT;
			}
		} else if (errno != ENOENT) {
			ret = PKG_EIO;
		} else if (dataDir(API_DATA_DIR_MKDIR, copy, NULL) != 0) {
			ret = PKG_EIO;
		} else {
			ret = apply_undo_add(context, copy, NULL,
			    APPLY_UNDO_DIRECTORY);
			if (ret != PKG_OK) {
				(void)dataDir(API_DATA_DIR_RMDIR, copy, NULL);
			}
		}
		copy[i] = saved;
	}
	free(copy);
	return (ret);
}

static int
apply_install_entry(struct apply_context *context,
    struct apply_entry *entry)
{
	struct api_fs_stat status;
	char *target, *parent, *link_target, *slash;
	int existed, ret;

	target = NULL;
	parent = NULL;
	link_target = NULL;
	ret = apply_join(context->config->root_path, entry->path, &target);
	if (ret != PKG_OK) {
		return (ret);
	}
	memset(&status, 0, sizeof(status));
	existed = fsStat(target, &status, API_FS_STAT_NOFOLLOW) == 0;
	if (entry->kind == APPLY_ENTRY_DIRECTORY) {
		if (existed && status.type != API_FS_TYPE_DIR) {
			ret = apply_backup(context, target,
			    APPLY_UNDO_REPLACE);
			if (ret != PKG_OK) {
				free(target);
				return (ret);
			}
			existed = 0;
		}
		ret = apply_directory(context, target);
		if (ret == PKG_OK && !existed) {
			ret = apply_attributes(target, entry);
		}
		free(target);
		return (ret);
	}
	parent = malloc(strlen(target) + 1);
	if (parent == NULL) {
		free(target);
		return (PKG_ENOMEM);
	}
	memcpy(parent, target, strlen(target) + 1);
	slash = strrchr(parent, '/');
	if (slash != NULL && slash != parent) {
		*slash = 0;
		ret = apply_directory(context, parent);
	}
	free(parent);
	if (ret != PKG_OK) {
		free(target);
		return (ret);
	}
	ret = apply_backup(context, target, APPLY_UNDO_REPLACE);
	if (ret != PKG_OK) {
		free(target);
		return (ret);
	}
	if (entry->kind == APPLY_ENTRY_FILE) {
		if (fsRename(entry->stage, target) != 0) {
			ret = PKG_EIO;
		} else {
			ret = apply_attributes(target, entry);
		}
	} else if (entry->kind == APPLY_ENTRY_SYMLINK) {
		ret = fsLinkNew(entry->link, target, API_LINK_SYMLINK) == 0 ?
		    PKG_OK : PKG_EIO;
	} else {
		ret = apply_join(context->config->root_path, entry->link,
		    &link_target);
		if (ret == PKG_OK) {
			ret = fsLinkNew(link_target, target, API_LINK_HARD) == 0 ?
			    PKG_OK : PKG_EIO;
		}
	}
	free(link_target);
	free(target);
	return (ret);
}

static int
apply_remove_path(struct apply_context *context,
    const struct apply_path *path)
{
	char *target;
	int ret;

	if (path->kind == APPLY_ENTRY_DIRECTORY) {
		return (PKG_OK);
	}
	ret = apply_join(context->config->root_path, path->path, &target);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = apply_backup(context, target, APPLY_UNDO_REMOVE);
	free(target);
	return (ret);
}

static int
apply_remove_old(struct apply_context *context)
{
	const struct apply_package *package;
	const struct apply_path *path;
	size_t i, j;
	int ret;

	ret = PKG_OK;
	for (i = 0; ret == PKG_OK && i < context->package_count; i++) {
		package = &context->packages[i];
		for (j = 0; ret == PKG_OK && j < package->old_count; j++) {
			path = &package->old_paths[j];
			if (apply_find_new(context, path->path, 0)) {
				continue;
			}
			ret = apply_remove_path(context, path);
		}
	}
	return (ret);
}

static int
apply_commit_files(struct apply_context *context)
{
	struct apply_package *package;
	struct apply_entry *entry;
	size_t i, j;
	int ret;

	ret = PKG_OK;
	for (i = 0; ret == PKG_OK && i < context->package_count; i++) {
		package = &context->packages[i];
		for (j = 0; ret == PKG_OK && j < package->entry_count; j++) {
			entry = &package->entries[j];
			if (entry->kind == APPLY_ENTRY_DIRECTORY) {
				ret = apply_install_entry(context, entry);
			}
		}
	}
	for (i = 0; ret == PKG_OK && i < context->package_count; i++) {
		package = &context->packages[i];
		for (j = 0; ret == PKG_OK && j < package->entry_count; j++) {
			entry = &package->entries[j];
			if (entry->kind == APPLY_ENTRY_FILE ||
			    entry->kind == APPLY_ENTRY_SYMLINK) {
				ret = apply_install_entry(context, entry);
			}
		}
	}
	for (i = 0; ret == PKG_OK && i < context->package_count; i++) {
		package = &context->packages[i];
		for (j = 0; ret == PKG_OK && j < package->entry_count; j++) {
			entry = &package->entries[j];
			if (entry->kind == APPLY_ENTRY_HARDLINK) {
				ret = apply_install_entry(context, entry);
			}
		}
	}
	if (ret == PKG_OK) {
		ret = apply_remove_old(context);
	}
	return (ret);
}

static int
apply_status_build(struct apply_context *context,
    struct apply_buffer *buffer)
{
	const struct pkg_package *package;
	struct pkg_slice paragraph;
	struct pkg_field field;
	size_t i, j, length;
	int changed, ret;

	ret = PKG_OK;
	for (i = 0; ret == PKG_OK && i < context->catalogue->db.count; i++) {
		package = &context->catalogue->db.packages[i];
		if ((package->flags & PKG_INSTALLED) == 0) {
			continue;
		}
		changed = 0;
		for (j = 0; j < context->plan->count; j++) {
			if (context->plan->changes[j].installed == package) {
				changed = 1;
				break;
			}
		}
		if (changed) {
			continue;
		}
		length = strlen(package->control);
		while (length != 0 && package->control[length - 1] == '\n') {
			length--;
		}
		ret = apply_buffer_write(buffer, package->control, length);
		if (ret == PKG_OK) {
			ret = apply_buffer_text(buffer, "\n");
		}
		if (ret == PKG_OK) {
			ret = apply_buffer_text(buffer, "\n");
		}
	}
	for (i = 0; ret == PKG_OK && i < context->package_count; i++) {
		package = context->packages[i].package;
		if (package == NULL) {
			continue;
		}
		paragraph.data = package->control;
		paragraph.size = strlen(package->control);
		if (pkg_field_get(paragraph, "Status", &field) != PKG_DONE ||
		    pkg_field_get(paragraph, "Auto-Installed", &field) !=
		    PKG_DONE) {
			return (PKG_EFORMAT);
		}
		length = paragraph.size;
		while (length != 0 && package->control[length - 1] == '\n') {
			length--;
		}
		ret = apply_buffer_write(buffer, package->control, length);
		if (ret == PKG_OK) {
			ret = apply_buffer_text(buffer,
			    "\nStatus: install ok installed\n"
			    "Auto-Installed: no\n\n");
		}
	}
	return (ret);
}

static int
apply_state_stage(struct apply_context *context)
{
	struct apply_package *package;
	struct apply_buffer buffer;
	size_t i;
	int ret;

	memset(&buffer, 0, sizeof(buffer));
	ret = apply_status_build(context, &buffer);
	if (ret == PKG_OK) {
		ret = apply_stage_path(context, "status", &context->status_stage);
	}
	if (ret == PKG_OK) {
		ret = apply_write_file(context->status_stage, buffer.data,
		    buffer.size);
	}
	free(buffer.data);
	for (i = 0; ret == PKG_OK && i < context->package_count; i++) {
		package = &context->packages[i];
		if (package->package == NULL) {
			continue;
		}
		memset(&buffer, 0, sizeof(buffer));
		ret = apply_manifest_build(package, &buffer);
		if (ret == PKG_OK) {
			ret = apply_stage_path(context, "manifest",
			    &package->manifest_stage);
		}
		if (ret == PKG_OK) {
			ret = apply_write_file(package->manifest_stage, buffer.data,
			    buffer.size);
		}
		free(buffer.data);
	}
	return (ret);
}

static int
apply_state_commit(struct apply_context *context)
{
	struct apply_package *package;
	char *info_directory;
	size_t i;
	int ret;

	info_directory = NULL;
	ret = apply_join(context->config->state_path, "info", &info_directory);
	if (ret == PKG_OK) {
		ret = apply_directory(context, info_directory);
	}
	free(info_directory);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = apply_backup(context, context->status_path,
	    APPLY_UNDO_REPLACE);
	if (ret == PKG_OK && fsRename(context->status_stage,
	    context->status_path) != 0) {
		ret = PKG_EIO;
	}
	for (i = 0; ret == PKG_OK && i < context->package_count; i++) {
		package = &context->packages[i];
		if (package->package == NULL) {
			ret = apply_backup(context, package->info_path,
			    APPLY_UNDO_REMOVE);
			continue;
		}
		ret = apply_backup(context, package->info_path,
		    APPLY_UNDO_REPLACE);
		if (ret == PKG_OK && fsRename(package->manifest_stage,
		    package->info_path) != 0) {
			ret = PKG_EIO;
		}
	}
	if (ret != PKG_OK) {
		return (ret);
	}
	return (PKG_OK);
}

static void
apply_rollback(struct apply_context *context)
{
	struct apply_undo *undo;
	size_t count;

	count = context->undo_count;
	while (count != 0) {
		undo = &context->undo[--count];
		if (undo->kind == APPLY_UNDO_DIRECTORY) {
			(void)dataDir(API_DATA_DIR_RMDIR, undo->path, NULL);
		} else if (undo->kind == APPLY_UNDO_REPLACE) {
			(void)fsUnlink(undo->path);
			if (undo->backup != NULL) {
				(void)fsRename(undo->backup, undo->path);
			}
		} else if (undo->backup != NULL) {
			(void)fsRename(undo->backup, undo->path);
		}
	}
}

static void
apply_finish(struct apply_context *context, int success)
{
	struct apply_package *package;
	struct apply_entry *entry;
	struct apply_undo *undo;
	size_t i, j;

	if (!success) {
		apply_rollback(context);
	}
	for (i = 0; i < context->undo_count; i++) {
		undo = &context->undo[i];
		if (success && undo->backup != NULL) {
			(void)fsUnlink(undo->backup);
		}
	}
	for (i = 0; i < context->package_count; i++) {
		package = &context->packages[i];
		for (j = 0; j < package->entry_count; j++) {
			entry = &package->entries[j];
			if (entry->handle >= 0) {
				(void)dataClose(entry->handle);
			}
			if (entry->stage != NULL) {
				(void)fsUnlink(entry->stage);
			}
			free(entry->path);
			free(entry->link);
			free(entry->stage);
		}
		for (j = 0; j < package->old_count; j++) {
			free(package->old_paths[j].path);
		}
		if (package->manifest_stage != NULL) {
			(void)fsUnlink(package->manifest_stage);
		}
		free(package->entries);
		free(package->old_paths);
		free(package->info_path);
		free(package->manifest_stage);
	}
	if (context->status_stage != NULL) {
		(void)fsUnlink(context->status_stage);
	}
	for (i = 0; i < context->undo_count; i++) {
		free(context->undo[i].path);
		free(context->undo[i].backup);
	}
	if (context->transaction != NULL) {
		(void)dataDir(API_DATA_DIR_RMDIR, context->transaction, NULL);
	}
	free(context->packages);
	free(context->undo);
	free(context->transaction);
	free(context->status_path);
	free(context->status_stage);
	memset(context, 0, sizeof(*context));
}

static int
apply_prepare(struct apply_context *context)
{
	struct api_fs_stat status;
	struct apply_package *package;
	char *transaction;
	uint64_t work;
	size_t i;
	int ret;

	ret = apply_mkdir(context->config->state_path);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = apply_join(context->config->state_path, ".apt-transaction",
	    &transaction);
	if (ret != PKG_OK) {
		return (ret);
	}
	memset(&status, 0, sizeof(status));
	if (fsStat(transaction, &status, API_FS_STAT_NOFOLLOW) == 0) {
		free(transaction);
		return (PKG_ECONFLICT);
	}
	if (errno != ENOENT || dataDir(API_DATA_DIR_MKDIR, transaction,
	    NULL) != 0) {
		free(transaction);
		return (PKG_EIO);
	}
	context->transaction = transaction;
	ret = apply_join(context->config->state_path, "status",
	    &context->status_path);
	if (ret != PKG_OK) {
		return (ret);
	}
	if (context->plan->count > SIZE_MAX / sizeof(*context->packages)) {
		return (PKG_EOVERFLOW);
	}
	context->packages = calloc(context->plan->count,
	    sizeof(*context->packages));
	if (context->packages == NULL) {
		return (PKG_ENOMEM);
	}
	for (i = 0; i < context->plan->count; i++) {
		ret = apply_package_add(context, &context->plan->changes[i],
		    &package);
		if (ret != PKG_OK) {
			return (ret);
		}
		ret = apply_progress_work(package, &work);
		if (ret != PKG_OK || UINT64_MAX - context->progress_total < work) {
			return (ret != PKG_OK ? ret : PKG_EOVERFLOW);
		}
		context->progress_total += work;
	}
	return (PKG_OK);
}

int
pm_apply_plan(const struct pm_config *config,
    const struct pm_catalogue *catalogue, const struct pm_plan *plan)
{
	struct pm_transport transport;
	struct apply_context context;
	size_t i;
	int transport_ready, ret;

	if (config == NULL || catalogue == NULL || plan == NULL) {
		return (PKG_EINVAL);
	}
	if (plan->count == 0) {
		return (PKG_OK);
	}
	memset(&context, 0, sizeof(context));
	memset(&transport, 0, sizeof(transport));
	context.config = config;
	context.catalogue = catalogue;
	context.plan = plan;
	transport_ready = 0;
	ret = apply_prepare(&context);
	if (ret == PKG_OK) {
		apply_progress_render(&context, "Preparing", NULL, 0, 1);
		ret = pm_transport_init(&transport, config->timeout_seconds, NULL);
		if (ret == PKG_OK) {
			transport_ready = 1;
		}
	}
	for (i = 0; ret == PKG_OK && i < context.package_count; i++) {
		ret = apply_package_stage(&context, &context.packages[i],
		    &transport);
	}
	if (ret == PKG_OK) {
		apply_progress_render(&context, "Checking", NULL, 0, 1);
		ret = apply_preflight(&context);
	}
	if (ret == PKG_OK) {
		ret = apply_state_stage(&context);
	}
	if (ret == PKG_OK) {
		apply_progress_render(&context, "Installing", NULL, 0, 1);
		ret = apply_commit_files(&context);
	}
	if (ret == PKG_OK) {
		ret = apply_state_commit(&context);
	}
	if (transport_ready) {
		pm_transport_free(&transport);
	}
	apply_progress_end(&context, ret == PKG_OK);
	apply_finish(&context, ret == PKG_OK);
	return (ret);
}
