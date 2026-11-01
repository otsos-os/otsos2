/* !DEFINES!

$define %type pm_release as Debian distribution metadata and index checksums
$define %func release_space as function with args character
$define %func release_token as function with args text, offset, token
$define %func release_number as function with args token, number
$define %func release_date as function with args text, seconds
$define %func release_hex as function with args character
$define %func release_digest as function with args token, bytes, size
$define %func release_hashes as function with args release, text, hash
$define %func release_words as function with args text, word
$define %func release_path_component as function with args path, start, end
$define %func pm_install_path_valid as function with args path
$define %func pm_repository_path_valid as function with args path
$define %func pm_release_parse as function with args data, size, release
$define %func pm_release_free as procedure with args release
$define %func pm_release_check as function with args release, suite, now, expiry
$define %func pm_release_index as function with args release, component, arch
$define %func pm_index_verify as function with args index, source

*/

/* !SPACE!

$space %internal release_space, release_token, release_number, release_date
$space %internal release_hex, release_digest, release_hashes, release_words
$space %internal release_path_component
$space %export pm_install_path_valid, pm_repository_path_valid
$space %export pm_release_parse, pm_release_free
$space %export pm_release_check, pm_release_index, pm_index_verify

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

#include <pm_release.h>
#include <libcrypto.h>
#include <stdlib.h>
#include <string.h>

static int
release_space(char c)
{
	return (c == ' ' || c == '\t' || c == '\r' || c == '\n');
}

static int
release_token(const char *text, size_t *offset, struct pkg_slice *token)
{
	size_t start;

	while (release_space(text[*offset])) {
		(*offset)++;
	}
	start = *offset;
	while (text[*offset] != 0 && !release_space(text[*offset])) {
		(*offset)++;
	}
	token->data = text + start;
	token->size = *offset - start;
	return (token->size != 0);
}

static int
release_number(struct pkg_slice token, uint64_t *number)
{
	uint64_t value;
	size_t i;
	unsigned int digit;

	value = 0;
	if (token.size == 0) {
		return (PKG_EFORMAT);
	}
	for (i = 0; i < token.size; i++) {
		if (token.data[i] < '0' || token.data[i] > '9') {
			return (PKG_EFORMAT);
		}
		digit = token.data[i] - '0';
		if (value > (UINT64_MAX - digit) / 10) {
			return (PKG_EOVERFLOW);
		}
		value = value * 10 + digit;
	}
	*number = value;
	return (PKG_OK);
}

/* Debian Release dates use UTC RFC 2822 timestamps. */
static int
release_date(const char *text, int64_t *seconds)
{
	static const char *const months[] = {
		"Jan", "Feb", "Mar", "Apr", "May", "Jun",
		"Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
	};
	static const char *const weekdays[] = {
		"Sun,", "Mon,", "Tue,", "Wed,", "Thu,", "Fri,", "Sat,"
	};
	static const unsigned int days[] = {
		31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
	};
	struct pkg_slice token, clock;
	uint64_t day, year, hour, minute, second;
	size_t offset, i, weekday, month;
	int64_t y, era, yoe, doy, doe, date_days;
	int leap;

	offset = 0;
	if (!release_token(text, &offset, &token)) {
		return (PKG_EFORMAT);
	}
	for (weekday = 0; weekday < 7; weekday++) {
		if (pkg_slice_equal(token, weekdays[weekday])) {
			break;
		}
	}
	if (weekday == 7 || !release_token(text, &offset, &token) ||
	    release_number(token, &day) != PKG_OK ||
	    !release_token(text, &offset, &token)) {
		return (PKG_EFORMAT);
	}
	for (month = 0; month < 12; month++) {
		if (pkg_slice_equal(token, months[month])) {
			break;
		}
	}
	if (month == 12 || !release_token(text, &offset, &token) ||
	    token.size != 4 || release_number(token, &year) != PKG_OK ||
	    year < 1970 || !release_token(text, &offset, &clock) ||
	    clock.size != 8 || clock.data[2] != ':' || clock.data[5] != ':') {
		return (PKG_EFORMAT);
	}
	token.size = 2;
	token.data = clock.data;
	if (release_number(token, &hour) != PKG_OK) {
		return (PKG_EFORMAT);
	}
	token.data = clock.data + 3;
	if (release_number(token, &minute) != PKG_OK) {
		return (PKG_EFORMAT);
	}
	token.data = clock.data + 6;
	if (release_number(token, &second) != PKG_OK || hour > 23 ||
	    minute > 59 || second > 59 ||
	    !release_token(text, &offset, &token) ||
	    (!pkg_slice_equal(token, "UTC") && !pkg_slice_equal(token, "GMT") &&
	    !pkg_slice_equal(token, "+0000"))) {
		return (PKG_EFORMAT);
	}
	if (release_token(text, &offset, &token)) {
		return (PKG_EFORMAT);
	}
	leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
	if (day == 0 || day > days[month] + (month == 1 && leap)) {
		return (PKG_EFORMAT);
	}
	/* Gregorian civil date to days relative to 1970-01-01. */
	y = (int64_t)year - (month < 2);
	era = y / 400;
	yoe = y - era * 400;
	i = month < 2 ? month + 10 : month - 2;
	doy = (153 * (int64_t)i + 2) / 5 + (int64_t)day - 1;
	doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	date_days = era * 146097 + doe - 719468;
	if ((date_days + 4) % 7 != (int64_t)weekday) {
		return (PKG_EFORMAT);
	}
	*seconds = date_days * 86400 + (int64_t)hour * 3600 +
	    (int64_t)minute * 60 + (int64_t)second;
	return (PKG_OK);
}

