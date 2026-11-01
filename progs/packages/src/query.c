/* !DEFINES!

$define %func query_lower as function with args character
$define %func query_contains as function with args text, pattern
$define %func query_pattern as function with args pattern, text
$define %func query_first_version as function with args catalogue, index,
	architecture
$define %func pm_query_architecture as function with args package, architecture
$define %func pm_query_package as function with args package, query,
	architecture
$define %func pm_query_candidate as function with args catalogue, query,
	architecture
$define %func pm_query_search as function with args catalogue, terms, count,
	names only, architecture, callback, argument
$define %func pm_query_list as function with args catalogue, patterns, count,
	architecture, callback, argument

*/

/* !SPACE!

$space %internal query_lower, query_contains, query_pattern
$space %internal query_first_version
$space %export pm_query_architecture, pm_query_package, pm_query_candidate
$space %export pm_query_search, pm_query_list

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

#include <pm_query.h>
#include <string.h>

static unsigned char
query_lower(unsigned char character)
{
	return (character >= 'A' && character <= 'Z' ?
	    character + ('a' - 'A') : character);
}

static int
query_contains(const char *text, const char *pattern)
{
	size_t i, j;

	if (text == NULL || pattern == NULL) {
		return (0);
	}
	for (i = 0;; i++) {
		for (j = 0; pattern[j] != 0; j++) {
			if (text[i + j] == 0 ||
			    query_lower((unsigned char)text[i + j]) !=
			    query_lower((unsigned char)pattern[j])) {
				break;
			}
		}
		if (pattern[j] == 0) {
			return (1);
		}
		if (text[i] == 0) {
			return (0);
		}
	}
}

static int
query_pattern(const char *pattern, const char *text)
{
	const char *star, *retry;

	star = NULL;
	retry = NULL;
	while (*text != 0) {
		if (*pattern == '?' || query_lower((unsigned char)*pattern) ==
		    query_lower((unsigned char)*text)) {
			pattern++;
			text++;
		} else if (*pattern == '*') {
			star = pattern++;
			retry = text;
		} else if (star != NULL) {
			pattern = star + 1;
			text = ++retry;
		} else {
			return (0);
		}
	}
	while (*pattern == '*') {
		pattern++;
	}
	return (*pattern == 0);
}

int
pm_query_architecture(const struct pkg_package *package,
    const char *architecture)
{
	const char *value;

	if (package == NULL || architecture == NULL) {
		return (0);
	}
	value = pkg_package_field(package, PKG_ARCHITECTURE);
	return (strcmp(value, architecture) == 0 || strcmp(value, "all") == 0);
}

int
pm_query_package(const struct pkg_package *package, const char *query,
    const char *architecture)
{
	struct pkg_slice name, arch;
	size_t i, start;

	if (package == NULL || query == NULL || architecture == NULL) {
		return (0);
	}
	i = 0;
	while (query[i] != 0 && query[i] != ':' && query[i] != '=') {
		i++;
	}
	name.data = query;
	name.size = i;
	if (!pkg_slice_equal(name, pkg_package_field(package, PKG_NAME))) {
		return (0);
	}
	if (query[i] == ':') {
		start = ++i;
		while (query[i] != 0 && query[i] != '=') {
			i++;
		}
		arch.data = query + start;
		arch.size = i - start;
		if (!pkg_slice_equal(arch,
		    pkg_package_field(package, PKG_ARCHITECTURE))) {
			return (0);
		}
	} else if (!pm_query_architecture(package, architecture)) {
		return (0);
	}
	return (query[i] != '=' || strcmp(query + i + 1,
	    pkg_package_field(package, PKG_VERSION)) == 0);
}

const struct pkg_package *
pm_query_candidate(const struct pm_catalogue *catalogue, const char *query,
    const char *architecture)
{
	size_t i;

	if (catalogue == NULL || query == NULL || architecture == NULL) {
		return (NULL);
	}
	for (i = 0; i < catalogue->db.count; i++) {
		if (pm_query_package(catalogue->sorted[i], query, architecture)) {
			return (catalogue->sorted[i]);
		}
	}
	return (NULL);
}

static int
query_first_version(const struct pm_catalogue *catalogue, size_t index,
    const char *architecture)
{
	const struct pkg_package *package;
	const char *name;
	size_t i;

	package = catalogue->sorted[index];
	if (!pm_query_architecture(package, architecture)) {
		return (0);
	}
	name = pkg_package_field(package, PKG_NAME);
	i = index;
	while (i != 0) {
		i--;
		if (strcmp(pkg_package_field(catalogue->sorted[i], PKG_NAME),
		    name) != 0) {
			break;
		}
		if (pm_query_architecture(catalogue->sorted[i], architecture)) {
			return (0);
		}
	}
	return (1);
}

int
pm_query_search(const struct pm_catalogue *catalogue, char *const *terms,
    size_t count, int names_only, const char *architecture,
    pm_query_callback callback, void *argument)
{
	const struct pkg_package *package;
	const char *name, *description;
	size_t i, j;
	int match, ret;

	if (catalogue == NULL || terms == NULL || count == 0 ||
	    architecture == NULL || callback == NULL) {
		return (PKG_EINVAL);
	}
	for (i = 0; i < catalogue->db.count; i++) {
		if (!query_first_version(catalogue, i, architecture)) {
			continue;
		}
		package = catalogue->sorted[i];
		name = pkg_package_field(package, PKG_NAME);
		description = pkg_package_field(package, PKG_DESCRIPTION);
		match = 1;
		for (j = 0; j < count; j++) {
			if (!query_contains(name, terms[j]) && (names_only ||
			    !query_contains(description, terms[j]))) {
				match = 0;
				break;
			}
		}
		if (!match) {
			continue;
		}
		ret = callback(package, argument);
		if (ret != PKG_OK) {
			return (ret);
		}
	}
	return (PKG_OK);
}

int
pm_query_list(const struct pm_catalogue *catalogue, char *const *patterns,
    size_t count, const char *architecture, pm_query_callback callback,
    void *argument)
{
	const struct pkg_package *package;
	const char *name;
	size_t i, j;
	int match, ret;

	if (catalogue == NULL || architecture == NULL || callback == NULL ||
	    (count != 0 && patterns == NULL)) {
		return (PKG_EINVAL);
	}
	for (i = 0; i < catalogue->db.count; i++) {
		if (!query_first_version(catalogue, i, architecture)) {
			continue;
		}
		package = catalogue->sorted[i];
		name = pkg_package_field(package, PKG_NAME);
		match = count == 0;
		for (j = 0; !match && j < count; j++) {
			match = query_pattern(patterns[j], name);
		}
		if (!match) {
			continue;
		}
		ret = callback(package, argument);
		if (ret != PKG_OK) {
			return (ret);
		}
	}
	return (PKG_OK);
}
