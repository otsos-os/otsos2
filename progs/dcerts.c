/* !DEFINES!

$define %type dcerts_url as owned HTTPS URL
$define %type dcerts_connection as native TCP and TLS connection
$define %type dcerts_response as owned HTTP response
$define %func dcerts_fetch as function with args URL, verify TLS, body, size
$define %func dcerts_install_tls as function with args void
$define %func dcerts_install_dpgp as function with args void
$define %func main as start with args int, char **

*/

/* !SPACE!

$space %internal dcerts_now, dcerts_deadline, dcerts_wait
$space %internal dcerts_read_file, dcerts_mkdir_p, dcerts_install
$space %internal dcerts_url_parse, dcerts_url_resolve, dcerts_url_free
$space %internal dcerts_connect, dcerts_tls, dcerts_send, dcerts_receive
$space %internal dcerts_response_parse, dcerts_response_free
$space %internal dcerts_fetch, dcerts_fingerprint
$space %internal dcerts_install_tls, dcerts_install_dpgp
$space %export main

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

#include <errno.h>
#include <libcrypto.h>
#include <libdns.h>
#include <libtls.h>
#include <native.h>
#include <openpgp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DCERTS_TIMEOUT		30U
#define DCERTS_READ_SIZE	16384U
#define DCERTS_MAX_FILE		(4U * 1024U * 1024U)
#define DCERTS_REDIRECTS	8U
#define DCERTS_CA_URL		"https://curl.se/ca/cacert.pem"
#define DCERTS_CA_PATH		"/usr/security/certs/roots.pem"
#define DCERTS_KEY_PATH		"/usr/security/keys/debian-archive-trixie.asc"
#define DCERTS_KEY_URL		"https://ftp-master.debian.org/keys/"
#define DCERTS_KEY_ARCHIVE	DCERTS_KEY_URL "archive-key-13.asc"
#define DCERTS_KEY_SECURITY	DCERTS_KEY_URL "archive-key-13-security.asc"

struct dcerts_url {
	char *host;
	char *path;
	uint16_t port;
};

struct dcerts_connection {
	tls_conn_t *tls;
	uint64_t deadline;
	int socket;
	int kqueue;
};

struct dcerts_response {
	unsigned char *body;
	char *location;
	size_t body_size;
	unsigned int status;
};

static const uint8_t dcerts_archive_fingerprint[20] = {
	0x04, 0xb5, 0x4c, 0x3c, 0xdc, 0xa7, 0x97, 0x51,
	0xb1, 0x6b, 0xc6, 0xb5, 0x22, 0x56, 0x29, 0xdf,
	0x75, 0xb1, 0x88, 0xbd
};

static const uint8_t dcerts_security_fingerprint[20] = {
	0x5e, 0x04, 0xa1, 0xe3, 0x22, 0x3a, 0x19, 0xa2,
	0x07, 0x06, 0xe2, 0x0f, 0x99, 0x04, 0x61, 0x3d,
	0x4c, 0xce, 0x68, 0xc6
};

static int
dcerts_now(uint64_t *milliseconds, int64_t *wall)
{
	struct api_timeinfo time;

	memset(&time, 0, sizeof(time));
	if (sysTimeInfo(&time) != 0 || time.uptime_sec > UINT64_MAX / 1000 ||
	    time.uptime_nsec >= 1000000000) {
		return (-1);
	}
	if (milliseconds != NULL) {
		*milliseconds = time.uptime_sec * 1000 +
		    time.uptime_nsec / 1000000;
	}
	if (wall != NULL) {
		if (time.wall_sec > INT64_MAX) {
			return (-1);
		}
		*wall = (int64_t)time.wall_sec;
	}
	return (0);
}

static int
dcerts_deadline(uint64_t *deadline)
{
	uint64_t now, interval;

	if (dcerts_now(&now, NULL) != 0) {
		return (-1);
	}
	interval = (uint64_t)DCERTS_TIMEOUT * 1000;
	*deadline = now > UINT64_MAX - interval ? UINT64_MAX : now + interval;
	return (0);
}

static int
dcerts_wait(int kqueue, uint64_t deadline)
{
	struct kevent event;
	uint64_t now, remaining;
	int ret;

	if (dcerts_now(&now, NULL) != 0 || now >= deadline) {
		return (-1);
	}
	remaining = deadline - now;
	memset(&event, 0, sizeof(event));
	ret = eventWait(kqueue, NULL, 0, &event, 1, (int64_t)remaining);
	return (ret > 0 && (event.flags & EV_ERROR) == 0 ? 0 : -1);
}

static int
dcerts_read_file(const char *path, unsigned char **data, size_t *size)
{
	struct api_fs_stat status;
	unsigned char *buffer;
	size_t length;
	int handle, ret;

	*data = NULL;
	*size = 0;
	memset(&status, 0, sizeof(status));
	if (fsStat(path, &status, 0) != 0 ||
	    status.type != API_FS_TYPE_REG || status.size <= 0 ||
	    (uint64_t)status.size > DCERTS_MAX_FILE) {
		return (-1);
	}
	length = (size_t)status.size;
	buffer = malloc(length + 1);
	if (buffer == NULL) {
		return (-1);
	}
	handle = dataOpen(path, API_OPEN_READ);
	if (handle < 0) {
		free(buffer);
		return (-1);
	}
	ret = dataReadFull(handle, buffer, length);
	(void)dataClose(handle);
	if (ret != 0) {
		free(buffer);
		return (-1);
	}
	buffer[length] = 0;
	*data = buffer;
	*size = length;
	return (0);
}

static int
dcerts_is_dir(const char *path)
{
	struct api_fs_stat status;

	memset(&status, 0, sizeof(status));
	return (fsStat(path, &status, 0) == 0 &&
	    status.type == API_FS_TYPE_DIR);
}

static int
dcerts_mkdir_p(const char *path)
{
	char partial[4096];
	char saved;
	size_t i, size;

	if (path == NULL || path[0] != '/') {
		return (-1);
	}
	size = strlen(path);
	if (size < 2 || size >= sizeof(partial)) {
		return (-1);
	}
	memcpy(partial, path, size + 1);
	for (i = 1; i <= size; i++) {
		if (partial[i] != '/' && partial[i] != 0) {
			continue;
		}
		saved = partial[i];
		partial[i] = 0;
		if (!dcerts_is_dir(partial) &&
		    dataDir(API_DATA_DIR_MKDIR, partial, NULL) != 0 &&
		    !dcerts_is_dir(partial)) {
			return (-1);
		}
		partial[i] = saved;
	}
	return (0);
}

static int
dcerts_parent(const char *path)
{
	char parent[4096];
	char *slash;
	size_t size;

	size = strlen(path);
	if (size >= sizeof(parent)) {
		return (-1);
	}
	memcpy(parent, path, size + 1);
	slash = strrchr(parent, '/');
	if (slash == NULL || slash == parent) {
		return (0);
	}
	*slash = 0;
	return (dcerts_mkdir_p(parent));
}

static int
dcerts_write(const char *path, const void *data, size_t size)
{
	int handle, ret;

	handle = dataOpen(path, API_OPEN_WRITE | API_OPEN_CREATE |
	    API_OPEN_TRUNC);
	if (handle < 0) {
		return (-1);
	}
	ret = dataWriteFull(handle, data, size);
	if (dataClose(handle) != 0) {
		ret = -1;
	}
	return (ret == 0 ? 0 : -1);
}

static int
dcerts_install(const char *path, const void *data, size_t size)
{
	struct api_fs_stat status;
	char temporary[4096], backup[4096];
	int had_old;

	if (snprintf(temporary, sizeof(temporary), "%s.new", path) < 0 ||
	    snprintf(backup, sizeof(backup), "%s.old", path) < 0 ||
	    dcerts_parent(path) != 0) {
		return (-1);
	}
	(void)fsUnlink(temporary);
	if (dcerts_write(temporary, data, size) != 0) {
		(void)fsUnlink(temporary);
		return (-1);
	}
	memset(&status, 0, sizeof(status));
	had_old = fsStat(path, &status, 0) == 0;
	if (had_old) {
		(void)fsUnlink(backup);
		if (fsRename(path, backup) != 0) {
			(void)fsUnlink(temporary);
			return (-1);
		}
	}
	if (fsRename(temporary, path) != 0) {
		if (had_old) {
			(void)fsRename(backup, path);
		}
		(void)fsUnlink(temporary);
		return (-1);
	}
	if (had_old) {
		(void)fsUnlink(backup);
	}
	return (0);
}

static char *
dcerts_copy(const char *text, size_t size)
{
	char *copy;

	if (size == SIZE_MAX) {
		return (NULL);
	}
	copy = malloc(size + 1);
	if (copy != NULL) {
		memcpy(copy, text, size);
		copy[size] = 0;
	}
	return (copy);
}

static void
dcerts_url_free(struct dcerts_url *url)
{
	free(url->host);
	free(url->path);
	memset(url, 0, sizeof(*url));
}

static int
dcerts_url_parse(const char *text, struct dcerts_url *url)
{
	const char *host, *end, *path, *port_text;
	unsigned int port, digit;
	size_t host_size;

	memset(url, 0, sizeof(*url));
	if (text == NULL || strncmp(text, "https://", 8) != 0) {
		return (-1);
	}
	host = text + 8;
	end = host;
	while (*end != 0 && *end != '/' && *end != ':') {
		end++;
	}
	host_size = (size_t)(end - host);
	if (host_size == 0 || host_size > 253) {
		return (-1);
	}
	url->host = dcerts_copy(host, host_size);
	if (url->host == NULL) {
		return (-1);
	}
	port = 443;
	if (*end == ':') {
		port = 0;
		port_text = ++end;
		while (*end >= '0' && *end <= '9') {
			digit = (unsigned int)(*end - '0');
			if (port > (65535U - digit) / 10) {
				dcerts_url_free(url);
				return (-1);
			}
			port = port * 10 + digit;
			end++;
		}
		if (end == port_text || port == 0) {
			dcerts_url_free(url);
			return (-1);
		}
	}
	if (*end != 0 && *end != '/') {
		dcerts_url_free(url);
		return (-1);
	}
	path = *end == 0 ? "/" : end;
	url->path = dcerts_copy(path, strlen(path));
	if (url->path == NULL) {
		dcerts_url_free(url);
		return (-1);
	}
	url->port = (uint16_t)port;
	return (0);
}

static int
dcerts_url_resolve(const struct dcerts_url *base, const char *reference,
    struct dcerts_url *url)
{
	char *text;
	const char *slash;
	size_t prefix, reference_size;
	int ret;

	if (strncmp(reference, "https://", 8) == 0) {
		return (dcerts_url_parse(reference, url));
	}
	if (strstr(reference, "://") != NULL) {
		return (-1);
	}
	memset(url, 0, sizeof(*url));
	url->host = dcerts_copy(base->host, strlen(base->host));
	if (url->host == NULL) {
		return (-1);
	}
	url->port = base->port;
	if (reference[0] == '/') {
		url->path = dcerts_copy(reference, strlen(reference));
	} else {
		slash = strrchr(base->path, '/');
		prefix = slash == NULL ? 1 : (size_t)(slash - base->path + 1);
		reference_size = strlen(reference);
		if (prefix > SIZE_MAX - reference_size - 1) {
			dcerts_url_free(url);
			return (-1);
		}
		text = malloc(prefix + reference_size + 1);
		if (text == NULL) {
			dcerts_url_free(url);
			return (-1);
		}
		memcpy(text, base->path, prefix);
		memcpy(text + prefix, reference, reference_size + 1);
		url->path = text;
	}
	ret = url->path == NULL ? -1 : 0;
	if (ret != 0) {
		dcerts_url_free(url);
	}
	return (ret);
}

static int
dcerts_tls_read(void *context, void *buffer, size_t size)
{
	struct dcerts_connection *connection;
	struct api_net_msg message;
	ssize_t got;

	connection = context;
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
dcerts_tls_write(void *context, const void *buffer, size_t size)
{
	struct dcerts_connection *connection;
	struct api_net_msg message;
	ssize_t sent;

	connection = context;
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

static void
dcerts_close(struct dcerts_connection *connection)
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
dcerts_connect(struct dcerts_connection *connection,
    const struct dcerts_url *url)
{
	struct api_net_addr address;
	struct api_net_state state;
	struct kevent changes[2];
	uint32_t ip;
	int ret;

	memset(connection, 0, sizeof(*connection));
	connection->socket = -1;
	connection->kqueue = -1;
	if (dns_resolve(url->host, DCERTS_TIMEOUT * 1000, &ip) != DNS_OK) {
		return (-1);
	}
	connection->socket = netOpen(API_NET_PROTO_TCP, API_NET_MODE_STREAM,
	    API_NET_OPEN_NONBLOCK);
	connection->kqueue = eventKqueue();
	if (connection->socket < 0 || connection->kqueue < 0) {
		dcerts_close(connection);
		return (-1);
	}
	memset(changes, 0, sizeof(changes));
	changes[0].ident = (uint64_t)connection->socket;
	changes[0].filter = EVFILT_READ;
	changes[0].flags = EV_ADD | EV_CLEAR;
	changes[1].ident = (uint64_t)connection->socket;
	changes[1].filter = EVFILT_WRITE;
	changes[1].flags = EV_ADD | EV_CLEAR;
	if (eventWait(connection->kqueue, changes, 2, NULL, 0, 0) < 0 ||
	    dcerts_deadline(&connection->deadline) != 0) {
		dcerts_close(connection);
		return (-1);
	}
	memset(&address, 0, sizeof(address));
	address.family = API_NET_ADDR_IP4;
	address.ip = ip;
	address.port = url->port;
	ret = netConnect(connection->socket, &address);
	if (ret == 0) {
		return (0);
	}
	if (errno != EAGAIN) {
		dcerts_close(connection);
		return (-1);
	}
	for (;;) {
		if (dcerts_wait(connection->kqueue, connection->deadline) != 0) {
			break;
		}
		memset(&state, 0, sizeof(state));
		if (netCtl(connection->socket, API_NET_CTL_GET_STATE,
		    &state) != 0 || state.error != 0) {
			break;
		}
		if (state.state == API_NET_STATE_CONNECTED ||
		    state.state == API_NET_STATE_PEER_CLOSED) {
			return (0);
		}
		if (state.state != API_NET_STATE_CONNECTING) {
			break;
		}
	}
	dcerts_close(connection);
	return (-1);
}

static int
dcerts_tls(struct dcerts_connection *connection,
    const struct dcerts_url *url, int verify)
{
	static const char *alpn[] = { "http/1.1" };
	tls_trust_store_t *trust;
	tls_transport_t io;
	tls_config_t config;
	unsigned char *pem;
	size_t pem_size;
	int64_t wall;
	int ret;

	trust = NULL;
	pem = NULL;
	if (verify) {
		if (dcerts_read_file(DCERTS_CA_PATH, &pem, &pem_size) != 0) {
			fprintf(stderr, "dcerts: no TLS roots; run dcerts --tls\n");
			return (-1);
		}
		trust = tls_trust_store_new();
		if (trust == NULL ||
		    tls_trust_store_add_pem(trust, pem, pem_size) != TLS_OK ||
		    tls_trust_store_count(trust) == 0) {
			free(pem);
			tls_trust_store_free(trust);
			return (-1);
		}
		free(pem);
	}
	if (dcerts_now(NULL, &wall) != 0) {
		tls_trust_store_free(trust);
		return (-1);
	}
	memset(&config, 0, sizeof(config));
	config.server_name = url->host;
	config.alpn = alpn;
	config.alpn_count = 1;
	config.store = trust;
	config.verify = verify;
	config.now = wall;
	memset(&io, 0, sizeof(io));
	io.read = dcerts_tls_read;
	io.write = dcerts_tls_write;
	io.ctx = connection;
	connection->tls = tls_conn_new(&config, &io);
	if (connection->tls == NULL ||
	    dcerts_deadline(&connection->deadline) != 0) {
		tls_trust_store_free(trust);
		return (-1);
	}
	for (;;) {
		ret = tls_handshake(connection->tls);
		if (ret == TLS_OK) {
			tls_trust_store_free(trust);
			return (0);
		}
		if (ret != TLS_ERR_AGAIN ||
		    dcerts_wait(connection->kqueue,
		    connection->deadline) != 0) {
			fprintf(stderr, "dcerts: TLS: %s\n", tls_strerror(ret));
			tls_trust_store_free(trust);
			return (-1);
		}
	}
}

static int
dcerts_send(struct dcerts_connection *connection, const void *data,
    size_t size)
{
	const unsigned char *bytes;
	size_t offset;
	ssize_t sent;

	bytes = data;
	offset = 0;
	if (dcerts_deadline(&connection->deadline) != 0) {
		return (-1);
	}
	while (offset < size) {
		sent = tls_write(connection->tls, bytes + offset, size - offset);
		if (sent > 0) {
			offset += (size_t)sent;
			if (dcerts_deadline(&connection->deadline) != 0) {
				return (-1);
			}
			continue;
		}
		if (sent != TLS_ERR_AGAIN ||
		    dcerts_wait(connection->kqueue,
		    connection->deadline) != 0) {
			return (-1);
		}
	}
	return (0);
}

static int
dcerts_receive(struct dcerts_connection *connection, unsigned char **data,
    size_t *size)
{
	unsigned char buffer[DCERTS_READ_SIZE];
	unsigned char *output, *grown;
	size_t used, capacity, target;
	int got;

	output = NULL;
	used = 0;
	capacity = 0;
	if (dcerts_deadline(&connection->deadline) != 0) {
		return (-1);
	}
	for (;;) {
		got = tls_read(connection->tls, buffer, sizeof(buffer));
		if (got > 0) {
			if ((size_t)got > DCERTS_MAX_FILE - used) {
				free(output);
				return (-1);
			}
			target = used + (size_t)got + 1;
			if (target > capacity) {
				capacity = capacity == 0 ? DCERTS_READ_SIZE : capacity;
				while (capacity < target) {
					capacity *= 2;
				}
				grown = realloc(output, capacity);
				if (grown == NULL) {
					free(output);
					return (-1);
				}
				output = grown;
			}
			memcpy(output + used, buffer, (size_t)got);
			used += (size_t)got;
			if (dcerts_deadline(&connection->deadline) != 0) {
				free(output);
				return (-1);
			}
			continue;
		}
		if (got == 0) {
			break;
		}
		if (got != TLS_ERR_AGAIN ||
		    dcerts_wait(connection->kqueue,
		    connection->deadline) != 0) {
			free(output);
			return (-1);
		}
	}
	if (used == 0) {
		free(output);
		return (-1);
	}
	output[used] = 0;
	*data = output;
	*size = used;
	return (0);
}

static int
dcerts_case_equal(const char *left, size_t size, const char *right)
{
	size_t i;
	unsigned char a, b;

	if (strlen(right) != size) {
		return (0);
	}
	for (i = 0; i < size; i++) {
		a = (unsigned char)left[i];
		b = (unsigned char)right[i];
		if (a >= 'A' && a <= 'Z') {
			a = (unsigned char)(a + 'a' - 'A');
		}
		if (b >= 'A' && b <= 'Z') {
			b = (unsigned char)(b + 'a' - 'A');
		}
		if (a != b) {
			return (0);
		}
	}
	return (1);
}

static const unsigned char *
dcerts_crlf(const unsigned char *data, const unsigned char *end)
{
	while (data + 1 < end) {
		if (data[0] == '\r' && data[1] == '\n') {
			return (data);
		}
		data++;
	}
	return (NULL);
}

static int
dcerts_chunked(const unsigned char *data, size_t size,
    unsigned char **body, size_t *body_size)
{
	unsigned char *output;
	const unsigned char *line, *end;
	size_t offset, used, chunk, digit;
	unsigned char character;

	output = malloc(size + 1);
	if (output == NULL) {
		return (-1);
	}
	offset = 0;
	used = 0;
	while (offset < size) {
		line = dcerts_crlf(data + offset, data + size);
		if (line == NULL) {
			free(output);
			return (-1);
		}
		end = line;
		chunk = 0;
		while (data + offset < end && data[offset] != ';') {
			character = data[offset++];
			if (character >= '0' && character <= '9') {
				digit = (size_t)(character - '0');
			} else if (character >= 'a' && character <= 'f') {
				digit = (size_t)(character - 'a' + 10);
			} else if (character >= 'A' && character <= 'F') {
				digit = (size_t)(character - 'A' + 10);
			} else {
				free(output);
				return (-1);
			}
			if (chunk > (SIZE_MAX - digit) / 16) {
				free(output);
				return (-1);
			}
			chunk = chunk * 16 + digit;
		}
		offset = (size_t)(line - data) + 2;
		if (chunk == 0) {
			output[used] = 0;
			*body = output;
			*body_size = used;
			return (0);
		}
		if (chunk > size - offset || used > size - chunk) {
			free(output);
			return (-1);
		}
		memcpy(output + used, data + offset, chunk);
		used += chunk;
		offset += chunk;
		if (offset + 2 > size || data[offset] != '\r' ||
		    data[offset + 1] != '\n') {
			free(output);
			return (-1);
		}
		offset += 2;
	}
	free(output);
	return (-1);
}

static void
dcerts_response_free(struct dcerts_response *response)
{
	free(response->body);
	free(response->location);
	memset(response, 0, sizeof(*response));
}

static int
dcerts_response_parse(const unsigned char *data, size_t size,
    struct dcerts_response *response)
{
	const unsigned char *line, *end, *colon, *value;
	size_t offset, name_size, value_size, content_length, body_size;
	unsigned int status;
	int chunked, has_length;

	memset(response, 0, sizeof(*response));
	end = data + size;
	line = dcerts_crlf(data, end);
	if (line == NULL || (size_t)(line - data) < 12 ||
	    memcmp(data, "HTTP/1.", 7) != 0 || data[8] != ' ' ||
	    data[9] < '0' || data[9] > '9' || data[10] < '0' ||
	    data[10] > '9' || data[11] < '0' || data[11] > '9') {
		return (-1);
	}
	status = (unsigned int)(data[9] - '0') * 100 +
	    (unsigned int)(data[10] - '0') * 10 +
	    (unsigned int)(data[11] - '0');
	offset = (size_t)(line - data) + 2;
	chunked = 0;
	has_length = 0;
	content_length = 0;
	while (offset < size) {
		line = dcerts_crlf(data + offset, end);
		if (line == NULL) {
			return (-1);
		}
		if (line == data + offset) {
			offset += 2;
			break;
		}
		colon = data + offset;
		while (colon < line && *colon != ':') {
			colon++;
		}
		if (colon == line) {
			return (-1);
		}
		name_size = (size_t)(colon - data - offset);
		value = colon + 1;
		while (value < line && (*value == ' ' || *value == '\t')) {
			value++;
		}
		value_size = (size_t)(line - value);
		while (value_size != 0 &&
		    (value[value_size - 1] == ' ' ||
		    value[value_size - 1] == '\t')) {
			value_size--;
		}
		if (dcerts_case_equal((const char *)data + offset, name_size,
		    "Location")) {
			free(response->location);
			response->location = dcerts_copy((const char *)value,
			    value_size);
			if (response->location == NULL) {
				return (-1);
			}
		} else if (dcerts_case_equal((const char *)data + offset,
		    name_size, "Transfer-Encoding") &&
		    dcerts_case_equal((const char *)value, value_size,
		    "chunked")) {
			chunked = 1;
		} else if (dcerts_case_equal((const char *)data + offset,
		    name_size, "Content-Length")) {
			content_length = 0;
			has_length = value_size != 0;
			while (value_size-- != 0) {
				if (*value < '0' || *value > '9' ||
				    content_length > (SIZE_MAX -
				    (size_t)(*value - '0')) / 10) {
					return (-1);
				}
				content_length = content_length * 10 +
				    (size_t)(*value++ - '0');
			}
		}
		offset = (size_t)(line - data) + 2;
	}
	if (offset > size) {
		return (-1);
	}
	body_size = size - offset;
	if (chunked) {
		if (dcerts_chunked(data + offset, body_size, &response->body,
		    &response->body_size) != 0) {
			dcerts_response_free(response);
			return (-1);
		}
	} else {
		if (has_length && content_length != body_size) {
			dcerts_response_free(response);
			return (-1);
		}
		response->body = (unsigned char *)dcerts_copy(
		    (const char *)data + offset, body_size);
		if (response->body == NULL) {
			dcerts_response_free(response);
			return (-1);
		}
		response->body_size = body_size;
	}
	response->status = status;
	return (0);
}

static int
dcerts_request(const struct dcerts_url *url, int verify,
    unsigned char **raw, size_t *raw_size)
{
	struct dcerts_connection connection;
	char *request;
	size_t request_size, need;
	int ret;

	need = strlen(url->host) + strlen(url->path) + 128;
	request = malloc(need);
	if (request == NULL) {
		return (-1);
	}
	ret = snprintf(request, need, "GET %s HTTP/1.1\r\nHost: %s\r\n"
	    "User-Agent: dcerts/1\r\nAccept: */*\r\n"
	    "Accept-Encoding: identity\r\nConnection: close\r\n\r\n",
	    url->path, url->host);
	if (ret < 0 || (size_t)ret >= need) {
		free(request);
		return (-1);
	}
	request_size = (size_t)ret;
	ret = dcerts_connect(&connection, url);
	if (ret == 0) {
		ret = dcerts_tls(&connection, url, verify);
	}
	if (ret == 0) {
		ret = dcerts_send(&connection, request, request_size);
	}
	if (ret == 0) {
		ret = dcerts_receive(&connection, raw, raw_size);
	}
	dcerts_close(&connection);
	free(request);
	return (ret);
}