static int
release_path_component(const char *path, size_t start, size_t end)
{
	return (end != start &&
	    !(end - start == 1 && path[start] == '.') &&
	    !(end - start == 2 && path[start] == '.' &&
	    path[start + 1] == '.'));
}

int
pm_install_path_valid(const char *path)
{
	size_t i, start;
	unsigned char c;

	if (path == NULL || path[0] == 0 || path[0] == '/') {
		return (0);
	}
	start = 0;
	for (i = 0;; i++) {
		c = (unsigned char)path[i];
		if (c == '/' || c == 0) {
			if (!release_path_component(path, start, i)) {
				return (0);
			}
			start = i + 1;
			if (c == 0) {
				return (1);
			}
		} else if (c < 32 || c == 127) {
			return (0);
		}
	}
}

int
pm_repository_path_valid(const char *path)
{
	size_t i, start;
	unsigned char c;

	if (path == NULL || path[0] == 0 || path[0] == '/') {
		return (0);
	}
	start = 0;
	for (i = 0;; i++) {
		c = (unsigned char)path[i];
		if (c == '/' || c == 0) {
			if (!release_path_component(path, start, i)) {
				return (0);
			}
			start = i + 1;
			if (c == 0) {
				return (1);
			}
		} else if (c < 33 || c >= 127 || c == '\\' || c == '%' ||
		    c == '?' || c == '#' || c == ':') {
			return (0);
		}
	}
}

static int
release_hex(char c)
{
	if (c >= '0' && c <= '9') {
		return (c - '0');
	}
	if (c >= 'a' && c <= 'f') {
		return (c - 'a' + 10);
	}
	return (c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1);
}

static int
release_digest(struct pkg_slice token, uint8_t *bytes, size_t size)
{
	size_t i;
	int a, b;

	if (token.size != size * 2) {
		return (PKG_EFORMAT);
	}
	for (i = 0; i < size; i++) {
		a = release_hex(token.data[i * 2]);
		b = release_hex(token.data[i * 2 + 1]);
		if (a < 0 || b < 0) {
			return (PKG_EFORMAT);
		}
		bytes[i] = (uint8_t)(a * 16 + b);
	}
	return (PKG_OK);
}

