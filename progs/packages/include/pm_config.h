/* !DEFINES!

$define %type pm_repository as owned userspace registry repository settings
$define %type pm_trusted_key as named OpenPGP keyring path
$define %type pm_config as coherent package-manager registry snapshot
$define %func pm_config_load as function with args config
$define %func pm_config_free as procedure with args config
$define %func pm_config_key as function with args config, name

*/

/* !SPACE!

$space %export pm_config_load, pm_config_free, pm_config_key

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

#ifndef PM_CONFIG_H
#define PM_CONFIG_H

#include <pkg_db.h>

struct pm_repository {
	char *name;
	char *uri;
	char *suite;
	char **components;
	char **architectures;
	char **signed_by;
	size_t component_count;
	size_t architecture_count;
	size_t key_count;
	int enabled;
};

struct pm_trusted_key {
	char *name;
	char *path;
};

struct pm_config {
	struct pm_repository *repositories;
	struct pm_trusted_key *trusted_keys;
	struct pkg_solve_policy solver;
	char *architecture;
	char *state_path;
	char *lists_path;
	char *archives_path;
	char *root_path;
	size_t repository_count;
	size_t trusted_key_count;
	uint64_t generation;
	uint32_t timeout_seconds;
	int require_signature;
	int check_valid_until;
};

int
pm_config_load(struct pm_config *config);
void
pm_config_free(struct pm_config *config);
const struct pm_trusted_key *
pm_config_key(const struct pm_config *config, const char *name);

#endif
