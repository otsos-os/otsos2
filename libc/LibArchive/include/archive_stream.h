/* !DEFINES!

$define %type la_ar_entry as ar member name, size and absolute payload offset
$define %type la_tar_entry as tar member name, target and filesystem metadata
$define %type la_ar_callback as callback inspecting an ar member
$define %type la_tar_callback as callback receiving entry begin, data and end
$define %type la_tar_parser as incremental tar metadata and payload state
$define %func la_ar_walk as function with args read, context, callback, argument
$define %func la_tar_walk as function with args
	read, context, callback, argument
$define %func la_tar_create as function with args callback, argument, parser
$define %func la_tar_feed as function with args parser, data, size
$define %func la_tar_finish as function with args parser
$define %func la_tar_free as procedure with args parser
$define %func la_gzip_stream as function with args
	read, context, size, write, arg
$define %func la_xz_stream as function with args read, context, size, write, arg

*/

/* !SPACE!

$space %export la_ar_walk, la_tar_walk, la_gzip_stream
$space %export la_xz_stream
$space %export la_tar_create, la_tar_feed, la_tar_finish, la_tar_free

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

#ifndef ARCHIVE_STREAM_H
#define ARCHIVE_STREAM_H

#include <libarchive.h>

#define LA_TAR_BEGIN 1
#define LA_TAR_DATA 2
#define LA_TAR_END 3

struct la_ar_entry {
	char name[17];
	uint64_t size;
	uint64_t offset;
};

struct la_tar_entry {
	const char *path;
	const char *link;
	uint64_t size;
	int64_t mtime;
	uint32_t mode;
	uint32_t uid;
	uint32_t gid;
	uint32_t device_major;
	uint32_t device_minor;
	uint32_t mtime_nsec;
	char type;
};

typedef int (*la_ar_callback)(void *arg, const struct la_ar_entry *entry,
			      la_read_fn read, void *context);
typedef int (*la_tar_callback)(void *arg, const struct la_tar_entry *entry,
			       int phase, const void *data, size_t size);

struct la_tar_parser;

int
la_tar_create(la_tar_callback callback, void *argument,
	      struct la_tar_parser **parser);
int
la_tar_feed(struct la_tar_parser *parser, const void *data, size_t size);
int
la_tar_finish(struct la_tar_parser *parser);
void
la_tar_free(struct la_tar_parser *parser);

int
la_ar_walk(la_read_fn read, void *context, la_ar_callback callback,
	   void *argument);
int
la_tar_walk(la_read_fn read, void *context, la_tar_callback callback,
	    void *argument);
int
la_gzip_stream(la_read_fn read, void *context, uint64_t compressed_size,
	       la_write_fn write, void *argument);
int
la_xz_stream(la_read_fn read, void *context, uint64_t compressed_size,
	     la_write_fn write, void *argument);

#endif