static int
release_hashes(struct pm_release *release, const char *text,
    unsigned int hash)
{
	struct pm_index *index, *grown;
	struct pkg_slice digest, number, path;
	char *name;
	uint64_t size;
	size_t offset, i, capacity, line_end;
	int ret;

	offset = 0;
	while (text[offset] != 0) {
		while (release_space(text[offset])) {
			offset++;
		}
		if (text[offset] == 0) {
			break;
		}
		/* All three tokens must belong to the same checksum line. */
		line_end = offset;
		while (text[line_end] != 0 && text[line_end] != '\n') {
			line_end++;
		}
		if (!release_token(text, &offset, &digest) ||
		    offset > line_end ||
		    !release_token(text, &offset, &number) ||
		    offset > line_end ||
		    !release_token(text, &offset, &path) || offset > line_end) {
			return (PKG_EFORMAT);
		}
		while (offset < line_end && release_space(text[offset])) {
			offset++;
		}
		if (offset != line_end) {
			return (PKG_EFORMAT);
		}
		ret = release_number(number, &size);
		if (ret != PKG_OK) {
			return (ret);
		}
		ret = pkg_slice_copy(path, &name);
		if (ret != PKG_OK) {
			return (ret);
		}
		if (!pm_repository_path_valid(name)) {
			free(name);
			return (PKG_EFORMAT);
		}
		for (i = 0; i < release->count; i++) {
			if (strcmp(release->indexes[i].path, name) == 0) {
				break;
			}
		}
		if (i == release->count) {
			if (release->count == release->capacity) {
				capacity = release->capacity == 0 ? 32 :
				    release->capacity * 2;
				if (capacity < release->capacity ||
				    capacity > SIZE_MAX / sizeof(*grown)) {
					free(name);
					return (PKG_EOVERFLOW);
				}
				grown = realloc(release->indexes,
				    capacity * sizeof(*grown));
				if (grown == NULL) {
					free(name);
					return (PKG_ENOMEM);
				}
				release->indexes = grown;
				release->capacity = capacity;
			}
			index = &release->indexes[release->count++];
			memset(index, 0, sizeof(*index));
			index->path = name;
			index->size = size;
		} else {
			free(name);
			index = &release->indexes[i];
			if (index->size != size || (index->hashes & hash)) {
				return (PKG_EFORMAT);
			}
		}
		ret = release_digest(digest, hash == PM_INDEX_SHA256 ?
		    index->sha256 : index->sha512,
		    hash == PM_INDEX_SHA256 ? 32 : 64);
		if (ret != PKG_OK) {
			return (ret);
		}
		index->hashes |= hash;
	}
	return (PKG_OK);
}

void
pm_release_free(struct pm_release *release)
{
	size_t i;

	if (release == NULL) {
		return;
	}
	for (i = 0; i < release->count; i++) {
		free(release->indexes[i].path);
	}
	free(release->indexes);
	free(release->origin);
	free(release->label);
	free(release->suite);
	free(release->codename);
	free(release->components);
	free(release->architectures);
	memset(release, 0, sizeof(*release));
}

int
pm_release_parse(const void *data, size_t size, struct pm_release *release)
{
	static const char *const names[] = {
		"Origin", "Label", "Suite", "Codename", "Components",
		"Architectures", "Date", "Valid-Until", "Acquire-By-Hash",
		"NotAutomatic", "ButAutomaticUpgrades", "SHA256", "SHA512"
	};
	struct pkg_control cursor;
	struct pkg_field field;
	struct pkg_slice paragraph, extra;
	char **destination, *text;
	size_t i;
	int ret;

	if (release == NULL || (data == NULL && size != 0)) {
		return (PKG_EINVAL);
	}
	memset(release, 0, sizeof(*release));
	pkg_control_init(&cursor, data, size);
	if (pkg_control_next(&cursor, &paragraph) != PKG_ITEM ||
	    pkg_control_next(&cursor, &extra) != PKG_DONE) {
		return (PKG_EFORMAT);
	}
	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
		ret = pkg_field_get(paragraph, names[i], &field);
		if (ret < 0) {
			goto fail;
		}
		if (ret == PKG_DONE) {
			continue;
		}
		ret = pkg_field_text(&field, &text);
		if (ret != PKG_OK) {
			goto fail;
		}
		if (i < 6) {
			destination = i == 0 ? &release->origin :
			    i == 1 ? &release->label :
			    i == 2 ? &release->suite :
			    i == 3 ? &release->codename :
			    i == 4 ? &release->components :
			    &release->architectures;
			*destination = text;
			continue;
		}
		if (i == 6 || i == 7) {
			ret = release_date(text, i == 6 ? &release->date :
			    &release->valid_until);
			if (i == 6) {
				release->has_date = ret == PKG_OK;
			} else {
				release->has_valid_until = ret == PKG_OK;
			}
		} else if (i < 11) {
			if (strcmp(text, "yes") != 0 &&
			    strcmp(text, "no") != 0) {
				ret = PKG_EFORMAT;
			} else if (i == 8) {
				release->by_hash = strcmp(text, "yes") == 0;
			} else if (i == 9) {
				release->not_automatic =
				    strcmp(text, "yes") == 0;
			} else {
				release->automatic_upgrades =
				    strcmp(text, "yes") == 0;
			}
		} else {
			ret = release_hashes(release, text, i == 11 ?
			    PM_INDEX_SHA256 : PM_INDEX_SHA512);
		}
		free(text);
		if (ret != PKG_OK) {
			goto fail;
		}
	}
	if (release->count == 0 || (release->has_date &&
	    release->has_valid_until && release->valid_until < release->date)) {
		ret = PKG_EFORMAT;
		goto fail;
	}
	return (PKG_OK);
