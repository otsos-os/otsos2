/* !DEFINES!

$define %type update_memory as growable bytes and sequential reader
$define %type update_output as decompressor output with retained error
$define %type update_stage as one staged list replacement
$define %type update_transaction as staged list replacements
$define %func update_memory_read as function with args context, buffer, size
$define %func update_source_read as function with args context, offset,
	buffer, size
$define %func update_memory_write as function with args context, data, size
$define %func update_archive_error as function with args error
$define %func update_decode as function with args path, data, size, output
$define %func update_validate_packages as function with args data, size, origin
$define %func update_suffix as function with args text, suffix, output
$define %func update_parent as function with args path
$define %func update_write as function with args path, data, size
$define %func update_transaction_free as procedure with args transaction
$define %func update_transaction_stage as function with args transaction,
	path, data, size
$define %func update_transaction_rollback as procedure with args transaction,
	count
$define %func update_transaction_commit as function with args transaction
$define %func update_relative as function with args suite, path, relative
$define %func update_hex as procedure with args bytes, size, text
$define %func update_index_path as function with args release, index, path
$define %func update_list_file as function with args lists, repository, name,
	path
$define %func update_verify as function with args index, data, size
$define %func update_metadata as function with args config, repository,
	transport, transaction, release, now
$define %func update_index as function with args config, repository, release,
	component, architecture, transport, transaction
$define %func update_repository as function with args config, repository,
	transport, transaction, now
$define %func pm_update_run as function with args config

*/

