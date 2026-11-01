/* !DEFINES!

$define %type dns_resolver as native UDP resolver state
$define %func resolver_deadline as function with args now, timeout
$define %func resolver_now as function with args milliseconds
$define %func resolver_send as function with args resolver, now
$define %func resolver_source as function with args resolver, address
$define %func dns_resolver_start as function with args host, timeout, now,
	resolver, address
$define %func dns_resolver_step as function with args resolver, now, address
$define %func dns_resolver_fd as function with args resolver
$define %func dns_resolver_deadline as function with args resolver
$define %func dns_resolver_free as procedure with args resolver
$define %func dns_resolve as function with args host, timeout, address

*/

/* !SPACE!

$space %internal resolver_deadline, resolver_now, resolver_send
$space %internal resolver_source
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

#include <libdns.h>

#include <errno.h>
#include <native.h>
#include <stdlib.h>
#include <string.h>

#define RESOLVER_PORT		53
#define RESOLVER_PACKET_SIZE	512
#define RESOLVER_TRIES		2

struct dns_resolver {
	uint32_t servers[NATIVE_DNS_MAX_SERVERS];
	char host[254];
	size_t server_count;
	uint64_t deadline;
	uint32_t timeout_ms;
	uint16_t id;
	unsigned int server;
	unsigned int attempt;
	int socket;
};

static uint64_t
resolver_deadline(uint64_t now, uint32_t timeout)
{
	return (now > UINT64_MAX - timeout ? UINT64_MAX : now + timeout);
}

static int
resolver_now(uint64_t *milliseconds)
{
	struct api_timeinfo time;

	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) != 0 || time.uptime_sec > UINT64_MAX / 1000 ||
	    time.uptime_nsec >= 1000000000) {
		return (DNS_EIO);
	}
	*milliseconds = time.uptime_sec * 1000 + time.uptime_nsec / 1000000;
	return (DNS_OK);
}

static int
resolver_send(dns_resolver_t *resolver, uint64_t now)
{
	struct api_net_addr address;
	struct api_net_msg message;
	unsigned char packet[RESOLVER_PACKET_SIZE];
	size_t size;
	int ret;

	ret = dns_query_build(resolver->host, resolver->id, packet,
	    sizeof(packet), &size);
	if (ret != DNS_OK) {
		return (ret);
	}
	memset(&address, 0, sizeof(address));
	address.family = API_NET_ADDR_IP4;
	address.port = RESOLVER_PORT;
	address.ip = resolver->servers[resolver->server];
	memset(&message, 0, sizeof(message));
	message.data = packet;
	message.length = (uint32_t)size;
	message.addr = &address;
	resolver->deadline = resolver_deadline(now, resolver->timeout_ms);
	if (netSend(resolver->socket, &message) < 0) {
		resolver->deadline = now;
	}
	return (DNS_PENDING);
}

static int
resolver_source(const dns_resolver_t *resolver,
    const struct api_net_addr *address)
{
	return (address->family == API_NET_ADDR_IP4 &&
	    address->port == RESOLVER_PORT &&
	    address->ip == resolver->servers[resolver->server]);
}

int
dns_resolver_start(const char *host, uint32_t timeout_ms, uint64_t now_ms,
    dns_resolver_t **resolver, uint32_t *address)
{
	dns_resolver_t *state;
	size_t length;
	int ret;

	if (host == NULL || resolver == NULL || address == NULL ||
	    timeout_ms == 0) {
		return (DNS_EINVAL);
	}
	*resolver = NULL;
	ret = dns_ipv4_parse(host, address);
	if (ret == DNS_OK) {
		return (DNS_OK);
	}
	length = strlen(host);
	if (length >= sizeof(state->host)) {
		return (DNS_EFORMAT);
	}
	state = calloc(1, sizeof(*state));
	if (state == NULL) {
		return (DNS_ENOMEM);
	}
	state->socket = -1;
	memcpy(state->host, host, length + 1);
	state->timeout_ms = timeout_ms;
	if (netDnsServers(state->servers, NATIVE_DNS_MAX_SERVERS,
	    &state->server_count) != 0 || state->server_count == 0) {
		dns_resolver_free(state);
		return (DNS_ENOTFOUND);
	}
	state->socket = netOpen(API_NET_PROTO_UDP, API_NET_MODE_DGRAM,
	    API_NET_OPEN_NONBLOCK);
	if (state->socket < 0) {
		dns_resolver_free(state);
		return (DNS_EIO);
	}
	if (sysRandom(&state->id, sizeof(state->id)) != 0) {
		state->id = (uint16_t)now_ms;
	}
	ret = resolver_send(state, now_ms);
	if (ret != DNS_PENDING) {
		dns_resolver_free(state);
		return (ret);
	}
	*resolver = state;
	return (DNS_PENDING);
}

int
dns_resolver_step(dns_resolver_t *resolver, uint64_t now_ms,
    uint32_t *address)
{
	unsigned char packet[RESOLVER_PACKET_SIZE];
	struct api_net_addr source;
	struct api_net_msg message;
	ssize_t got;
	int ret;

	if (resolver == NULL || address == NULL || resolver->socket < 0) {
		return (DNS_EINVAL);
	}
	for (;;) {
		memset(&source, 0, sizeof(source));
		memset(&message, 0, sizeof(message));
		message.data = packet;
		message.length = sizeof(packet);
		message.addr = &source;
		got = netRecv(resolver->socket, &message);
		if (got < 0) {
			if (errno != EAGAIN) {
				return (DNS_EIO);
			}
			break;
		}
		if (got == 0) {
			break;
		}
		if (!resolver_source(resolver, &source)) {
			continue;
		}
		ret = dns_response_parse(packet, (size_t)got, resolver->id,
		    resolver->host, address);
		if (ret == DNS_OK || ret == DNS_ENOTFOUND) {
			return (ret);
		}
	}
	if (now_ms < resolver->deadline) {
		return (DNS_PENDING);
	}
	resolver->attempt++;
	if (resolver->attempt >= RESOLVER_TRIES) {
		resolver->attempt = 0;
		resolver->server++;
		if ((size_t)resolver->server >= resolver->server_count) {
			return (DNS_ENOTFOUND);
		}
	}
	return (resolver_send(resolver, now_ms));
}

int
dns_resolver_fd(const dns_resolver_t *resolver)
{
	return (resolver == NULL ? -1 : resolver->socket);
}

uint64_t
dns_resolver_deadline(const dns_resolver_t *resolver)
{
	return (resolver == NULL ? 0 : resolver->deadline);
}

void
dns_resolver_free(dns_resolver_t *resolver)
{
	if (resolver == NULL) {
		return;
	}
	if (resolver->socket >= 0) {
		dataClose(resolver->socket);
	}
	free(resolver);
}

int
dns_resolve(const char *host, uint32_t timeout_ms, uint32_t *address)
{
	dns_resolver_t *resolver;
	struct kevent change, event;
	uint64_t now, deadline, remaining;
	int kqueue, ret, waited;

	ret = resolver_now(&now);
	if (ret != DNS_OK) {
		return (ret);
	}
	ret = dns_resolver_start(host, timeout_ms, now, &resolver, address);
	if (ret != DNS_PENDING) {
		return (ret);
	}
	kqueue = eventKqueue();
	if (kqueue < 0) {
		dns_resolver_free(resolver);
		return (DNS_EIO);
	}
	memset(&change, 0, sizeof(change));
	change.ident = (uint64_t)dns_resolver_fd(resolver);
	change.filter = EVFILT_READ;
	change.flags = EV_ADD | EV_CLEAR;
	if (eventWait(kqueue, &change, 1, NULL, 0, 0) < 0) {
		ret = DNS_EIO;
		goto done;
	}
	for (;;) {
		ret = resolver_now(&now);
		if (ret != DNS_OK) {
			break;
		}
		ret = dns_resolver_step(resolver, now, address);
		if (ret != DNS_PENDING) {
			break;
		}
		deadline = dns_resolver_deadline(resolver);
		remaining = deadline > now ? deadline - now : 0;
		memset(&event, 0, sizeof(event));
		waited = eventWait(kqueue, NULL, 0, &event, 1,
		    (int64_t)remaining);
		if (waited < 0 || (waited > 0 &&
		    (event.flags & EV_ERROR) != 0)) {
			ret = DNS_EIO;
			break;
		}
	}

done:
	eventClose(kqueue);
	dns_resolver_free(resolver);
	return (ret);
}
