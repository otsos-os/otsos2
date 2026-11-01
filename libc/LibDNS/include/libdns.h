/* !DEFINES!

$define %func dns_ipv4_parse as function with args text, address
$define %func dns_query_build as function with args host, id, output, capacity,
	size
$define %func dns_response_parse as function with args data, size, id, host,
	address
$define %type dns_resolver as opaque native asynchronous resolver state
$define %func dns_resolver_start as function with args host, timeout, now,
	resolver, address
$define %func dns_resolver_step as function with args resolver, now, address
$define %func dns_resolver_fd as function with args resolver
$define %func dns_resolver_deadline as function with args resolver
$define %func dns_resolver_free as procedure with args resolver
$define %func dns_resolve as function with args host, timeout, address

*/

/* !SPACE!

$space %export dns_ipv4_parse, dns_query_build, dns_response_parse
$space %export dns_resolver_start, dns_resolver_step, dns_resolver_fd
$space %export dns_resolver_deadline, dns_resolver_free, dns_resolve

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

#ifndef LIBDNS_H
#define LIBDNS_H

#include <stddef.h>
#include <stdint.h>

#define DNS_OK		0
#define DNS_EINVAL	(-1)
#define DNS_EFORMAT	(-2)
#define DNS_EOVERFLOW	(-3)
#define DNS_ENOTFOUND	(-4)
#define DNS_ENOMATCH	(-5)
#define DNS_EIO		(-6)
#define DNS_ENOMEM	(-7)
#define DNS_PENDING	1

typedef struct dns_resolver dns_resolver_t;

int	dns_ipv4_parse(const char *text, uint32_t *address);
int	dns_query_build(const char *host, uint16_t id, unsigned char *output,
	    size_t capacity, size_t *size);
int	dns_response_parse(const void *data, size_t size, uint16_t id,
	    const char *host, uint32_t *address);
int	dns_resolver_start(const char *host, uint32_t timeout_ms,
	    uint64_t now_ms, dns_resolver_t **resolver, uint32_t *address);
int	dns_resolver_step(dns_resolver_t *resolver, uint64_t now_ms,
	    uint32_t *address);
int	dns_resolver_fd(const dns_resolver_t *resolver);
uint64_t dns_resolver_deadline(const dns_resolver_t *resolver);
void	dns_resolver_free(dns_resolver_t *resolver);
int	dns_resolve(const char *host, uint32_t timeout_ms, uint32_t *address);

#endif
