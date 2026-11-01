/* !DEFINES!

$define %type pkg_version_parts as epoch, upstream and revision spans
$define %func version_digit as function with args unsigned char
$define %func version_letter as function with args unsigned char
$define %func version_split as procedure with args version, parts
$define %func version_order as function with args unsigned char
$define %func version_numeric as function with args span, span
$define %func version_part_compare as function with args span, span
$define %func pkg_version_valid as function with args const char *
$define %func pkg_version_compare as function with args
	const char *, const char *
$define %func pkg_version_satisfies as function with args
	version, op, constraint
$define %func pkg_name_valid as function with args const char *

*/

/* !SPACE!

$space %internal version_digit, version_letter, version_split, version_order
$space %internal version_numeric, version_part_compare
$space %export pkg_version_valid, pkg_version_compare, pkg_version_satisfies
$space %export pkg_name_valid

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

#include <pkg.h>
#include <string.h>

struct pkg_version_parts {
	struct pkg_slice epoch;
	struct pkg_slice upstream;
	struct pkg_slice revision;
};

static int
version_digit(unsigned char c)
{
	return (c >= '0' && c <= '9');
}

static int
version_letter(unsigned char c)
{
	return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'));
}

static void
version_split(const char *text, struct pkg_version_parts *parts)
{
	const char *colon, *dash;
	size_t size;

	size = strlen(text);
	colon = strchr(text, ':');
	parts->epoch.data = "0";
	parts->epoch.size = 1;
	if (colon != NULL) {
		parts->epoch.data = text;
		parts->epoch.size = (size_t)(colon - text);
		text = colon + 1;
		size = strlen(text);
	}
	dash = strrchr(text, '-');
	parts->upstream.data = text;
	parts->upstream.size = dash == NULL ? size : (size_t)(dash - text);
	parts->revision.data = dash == NULL ? "0" : dash + 1;
	parts->revision.size = dash == NULL ? 1 : strlen(dash + 1);
}

/* Numeric comparison never converts a version component to machine integers. */
static int
version_numeric(struct pkg_slice a, struct pkg_slice b)
{
	int cmp;

	while (a.size > 0 && *a.data == '0') {
		a.data++;
		a.size--;
	}
	while (b.size > 0 && *b.data == '0') {
		b.data++;
		b.size--;
	}
	if (a.size != b.size) {
		return (a.size < b.size ? -1 : 1);
	}
	cmp = memcmp(a.data, b.data, a.size);
	return (cmp < 0 ? -1 : cmp > 0 ? 1 : 0);
}

static int
version_order(unsigned char c)
{
	if (c == '~') {
		return (-1);
	}
	if (c == 0 || version_digit(c)) {
		return (0);
	}
	return (version_letter(c) ? (int)c : (int)c + 256);
}

static int
version_part_compare(struct pkg_slice a, struct pkg_slice b)
{
	struct pkg_slice na, nb;
	size_t i, j, begin;
	int ca, cb, cmp;

	i = 0;
	j = 0;
	while (i < a.size || j < b.size) {
		while ((i < a.size && !version_digit(a.data[i])) ||
		       (j < b.size && !version_digit(b.data[j]))) {
			ca = version_order(i < a.size ? a.data[i] : 0);
			cb = version_order(j < b.size ? b.data[j] : 0);
			if (ca != cb) {
				return (ca < cb ? -1 : 1);
			}
			if (i < a.size) {
				i++;
			}
			if (j < b.size) {
				j++;
			}
		}
		begin = i;
		while (i < a.size && version_digit(a.data[i])) {
			i++;
		}
		na.data = a.data + begin;
		na.size = i - begin;
		begin = j;
		while (j < b.size && version_digit(b.data[j])) {
			j++;
		}
		nb.data = b.data + begin;
		nb.size = j - begin;
		cmp = version_numeric(na, nb);
		if (cmp != 0) {
			return (cmp);
		}
	}
	return (0);
}

int
pkg_version_valid(const char *version)
{
	struct pkg_version_parts parts;
	const char *colon;
	size_t i;
	unsigned char c;

	if (version == NULL || *version == 0) {
		return (0);
	}
	colon = strchr(version, ':');
	if (colon != NULL) {
		if (colon == version) {
			return (0);
		}
		for (i = 0; version + i != colon; i++) {
			if (!version_digit(version[i])) {
				return (0);
			}
		}
	}
	version_split(version, &parts);
	if (parts.upstream.size == 0 ||
	    !version_digit(parts.upstream.data[0]) ||
	    parts.revision.size == 0) {
		return (0);
	}
	for (i = 0; i < parts.upstream.size; i++) {
		c = parts.upstream.data[i];
		if (!version_digit(c) && !version_letter(c) && c != '.' &&
		    c != '+' && c != '-' && c != '~' && c != ':') {
			return (0);
		}
	}
	for (i = 0; i < parts.revision.size; i++) {
		c = parts.revision.data[i];
		if (!version_digit(c) && !version_letter(c) && c != '.' &&
		    c != '+' && c != '~') {
			return (0);
		}
	}
	return (1);
}

/* The caller validates input once when importing package metadata. */
int
pkg_version_compare(const char *a, const char *b)
{
	struct pkg_version_parts pa, pb;
	int cmp;

	version_split(a, &pa);
	version_split(b, &pb);
	cmp = version_numeric(pa.epoch, pb.epoch);
	if (cmp == 0) {
		cmp = version_part_compare(pa.upstream, pb.upstream);
	}
	if (cmp == 0) {
		cmp = version_part_compare(pa.revision, pb.revision);
	}
	return (cmp);
}

int
pkg_version_satisfies(const char *version, enum pkg_relation_op op,
		      const char *constraint)
{
	int cmp;

	if (!pkg_version_valid(version)) {
		return (0);
	}
	if (op == PKG_REL_ANY) {
		return (1);
	}
	if (!pkg_version_valid(constraint)) {
		return (0);
	}
	cmp = pkg_version_compare(version, constraint);
	switch (op) {
	case PKG_REL_LT:
		return (cmp < 0);
	case PKG_REL_LE:
		return (cmp <= 0);
	case PKG_REL_EQ:
		return (cmp == 0);
	case PKG_REL_GE:
		return (cmp >= 0);
	case PKG_REL_GT:
		return (cmp > 0);
	default:
		return (0);
	}
}

int
pkg_name_valid(const char *name)
{
	size_t i;
	unsigned char c;

	if (name == NULL || name[0] == 0 || name[1] == 0) {
		return (0);
	}
	for (i = 0; name[i] != 0; i++) {
		c = name[i];
		if ((c >= 'a' && c <= 'z') || version_digit(c)) {
			continue;
		}
		if (i == 0 || (c != '+' && c != '-' && c != '.')) {
			return (0);
		}
	}
	return (1);
}