/* !SPACE!

$space %internal update_memory_read, update_source_read, update_memory_write
$space %internal update_archive_error, update_decode
$space %internal update_validate_packages, update_suffix, update_parent
$space %internal update_write, update_transaction_free
$space %internal update_transaction_stage, update_transaction_rollback
$space %internal update_transaction_commit, update_relative, update_hex
$space %internal update_index_path, update_list_file, update_verify
$space %internal update_metadata, update_index, update_repository
$space %export pm_update_run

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

#include <pm_catalogue.h>
#include <pm_fetch.h>
#include <pm_file.h>
#include <pm_http.h>
#include <pm_release.h>
#include <pm_transport.h>
#include <pm_trust.h>
#include <pm_update.h>

#include <archive_stream.h>
#include <errno.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct update_memory {
	unsigned char *data;
	size_t size, capacity, offset;
};

struct update_output {
	struct update_memory memory;
	int error;
};

struct update_stage {
	char *path, *temporary, *backup;
	int had_old, committed;
};

struct update_transaction {
	struct update_stage *stages;
	size_t count, capacity;
};

static long
update_memory_read(void *context, void *buffer, size_t size)
{
	struct update_memory *memory;

	memory = context;
	if (size > memory->size - memory->offset) {
		size = memory->size - memory->offset;
	}
	if (size != 0) {
		memcpy(buffer, memory->data + memory->offset, size);
		memory->offset += size;
	}
	return ((long)size);
}

static long
update_source_read(void *context, uint64_t offset, void *buffer, size_t size)
{
	struct update_memory *memory;

	memory = context;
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
update_memory_write(void *context, const void *data, size_t size)
{
	struct update_output *output;
	unsigned char *grown;
	size_t need, capacity;

	output = context;
	if (output->memory.size == SIZE_MAX ||
	    size > SIZE_MAX - output->memory.size - 1) {
		output->error = PKG_EOVERFLOW;
		return (output->error);
	}
	need = output->memory.size + size + 1;
	capacity = output->memory.capacity;
	if (capacity < need) {
		if (capacity == 0) {
			capacity = 16384;
		}
		while (capacity < need) {
			if (capacity > SIZE_MAX / 2) {
				capacity = need;
				break;
			}
			capacity *= 2;
		}
		grown = realloc(output->memory.data, capacity);
		if (grown == NULL) {
			output->error = PKG_ENOMEM;
			return (output->error);
		}
		output->memory.data = grown;
		output->memory.capacity = capacity;
	}
	memcpy(output->memory.data + output->memory.size, data, size);
	output->memory.size += size;
	output->memory.data[output->memory.size] = 0;
	return (PKG_OK);
}

static int
update_archive_error(int error)
{
	switch (error) {
	case LA_INF_OK:
		return (PKG_OK);
	case LA_INF_IO:
		return (PKG_EIO);
	case LA_INF_NOMEM:
		return (PKG_ENOMEM);
	case LA_INF_OVERFLOW:
	case LA_INF_TOO_LARGE:
		return (PKG_EOVERFLOW);
	case LA_INF_UNSUPPORTED:
		return (PKG_EUNSUPPORTED);
	default:
		return (PKG_EFORMAT);
	}
}

static int
update_decode(const char *path, unsigned char *data, size_t size,
    struct update_memory *result)
{
	struct update_output output;
	struct update_memory input;
	int ret;

	memset(result, 0, sizeof(*result));
	memset(&output, 0, sizeof(output));
	memset(&input, 0, sizeof(input));
	input.data = data;
	input.size = size;
	if (strlen(path) >= 3 && strcmp(path + strlen(path) - 3, ".gz") == 0) {
		ret = la_gzip_stream(update_memory_read, &input, size,
		    update_memory_write, &output);
	} else if (strlen(path) >= 3 &&
	    strcmp(path + strlen(path) - 3, ".xz") == 0) {
		ret = la_xz_stream(update_memory_read, &input, size,
		    update_memory_write, &output);
	} else {
		ret = update_memory_write(&output, data, size);
		if (ret == PKG_OK) {
			ret = LA_INF_OK;
		}
	}
	if (output.error != PKG_OK) {
		ret = output.error;
	} else if (ret != LA_INF_OK) {
		ret = update_archive_error(ret);
	} else {
		ret = PKG_OK;
	}
	if (ret != PKG_OK) {
		free(output.memory.data);
		return (ret);
	}
	*result = output.memory;
	return (PKG_OK);
}

static int
update_validate_packages(const void *data, size_t size, const char *origin)
{
	struct pkg_db database;
	int ret;

	memset(&database, 0, sizeof(database));
	ret = pkg_db_import(&database, data, size, origin);
	pkg_db_free(&database);
	return (ret);
}

static int
update_suffix(const char *text, const char *suffix, char **output)
{
	char *result;
	size_t text_size, suffix_size;

	text_size = strlen(text);
	suffix_size = strlen(suffix);
	if (text_size > SIZE_MAX - suffix_size - 1) {
		return (PKG_EOVERFLOW);
	}
	result = malloc(text_size + suffix_size + 1);
	if (result == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(result, text, text_size);
	memcpy(result + text_size, suffix, suffix_size + 1);
	*output = result;
	return (PKG_OK);
}

static int
update_parent(const char *path)
{
	struct api_fs_stat status;
	char *parent;
	size_t length, i;
	char saved;

	length = strlen(path);
	parent = malloc(length + 1);
	if (parent == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(parent, path, length + 1);
	while (length != 0 && parent[length - 1] != '/') {
		length--;
	}
	if (length <= 1) {
		free(parent);
		return (PKG_OK);
	}
	parent[length - 1] = 0;
	for (i = 1;; i++) {
		if (parent[i] != '/' && parent[i] != 0) {
			continue;
		}
		saved = parent[i];
		parent[i] = 0;
		memset(&status, 0, sizeof(status));
		if (fsStat(parent, &status, 0) != 0) {
			if (dataDir(API_DATA_DIR_MKDIR, parent, NULL) != 0) {
				free(parent);
				return (PKG_EIO);
			}
		} else if (status.type != API_FS_TYPE_DIR) {
			free(parent);
			return (PKG_EFORMAT);
		}
		parent[i] = saved;
		if (saved == 0) {
			break;
		}
	}
	free(parent);
	return (PKG_OK);
}

static int
update_write(const char *path, const void *data, size_t size)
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

static void
update_transaction_free(struct update_transaction *transaction)
{
	struct update_stage *stage;
	size_t i;

	for (i = 0; i < transaction->count; i++) {
		stage = &transaction->stages[i];
		if (!stage->committed) {
			(void)fsUnlink(stage->temporary);
		}
		free(stage->path);
		free(stage->temporary);
		free(stage->backup);
	}
	free(transaction->stages);
	memset(transaction, 0, sizeof(*transaction));
}

static int
update_transaction_stage(struct update_transaction *transaction,
    const char *path, const void *data, size_t size)
{
	struct update_stage *grown, *stage;
	size_t capacity;
	int ret;

	if (transaction->count == transaction->capacity) {
		capacity = transaction->capacity == 0 ? 8 :
		    transaction->capacity * 2;
		if (capacity < transaction->capacity ||
		    capacity > SIZE_MAX / sizeof(*grown)) {
			return (PKG_EOVERFLOW);
		}
		grown = realloc(transaction->stages, capacity * sizeof(*grown));
		if (grown == NULL) {
			return (PKG_ENOMEM);
		}
		transaction->stages = grown;
		transaction->capacity = capacity;
	}
	stage = &transaction->stages[transaction->count];
	memset(stage, 0, sizeof(*stage));
	ret = update_suffix(path, ".new", &stage->temporary);
	if (ret == PKG_OK) {
		ret = update_suffix(path, ".old", &stage->backup);
	}
	if (ret == PKG_OK) {
		struct pkg_slice slice;

		slice.data = path;
		slice.size = strlen(path);
		ret = pkg_slice_copy(slice, &stage->path);
	}
	if (ret == PKG_OK) {
		ret = update_parent(path);
	}
	if (ret == PKG_OK) {
		ret = update_write(stage->temporary, data, size);
	}
	if (ret != PKG_OK) {
		(void)fsUnlink(stage->temporary);
		free(stage->path);
		free(stage->temporary);
		free(stage->backup);
		memset(stage, 0, sizeof(*stage));
		return (ret);
	}
	transaction->count++;
	return (PKG_OK);
}

static void
update_transaction_rollback(struct update_transaction *transaction,
    size_t count)
{
	struct update_stage *stage;

	while (count != 0) {
		stage = &transaction->stages[--count];
		if (!stage->committed) {
			continue;
		}
		(void)fsUnlink(stage->path);
		if (stage->had_old) {
			(void)fsRename(stage->backup, stage->path);
		}
		stage->committed = 0;
	}
}

static int
update_transaction_commit(struct update_transaction *transaction)
{
	struct update_stage *stage;
	struct api_fs_stat status;
	size_t i;

	for (i = 0; i < transaction->count; i++) {
		stage = &transaction->stages[i];
		memset(&status, 0, sizeof(status));
		stage->had_old = fsStat(stage->path, &status, 0) == 0;
		if (stage->had_old) {
			if (fsStat(stage->backup, &status, 0) == 0 &&
			    fsUnlink(stage->backup) != 0) {
				update_transaction_rollback(transaction, i);
				return (PKG_EIO);
			}
			if (fsRename(stage->path, stage->backup) != 0) {
				update_transaction_rollback(transaction, i);
				return (PKG_EIO);
			}
		}
		if (fsRename(stage->temporary, stage->path) != 0) {
			if (stage->had_old) {
				(void)fsRename(stage->backup, stage->path);
			}
			update_transaction_rollback(transaction, i);
			return (PKG_EIO);
		}
		stage->committed = 1;
	}
	for (i = 0; i < transaction->count; i++) {
		stage = &transaction->stages[i];
		if (stage->had_old) {
			(void)fsUnlink(stage->backup);
		}
	}
	return (PKG_OK);
}

static int
update_relative(const char *suite, const char *path, char **relative)
{
	const char *prefix;
	char *result;
	size_t prefix_size, suite_size, path_size, total;

	if (!pm_repository_path_valid(suite) ||
	    !pm_repository_path_valid(path)) {
		return (PKG_EFORMAT);
	}
	prefix = "dists/";
	prefix_size = strlen(prefix);
	suite_size = strlen(suite);
	path_size = strlen(path);
	if (prefix_size > SIZE_MAX - suite_size - 1 ||
	    prefix_size + suite_size + 1 > SIZE_MAX - path_size - 1) {
		return (PKG_EOVERFLOW);
	}
	total = prefix_size + suite_size + 1 + path_size + 1;
	result = malloc(total);
	if (result == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(result, prefix, prefix_size);
	memcpy(result + prefix_size, suite, suite_size);
	result[prefix_size + suite_size] = '/';
	memcpy(result + prefix_size + suite_size + 1, path, path_size + 1);
	*relative = result;
	return (PKG_OK);
}

static void
update_hex(const uint8_t *bytes, size_t size, char *text)
{
	static const char digits[] = "0123456789abcdef";
	size_t i;

	for (i = 0; i < size; i++) {
		text[i * 2] = digits[bytes[i] >> 4];
		text[i * 2 + 1] = digits[bytes[i] & 15];
	}
	text[size * 2] = 0;
}

static int
update_index_path(const struct pm_release *release,
    const struct pm_index *index, char **path)
{
	char digest[65];
	char *result;
	const char *slash, *suffix;
	size_t directory, suffix_size;

	if (!release->by_hash || !(index->hashes & PM_INDEX_SHA256)) {
		struct pkg_slice slice;

		slice.data = index->path;
		slice.size = strlen(index->path);
		return (pkg_slice_copy(slice, path));
	}
	slash = strrchr(index->path, '/');
	if (slash == NULL) {
		return (PKG_EFORMAT);
	}
	directory = (size_t)(slash - index->path);
	update_hex(index->sha256, 32, digest);
	suffix = "/by-hash/SHA256/";
	suffix_size = strlen(suffix);
	if (directory > SIZE_MAX - suffix_size - sizeof(digest)) {
		return (PKG_EOVERFLOW);
	}
	result = malloc(directory + suffix_size + sizeof(digest));
	if (result == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(result, index->path, directory);
	memcpy(result + directory, suffix, suffix_size);
	memcpy(result + directory + suffix_size, digest, sizeof(digest));
	*path = result;
	return (PKG_OK);
}

static int
update_list_file(const char *lists, const char *repository, const char *name,
    char **path)
{
	const char *pieces[5];
	char *result;
	size_t total, offset, length, i;

	if (lists == NULL || lists[0] != '/' ||
	    !pm_repository_path_valid(repository) ||
	    strchr(repository, '/') != NULL ||
	    !pm_repository_path_valid(name) || strchr(name, '/') != NULL) {
		return (PKG_EINVAL);
	}
	pieces[0] = lists;
	pieces[1] = "/";
	pieces[2] = repository;
	pieces[3] = "/";
	pieces[4] = name;
	total = 1;
	for (i = 0; i < 5; i++) {
		length = strlen(pieces[i]);
		if (length > SIZE_MAX - total) {
			return (PKG_EOVERFLOW);
		}
		total += length;
	}
	result = malloc(total);
	if (result == NULL) {
		return (PKG_ENOMEM);
	}
	offset = 0;
	for (i = 0; i < 5; i++) {
		length = strlen(pieces[i]);
		memcpy(result + offset, pieces[i], length);
		offset += length;
	}
	result[offset] = 0;
	*path = result;
	return (PKG_OK);
}

static int
update_verify(const struct pm_index *index, unsigned char *data, size_t size)
{
	struct update_memory memory;
	struct pkg_source source;

	memset(&memory, 0, sizeof(memory));
	memory.data = data;
	memory.size = size;
	memset(&source, 0, sizeof(source));
	source.read = update_source_read;
	source.context = &memory;
	source.size = size;
	return (pm_index_verify(index, &source));
}

static int
update_metadata(const struct pm_config *config,
    const struct pm_repository *repository, struct pm_transport *transport,
    struct update_transaction *transaction, struct pm_release *release,
    int64_t now)
{
	struct lopgp_result signature;
	struct pm_url url;
	unsigned char *inrelease, *detached;
	char *release_text, *relative, *list_path;
	size_t inrelease_size, detached_size, release_size;
	unsigned int status;
	int ret;

	inrelease = NULL;
	detached = NULL;
	release_text = NULL;
	relative = NULL;
	list_path = NULL;
	ret = update_relative(repository->suite, "InRelease", &relative);
	if (ret == PKG_OK) {
		ret = pm_repository_url(repository, relative, &url);
	}
	free(relative);
	relative = NULL;
	if (ret != PKG_OK) {
		goto done;
	}
	ret = pm_fetch(transport, &url, &inrelease, &inrelease_size,
	    &status);
	pm_url_free(&url);
	if (ret != PKG_OK) {
		goto done;
	}
	memset(&signature, 0, sizeof(signature));
	if (status == 200) {
		ret = pm_trust_inrelease(config, repository, inrelease,
		    inrelease_size, &release_text, &release_size, &signature);
		if (ret == PKG_OK) {
			ret = update_list_file(config->lists_path,
			    repository->name, "InRelease", &list_path);
		}
		if (ret == PKG_OK) {
			ret = update_transaction_stage(transaction, list_path,
			    inrelease, inrelease_size);
		}
	} else if (status == 404) {
		free(inrelease);
		inrelease = NULL;
		ret = update_relative(repository->suite, "Release", &relative);
		if (ret == PKG_OK) {
			ret = pm_repository_url(repository, relative, &url);
		}
		free(relative);
		relative = NULL;
		if (ret == PKG_OK) {
			ret = pm_fetch(transport, &url, &inrelease,
			    &inrelease_size, &status);
			pm_url_free(&url);
		}
		if (ret == PKG_OK && status != 200) {
			ret = PKG_ENOTFOUND;
		}
		if (ret == PKG_OK) {
			ret = update_relative(repository->suite, "Release.gpg",
			    &relative);
		}
		if (ret == PKG_OK) {
			ret = pm_repository_url(repository, relative, &url);
		}
		free(relative);
		relative = NULL;
		if (ret == PKG_OK) {
			ret = pm_fetch(transport, &url, &detached,
			    &detached_size, &status);
			pm_url_free(&url);
		}
		if (ret == PKG_OK && status != 200) {
			ret = PKG_ENOTFOUND;
		}
		if (ret == PKG_OK) {
			ret = pm_trust_detached(config, repository,
			    inrelease, inrelease_size, detached, detached_size,
			    &signature);
		}
		if (ret == PKG_OK) {
			release_text = (char *)inrelease;
			release_size = inrelease_size;
			inrelease = NULL;
			ret = update_list_file(config->lists_path,
			    repository->name, "Release", &list_path);
		}
		if (ret == PKG_OK) {
			ret = update_transaction_stage(transaction, list_path,
			    release_text, release_size);
		}
		free(list_path);
		list_path = NULL;
		if (ret == PKG_OK) {
			ret = update_list_file(config->lists_path,
			    repository->name, "Release.gpg", &list_path);
		}
		if (ret == PKG_OK) {
			ret = update_transaction_stage(transaction, list_path,
			    detached, detached_size);
		}
	} else {
		ret = PKG_EIO;
	}
	if (ret == PKG_OK) {
		ret = pm_release_parse(release_text, release_size, release);
	}
	if (ret == PKG_OK) {
		ret = pm_release_check(release, repository->suite, now,
		    config->check_valid_until);
	}

done:
	free(list_path);
	free(relative);
	free(inrelease);
	free(detached);
	free(release_text);
	return (ret);
}

static int
update_index(const struct pm_config *config,
    const struct pm_repository *repository, const struct pm_release *release,
    const char *component, const char *architecture,
    struct pm_transport *transport, struct update_transaction *transaction)
{
	const struct pm_index *index;
	struct update_memory decoded;
	struct pm_url url;
	unsigned char *body;
	char *index_path, *relative, *list_path;
	size_t body_size;
	unsigned int status;
	int ret;

	body = NULL;
	index_path = NULL;
	relative = NULL;
	list_path = NULL;
	memset(&decoded, 0, sizeof(decoded));
	index = pm_release_index(release, component, architecture);
	if (index == NULL) {
		return (PKG_ENOTFOUND);
	}
	ret = update_index_path(release, index, &index_path);
	if (ret == PKG_OK) {
		ret = update_relative(repository->suite, index_path, &relative);
	}
	if (ret == PKG_OK) {
		ret = pm_repository_url(repository, relative, &url);
	}
	if (ret == PKG_OK) {
		ret = pm_fetch(transport, &url, &body, &body_size, &status);
		pm_url_free(&url);
	}
	if (ret == PKG_OK && status != 200) {
		ret = status == 404 ? PKG_ENOTFOUND : PKG_EIO;
	}
	if (ret == PKG_OK) {
		ret = update_verify(index, body, body_size);
	}
	if (ret == PKG_OK) {
		ret = update_decode(index->path, body, body_size, &decoded);
	}
	if (ret == PKG_OK) {
		ret = update_validate_packages(decoded.data, decoded.size,
		    index->path);
	}
	if (ret == PKG_OK) {
		ret = pm_list_path(config->lists_path, repository->name,
		    component, architecture, &list_path);
	}
	if (ret == PKG_OK) {
		ret = update_transaction_stage(transaction, list_path,
		    decoded.data, decoded.size);
	}
	free(body);
	free(index_path);
	free(relative);
	free(list_path);
	free(decoded.data);
	return (ret);
}

static int
update_repository(const struct pm_config *config,
    const struct pm_repository *repository, struct pm_transport *transport,
    struct update_transaction *transaction, int64_t now)
{
	struct pm_release release;
	size_t i, j;
	int ret;

	memset(&release, 0, sizeof(release));
	printf("Get: %s %s InRelease\n", repository->uri,
	    repository->suite);
	ret = update_metadata(config, repository, transport, transaction,
	    &release, now);
	for (i = 0; ret == PKG_OK && i < repository->component_count; i++) {
		for (j = 0; ret == PKG_OK &&
		    j < repository->architecture_count; j++) {
			printf("Get: %s %s %s %s Packages\n", repository->uri,
			    repository->suite, repository->components[i],
			    repository->architectures[j]);
				ret = update_index(config, repository, &release,
				    repository->components[i],
				    repository->architectures[j], transport,
				    transaction);
		}
	}
	pm_release_free(&release);
	return (ret);
}

int
pm_update_run(const struct pm_config *config)
{
	struct update_transaction transaction;
	struct pm_transport transport;
	struct api_timeinfo time;
	size_t i;
	int ret;

	if (config == NULL) {
		return (PKG_EINVAL);
	}
	memset(&transaction, 0, sizeof(transaction));
	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) != 0 || time.wall_sec > INT64_MAX) {
		return (PKG_EIO);
	}
	ret = pm_transport_init(&transport, config->timeout_seconds, NULL);
	for (i = 0; ret == PKG_OK && i < config->repository_count; i++) {
		if (!config->repositories[i].enabled) {
			continue;
		}
		ret = update_repository(config, &config->repositories[i],
		    &transport, &transaction, (int64_t)time.wall_sec);
	}
	if (ret == PKG_OK) {
		ret = update_transaction_commit(&transaction);
	}
	update_transaction_free(&transaction);
	pm_transport_free(&transport);
	if (ret == PKG_OK) {
		puts("Reading package lists... Done");
	}
	return (ret);
}
