/* !DEFINES!

$define %func pm_fetch as function with args transport, URL, body, size,
	status
$define %func pm_repository_url as function with args repository, relative,
	URL

*/

/* !SPACE!

$space %export pm_fetch, pm_repository_url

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

#ifndef PM_FETCH_H
#define PM_FETCH_H

#include <pm_config.h>
#include <pm_transport.h>

int	pm_fetch(struct pm_transport *transport,
	    const struct pm_url *initial, unsigned char **body,
	    size_t *body_size, unsigned int *status);
int	pm_repository_url(const struct pm_repository *repository,
	    const char *relative, struct pm_url *url);

#endif
