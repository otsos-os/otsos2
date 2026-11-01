/* !DEFINES!

$define %type pm_catalogue as owned package database and sorted version index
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

#ifndef PM_CATALOGUE_H
#define PM_CATALOGUE_H

#include <pm_config.h>

struct pm_catalogue {
	struct pkg_db db;
	const struct pkg_package **sorted;
};

void
pm_catalogue_init(struct pm_catalogue *catalogue);
void
pm_catalogue_free(struct pm_catalogue *catalogue);
int
pm_catalogue_import(struct pm_catalogue *catalogue, const char *path,
    int32_t priority);
int
pm_catalogue_load(struct pm_catalogue *catalogue,
    const struct pm_config *config);
int
pm_catalogue_sort(struct pm_catalogue *catalogue);
int
pm_list_path(const char *lists, const char *repository, const char *component,
    const char *architecture, char **path);

#endif
