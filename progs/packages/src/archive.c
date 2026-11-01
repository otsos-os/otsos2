/* !DEFINES!

$define %func archive_repository as function with args config, package
$define %func archive_hex as function with args character
$define %func archive_digest as function with args actual, size, expected
$define %func pm_archive_fetch as function with args
	config, package, transport, data, size

*/

/* !SPACE!

$space %internal archive_repository, archive_hex, archive_digest
$space %export pm_archive_fetch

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

#include <pm_archive.h>
#include <pm_release.h>

#include <libcrypto.h>
#include <stdlib.h>
#include <string.h>

static const struct pm_repository *
archive_repository(const struct pm_config *config,
    const struct pkg_package *package)
{
	const struct pm_repository *repository;
	const char *origin, *suffix;
	size_t base, name, i;

	origin = package->origin;
	base = strlen(config->lists_path);
	while (base > 1 && config->lists_path[base - 1] == '/') {
		base--;
	}
	for (i = 0; i < config->repository_count; i++) {
		repository = &config->repositories[i];
		name = strlen(repository->name);
		if (strncmp(origin, config->lists_path, base) != 0 ||
		    origin[base] != '/' ||
		    strncmp(origin + base + 1, repository->name, name) != 0) {
			continue;
		}
		suffix = origin + base + 1 + name;
		if (*suffix == '/') {
			return (repository);
		}
	}
	return (NULL);
}

static int
archive_hex(char character)
{
	if (character >= '0' && character <= '9') {
		return (character - '0');
	}
	if (character >= 'a' && character <= 'f') {
		return (character - 'a' + 10);
	}
	if (character >= 'A' && character <= 'F') {
		return (character - 'A' + 10);
	}
	return (-1);
}

static int
archive_digest(const unsigned char *actual, size_t size,
    const char *expected)
{
	size_t i;
	int high, low;

	if (expected == NULL || strlen(expected) != size * 2) {
		return (0);
	}
	for (i = 0; i < size; i++) {
		high = archive_hex(expected[i * 2]);
		low = archive_hex(expected[i * 2 + 1]);
		if (high < 0 || low < 0 ||
		    actual[i] != (unsigned char)((high << 4) | low)) {
			return (0);
		}
	}
	return (1);
}

int
pm_archive_fetch(const struct pm_config *config,
    const struct pkg_package *package, struct pm_transport *transport,
    unsigned char **data, size_t *size)
{
	const struct pm_repository *repository;
	const char *filename, *sha256_expected, *sha512_expected;
	struct pm_url url;
	unsigned char sha256[LC_SHA256_DIGEST_SIZE];
	unsigned char sha512[LC_SHA512_DIGEST_SIZE];
	unsigned int status;
	int ret;

	if (config == NULL || package == NULL || transport == NULL ||
	    data == NULL || size == NULL) {
		return (PKG_EINVAL);
	}
	*data = NULL;
	*size = 0;
	repository = archive_repository(config, package);
	filename = pkg_package_field(package, PKG_FILENAME);
	if (repository == NULL || filename[0] == 0 || filename[0] == '/' ||
	    !pm_repository_path_valid(filename)) {
		return (PKG_EFORMAT);
	}
	ret = pm_repository_url(repository, filename, &url);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = pm_fetch(transport, &url, data, size, &status);
	pm_url_free(&url);
	if (ret != PKG_OK) {
		return (ret);
	}
	if (status != 200 || package->archive_size != *size) {
		free(*data);
		*data = NULL;
		*size = 0;
		return (status == 200 ? PKG_EVERIFY : PKG_ENOTFOUND);
	}
	sha256_expected = pkg_package_field(package, PKG_SHA256);
	sha512_expected = pkg_package_field(package, PKG_SHA512);
	lc_sha256(*data, *size, sha256);
	if (!archive_digest(sha256, sizeof(sha256), sha256_expected)) {
		free(*data);
		*data = NULL;
		*size = 0;
		return (PKG_EVERIFY);
	}
	if (sha512_expected[0] != 0) {
		lc_sha512(*data, *size, sha512);
	}
	if (sha512_expected[0] != 0 &&
	    !archive_digest(sha512, sizeof(sha512), sha512_expected)) {
		free(*data);
		*data = NULL;
		*size = 0;
		return (PKG_EVERIFY);
	}
	return (PKG_OK);
}
