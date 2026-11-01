/* !DEFINES!

$define %type pkg_package as owned Debian package version
$define %func package_free as procedure with args package
$define %func package_name_equal as function with args slice, text
$define %func package_decimal as function with args text, number
$define %func package_digest as function with args text, size
$define %func package_parse as function with args paragraph, origin, package
$define %func package_arch_matches as function with args package, relation, arch
$define %func pkg_db_init as procedure with args database
$define %func pkg_db_free as procedure with args database
$define %func pkg_db_truncate as procedure with args database, count
$define %func pkg_db_import as function with args database, bytes, size, origin
$define %func pkg_package_field as function with args package, field
$define %func pkg_package_matches as function with args package, relation, arch

*/

/* !SPACE!

$space %internal package_free, package_name_equal, package_decimal
$space %internal package_digest, package_parse
$space %internal package_arch_matches
$space %export pkg_db_init, pkg_db_free, pkg_db_truncate, pkg_db_import
$space %export pkg_package_field
$space %export pkg_package_matches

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

#include <pkg_db.h>
#include <stdlib.h>
#include <string.h>

static const char *const metadata_names[PKG_FIELD_COUNT] = {
    "Package",	      "Version",  "Architecture", "Depends",	"Pre-Depends",
    "Recommends",     "Suggests", "Provides",	  "Conflicts",	"Breaks",
    "Replaces",	      "Filename", "SHA256",	  "SHA512",	"Description",
    "Maintainer",     "Section",  "Priority",	  "Multi-Arch", "Essential",
    "Installed-Size", "Size"};

static void
package_free(struct pkg_package *package)
{
	free(package->storage);
	memset(package, 0, sizeof(*package));
}

static int
package_name_equal(struct pkg_slice slice, const char *text)
{
	size_t i;
	unsigned char left, right;

	if (strlen(text) != slice.size) {
		return (0);
	}
	for (i = 0; i < slice.size; i++) {
		left = (unsigned char)slice.data[i];
		right = (unsigned char)text[i];
		if (left >= 'A' && left <= 'Z') {
			left += 'a' - 'A';
		}
		if (right >= 'A' && right <= 'Z') {
			right += 'a' - 'A';
		}
		if (left != right) {
			return (0);
		}
	}
	return (1);
}

static int
package_decimal(const char *text, uint64_t *number)
{
	uint64_t value;
	size_t i;
	unsigned int digit;

	*number = 0;
	if (text == NULL) {
		return (PKG_OK);
	}
	if (*text == 0) {
		return (PKG_EFORMAT);
	}
	value = 0;
	for (i = 0; text[i] != 0; i++) {
		if (text[i] < '0' || text[i] > '9') {
			return (PKG_EFORMAT);
		}
		digit = (unsigned int)(text[i] - '0');
		if (value > (UINT64_MAX - digit) / 10) {
			return (PKG_EFORMAT);
		}
		value = value * 10 + digit;
	}
	*number = value;
	return (PKG_OK);
}

static int
package_digest(const char *text, size_t size)
{
	size_t i;

	if (text == NULL) {
		return (1);
	}
	if (strlen(text) != size) {
		return (0);
	}
	for (i = 0; i < size; i++) {
		if (!((text[i] >= '0' && text[i] <= '9') ||
		      (text[i] >= 'a' && text[i] <= 'f') ||
		      (text[i] >= 'A' && text[i] <= 'F'))) {
			return (0);
		}
	}
	return (1);
}

static int
package_parse(struct pkg_slice paragraph, const char *origin,
	      struct pkg_package *package)
{
	struct pkg_relation relation;
	struct pkg_field field, fields[PKG_FIELD_COUNT];
	struct pkg_relations cursor;
	char *storage, *output;
	size_t i, offset, origin_size, storage_size, written;
	uint32_t seen;
	int ret;

	memset(package, 0, sizeof(*package));
	memset(fields, 0, sizeof(fields));
	package->pin_priority = 500;
	origin = origin == NULL ? "" : origin;
	origin_size = strlen(origin);
	if (paragraph.size > SIZE_MAX - origin_size - 2) {
		return (PKG_EOVERFLOW);
	}
	storage_size = paragraph.size + origin_size + 2;
	offset = 0;
	seen = 0;
	while ((ret = pkg_field_next(paragraph, &offset, &field)) == PKG_ITEM) {
		for (i = 0; i < PKG_FIELD_COUNT; i++) {
			if (package_name_equal(field.name, metadata_names[i])) {
				break;
			}
		}
		if (i == PKG_FIELD_COUNT) {
			continue;
		}
		if (seen & ((uint32_t)1 << i)) {
			return (PKG_EFORMAT);
		}
		if (field.value.size == SIZE_MAX ||
		    field.value.size + 1 > SIZE_MAX - storage_size) {
			return (PKG_EOVERFLOW);
		}
		seen |= (uint32_t)1 << i;
		fields[i] = field;
		storage_size += field.value.size + 1;
	}
	if (ret < 0) {
		return (ret);
	}
	storage = malloc(storage_size);
	if (storage == NULL) {
		return (PKG_ENOMEM);
	}
	package->storage = storage;
	output = storage;
	for (i = 0; i < PKG_FIELD_COUNT; i++) {
		if (!(seen & ((uint32_t)1 << i))) {
			continue;
		}
		package->field[i] = output;
		ret = pkg_field_text_write(&fields[i], output,
		    fields[i].value.size + 1, &written);
		if (ret != PKG_OK) {
			return (ret);
		}
		output += written + 1;
	}
	package->control = output;
	memcpy(output, paragraph.data, paragraph.size);
	output[paragraph.size] = 0;
	output += paragraph.size + 1;
	package->origin = output;
	memcpy(output, origin, origin_size + 1);
	if (!pkg_name_valid(package->field[PKG_NAME]) ||
	    !pkg_version_valid(package->field[PKG_VERSION]) ||
	    package->field[PKG_ARCHITECTURE] == NULL ||
	    package->field[PKG_ARCHITECTURE][0] == 0) {
		return (PKG_EFORMAT);
	}
	if (!package_digest(package->field[PKG_SHA256], 64) ||
	    !package_digest(package->field[PKG_SHA512], 128)) {
		return (PKG_EFORMAT);
	}
	ret = package_decimal(package->field[PKG_SIZE], &package->archive_size);
	if (ret == PKG_OK) {
		ret = package_decimal(package->field[PKG_INSTALLED_SIZE],
				      &package->installed_size);
	}
	if (ret != PKG_OK || package->installed_size > UINT64_MAX / 1024) {
		return (PKG_EFORMAT);
	}
	package->installed_size *= 1024;
	for (i = PKG_DEPENDS; i <= PKG_REPLACES; i++) {
		pkg_relations_init(&cursor, package->field[i]);
		while ((ret = pkg_relation_next(&cursor, &relation)) ==
		       PKG_ITEM) {
			if (i == PKG_PROVIDES &&
			    (relation.alternative ||
			     (relation.op != PKG_REL_ANY &&
			      relation.op != PKG_REL_EQ))) {
				return (PKG_EFORMAT);
			}
		}
		if (ret < 0) {
			return (ret);
		}
	}
	if (package->field[PKG_MULTI_ARCH] != NULL &&
	    strcmp(package->field[PKG_MULTI_ARCH], "no") != 0 &&
	    strcmp(package->field[PKG_MULTI_ARCH], "same") != 0 &&
	    strcmp(package->field[PKG_MULTI_ARCH], "foreign") != 0 &&
	    strcmp(package->field[PKG_MULTI_ARCH], "allowed") != 0) {
		return (PKG_EFORMAT);
	}
	return (PKG_OK);
}

void
pkg_db_init(struct pkg_db *db)
{
	memset(db, 0, sizeof(*db));
}

void
pkg_db_free(struct pkg_db *db)
{
	size_t i;

	for (i = 0; i < db->count; i++) {
		package_free(&db->packages[i]);
	}
	free(db->packages);
	pkg_db_init(db);
}

void
pkg_db_truncate(struct pkg_db *db, size_t count)
{
	if (db == NULL) {
		return;
	}
	while (db->count > count) {
		package_free(&db->packages[--db->count]);
	}
}

/* Import is atomic: a malformed trailing stanza rolls the whole import back. */
int
pkg_db_import(struct pkg_db *db, const void *data, size_t size,
	      const char *origin)
{
	struct pkg_package package;
	struct pkg_control cursor;
	struct pkg_slice paragraph;
	struct pkg_package *grown;
	size_t initial, capacity;
	int ret;

	if (db == NULL || (data == NULL && size != 0)) {
		return (PKG_EINVAL);
	}
	initial = db->count;
	pkg_control_init(&cursor, data, size);
	while ((ret = pkg_control_next(&cursor, &paragraph)) == PKG_ITEM) {
		ret = package_parse(paragraph, origin, &package);
		if (ret != PKG_OK) {
			package_free(&package);
			break;
		}
		if (db->count == db->capacity) {
			capacity = db->capacity == 0 ? 64 : db->capacity * 2;
			if (capacity < db->capacity ||
			    capacity > SIZE_MAX / sizeof(*grown)) {
				package_free(&package);
				ret = PKG_EOVERFLOW;
				break;
			}
			grown =
			    realloc(db->packages, capacity * sizeof(*grown));
			if (grown == NULL) {
				package_free(&package);
				ret = PKG_ENOMEM;
				break;
			}
			db->packages = grown;
			db->capacity = capacity;
		}
		db->packages[db->count++] = package;
	}
	if (ret < 0) {
		while (db->count > initial) {
			package_free(&db->packages[--db->count]);
		}
		return (ret);
	}
	return (PKG_OK);
}

