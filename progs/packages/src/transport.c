/* !DEFINES!

$define %type pm_connection as one native TCP and optional TLS connection
$define %func transport_now as function with args milliseconds, wall seconds
$define %func transport_deadline as function with args timeout, deadline
$define %func transport_wait as function with args kqueue, deadline
$define %func transport_tls_error as function with args error
$define %func transport_dns_error as function with args error
$define %func transport_trust as function with args transport
$define %func transport_read_cb as function with args context, buffer, size
$define %func transport_write_cb as function with args context, buffer, size
$define %func transport_resolve as function with args host, timeout, address
$define %func connection_close as procedure with args connection
$define %func connection_watch as function with args connection
$define %func connection_open as function with args connection, URL, timeout
$define %func connection_tls as function with args connection, transport, URL
$define %func connection_send as function with args connection, data, size
$define %func connection_grow as function with args output, used, capacity,
	need
$define %func connection_receive as function with args connection, data, size
$define %func pm_transport_init as function with args transport, timeout,
	CA path
$define %func pm_transport_free as procedure with args transport
$define %func pm_transport_get as function with args transport, URL, data,
	size

*/

/* !SPACE!

$space %internal transport_now, transport_deadline, transport_wait
$space %internal transport_tls_error, transport_dns_error, transport_trust
$space %internal transport_read_cb, transport_write_cb
$space %internal transport_resolve
$space %internal connection_close, connection_watch, connection_open
$space %internal connection_tls, connection_send, connection_grow
$space %internal connection_receive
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

#include <pm_file.h>
#include <pm_transport.h>

#include <errno.h>
#include <libdns.h>
#include <libtls.h>
#include <native.h>
#include <stdlib.h>
#include <string.h>

#define TRANSPORT_READ_SIZE	16384
#define TRANSPORT_ALPN		"http/1.1"

struct pm_connection {
	tls_conn_t *tls;
	uint64_t deadline;
	uint32_t timeout_seconds;
	int socket;
	int kqueue;
};

static int
transport_now(uint64_t *milliseconds, int64_t *wall_seconds)
{
	struct api_timeinfo time;

	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) != 0 || time.uptime_sec > UINT64_MAX / 1000 ||
	    time.uptime_nsec >= 1000000000) {
		return (PKG_EIO);
	}
	if (milliseconds != NULL) {
		*milliseconds = time.uptime_sec * 1000 +
		    time.uptime_nsec / 1000000;
	}
	if (wall_seconds != NULL) {
		if (time.wall_sec > INT64_MAX) {
			return (PKG_EOVERFLOW);
		}
		*wall_seconds = (int64_t)time.wall_sec;
	}
	return (PKG_OK);
}

static int
transport_deadline(uint32_t timeout, uint64_t *deadline)
{
	uint64_t now, interval;
	int ret;

	ret = transport_now(&now, NULL);
	if (ret != PKG_OK) {
		return (ret);
	}
	interval = (uint64_t)timeout * 1000;
	*deadline = now > UINT64_MAX - interval ? UINT64_MAX : now + interval;
	return (PKG_OK);
}

static int
transport_wait(int kqueue, uint64_t deadline)
{
	struct kevent event;
	uint64_t now, remaining;
	int ret;

	ret = transport_now(&now, NULL);
	if (ret != PKG_OK) {
		return (ret);
	}
	if (now >= deadline) {
		return (PKG_EIO);
	}
	remaining = deadline - now;
	memset(&event, 0, sizeof(event));
	ret = eventWait(kqueue, NULL, 0, &event, 1, (int64_t)remaining);
	if (ret <= 0 || (event.flags & EV_ERROR) != 0) {
		return (PKG_EIO);
	}
	return (PKG_OK);
}

static int
transport_tls_error(int error)
{
	switch (error) {
	case TLS_ERR_NOMEM:
		return (PKG_ENOMEM);
	case TLS_ERR_CERT:
	case TLS_ERR_AUTH:
		return (PKG_EVERIFY);
	case TLS_ERR_UNSUPPORTED:
		return (PKG_EUNSUPPORTED);
	case TLS_ERR_INVAL:
	case TLS_ERR_PROTO:
	case TLS_ERR_CRYPTO:
	case TLS_ERR_RECORD_LIMIT:
		return (PKG_EFORMAT);
	default:
		return (PKG_EIO);
	}
}

static int
transport_dns_error(int error)
{
	switch (error) {
	case DNS_OK:
		return (PKG_OK);
	case DNS_EINVAL:
		return (PKG_EINVAL);
	case DNS_EFORMAT:
		return (PKG_EFORMAT);
	case DNS_EOVERFLOW:
		return (PKG_EOVERFLOW);
	case DNS_ENOTFOUND:
	case DNS_ENOMATCH:
		return (PKG_ENOTFOUND);
	case DNS_ENOMEM:
		return (PKG_ENOMEM);
	case DNS_EIO:
		return (PKG_EIO);
	default:
		return (PKG_EIO);
	}
}

static int
transport_trust(struct pm_transport *transport)
{
	tls_trust_store_t *trust;
	char *pem;
	size_t size;
	int ret;

	if (transport->trust != NULL) {
		return (PKG_OK);
	}
	ret = pm_file_read_all(transport->ca_path, &pem, &size);
	if (ret != PKG_OK) {
		return (ret);
	}
	trust = tls_trust_store_new();
	if (trust == NULL) {
		free(pem);
		return (PKG_ENOMEM);
	}
	ret = tls_trust_store_add_pem(trust, pem, size);
	free(pem);
	if (ret != TLS_OK || tls_trust_store_count(trust) == 0) {
		tls_trust_store_free(trust);
		return (ret == TLS_ERR_NOMEM ? PKG_ENOMEM : PKG_EVERIFY);
	}
	transport->trust = trust;
	return (PKG_OK);
}

static int
transport_read_cb(void *context, void *buffer, size_t size)
{
	struct pm_connection *connection;
	struct api_net_msg message;
	ssize_t got;

	connection = context;
	if (connection == NULL || connection->socket < 0 || size == 0) {
		return (TLS_ERR_INVAL);
	}
	if (size > UINT32_MAX) {
		size = UINT32_MAX;
	}
	memset(&message, 0, sizeof(message));
	message.data = buffer;
	message.length = (uint32_t)size;
	got = netRecv(connection->socket, &message);
	if (got < 0) {
		return (errno == EAGAIN ? TLS_ERR_AGAIN : TLS_ERR_IO);
	}
	return (got == 0 ? TLS_ERR_CLOSED : (int)got);
}

static int
transport_write_cb(void *context, const void *buffer, size_t size)
{
	struct pm_connection *connection;
	struct api_net_msg message;
	ssize_t sent;

	connection = context;
	if (connection == NULL || connection->socket < 0) {
		return (TLS_ERR_INVAL);
	}
	if (size > UINT32_MAX) {
		size = UINT32_MAX;
	}
	memset(&message, 0, sizeof(message));
	message.data = (void *)buffer;
	message.length = (uint32_t)size;
	sent = netSend(connection->socket, &message);
	if (sent < 0) {
		return (errno == EAGAIN ? TLS_ERR_AGAIN : TLS_ERR_IO);
	}
	return (sent == 0 ? TLS_ERR_AGAIN : (int)sent);
}

static int
transport_resolve(const char *host, uint32_t timeout, uint32_t *address)
{
	uint32_t milliseconds;
	int ret;

	milliseconds = timeout > UINT32_MAX / 1000 ? UINT32_MAX :
	    timeout * 1000;
	ret = dns_resolve(host, milliseconds, address);
	return (transport_dns_error(ret));
}

static void
connection_close(struct pm_connection *connection)
{
	if (connection->tls != NULL) {
		(void)tls_close(connection->tls);
		tls_conn_free(connection->tls);
	}
	if (connection->kqueue >= 0) {
		eventClose(connection->kqueue);
	}
	if (connection->socket >= 0) {
		dataClose(connection->socket);
	}
	memset(connection, 0, sizeof(*connection));
	connection->socket = -1;
	connection->kqueue = -1;
}

static int
connection_watch(struct pm_connection *connection)
{
	struct kevent changes[2];

	memset(changes, 0, sizeof(changes));
	changes[0].ident = (uint64_t)connection->socket;
	changes[0].filter = EVFILT_READ;
	changes[0].flags = EV_ADD | EV_CLEAR;
	changes[1].ident = (uint64_t)connection->socket;
	changes[1].filter = EVFILT_WRITE;
	changes[1].flags = EV_ADD | EV_CLEAR;
	return (eventWait(connection->kqueue, changes, 2, NULL, 0, 0) < 0 ?
	    PKG_EIO : PKG_OK);
}

static int
connection_open(struct pm_connection *connection, const struct pm_url *url,
    uint32_t timeout)
{
	struct api_net_addr address;
	struct api_net_state state;
	uint32_t ip;
	int ret;

	memset(connection, 0, sizeof(*connection));
	connection->socket = -1;
	connection->kqueue = -1;
	connection->timeout_seconds = timeout;
	ret = transport_resolve(url->host, timeout, &ip);
	if (ret != PKG_OK) {
		return (ret);
	}
	connection->socket = netOpen(API_NET_PROTO_TCP, API_NET_MODE_STREAM,
	    API_NET_OPEN_NONBLOCK);
	connection->kqueue = eventKqueue();
	if (connection->socket < 0 || connection->kqueue < 0) {
		connection_close(connection);
		return (PKG_EIO);
	}
	ret = connection_watch(connection);
	if (ret != PKG_OK) {
		connection_close(connection);
		return (ret);
	}
	ret = transport_deadline(timeout, &connection->deadline);
	if (ret != PKG_OK) {
		connection_close(connection);
		return (ret);
	}
	memset(&address, 0, sizeof(address));
	address.family = API_NET_ADDR_IP4;
	address.ip = ip;
	address.port = url->port;
	ret = netConnect(connection->socket, &address);
	if (ret == 0) {
		return (PKG_OK);
	}
	if (errno != EAGAIN) {
		connection_close(connection);
		return (PKG_EIO);
	}
	for (;;) {
		ret = transport_wait(connection->kqueue, connection->deadline);
		if (ret != PKG_OK) {
			break;
		}
		memset(&state, 0, sizeof(state));
		if (netCtl(connection->socket, API_NET_CTL_GET_STATE,
		    &state) != 0 || state.error != 0) {
			ret = PKG_EIO;
			break;
		}
		if (state.state == API_NET_STATE_CONNECTED ||
		    state.state == API_NET_STATE_PEER_CLOSED) {
			return (PKG_OK);
		}
		if (state.state != API_NET_STATE_CONNECTING) {
			ret = PKG_EIO;
			break;
		}
	}
	connection_close(connection);
	return (ret);
}

static int
connection_tls(struct pm_connection *connection,
    struct pm_transport *transport, const struct pm_url *url)
{
	static const char *alpn[] = { TRANSPORT_ALPN };
	tls_transport_t io;
	tls_config_t config;
	int64_t wall;
	int ret;

	ret = transport_trust(transport);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = transport_now(NULL, &wall);
	if (ret != PKG_OK) {
		return (ret);
	}
	memset(&config, 0, sizeof(config));
	config.server_name = url->host;
	config.alpn = alpn;
	config.alpn_count = 1;
	config.store = transport->trust;
	config.verify = 1;
	config.now = wall;
	memset(&io, 0, sizeof(io));
	io.read = transport_read_cb;
	io.write = transport_write_cb;
	io.ctx = connection;
	connection->tls = tls_conn_new(&config, &io);
	if (connection->tls == NULL) {
		return (PKG_ENOMEM);
	}
	ret = transport_deadline(connection->timeout_seconds,
	    &connection->deadline);
	if (ret != PKG_OK) {
		return (ret);
	}
	for (;;) {
		ret = tls_handshake(connection->tls);
		if (ret == TLS_OK) {
			return (PKG_OK);
		}
		if (ret != TLS_ERR_AGAIN) {
			return (transport_tls_error(ret));
		}
		ret = transport_wait(connection->kqueue, connection->deadline);
		if (ret != PKG_OK) {
			return (ret);
		}
	}
}

static int
connection_send(struct pm_connection *connection, const void *data,
    size_t size)
{
	struct api_net_msg message;
	const unsigned char *bytes;
	size_t offset, part;
	ssize_t sent;
	int ret;

	bytes = data;
	offset = 0;
	ret = transport_deadline(connection->timeout_seconds,
	    &connection->deadline);
	if (ret != PKG_OK) {
		return (ret);
	}
	while (offset < size) {
		part = size - offset;
		if (part > UINT32_MAX) {
			part = UINT32_MAX;
		}
		if (connection->tls != NULL) {
			sent = tls_write(connection->tls, bytes + offset, part);
			if (sent < 0 && sent != TLS_ERR_AGAIN) {
				return (transport_tls_error((int)sent));
			}
		} else {
			memset(&message, 0, sizeof(message));
			message.data = (void *)(bytes + offset);
			message.length = (uint32_t)part;
			sent = netSend(connection->socket, &message);
			if (sent < 0 && errno != EAGAIN) {
				return (PKG_EIO);
			}
		}
		if (sent > 0) {
			offset += (size_t)sent;
			ret = transport_deadline(connection->timeout_seconds,
			    &connection->deadline);
			if (ret != PKG_OK) {
				return (ret);
			}
			continue;
		}
		ret = transport_wait(connection->kqueue, connection->deadline);
		if (ret != PKG_OK) {
			return (ret);
		}
	}
	return (PKG_OK);
}

static int
connection_grow(unsigned char **output, size_t used, size_t *capacity,
    size_t need)
{
	unsigned char *grown;
	size_t target;

	if (used == SIZE_MAX || need > SIZE_MAX - used - 1) {
		return (PKG_EOVERFLOW);
	}
	target = used + need + 1;
	if (target <= *capacity) {
		return (PKG_OK);
	}
	if (*capacity == 0) {
		*capacity = TRANSPORT_READ_SIZE;
	}
	while (*capacity < target) {
		if (*capacity > SIZE_MAX / 2) {
			*capacity = target;
			break;
		}
		*capacity *= 2;
	}
	grown = realloc(*output, *capacity);
	if (grown == NULL) {
		return (PKG_ENOMEM);
	}
	*output = grown;
	return (PKG_OK);
}

static int
connection_receive(struct pm_connection *connection, unsigned char **data,
    size_t *size)
{
	unsigned char buffer[TRANSPORT_READ_SIZE];
	unsigned char *output;
	struct api_net_msg message;
	size_t used, capacity;
	ssize_t got;
	int ret;

	output = NULL;
	used = 0;
	capacity = 0;
	ret = transport_deadline(connection->timeout_seconds,
	    &connection->deadline);
	if (ret != PKG_OK) {
		return (ret);
	}
	for (;;) {
		if (connection->tls != NULL) {
			got = tls_read(connection->tls, buffer, sizeof(buffer));
			if (got < 0 && got != TLS_ERR_AGAIN) {
				ret = transport_tls_error((int)got);
				goto fail;
			}
		} else {
			memset(&message, 0, sizeof(message));
			message.data = buffer;
			message.length = sizeof(buffer);
			got = netRecv(connection->socket, &message);
			if (got < 0 && errno != EAGAIN) {
				ret = PKG_EIO;
				goto fail;
			}
		}
		if (got > 0) {
			ret = connection_grow(&output, used, &capacity,
			    (size_t)got);
			if (ret != PKG_OK) {
				goto fail;
			}
			memcpy(output + used, buffer, (size_t)got);
			used += (size_t)got;
			ret = transport_deadline(connection->timeout_seconds,
			    &connection->deadline);
			if (ret != PKG_OK) {
				goto fail;
			}
			continue;
		}
		if (got == 0) {
			break;
		}
		ret = transport_wait(connection->kqueue, connection->deadline);
		if (ret != PKG_OK) {
			goto fail;
		}
	}
	if (used == 0) {
		ret = PKG_EFORMAT;
		goto fail;
	}
	output[used] = 0;
	*data = output;
	*size = used;
	return (PKG_OK);

fail:
	free(output);
	return (ret);
}

int
pm_transport_init(struct pm_transport *transport, uint32_t timeout,
	const char *ca_path)
{
	struct pkg_slice path;
	int ret;

	if (transport == NULL || timeout == 0) {
		return (PKG_EINVAL);
	}
	memset(transport, 0, sizeof(*transport));
	if (ca_path == NULL) {
		ca_path = TLS_CA_FILE;
	}
	if (ca_path[0] != '/') {
		return (PKG_EFORMAT);
	}
	path.data = ca_path;
	path.size = strlen(ca_path);
	ret = pkg_slice_copy(path, &transport->ca_path);
	if (ret != PKG_OK) {
		return (ret);
	}
	transport->timeout_seconds = timeout;
	return (PKG_OK);
}

void
pm_transport_free(struct pm_transport *transport)
{
	if (transport == NULL) {
		return;
	}
	if (transport->trust != NULL) {
		tls_trust_store_free(transport->trust);
	}
	free(transport->ca_path);
	memset(transport, 0, sizeof(*transport));
}

int
pm_transport_get(struct pm_transport *transport, const struct pm_url *url,
    unsigned char **data, size_t *size)
{
	struct pm_connection connection;
	char *request;
	size_t request_size;
	int ret;

	if (transport == NULL || transport->ca_path == NULL || url == NULL ||
	    data == NULL || size == NULL) {
		return (PKG_EINVAL);
	}
	*data = NULL;
	*size = 0;
	request = NULL;
	ret = pm_http_request(url, &request, &request_size);
	if (ret != PKG_OK) {
		return (ret);
	}
	ret = connection_open(&connection, url, transport->timeout_seconds);
	if (ret == PKG_OK && url->tls) {
		ret = connection_tls(&connection, transport, url);
	}
	if (ret == PKG_OK) {
		ret = connection_send(&connection, request, request_size);
	}
	if (ret == PKG_OK) {
		ret = connection_receive(&connection, data, size);
	}
	connection_close(&connection);
	free(request);
	return (ret);
}
