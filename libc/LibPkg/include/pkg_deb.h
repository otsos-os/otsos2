/* !DEFINES!

$define %type pkg_deb_member as bounded Debian archive member
$define %type pkg_source as caller-owned random access byte source
$define %type pkg_deb as parsed Debian archive over a borrowed source
$define %func pkg_deb_open as function with args source, archive
$define %func pkg_deb_stream as function with args
	archive, member, write, argument
$define %func pkg_deb_control as function with args archive, database, text
$define %func pkg_deb_walk as function with args archive, member, callback, arg

*/

/* !SPACE!

$space %export pkg_deb_open, pkg_deb_stream, pkg_deb_control
$space %export pkg_deb_walk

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

#ifndef LIBPKG_DEB_H
#define LIBPKG_DEB_H

#include <archive_stream.h>
#include <pkg_db.h>

enum pkg_compression {
	PKG_COMP_NONE,
	PKG_COMP_GZIP,
	PKG_COMP_XZ,
	PKG_COMP_BZIP2,
	PKG_COMP_ZSTD,
	PKG_COMP_LZMA
};

/* Return bytes read, zero at EOF, or -1 on error. Short reads are allowed. */
typedef long (*pkg_read_fn)(void *context, uint64_t offset, void *buffer,
			   size_t size);

struct pkg_source {
	pkg_read_fn read;
	void *context;
	uint64_t size;
};

struct pkg_deb_member {
	uint64_t offset;
	uint64_t size;
	enum pkg_compression compression;
};

struct pkg_deb {
	struct pkg_source source;
	struct pkg_deb_member control;
	struct pkg_deb_member data;
	int members;
};

/* The caller keeps the source context alive throughout archive operations. */
int
pkg_deb_open(const struct pkg_source *source, struct pkg_deb *archive);
int
pkg_deb_stream(struct pkg_deb *archive, const struct pkg_deb_member *member,
	       la_write_fn write, void *argument);
int
pkg_deb_control(struct pkg_deb *archive, struct pkg_db *db, char **text);
int
pkg_deb_walk(struct pkg_deb *archive, const struct pkg_deb_member *member,
	     la_tar_callback callback, void *argument);

#endif