const char *
pkg_package_field(const struct pkg_package *package,
		  enum pkg_metadata_field field)
{
	if (package == NULL || field >= PKG_FIELD_COUNT || field < 0 ||
	    package->field[field] == NULL) {
		return ("");
	}
	return (package->field[field]);
}

static int
package_arch_matches(const struct pkg_package *package,
		     const struct pkg_relation *relation,
		     const char *architecture)
{
	const char *arch, *multi;

	arch = pkg_package_field(package, PKG_ARCHITECTURE);
	multi = pkg_package_field(package, PKG_MULTI_ARCH);
	if (relation->architecture.size != 0) {
		if (pkg_slice_equal(relation->architecture, "any")) {
			return (strcmp(multi, "allowed") == 0);
		}
		if (!pkg_slice_equal(relation->architecture, "native")) {
			return (pkg_slice_equal(relation->architecture, arch));
		}
	} else if (strcmp(multi, "foreign") == 0) {
		return (1);
	}
	return (strcmp(arch, "all") == 0 || strcmp(arch, architecture) == 0);
}

int
pkg_package_matches(const struct pkg_package *package,
		    const struct pkg_relation *relation,
		    const char *architecture)
{
	struct pkg_relation provided;
	struct pkg_relations cursor;
	char *version, *provided_version;
	int ret, matches;

	if (package == NULL || relation == NULL || architecture == NULL ||
	    !package_arch_matches(package, relation, architecture)) {
		return (0);
	}
	version = NULL;
	if (relation->op != PKG_REL_ANY) {
		ret = pkg_slice_copy(relation->version, &version);
		if (ret < 0) {
			return (ret);
		}
	}
	if (pkg_slice_equal(relation->name,
			    pkg_package_field(package, PKG_NAME))) {
		matches = pkg_version_satisfies(package->field[PKG_VERSION],
						relation->op, version);
		free(version);
		return (matches);
	}
	/* Versioned dependencies require a versioned Provides declaration. */
	pkg_relations_init(&cursor, package->field[PKG_PROVIDES]);
	while ((ret = pkg_relation_next(&cursor, &provided)) == PKG_ITEM) {
		if (provided.name.size != relation->name.size ||
		    memcmp(provided.name.data, relation->name.data,
			   relation->name.size) != 0) {
			continue;
		}
		if (relation->op == PKG_REL_ANY) {
			free(version);
			return (1);
		}
		if (provided.op != PKG_REL_EQ) {
			continue;
		}
		ret = pkg_slice_copy(provided.version, &provided_version);
		if (ret != PKG_OK) {
			free(version);
			return (ret);
		}
		matches = pkg_version_satisfies(provided_version, relation->op,
						version);
		free(provided_version);
		if (matches) {
			free(version);
			return (1);
		}
	}
	free(version);
	return (ret < 0 ? ret : 0);
}
