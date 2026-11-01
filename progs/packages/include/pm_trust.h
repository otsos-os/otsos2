/* !DEFINES!

$define %func pm_trust_inrelease as function with args
	config, repository, signed message, release text, signature result
$define %func pm_trust_detached as function with args
	config, repository, release text, detached signature, signature result

*/

/* !SPACE!

$space %export pm_trust_inrelease, pm_trust_detached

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

#ifndef PM_TRUST_H
#define PM_TRUST_H

#include <openpgp.h>
#include <pm_config.h>

int	pm_trust_inrelease(const struct pm_config *config,
	    const struct pm_repository *repository, const void *message,
	    size_t message_size, char **release, size_t *release_size,
	    struct lopgp_result *result);
int	pm_trust_detached(const struct pm_config *config,
	    const struct pm_repository *repository, const void *release,
	    size_t release_size, const void *signature, size_t signature_size,
	    struct lopgp_result *result);

#endif
