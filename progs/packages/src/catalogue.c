/* !DEFINES!

$define %type pm_catalogue as catalogue and sorted borrowed version pointers
$define %func catalogue_compare as function with args a, b
$define %func pm_catalogue_init as procedure with args catalogue
$define %func pm_catalogue_free as procedure with args catalogue
$define %func pm_catalogue_import as function with args
	catalogue, path, priority
$define %func pm_catalogue_load as function with args catalogue, config
$define %func pm_catalogue_sort as function with args catalogue
$define %func pm_list_path as function with args
	lists, repository, comp, arch, path

*/

/* !SPACE!

$space %internal catalogue_compare
$space %export pm_catalogue_init, pm_catalogue_free, pm_catalogue_import
$space %export pm_catalogue_load, pm_catalogue_sort, pm_list_path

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

#include <pm_catalogue.h>
#include <pm_file.h>
#include <pm_release.h>
#include <stdlib.h>
#include <string.h>

void
pm_catalogue_init(struct pm_catalogue *catalogue)
{
	memset(catalogue, 0, sizeof(*catalogue));
}

void
pm_catalogue_free(struct pm_catalogue *catalogue)
{
	free(catalogue->sorted);
	pkg_db_free(&catalogue->db);
	memset(catalogue, 0, sizeof(*catalogue));
}

int
pm_catalogue_import(struct pm_catalogue *catalogue, const char *path,
    int32_t priority)
{
	char *text;
	size_t size, initial, i;
	int ret;

	if (catalogue == NULL) {
		return (PKG_EINVAL);
	}
	ret = pm_file_read_all(path, &text, &size);
	if (ret != PKG_OK) {
		return (ret);
	}
	initial = catalogue->db.count;
	ret = pkg_db_import(&catalogue->db, text, size, path);
	free(text);
	if (ret == PKG_OK) {
		for (i = initial; i < catalogue->db.count; i++) {
			catalogue->db.packages[i].pin_priority = priority;
		}
	}
	/* Imports may relocate the database; discard the old pointer index. */
	free(catalogue->sorted);
	catalogue->sorted = NULL;
	return (ret);
}

static int
catalogue_compare(const void *a, const void *b)
{
	const struct pkg_package *left, *right;
	int comparison;

	left = *(const struct pkg_package *const *)a;
	right = *(const struct pkg_package *const *)b;
	comparison = strcmp(pkg_package_field(left, PKG_NAME),
	    pkg_package_field(right, PKG_NAME));
	if (comparison != 0) {
		return (comparison);
	}
	if (left->pin_priority != right->pin_priority) {
		return (left->pin_priority > right->pin_priority ? -1 : 1);
	}
	comparison = pkg_version_compare(
	    pkg_package_field(right, PKG_VERSION),
	    pkg_package_field(left, PKG_VERSION));
	if (comparison != 0) {
		return (comparison);
	}
	comparison = strcmp(pkg_package_field(left, PKG_ARCHITECTURE),
	    pkg_package_field(right, PKG_ARCHITECTURE));
	return (comparison != 0 ? comparison :
	    strcmp(left->origin, right->origin));
}

int
pm_catalogue_sort(struct pm_catalogue *catalogue)
{
	const struct pkg_package **sorted;
	size_t i;

	if (catalogue == NULL) {
		return (PKG_EINVAL);
	}
	if (catalogue->db.count > SIZE_MAX / sizeof(*sorted)) {
		return (PKG_EOVERFLOW);
	}
	sorted = malloc((catalogue->db.count == 0 ? 1 : catalogue->db.count) *
	    sizeof(*sorted));
	if (sorted == NULL) {
		return (PKG_ENOMEM);
	}
	for (i = 0; i < catalogue->db.count; i++) {
		sorted[i] = &catalogue->db.packages[i];
	}
	qsort(sorted, catalogue->db.count, sizeof(*sorted), catalogue_compare);
	free(catalogue->sorted);
	catalogue->sorted = sorted;
	return (PKG_OK);
}

int
pm_list_path(const char *lists, const char *repository, const char *component,
    const char *architecture, char **path)
{
	const char *pieces[7];
	char *result;
	size_t total, offset, i, length;

	if (path == NULL || lists == NULL || lists[0] != '/' ||
	    !pm_repository_path_valid(repository) ||
	    strchr(repository, '/') != NULL ||
	    !pm_repository_path_valid(component) ||
	    !pm_repository_path_valid(architecture) ||
	    strchr(architecture, '/') != NULL) {
		return (PKG_EINVAL);
	}
	*path = NULL;
	pieces[0] = lists;
	pieces[1] = "/";
	pieces[2] = repository;
	pieces[3] = "/";
	pieces[4] = component;
	pieces[5] = "/binary-";
	pieces[6] = architecture;
	total = sizeof("/Packages");
	for (i = 0; i < 7; i++) {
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
	for (i = 0; i < 7; i++) {
		length = strlen(pieces[i]);
		memcpy(result + offset, pieces[i], length);
		offset += length;
	}
	memcpy(result + offset, "/Packages", sizeof("/Packages"));
	*path = result;
	return (PKG_OK);
}

int
pm_catalogue_load(struct pm_catalogue *catalogue,
    const struct pm_config *config)
{
	const struct pm_repository *repository;
	char *path;
	size_t i, j, k;
	int ret;

	if (catalogue == NULL || config == NULL) {
		return (PKG_EINVAL);
	}
	for (i = 0; i < config->repository_count; i++) {
		repository = &config->repositories[i];
		if (!repository->enabled) {
			continue;
		}
		for (j = 0; j < repository->component_count; j++) {
			for (k = 0; k < repository->architecture_count; k++) {
				ret = pm_list_path(config->lists_path,
				    repository->name,
				    repository->components[j],
				    repository->architectures[k], &path);
				if (ret != PKG_OK) {
					return (ret);
				}
				ret = pm_catalogue_import(catalogue, path, 500);
				free(path);
				if (ret != PKG_OK && ret != PKG_ENOTFOUND) {
					return (ret);
				}
			}
		}
	}
	return (pm_catalogue_sort(catalogue));
}
