/* !DEFINES!

$define %type pm_query_callback as package query result consumer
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

#ifndef PM_QUERY_H
#define PM_QUERY_H

#include <pm_catalogue.h>

typedef int (*pm_query_callback)(const struct pkg_package *package,
	void *argument);

int	pm_query_architecture(const struct pkg_package *package,
	    const char *architecture);
int	pm_query_package(const struct pkg_package *package, const char *query,
	    const char *architecture);
const struct pkg_package *
pm_query_candidate(const struct pm_catalogue *catalogue, const char *query,
	    const char *architecture);
int	pm_query_search(const struct pm_catalogue *catalogue,
	    char *const *terms, size_t count, int names_only,
	    const char *architecture, pm_query_callback callback, void *argument);
int	pm_query_list(const struct pm_catalogue *catalogue,
	    char *const *patterns, size_t count, const char *architecture,
	    pm_query_callback callback, void *argument);

#endif