static int
dcerts_fetch(const char *text, int verify, unsigned char **body,
    size_t *body_size)
{
	struct dcerts_response response;
	struct dcerts_url current, next;
	unsigned char *raw;
	size_t raw_size;
	unsigned int redirects;
	int ret, redirect;

	*body = NULL;
	*body_size = 0;
	if (dcerts_url_parse(text, &current) != 0) {
		return (-1);
	}
	ret = -1;
	for (redirects = 0; redirects <= DCERTS_REDIRECTS; redirects++) {
		fprintf(stdout, "Get: https://%s%s\n", current.host,
		    current.path);
		if (dcerts_request(&current, verify, &raw, &raw_size) != 0) {
			break;
		}
		if (dcerts_response_parse(raw, raw_size, &response) != 0) {
			free(raw);
			break;
		}
		free(raw);
		redirect = response.status == 301 || response.status == 302 ||
		    response.status == 303 || response.status == 307 ||
		    response.status == 308;
		if (!redirect) {
			if (response.status != 200) {
				fprintf(stderr, "dcerts: HTTP status %u\n",
				    response.status);
				dcerts_response_free(&response);
				break;
			}
			*body = response.body;
			*body_size = response.body_size;
			response.body = NULL;
			dcerts_response_free(&response);
			ret = 0;
			break;
		}
		if (response.location == NULL ||
		    dcerts_url_resolve(&current, response.location, &next) != 0) {
			dcerts_response_free(&response);
			break;
		}
		dcerts_response_free(&response);
		dcerts_url_free(&current);
		current = next;
	}
	dcerts_url_free(&current);
	return (ret);
}

