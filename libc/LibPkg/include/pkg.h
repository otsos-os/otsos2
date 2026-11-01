/* !DEFINES!

$define %type pkg_slice as borrowed text with explicit byte length
$define %type pkg_control as Debian control paragraph cursor
$define %type pkg_field as Debian control field and folded value
$define %type pkg_relation as parsed binary package dependency alternative
$define %type pkg_relations as dependency expression cursor
$define %func pkg_version_valid as function with args const char *
$define %func pkg_version_compare as function with args
	const char *, const char *
$define %func pkg_version_satisfies as function with args
	version, op, constraint
$define %func pkg_name_valid as function with args const char *
$define %func pkg_control_init as procedure with args cursor, bytes, size
$define %func pkg_control_next as function with args cursor, paragraph
$define %func pkg_field_next as function with args paragraph, offset, field
$define %func pkg_field_get as function with args paragraph, name, field
$define %func pkg_field_text as function with args field, allocated text
$define %func pkg_field_text_write as function with args
	field, buffer, capacity, written
$define %func pkg_relations_init as procedure with args cursor, expression
$define %func pkg_relation_next as function with args cursor, relation
$define %func pkg_slice_equal as function with args slice, text
$define %func pkg_slice_copy as function with args slice, allocated text
$define %func pkg_strerror as function with args error

*/

/* !SPACE!

$space %export pkg_version_valid, pkg_version_compare, pkg_version_satisfies
$space %export pkg_name_valid, pkg_control_init, pkg_control_next
$space %export pkg_field_next, pkg_field_get, pkg_field_text
$space %export pkg_field_text_write
$space %export pkg_relations_init, pkg_relation_next
$space %export pkg_slice_equal, pkg_slice_copy, pkg_strerror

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

#ifndef LIBPKG_H
#define LIBPKG_H

#include <stddef.h>
#include <stdint.h>

#define PKG_OK 0
#define PKG_DONE 0
#define PKG_ITEM 1
#define PKG_EINVAL -1
#define PKG_ENOMEM -2
#define PKG_EFORMAT -3
#define PKG_EIO -4
#define PKG_EUNSUPPORTED -5
#define PKG_EVERIFY -6
#define PKG_EDEPEND -7
#define PKG_ECONFLICT -8
#define PKG_EOVERFLOW -9
#define PKG_ENOTFOUND -10

enum pkg_relation_op {
	PKG_REL_ANY,
	PKG_REL_LT,
	PKG_REL_LE,
	PKG_REL_EQ,
	PKG_REL_GE,
	PKG_REL_GT
};

struct pkg_slice {
	const char *data;
	size_t size;
};

struct pkg_control {
	const char *data;
	size_t size;
	size_t offset;
	size_t line;
};

struct pkg_field {
	struct pkg_slice name;
	struct pkg_slice value;
};

struct pkg_relation {
	struct pkg_slice name;
	struct pkg_slice architecture;
	struct pkg_slice version;
	enum pkg_relation_op op;
	int alternative;
};

struct pkg_relations {
	const char *text;
	size_t offset;
	int done;
};

int
pkg_version_valid(const char *version);
int
pkg_version_compare(const char *a, const char *b);
int
pkg_version_satisfies(const char *version, enum pkg_relation_op op,
		      const char *constraint);
int
pkg_name_valid(const char *name);
void
pkg_control_init(struct pkg_control *cursor, const void *data, size_t size);
int
pkg_control_next(struct pkg_control *cursor, struct pkg_slice *paragraph);
int
pkg_field_next(struct pkg_slice paragraph, size_t *offset,
	       struct pkg_field *field);
int
pkg_field_get(struct pkg_slice paragraph, const char *name,
	      struct pkg_field *field);
int
pkg_field_text(const struct pkg_field *field, char **text);
int
pkg_field_text_write(const struct pkg_field *field, char *text,
	      size_t capacity, size_t *written);
void
pkg_relations_init(struct pkg_relations *cursor, const char *expression);
int
pkg_relation_next(struct pkg_relations *cursor, struct pkg_relation *rel);
int
pkg_slice_equal(struct pkg_slice slice, const char *text);
int
pkg_slice_copy(struct pkg_slice slice, char **text);
const char *
pkg_strerror(int error);

#endif
