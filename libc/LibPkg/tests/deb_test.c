/* !DEFINES!

$define %type deb_test_memory as bounded test output accumulator
$define %type deb_test_tar as tar entry content hash and byte counter
$define %type deb_test_source as host file and injected read behavior
$define %func deb_test_source_read as function with args
	context, offset, buffer, size
$define %func deb_test_write as function with args memory, bytes, size
$define %func deb_test_read as function with args memory, bytes, size
$define %func deb_test_json as procedure with args text
$define %func deb_test_entry as function with args
	state, entry, phase, data, size
$define %func deb_test_sink as function with args error, bytes, size
$define %func deb_test_alloc as function with args archive, control
$define %func deb_test_raw as function with args path, fragment
$define %func main as start with args argc, argv

*/

/* !SPACE!

$space %internal deb_test_write, deb_test_read, deb_test_json, deb_test_entry
$space %internal deb_test_sink, deb_test_alloc
$space %internal deb_test_raw
$space %internal deb_test_source_read
$space %export main

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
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

#include <pkg_deb.h>
#include <libcrypto.h>
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host_fault.h"

struct deb_test_memory {
	char *data;
	size_t size, offset;
};

struct deb_test_tar {
	lc_sha256_ctx hash;
	uint64_t size;
};

struct deb_test_source {
	FILE *file;
	size_t fragment;
	int failure;
};

static long
deb_test_source_read(void *context, uint64_t offset, void *buffer, size_t size)
{
	struct deb_test_source *source;
	size_t got;

	source = context;
	if (source->failure || offset > LONG_MAX ||
	    fseek(source->file, (long)offset, SEEK_SET) != 0) {
		return (-1);
	}
	if (source->fragment != 0 && size > source->fragment) {
		size = source->fragment;
	}
	got = fread(buffer, 1, size, source->file);
	return (ferror(source->file) ? -1 : (long)got);
}

static int
deb_test_write(void *context, const void *data, size_t size)
{
	struct deb_test_memory *memory;
	char *grown;

	memory = context;
	if (memory->size == SIZE_MAX || size > SIZE_MAX - memory->size - 1) {
		return (PKG_EOVERFLOW);
	}
	grown = realloc(memory->data, memory->size + size + 1);
	if (grown == NULL) {
		return (PKG_ENOMEM);
	}
	memory->data = grown;
	memcpy(memory->data + memory->size, data, size);
	memory->size += size;
	return (0);
}

static long
deb_test_read(void *context, void *buffer, size_t size)
{
	struct deb_test_memory *memory;

	memory = context;
	if (size > memory->size - memory->offset) {
		size = memory->size - memory->offset;
	}
	if (size != 0) {
		memcpy(buffer, memory->data + memory->offset, size);
	}
	memory->offset += size;
	return ((long)size);
}

static void
deb_test_json(const char *text)
{
	const unsigned char *byte;

	putchar('"');
	for (byte = (const unsigned char *)text; *byte != 0; byte++) {
		if (*byte == '"' || *byte == '\\') {
			putchar('\\');
			putchar(*byte);
		} else if (*byte < 32) {
			printf("\\u%04x", *byte);
		} else {
			putchar(*byte);
		}
	}
	putchar('"');
}

static int
deb_test_entry(void *context, const struct la_tar_entry *entry, int phase,
	       const void *data, size_t size)
{
	uint8_t digest[32];
	struct deb_test_tar *state;
	size_t i;

	state = context;
	if (phase == LA_TAR_BEGIN) {
		state->size = 0;
		lc_sha256_init(&state->hash);
	} else if (phase == LA_TAR_DATA) {
		state->size += size;
		lc_sha256_update(&state->hash, data, size);
	} else if (phase == LA_TAR_END) {
		assert(state->size == entry->size);
		lc_sha256_final(&state->hash, digest);
		printf("{\"path\":");
		deb_test_json(entry->path);
		printf(",\"link\":");
		deb_test_json(entry->link);
		printf(",\"type\":%u,\"mode\":%u,\"uid\":%u,\"gid\":%u,"
		       "\"size\":%llu,\"mtime\":%lld,\"mtime_nsec\":%u,"
		       "\"device_major\":%u,\"device_minor\":%u,\"sha256\":\"",
		       (unsigned char)entry->type, entry->mode, entry->uid,
		       entry->gid, (unsigned long long)entry->size,
		       (long long)entry->mtime, entry->mtime_nsec,
		       entry->device_major, entry->device_minor);
		for (i = 0; i < sizeof(digest); i++) {
			printf("%02x", digest[i]);
		}
		puts("\"}");
	}
	return (0);
}

static int
deb_test_raw(const char *path, size_t fragment)
{
	uint8_t buffer[4096];
	struct deb_test_tar state;
	struct la_tar_parser *parser;
	FILE *file;
	size_t got;
	int ret;

	if (fragment == 0 || fragment > sizeof(buffer)) {
		return (1);
	}
	file = fopen(path, "rb");
	assert(file != NULL);
	ret = la_tar_create(deb_test_entry, &state, &parser);
	assert(ret == 0);
	while ((got = fread(buffer, 1, fragment, file)) != 0) {
		ret = la_tar_feed(parser, buffer, got);
		if (ret != 0) {
			break;
		}
	}
	assert(!ferror(file));
	if (ret == 0) {
		ret = la_tar_finish(parser);
	}
	la_tar_free(parser);
	fclose(file);
	return (ret == 0 ? 0 : 1);
}

static int
deb_test_sink(void *argument, const void *data, size_t size)
{
	(void)data;
	(void)size;
	return (argument == NULL ? 0 : *(int *)argument);
}

static int
deb_test_alloc(struct pkg_deb *archive, int control)
{
	struct pkg_db db;
	char *text;
	long point;
	int ret;

	for (point = 0;; point++) {
		pkg_db_init(&db);
		text = NULL;
		host_fault_alloc(point);
		ret = control ? pkg_deb_control(archive, &db, &text)
			      : pkg_deb_stream(archive, &archive->data,
					       deb_test_sink, NULL);
		host_fault_alloc(-1);
		free(text);
		if (ret != 0) {
			assert(db.count == 0);
			assert(ret == PKG_ENOMEM);
		}
		pkg_db_free(&db);
		if (ret == 0) {
			break;
		}
	}
	printf("%ld allocation failure points passed\n", point);
	return (0);
}

int
main(int argc, char **argv)
{
	struct deb_test_tar tar;
	struct pkg_deb archive;
	struct pkg_db db;
	struct deb_test_memory memory;
	struct deb_test_source input;
	struct pkg_source source;
	char *control;
	long length;
	int ret, error;

	if (argc != 3) {
		fprintf(stderr, "usage: deb_tests info|data|tar PACKAGE.deb\n");
		return (2);
	}
	if (strncmp(argv[1], "raw-tar-", 8) == 0) {
		return (deb_test_raw(argv[2], (size_t)atoi(argv[1] + 8)));
	}
	memset(&input, 0, sizeof(input));
	input.file = fopen(argv[2], "rb");
	assert(input.file != NULL);
	assert(fseek(input.file, 0, SEEK_END) == 0);
	length = ftell(input.file);
	assert(length >= 0);
	source.read = deb_test_source_read;
	source.context = &input;
	source.size = (uint64_t)length;
	if (strcmp(argv[1], "info-short") == 0 ||
	    strcmp(argv[1], "data-short") == 0) {
		input.fragment = 7;
	}
	ret = pkg_deb_open(&source, &archive);
	if (ret != PKG_OK) {
		fprintf(stderr, "open: %s (%d)\n", pkg_strerror(ret), ret);
		fclose(input.file);
		return (1);
	}
	if (input.fragment != 0) {
		input.fragment = 4093;
	}
	pkg_db_init(&db);
	memset(&memory, 0, sizeof(memory));
	control = NULL;
	if (strcmp(argv[1], "alloc-info") == 0 ||
	    strcmp(argv[1], "alloc-data") == 0) {
		ret = deb_test_alloc(&archive,
				     strcmp(argv[1], "alloc-info") == 0);
	} else if (strcmp(argv[1], "stop") == 0) {
		error = PKG_EVERIFY;
		ret = pkg_deb_stream(&archive, &archive.data, deb_test_sink,
				     &error);
	} else if (strcmp(argv[1], "io-info") == 0 ||
		   strcmp(argv[1], "io-data") == 0) {
		input.failure = 1;
		ret = strcmp(argv[1], "io-info") == 0
			  ? pkg_deb_control(&archive, &db, &control)
			  : pkg_deb_stream(&archive, &archive.data,
					   deb_test_sink, NULL);
		input.failure = 0;
	} else if (strcmp(argv[1], "info") == 0 ||
		   strcmp(argv[1], "info-short") == 0) {
		ret = pkg_deb_control(&archive, &db, &control);
		if (ret == 0) {
			assert(db.count == 1);
			assert(pkg_name_valid(db.packages[0].field[PKG_NAME]));
			assert(pkg_version_valid(
			    db.packages[0].field[PKG_VERSION]));
			fputs(control, stdout);
		}
	} else if (strcmp(argv[1], "tar") == 0) {
		ret =
		    pkg_deb_walk(&archive, &archive.data, deb_test_entry, &tar);
	} else if (strcmp(argv[1], "data") == 0 ||
		   strcmp(argv[1], "data-short") == 0 ||
		   strcmp(argv[1], "tar-pull") == 0) {
		ret = pkg_deb_stream(&archive, &archive.data, deb_test_write,
				     &memory);
		if (ret == 0 && strcmp(argv[1], "tar-pull") != 0) {
			assert(fwrite(memory.data, 1, memory.size, stdout) ==
			       memory.size);
		} else if (ret == 0) {
			ret = la_tar_walk(deb_test_read, &memory,
					  deb_test_entry, &tar);
		}
	} else {
		ret = PKG_EINVAL;
	}
	free(control);
	free(memory.data);
	pkg_db_free(&db);
	assert(fclose(input.file) == 0);
	if (ret != 0) {
		fprintf(stderr, "decode: %s (%d)\n", pkg_strerror(ret), ret);
	}
	return (ret == 0 ? 0 : 1);
}