static int
dcerts_fingerprint(const void *data, size_t size,
    const uint8_t fingerprint[20])
{
	struct lopgp_keyring keyring;
	size_t i;
	int found;

	memset(&keyring, 0, sizeof(keyring));
	if (lopgp_keyring_parse(data, size, &keyring) != LOPGP_OK) {
		return (-1);
	}
	found = 0;
	for (i = 0; i < keyring.count; i++) {
		if (!keyring.keys[i].subkey &&
		    keyring.keys[i].fingerprint_size == 20 &&
		    lc_memeq(keyring.keys[i].fingerprint, fingerprint, 20)) {
			found = 1;
			break;
		}
	}
	lopgp_keyring_free(&keyring);
	return (found ? 0 : -1);
}

static int
dcerts_install_tls(void)
{
	tls_trust_store_t *trust;
	unsigned char *body;
	size_t size, roots;

	if (dcerts_fetch(DCERTS_CA_URL, 0, &body, &size) != 0) {
		fprintf(stderr, "dcerts: TLS root download failed\n");
		return (1);
	}
	trust = tls_trust_store_new();
	if (trust == NULL ||
	    tls_trust_store_add_pem(trust, body, size) != TLS_OK) {
		fprintf(stderr, "dcerts: invalid TLS certificate bundle\n");
		tls_trust_store_free(trust);
		free(body);
		return (1);
	}
	roots = tls_trust_store_count(trust);
	tls_trust_store_free(trust);
	if (roots == 0 || dcerts_install(DCERTS_CA_PATH, body, size) != 0) {
		fprintf(stderr, "dcerts: cannot install %s\n", DCERTS_CA_PATH);
		free(body);
		return (1);
	}
	free(body);
	fprintf(stdout, "dcerts: installed %zu TLS roots to %s\n", roots,
	    DCERTS_CA_PATH);
	return (0);
}

