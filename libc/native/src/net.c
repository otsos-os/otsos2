/* !DEFINES!

$define %func netOpen as function with args int, int, uint32_t
$define %func netBind as function with args int, const struct api_net_addr *
$define %func netConnect as function with args int, const struct api_net_addr *
$define %func netListen as function with args int, int
$define %func netAccept as function with args int, struct api_net_addr *,
	uint32_t
$define %func netSend as function with args int, const struct api_net_msg *
$define %func netRecv as function with args int, struct api_net_msg *
$define %func netInterface as function with args uint32_t, api_net_iface *
$define %func netCtl as function with args int, int, void *
$define %func netIpv4Parse as function with args const char *, uint32_t *
$define %func netIpv4Format as procedure with args uint32_t, char *, size_t
$define %func netDnsServers as function with args uint32_t *, size_t, size_t *
$define %func net_ping_now_us as function with args uint64_t *
$define %func netPingClose as procedure with args struct native_ping *
$define %func netPingBegin as function with args struct native_ping *, uint32_t,
	uint32_t, uint32_t
$define %func netPingStep as function with args struct native_ping *
$define %func netPingInit as procedure with args struct native_ping *

*/

/* !SPACE!

$space %export netOpen
$space %export netBind
$space %export netConnect
$space %export netListen
$space %export netAccept
$space %export netSend
$space %export netRecv
$space %export netInterface, netCtl
$space %export netIpv4Parse
$space %export netIpv4Format
$space %export netDnsServers
$space %internal net_ping_now_us
$space %export netPingClose
$space %export netPingBegin
$space %export netPingStep
$space %export netPingInit

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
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

#include <native.h>
#include <stdint.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "private.h"

int
netOpen(int proto, int mode, uint32_t flags)
{
	return (__sysret_int(
	    __syscall3(CALL_NET_OPEN, (long)proto, (long)mode, (long)flags)));
}

int
netBind(int handle, const struct api_net_addr *addr)
{
	return (
	    __sysret_int(__syscall2(CALL_NET_BIND, (long)handle, (long)addr)));
}

int
netConnect(int handle, const struct api_net_addr *addr)
{
	return (__sysret_int(
	    __syscall2(CALL_NET_CONNECT, (long)handle, (long)addr)));
}

int
netListen(int handle, int backlog)
{
	return (__sysret_int(
	    __syscall2(CALL_NET_LISTEN, (long)handle, (long)backlog)));
}

int
netAccept(int handle, struct api_net_addr *addr, uint32_t flags)
{
	return (__sysret_int(__syscall3(CALL_NET_ACCEPT, (long)handle,
					(long)addr, (long)flags)));
}

ssize_t
netSend(int handle, const struct api_net_msg *msg)
{
	return ((ssize_t)__sysret(
	    __syscall2(CALL_NET_SEND, (long)handle, (long)msg)));
}

ssize_t
netRecv(int handle, struct api_net_msg *msg)
{
	return ((ssize_t)__sysret(
	    __syscall2(CALL_NET_RECV, (long)handle, (long)msg)));
}

int
netInterface(uint32_t index, struct api_net_iface *out)
{
	struct sysctl_io io[2];
	struct api_net_iface *rows;
	struct sysctl_info info;
	size_t i, bytes;
	uint32_t preferred;
	int error;

	if (!out) {
		errno = EFAULT;
		return (-1);
	}
	if (sysctlInfo("net.if.list", &info) < 0) {
		return (-1);
	}
	if (info.stride != sizeof(*rows)) {
		errno = EIO;
		return (-1);
	}
	bytes = info.limit * sizeof(*rows);
	rows = malloc(bytes);
	if (!rows) {
		errno = ENOMEM;
		return (-1);
	}
	io[0] = (struct sysctl_io){"net.if.list", rows, bytes, SYSCTL_TABLE, 0};
	io[1] = SYSCTL_ITEM("net.if.preferred", preferred, SYSCTL_U32);
	error = ENODEV;
	if (sysctlReadv(io, 2) < 0) {
		error = errno;
	} else {
		if (!index) {
			index = preferred;
		}
		for (i = 0; i < io[0].length / sizeof(*rows); i++) {
			if (rows[i].ifindex == index) {
				*out = rows[i];
				error = 0;
				break;
			}
		}
	}
	free(rows);
	if (error) {
		errno = error;
		return (-1);
	}
	return (0);
}

int
netCtl(int handle, int op, void *arg)
{
	return (__sysret_int(
	    __syscall3(CALL_NET_CTL, (long)handle, (long)op, (long)arg)));
}

int
netIpv4Parse(const char *text, uint32_t *address)
{
	uint32_t result, octet;
	int part, digits;

	if (text == NULL || address == NULL) {
		errno = EINVAL;
		return (-1);
	}
	result = 0;
	for (part = 0; part < 4; part++) {
		octet = 0;
		digits = 0;
		while (*text >= '0' && *text <= '9') {
			octet = octet * 10 + (uint32_t)(*text++ - '0');
			if (++digits > 3 || octet > 255) {
				errno = EINVAL;
				return (-1);
			}
		}
		if (digits == 0 || (part != 3 && *text++ != '.')) {
			errno = EINVAL;
			return (-1);
		}
		result = (result << 8) | octet;
	}
	if (*text != '\0') {
		errno = EINVAL;
		return (-1);
	}
	*address = result;
	return (0);
}

void
netIpv4Format(uint32_t address, char *text, size_t capacity)
{
	if (text != NULL && capacity != 0) {
		snprintf(text, capacity, "%u.%u.%u.%u", address >> 24,
			 (address >> 16) & 255, (address >> 8) & 255,
			 address & 255);
	}
}

int
netDnsServers(uint32_t *addresses, size_t capacity, size_t *count)
{
	char **servers;
	size_t n, i, used;
	uint32_t address;
	int reg, automatic, result;

	if (addresses == NULL || count == NULL || capacity == 0) {
		errno = EINVAL;
		return (-1);
	}
	*count = 0;
	automatic = 1;
	reg = regOpen("network", "DNS", API_REG_OPEN_READ, 1);
	if (reg >= 0) {
		(void)regGetBool(reg, "Automatic", &automatic);
		if (automatic) {
			(void)regClose(reg);
			reg = -1;
		}
	}
	if (automatic) {
		reg = regOpen("NETWORK", "DNS", API_REG_OPEN_READ, 0);
	}
	if (reg < 0) {
		return (-1);
	}
	result = regGetStrings(reg, "Servers", &servers, &n);
	(void)regClose(reg);
	if (result < 0) {
		return (-1);
	}
	used = 0;
	for (i = 0; i < n; i++) {
		if (netIpv4Parse(servers[i], &address) != 0 || address == 0 ||
		    address == UINT32_MAX || (address >> 28) >= 14) {
			regFreeStrings(servers, n);
			errno = EINVAL;
			return (-1);
		}
		if (used == capacity) {
			regFreeStrings(servers, n);
			errno = ENOSPC;
			return (-1);
		}
		addresses[used++] = address;
	}
	regFreeStrings(servers, n);
	*count = used;
	return (0);
}

static int
net_ping_now_us(uint64_t *now)
{
	struct api_timeinfo time;

	if (sysTimeInfo(&time) != 0) {
		return (-1);
	}
	*now = time.uptime_sec * 1000000 + time.uptime_nsec / 1000;
	return (0);
}

void
netPingClose(struct native_ping *ping)
{
	if (ping != NULL && ping->handle >= 0) {
		(void)dataClose(ping->handle);
		ping->handle = -1;
	}
}

int
netPingBegin(struct native_ping *ping, uint32_t address, uint32_t ifindex,
	     uint32_t timeout_ms)
{
	struct api_net_msg message;
	unsigned char request[24];
	struct api_net_addr peer;
	uint64_t now;
	uint32_t sequence;
	int handle, saved_errno;

	if (ping == NULL || address == 0 || address == UINT32_MAX ||
	    timeout_ms == 0) {
		errno = EINVAL;
		return (-1);
	}
	handle = netOpen(API_NET_PROTO_ICMP, API_NET_MODE_DGRAM,
			 API_NET_OPEN_NONBLOCK);
	if (handle < 0) {
		return (-1);
	}
	memset(&peer, 0, sizeof(peer));
	peer.family = API_NET_ADDR_IP4;
	peer.ip = address;
	peer.ifindex = ifindex;
	if (netConnect(handle, &peer) != 0) {
		saved_errno = errno;
		(void)dataClose(handle);
		errno = saved_errno;
		return (-1);
	}
	if (net_ping_now_us(&now) != 0) {
		saved_errno = errno;
		(void)dataClose(handle);
		errno = saved_errno;
		return (-1);
	}
	sequence = (ping->sequence + 1) & 0xffff;
	memset(request, 0, sizeof(request));
	request[0] = 8;
	request[6] = (unsigned char)(sequence >> 8);
	request[7] = (unsigned char)sequence;
	memcpy(request + 8, &now, sizeof(now));
	memset(&message, 0, sizeof(message));
	message.data = request;
	message.length = sizeof(request);
	if (netSend(handle, &message) != sizeof(request)) {
		saved_errno = errno;
		(void)dataClose(handle);
		errno = saved_errno;
		return (-1);
	}
	netPingClose(ping);
	ping->handle = handle;
	ping->address = address;
	ping->sequence = sequence;
	ping->sent_us = now;
	ping->deadline_us = now + (uint64_t)timeout_ms * 1000;
	ping->elapsed_us = 0;
	return (0);
}

int
netPingStep(struct native_ping *ping)
{
	unsigned char response[128];
	struct api_net_msg message;
	struct api_net_addr peer;
	uint64_t stamp, now;
	ssize_t length;
	int i, saved_errno;

	if (ping == NULL || ping->handle < 0) {
		errno = EINVAL;
		return (-1);
	}
	for (i = 0; i < 16; i++) {
		memset(&message, 0, sizeof(message));
		memset(&peer, 0, sizeof(peer));
		message.data = response;
		message.addr = &peer;
		message.length = sizeof(response);
		length = netRecv(ping->handle, &message);
		if (length < 0) {
			if (errno == EAGAIN) {
				break;
			}
			saved_errno = errno;
			netPingClose(ping);
			errno = saved_errno;
			return (-1);
		}
		if (length < 16 || response[0] != 0 || response[1] != 0 ||
		    peer.ip != ping->address ||
		    ((uint32_t)response[6] << 8 | response[7]) !=
			ping->sequence) {
			continue;
		}
		memcpy(&stamp, response + 8, sizeof(stamp));
		if (stamp != ping->sent_us) {
			continue;
		}
		if (net_ping_now_us(&now) != 0) {
			saved_errno = errno;
			netPingClose(ping);
			errno = saved_errno;
			return (-1);
		}
		ping->elapsed_us =
		    now >= ping->sent_us ? now - ping->sent_us : 0;
		netPingClose(ping);
		return (1);
	}
	if (net_ping_now_us(&now) != 0) {
		saved_errno = errno;
		netPingClose(ping);
		errno = saved_errno;
		return (-1);
	}
	if (now >= ping->deadline_us) {
		netPingClose(ping);
		errno = ETIMEDOUT;
		return (-1);
	}
	return (0);
}

void
netPingInit(struct native_ping *ping)
{
	if (ping != NULL) {
		memset(ping, 0, sizeof(*ping));
		ping->handle = -1;
	}
}