fail:
	pm_release_free(release);
	return (ret);
}

int
pm_release_check(const struct pm_release *release, const char *suite,
    int64_t now, int check_expiry)
{
	if (release == NULL || suite == NULL || now < 0) {
		return (PKG_EINVAL);
	}
	if ((release->suite == NULL ||
	    strcmp(release->suite, suite) != 0) &&
	    (release->codename == NULL ||
	    strcmp(release->codename, suite) != 0)) {
		return (PKG_EVERIFY);
	}
	if (release->has_date && release->date > now) {
		return (PKG_EVERIFY);
	}
	if (check_expiry && release->has_valid_until &&
	    now >= release->valid_until) {
		return (PKG_EVERIFY);
	}
	return (PKG_OK);
}

static int
release_words(const char *text, const char *word)
{
	struct pkg_slice token;
	size_t offset;

	if (text == NULL || word == NULL) {
		return (0);
	}
	offset = 0;
	while (release_token(text, &offset, &token)) {
		if (pkg_slice_equal(token, word)) {
			return (1);
		}
	}
	return (0);
}

const struct pm_index *
pm_release_index(const struct pm_release *release, const char *component,
    const char *architecture)
{
	static const char *const suffixes[] = { ".xz", ".gz", "" };
	const struct pm_index *index;
	const char *path, *tail;
	size_t i, j, length, arch_length;

	if (release == NULL || component == NULL ||
	    !release_words(release->architectures, architecture)) {
		return (NULL);
	}
	length = strlen(component);
	arch_length = strlen(architecture);
	for (j = 0; j < sizeof(suffixes) / sizeof(suffixes[0]); j++) {
		for (i = 0; i < release->count; i++) {
			index = &release->indexes[i];
			path = index->path;
			if (strlen(path) < length + 8 + arch_length + 9 ||
			    memcmp(path, component, length) != 0 ||
			    memcmp(path + length, "/binary-", 8) != 0 ||
			    memcmp(path + length + 8, architecture,
			    arch_length) != 0) {
				continue;
			}
			tail = path + length + 8 + arch_length;
			if (memcmp(tail, "/Packages", 9) == 0 &&
			    strcmp(tail + 9, suffixes[j]) == 0) {
				return (index);
			}
		}
	}
	return (NULL);
}

int
pm_index_verify(const struct pm_index *index, const struct pkg_source *source)
{
	uint8_t buffer[16384];
	lc_sha512_ctx sha512;
	lc_sha256_ctx sha256;
	uint8_t digest[64];
	uint64_t offset, left;
	size_t size;
	long got;

	if (index == NULL || source == NULL || source->read == NULL ||
	    index->hashes == 0) {
		return (PKG_EINVAL);
	}
	if (index->size != source->size) {
		return (PKG_EVERIFY);
	}
	lc_sha256_init(&sha256);
	lc_sha512_init(&sha512);
	offset = 0;
	while (offset < source->size) {
		left = source->size - offset;
		size = left < sizeof(buffer) ? (size_t)left : sizeof(buffer);
		got = source->read(source->context, offset, buffer, size);
		if (got <= 0 || (size_t)got > size) {
			return (PKG_EIO);
		}
		if (index->hashes & PM_INDEX_SHA256) {
			lc_sha256_update(&sha256, buffer, (size_t)got);
		}
		if (index->hashes & PM_INDEX_SHA512) {
			lc_sha512_update(&sha512, buffer, (size_t)got);
		}
		offset += (uint64_t)got;
	}
	if (index->hashes & PM_INDEX_SHA256) {
		lc_sha256_final(&sha256, digest);
		if (!lc_memeq(digest, index->sha256, 32)) {
			return (PKG_EVERIFY);
		}
	}
	if (index->hashes & PM_INDEX_SHA512) {
		lc_sha512_final(&sha512, digest);
		if (!lc_memeq(digest, index->sha512, 64)) {
			return (PKG_EVERIFY);
		}
	}
	return (PKG_OK);
}