static int
dcerts_install_dpgp(void)
{
	unsigned char *archive, *security, *combined;
	size_t archive_size, security_size, combined_size;

	if (dcerts_fetch(DCERTS_KEY_ARCHIVE, 1, &archive,
	    &archive_size) != 0) {
		fprintf(stderr, "dcerts: Debian archive key download failed\n");
		return (1);
	}
	if (dcerts_fingerprint(archive, archive_size,
	    dcerts_archive_fingerprint) != 0) {
		fprintf(stderr, "dcerts: Debian archive key fingerprint mismatch\n");
		free(archive);
		return (1);
	}
	if (dcerts_fetch(DCERTS_KEY_SECURITY, 1, &security,
	    &security_size) != 0) {
		fprintf(stderr, "dcerts: Debian security key download failed\n");
		free(archive);
		return (1);
	}
	if (dcerts_fingerprint(security, security_size,
	    dcerts_security_fingerprint) != 0) {
		fprintf(stderr, "dcerts: Debian security key fingerprint mismatch\n");
		free(security);
		free(archive);
		return (1);
	}
	if (archive_size > SIZE_MAX - security_size - 1) {
		free(security);
		free(archive);
		return (1);
	}
	combined_size = archive_size + 1 + security_size;
	combined = malloc(combined_size);
	if (combined == NULL) {
		free(security);
		free(archive);
		return (1);
	}
	memcpy(combined, archive, archive_size);
	combined[archive_size] = '\n';
	memcpy(combined + archive_size + 1, security, security_size);
	free(security);
	free(archive);
	if (dcerts_install(DCERTS_KEY_PATH, combined, combined_size) != 0) {
		fprintf(stderr, "dcerts: cannot install %s\n", DCERTS_KEY_PATH);
		free(combined);
		return (1);
	}
	free(combined);
	fprintf(stdout, "dcerts: installed Debian trixie keys to %s\n",
	    DCERTS_KEY_PATH);
	return (0);
}

int
main(int argc, char **argv)
{
	personality(0);
	if (argc != 2 || argv[1] == NULL) {
		fprintf(stderr, "Usage: dcerts --tls | --dpgp\n");
		return (2);
	}
	if (strcmp(argv[1], "--tls") == 0) {
		return (dcerts_install_tls());
	}
	if (strcmp(argv[1], "--dpgp") == 0) {
		return (dcerts_install_dpgp());
	}
	fprintf(stderr, "Usage: dcerts --tls | --dpgp\n");
	return (2);
}
