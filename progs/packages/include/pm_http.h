/* !DEFINES!

$define %type pm_url as owned HTTP repository URL
$define %type pm_http_response as owned parsed HTTP response
$define %func pm_url_parse as function with args text, url
$define %func pm_url_resolve as function with args base, reference, url
$define %func pm_url_free as procedure with args url
$define %func pm_http_request as function with args url, request, size
$define %func pm_http_response_parse as function with args data, size, response
$define %func pm_http_response_free as procedure with args response

*/

/* !SPACE!

$space %export pm_url_parse, pm_url_resolve, pm_url_free
$space %export pm_http_request
$space %export pm_http_response_parse, pm_http_response_free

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

#ifndef PM_HTTP_H
#define PM_HTTP_H

#include <pkg.h>

struct pm_url {
	char *host;
	char *path;
	uint16_t port;
	int tls;
};

struct pm_http_response {
	unsigned char *body;
	char *location;
	size_t body_size;
	unsigned int status;
};

int	pm_url_parse(const char *text, struct pm_url *url);
int	pm_url_resolve(const struct pm_url *base, const char *reference,
	    struct pm_url *url);
void	pm_url_free(struct pm_url *url);
int	pm_http_request(const struct pm_url *url, char **request,
	    size_t *size);
int	pm_http_response_parse(const void *data, size_t size,
	    struct pm_http_response *response);
void	pm_http_response_free(struct pm_http_response *response);

#endif
