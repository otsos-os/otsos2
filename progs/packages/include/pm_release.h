/* !DEFINES!

$define %type pm_index as repository-relative index and strong checksums
$define %type pm_release as owned Debian Release metadata
$define %func pm_release_parse as function with args data, size, release
$define %func pm_release_free as procedure with args release
$define %func pm_release_check as function with args release, suite, now, expiry
$define %func pm_release_index as function with args release, component, arch
$define %func pm_index_verify as function with args index, source
$define %func pm_install_path_valid as function with args relative path
$define %func pm_repository_path_valid as function with args relative path

*/

/* !SPACE!

$space %export pm_release_parse, pm_release_free, pm_release_check
$space %export pm_release_index, pm_index_verify, pm_install_path_valid
$space %export pm_repository_path_valid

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

#ifndef PM_RELEASE_H
#define PM_RELEASE_H

#include <pkg_deb.h>

#define PM_INDEX_SHA256	1u
#define PM_INDEX_SHA512	2u

struct pm_index {
	char *path;
	uint64_t size;
	uint8_t sha512[64];
	uint8_t sha256[32];
	unsigned int hashes;
};

struct pm_release {
	struct pm_index *indexes;
	char *origin, *label, *suite, *codename;
	char *components, *architectures;
	size_t count, capacity;
	int64_t date, valid_until;
	int has_date, has_valid_until, by_hash;
	int not_automatic, automatic_upgrades;
};

int
pm_release_parse(const void *data, size_t size, struct pm_release *release);
void
pm_release_free(struct pm_release *release);
int
pm_release_check(const struct pm_release *release, const char *suite,
    int64_t now, int check_expiry);
const struct pm_index *
pm_release_index(const struct pm_release *release, const char *component,
    const char *architecture);
int
pm_index_verify(const struct pm_index *index, const struct pkg_source *source);
int
pm_install_path_valid(const char *path);
int
pm_repository_path_valid(const char *path);

#endif
