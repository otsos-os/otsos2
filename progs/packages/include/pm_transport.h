/* !DEFINES!

$define %type pm_transport as native HTTP transport and TLS trust state
$define %func pm_transport_init as function with args transport, timeout,
	CA path
$define %func pm_transport_free as procedure with args transport
$define %func pm_transport_get as function with args transport, URL, data,
	size

*/

/* !SPACE!

$space %export pm_transport_init, pm_transport_free, pm_transport_get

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

#ifndef PM_TRANSPORT_H
#define PM_TRANSPORT_H

#include <pm_http.h>

struct pm_transport {
	char *ca_path;
	void *trust;
	uint32_t timeout_seconds;
};

int	pm_transport_init(struct pm_transport *transport, uint32_t timeout,
	    const char *ca_path);
void	pm_transport_free(struct pm_transport *transport);
int	pm_transport_get(struct pm_transport *transport,
	    const struct pm_url *url, unsigned char **data, size_t *size);

#endif
