/* !DEFINES!

$define %type http_headers as parsed response framing and redirect fields
$define %func http_lower as function with args character
$define %func http_case_equal as function with args left, left size, right
$define %func http_copy as function with args data, size, text
$define %func http_host_valid as function with args host, size
$define %func http_target_valid as function with args target
$define %func http_has_scheme as function with args text
$define %func http_port as function with args text, size, port
$define %func http_path_normalize as function with args path, output
$define %func pm_url_parse as function with args text, url
$define %func pm_url_resolve as function with args base, reference, url
$define %func pm_url_free as procedure with args url
$define %func pm_http_request as function with args url, request, size
$define %func http_line as function with args data, size, offset, line, length
$define %func http_token as function with args data, size
$define %func http_decimal as function with args data, size, number
$define %func http_header as function with args headers, name, value
$define %func http_headers as function with args data, size, offset, status,
	headers
$define %func http_field_value as function with args data, size
$define %func http_chunk_size as function with args data, size, number
$define %func http_trailer as function with args data, size
$define %func http_chunked as function with args data, size, body, body size
$define %func http_body_copy as function with args data, size, body
$define %func pm_http_response_parse as function with args data, size, response
$define %func pm_http_response_free as procedure with args response

*/

/* !SPACE!

$space %internal http_lower, http_case_equal, http_copy, http_host_valid
$space %internal http_target_valid, http_has_scheme
$space %internal http_port, http_path_normalize
$space %internal http_line, http_token, http_decimal, http_header
$space %internal http_headers, http_field_value, http_chunk_size, http_trailer
$space %internal http_chunked, http_body_copy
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

#include <pm_http.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct http_headers {
	char *location;
	size_t content_length;
	int has_content_length;
	int has_transfer_encoding;
	int chunked;
	int content_encoded;
};

static unsigned char
http_lower(unsigned char character)
{
	if (character >= 'A' && character <= 'Z') {
		return ((unsigned char)(character + ('a' - 'A')));
	}
	return (character);
}

static int
http_case_equal(const char *left, size_t left_size, const char *right)
{
	size_t i, right_size;

	right_size = strlen(right);
	if (left_size != right_size) {
		return (0);
	}
	for (i = 0; i < left_size; i++) {
		if (http_lower((unsigned char)left[i]) !=
		    http_lower((unsigned char)right[i])) {
			return (0);
		}
	}
	return (1);
}

static int
http_copy(const void *data, size_t size, char **text)
{
	char *copy;

	if (size == SIZE_MAX) {
		return (PKG_EOVERFLOW);
	}
	copy = malloc(size + 1);
	if (copy == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(copy, data, size);
	copy[size] = 0;
	*text = copy;
	return (PKG_OK);
}

static int
http_host_valid(const char *host, size_t size)
{
	size_t i, label;
	unsigned char character;

	if (size == 0 || size > 253 || host[0] == '.' ||
	    host[size - 1] == '.') {
		return (0);
	}
	label = 0;
	for (i = 0; i < size; i++) {
		character = (unsigned char)host[i];
		if (character == '.') {
			if (label == 0 || label > 63 || host[i - 1] == '-') {
				return (0);
			}
			label = 0;
			continue;
		}
		if (!((character >= 'a' && character <= 'z') ||
		    (character >= 'A' && character <= 'Z') ||
		    (character >= '0' && character <= '9') ||
		    character == '-')) {
			return (0);
		}
		if (label == 0 && character == '-') {
			return (0);
		}
		label++;
	}
	return (label != 0 && label <= 63 && host[size - 1] != '-');
}

static int
http_target_valid(const char *target)
{
	size_t i;
	unsigned char character;

	if (target[0] != '/') {
		return (0);
	}
	for (i = 0; target[i] != 0; i++) {
		character = (unsigned char)target[i];
		if (character <= 0x20 || character == 0x7f ||
		    character == '#') {
			return (0);
		}
		if (character == '%') {
			if (target[i + 1] == 0 || target[i + 2] == 0 ||
			    !((target[i + 1] >= '0' && target[i + 1] <= '9') ||
			    (http_lower((unsigned char)target[i + 1]) >= 'a' &&
			    http_lower((unsigned char)target[i + 1]) <= 'f')) ||
			    !((target[i + 2] >= '0' && target[i + 2] <= '9') ||
			    (http_lower((unsigned char)target[i + 2]) >= 'a' &&
			    http_lower((unsigned char)target[i + 2]) <= 'f'))) {
				return (0);
			}
		}
	}
	return (1);
}

static int
http_has_scheme(const char *text)
{
	size_t i;
	unsigned char character;

	character = (unsigned char)text[0];
	if (!((character >= 'a' && character <= 'z') ||
	    (character >= 'A' && character <= 'Z'))) {
		return (0);
	}
	for (i = 1; text[i] != 0; i++) {
		character = (unsigned char)text[i];
		if (character == ':') {
			return (1);
		}
		if (character == '/' || character == '?' || character == '#') {
			return (0);
		}
		if (!((character >= 'a' && character <= 'z') ||
		    (character >= 'A' && character <= 'Z') ||
		    (character >= '0' && character <= '9') ||
		    character == '+' || character == '-' || character == '.')) {
			return (0);
		}
	}
	return (0);
}

static int
http_port(const char *text, size_t size, uint16_t *port)
{
	unsigned int value, digit;
	size_t i;

	if (size == 0) {
		return (PKG_EFORMAT);
	}
	value = 0;
	for (i = 0; i < size; i++) {
		if (text[i] < '0' || text[i] > '9') {
			return (PKG_EFORMAT);
		}
		digit = (unsigned int)(text[i] - '0');
		if (value > (65535u - digit) / 10) {
			return (PKG_EFORMAT);
		}
		value = value * 10 + digit;
	}
	if (value == 0) {
		return (PKG_EFORMAT);
	}
	*port = (uint16_t)value;
	return (PKG_OK);
}

static int
http_path_normalize(const char *path, char **output)
{
	char *copy;
	size_t *segments;
	size_t size, path_size, used, count, begin, end, segment_size;
	size_t last, last_size, i;
	unsigned char character;
	int trailing;

	size = strlen(path);
	if (size > SIZE_MAX - 2 ||
	    size + 1 > SIZE_MAX / sizeof(*segments)) {
		return (PKG_EOVERFLOW);
	}
	path_size = 0;
	while (path_size < size && path[path_size] != '?' &&
	    path[path_size] != '#') {
		path_size++;
	}
	for (i = 0; i < size && path[i] != '#'; i++) {
		character = (unsigned char)path[i];
		if (character <= 0x20 || character == 0x7f) {
			return (PKG_EFORMAT);
		}
	}
	copy = malloc(size + 2);
	segments = malloc((size + 1) * sizeof(*segments));
	if (copy == NULL || segments == NULL) {
		free(copy);
		free(segments);
		return (PKG_ENOMEM);
	}
	used = 0;
	count = 0;
	last = path_size;
	while (last != 0 && path[last - 1] != '/') {
		last--;
	}
	last_size = path_size - last;
	trailing = (path_size != 0 && path[path_size - 1] == '/') ||
	    (last_size == 1 && path[last] == '.') ||
	    (last_size == 2 && path[last] == '.' && path[last + 1] == '.');
	begin = path[0] == '/' ? 1 : 0;
	copy[used++] = '/';
	while (begin <= path_size) {
		end = begin;
		while (end < path_size && path[end] != '/') {
			end++;
		}
		segment_size = end - begin;
		if (segment_size == 2 && path[begin] == '.' &&
		    path[begin + 1] == '.') {
			if (count != 0) {
				used = segments[--count];
			}
		} else if (segment_size != 0 &&
		    !(segment_size == 1 && path[begin] == '.')) {
			segments[count++] = used;
			if (used > 1) {
				copy[used++] = '/';
			}
			memcpy(copy + used, path + begin, segment_size);
			used += segment_size;
		}
		if (end >= path_size) {
			break;
		}
		begin = end + 1;
	}
	if (trailing && used > 1 && copy[used - 1] != '/') {
		copy[used++] = '/';
	}
	if (path_size < size && path[path_size] == '?') {
		begin = path_size;
		end = path_size;
		while (end < size && path[end] != '#') {
			end++;
		}
		memcpy(copy + used, path + begin, end - begin);
		used += end - begin;
	}
	copy[used] = 0;
	free(segments);
	*output = copy;
	return (PKG_OK);
}

int
pm_url_parse(const char *text, struct pm_url *url)
{
	const char *authority, *end, *host_end, *port_text, *path;
	size_t text_size, host_size, port_size;
	uint16_t port;
	int tls, ret;

	if (text == NULL || url == NULL) {
		return (PKG_EINVAL);
	}
	memset(url, 0, sizeof(*url));
	text_size = strlen(text);
	if (text_size >= 7 && http_case_equal(text, 7, "http://")) {
		authority = text + 7;
		port = 80;
		tls = 0;
	} else if (text_size >= 8 &&
	    http_case_equal(text, 8, "https://")) {
		authority = text + 8;
		port = 443;
		tls = 1;
	} else {
		return (PKG_EUNSUPPORTED);
	}
	end = authority;
	while (*end != 0 && *end != '/' && *end != '?' && *end != '#') {
		end++;
	}
	if (memchr(authority, '@', (size_t)(end - authority)) != NULL ||
	    memchr(authority, '[', (size_t)(end - authority)) != NULL) {
		return (PKG_EUNSUPPORTED);
	}
	host_end = end;
	port_text = NULL;
	while (host_end > authority) {
		host_end--;
		if (*host_end == ':') {
			port_text = host_end + 1;
			break;
		}
	}
	if (port_text == NULL) {
		host_end = end;
	} else {
		port_size = (size_t)(end - port_text);
		ret = http_port(port_text, port_size, &port);
		if (ret != PKG_OK) {
			return (ret);
		}
	}
	host_size = (size_t)(host_end - authority);
	if (!http_host_valid(authority, host_size)) {
		return (PKG_EFORMAT);
	}
	ret = http_copy(authority, host_size, &url->host);
	if (ret != PKG_OK) {
		return (ret);
	}
	path = *end == '/' ? end : *end == '?' ? end : "/";
	ret = http_path_normalize(path, &url->path);
	if (ret != PKG_OK) {
		pm_url_free(url);
		return (ret);
	}
	url->port = port;
	url->tls = tls;
	return (PKG_OK);
}

int
pm_url_resolve(const struct pm_url *base, const char *reference,
    struct pm_url *url)
{
	char port[8];
	char *combined, *cursor;
	const char *query, *scheme;
	size_t need, prefix, reference_size, scheme_size, host_size;
	size_t port_size, base_path_size, authority_size;
	int custom_port, ret;

	if (base == NULL || base->host == NULL || base->path == NULL ||
	    reference == NULL || url == NULL) {
		return (PKG_EINVAL);
	}
	reference_size = strlen(reference);
	if (http_has_scheme(reference)) {
		return (pm_url_parse(reference, url));
	}
	scheme = base->tls ? "https" : "http";
	scheme_size = strlen(scheme);
	host_size = strlen(base->host);
	custom_port = base->port != (base->tls ? 443 : 80);
	port[0] = 0;
	if (custom_port) {
		(void)snprintf(port, sizeof(port), ":%u", base->port);
	}
	port_size = strlen(port);
	if (reference_size >= 2 && reference[0] == '/' &&
	    reference[1] == '/') {
		if (scheme_size > SIZE_MAX - 2 ||
		    reference_size > SIZE_MAX - scheme_size - 2) {
			return (PKG_EOVERFLOW);
		}
		need = scheme_size + reference_size + 2;
		combined = malloc(need);
		if (combined == NULL) {
			return (PKG_ENOMEM);
		}
		memcpy(combined, scheme, scheme_size);
		combined[scheme_size] = ':';
		memcpy(combined + scheme_size + 1, reference,
		    reference_size + 1);
	} else {
		query = strchr(base->path, '?');
		base_path_size = query == NULL ? strlen(base->path) :
		    (size_t)(query - base->path);
		if (reference[0] == '/') {
			prefix = 0;
		} else if (reference[0] == '?') {
			prefix = base_path_size;
		} else if (reference[0] == '#' || reference[0] == 0) {
			prefix = strlen(base->path);
		} else {
			prefix = base_path_size;
			while (prefix != 0 && base->path[prefix - 1] != '/') {
				prefix--;
			}
		}
		if (scheme_size > SIZE_MAX - 3 ||
		    scheme_size + 3 > SIZE_MAX - host_size ||
		    scheme_size + 3 + host_size > SIZE_MAX - port_size) {
			return (PKG_EOVERFLOW);
		}
		authority_size = scheme_size + 3 + host_size + port_size;
		if (authority_size > SIZE_MAX - prefix ||
		    authority_size + prefix > SIZE_MAX - reference_size ||
		    authority_size + prefix + reference_size == SIZE_MAX) {
			return (PKG_EOVERFLOW);
		}
		need = authority_size + prefix + reference_size + 1;
		combined = malloc(need);
		if (combined == NULL) {
			return (PKG_ENOMEM);
		}
		cursor = combined;
		memcpy(cursor, scheme, scheme_size);
		cursor += scheme_size;
		memcpy(cursor, "://", 3);
		cursor += 3;
		memcpy(cursor, base->host, host_size);
		cursor += host_size;
		memcpy(cursor, port, port_size);
		cursor += port_size;
		memcpy(cursor, base->path, prefix);
		cursor += prefix;
		memcpy(cursor, reference, reference_size);
		cursor[reference_size] = 0;
	}
	ret = pm_url_parse(combined, url);
	free(combined);
	return (ret);
}

void
pm_url_free(struct pm_url *url)
{
	if (url == NULL) {
		return;
	}
	free(url->host);
	free(url->path);
	memset(url, 0, sizeof(*url));
}

int
pm_http_request(const struct pm_url *url, char **request, size_t *size)
{
	const char *format;
	char *text;
	int length, custom_port;

	if (url == NULL || url->host == NULL || url->path == NULL ||
	    request == NULL || size == NULL) {
		return (PKG_EINVAL);
	}
	if (!http_host_valid(url->host, strlen(url->host)) || url->port == 0 ||
	    (url->tls != 0 && url->tls != 1) ||
	    !http_target_valid(url->path)) {
		return (PKG_EFORMAT);
	}
	custom_port = url->port != (url->tls ? 443 : 80);
	format = custom_port ?
	    "GET %s HTTP/1.1\r\nHost: %s:%u\r\n"
	    "User-Agent: otsos-apt/0.1\r\nAccept: */*\r\n"
	    "Accept-Encoding: identity\r\nConnection: close\r\n\r\n" :
	    "GET %s HTTP/1.1\r\nHost: %s\r\n"
	    "User-Agent: otsos-apt/0.1\r\nAccept: */*\r\n"
	    "Accept-Encoding: identity\r\nConnection: close\r\n\r\n";
	length = custom_port ? snprintf(NULL, 0, format, url->path,
	    url->host, url->port) : snprintf(NULL, 0, format, url->path,
	    url->host);
	if (length < 0 || (size_t)length == SIZE_MAX) {
		return (PKG_EOVERFLOW);
	}
	text = malloc((size_t)length + 1);
	if (text == NULL) {
		return (PKG_ENOMEM);
	}
	if (custom_port) {
		(void)snprintf(text, (size_t)length + 1, format, url->path,
		    url->host, url->port);
	} else {
		(void)snprintf(text, (size_t)length + 1, format, url->path,
		    url->host);
	}
	*request = text;
	*size = (size_t)length;
	return (PKG_OK);
}

static int
http_line(const unsigned char *data, size_t size, size_t *offset,
    const unsigned char **line, size_t *length)
{
	size_t i;

	if (*offset > size) {
		return (PKG_EFORMAT);
	}
	for (i = *offset; i + 1 < size; i++) {
		if (data[i] == '\r' && data[i + 1] == '\n') {
			*line = data + *offset;
			*length = i - *offset;
			*offset = i + 2;
			return (PKG_OK);
		}
		if (data[i] == '\r' || data[i] == '\n') {
			return (PKG_EFORMAT);
		}
	}
	return (PKG_EFORMAT);
}

static int
http_token(const unsigned char *data, size_t size)
{
	size_t i;
	unsigned char character;

	if (size == 0) {
		return (0);
	}
	for (i = 0; i < size; i++) {
		character = data[i];
		if ((character >= '0' && character <= '9') ||
		    (character >= 'A' && character <= 'Z') ||
		    (character >= 'a' && character <= 'z') ||
		    strchr("!#$%&'*+-.^_`|~", character) != NULL) {
			continue;
		}
		return (0);
	}
	return (1);
}

static int
http_decimal(const unsigned char *data, size_t size, size_t *number)
{
	size_t value, i;
	unsigned int digit;

	if (size == 0) {
		return (PKG_EFORMAT);
	}
	value = 0;
	for (i = 0; i < size; i++) {
		if (data[i] < '0' || data[i] > '9') {
			return (PKG_EFORMAT);
		}
		digit = (unsigned int)(data[i] - '0');
		if (value > (SIZE_MAX - digit) / 10) {
			return (PKG_EOVERFLOW);
		}
		value = value * 10 + digit;
	}
	*number = value;
	return (PKG_OK);
}

static int
http_field_value(const unsigned char *data, size_t size)
{
	size_t i;
	unsigned char character;

	for (i = 0; i < size; i++) {
		character = data[i];
		if (character == '\t' || character >= 0x20) {
			if (character != 0x7f) {
				continue;
			}
		}
		return (0);
	}
	return (1);
}

static int
http_header(struct http_headers *headers, const unsigned char *name,
    size_t name_size, const unsigned char *value, size_t value_size)
{
	char *location;
	size_t length;
	int ret;

	if (!http_field_value(value, value_size)) {
		return (PKG_EFORMAT);
	}
	while (value_size != 0 && (*value == ' ' || *value == '\t')) {
		value++;
		value_size--;
	}
	while (value_size != 0 &&
	    (value[value_size - 1] == ' ' || value[value_size - 1] == '\t')) {
		value_size--;
	}
	if (http_case_equal((const char *)name, name_size,
	    "Content-Length")) {
		ret = http_decimal(value, value_size, &length);
		if (ret != PKG_OK) {
			return (ret);
		}
		if (headers->has_content_length &&
		    headers->content_length != length) {
			return (PKG_EFORMAT);
		}
		headers->content_length = length;
		headers->has_content_length = 1;
	} else if (http_case_equal((const char *)name, name_size,
	    "Transfer-Encoding")) {
		if (headers->has_transfer_encoding) {
			return (PKG_EFORMAT);
		}
		if (!http_case_equal((const char *)value, value_size,
		    "chunked")) {
			return (PKG_EUNSUPPORTED);
		}
		headers->has_transfer_encoding = 1;
		headers->chunked = 1;
	} else if (http_case_equal((const char *)name, name_size,
	    "Content-Encoding")) {
		if (!http_case_equal((const char *)value, value_size,
		    "identity")) {
			headers->content_encoded = 1;
		}
	} else if (http_case_equal((const char *)name, name_size, "Location")) {
		if (headers->location != NULL || value_size == 0) {
			return (PKG_EFORMAT);
		}
		ret = http_copy(value, value_size, &location);
		if (ret != PKG_OK) {
			return (ret);
		}
		headers->location = location;
	}
	return (PKG_OK);
}

static int
http_headers(const unsigned char *data, size_t size, size_t *offset,
    unsigned int *status, struct http_headers *headers)
{
	const unsigned char *line, *colon;
	size_t length, name_size;
	unsigned int code;
	int ret;

	memset(headers, 0, sizeof(*headers));
	ret = http_line(data, size, offset, &line, &length);
	if (ret != PKG_OK || length < 12 ||
	    (memcmp(line, "HTTP/1.0 ", 9) != 0 &&
	    memcmp(line, "HTTP/1.1 ", 9) != 0) ||
	    line[9] < '0' || line[9] > '9' ||
	    line[10] < '0' || line[10] > '9' ||
	    line[11] < '0' || line[11] > '9' ||
	    (length > 12 && line[12] != ' ')) {
		return (PKG_EFORMAT);
	}
	code = (unsigned int)(line[9] - '0') * 100 +
	    (unsigned int)(line[10] - '0') * 10 + line[11] - '0';
	if (code < 100 || code > 599) {
		return (PKG_EFORMAT);
	}
	for (;;) {
		ret = http_line(data, size, offset, &line, &length);
		if (ret != PKG_OK) {
			goto fail;
		}
		if (length == 0) {
			break;
		}
		if (line[0] == ' ' || line[0] == '\t') {
			ret = PKG_EFORMAT;
			goto fail;
		}
		colon = memchr(line, ':', length);
		if (colon == NULL) {
			ret = PKG_EFORMAT;
			goto fail;
		}
		name_size = (size_t)(colon - line);
		if (!http_token(line, name_size)) {
			ret = PKG_EFORMAT;
			goto fail;
		}
		ret = http_header(headers, line, name_size, colon + 1,
		    length - name_size - 1);
		if (ret != PKG_OK) {
			goto fail;
		}
	}
	if (headers->chunked && headers->has_content_length) {
		ret = PKG_EFORMAT;
		goto fail;
	}
	if (headers->content_encoded) {
		ret = PKG_EUNSUPPORTED;
		goto fail;
	}
	*status = code;
	return (PKG_OK);

fail:
	free(headers->location);
	memset(headers, 0, sizeof(*headers));
	return (ret);
}

static int
http_chunk_size(const unsigned char *data, size_t size, size_t *number)
{
	size_t value, i, begin;
	unsigned int digit;
	unsigned char character;

	value = 0;
	for (i = 0; i < size; i++) {
		if (data[i] >= '0' && data[i] <= '9') {
			digit = (unsigned int)(data[i] - '0');
		} else if (http_lower(data[i]) >= 'a' &&
		    http_lower(data[i]) <= 'f') {
			digit = (unsigned int)(http_lower(data[i]) - 'a') + 10;
		} else {
			break;
		}
		if (value > (SIZE_MAX - digit) / 16) {
			return (PKG_EOVERFLOW);
		}
		value = value * 16 + digit;
	}
	if (i == 0) {
		return (PKG_EFORMAT);
	}
	while (i < size) {
		while (i < size && (data[i] == ' ' || data[i] == '\t')) {
			i++;
		}
		if (i == size) {
			break;
		}
		if (data[i++] != ';') {
			return (PKG_EFORMAT);
		}
		while (i < size && (data[i] == ' ' || data[i] == '\t')) {
			i++;
		}
		begin = i;
		while (i < size && data[i] != '=' && data[i] != ';' &&
		    data[i] != ' ' && data[i] != '\t') {
			i++;
		}
		if (!http_token(data + begin, i - begin)) {
			return (PKG_EFORMAT);
		}
		while (i < size && (data[i] == ' ' || data[i] == '\t')) {
			i++;
		}
		if (i == size || data[i] == ';') {
			continue;
		}
		if (data[i++] != '=') {
			return (PKG_EFORMAT);
		}
		while (i < size && (data[i] == ' ' || data[i] == '\t')) {
			i++;
		}
		if (i < size && data[i] == '"') {
			i++;
			for (;;) {
				if (i == size) {
					return (PKG_EFORMAT);
				}
				character = data[i++];
				if (character == '"') {
					break;
				}
				if (character == '\\') {
					if (i == size) {
						return (PKG_EFORMAT);
					}
					character = data[i++];
				}
				if (character != '\t' && character < 0x20) {
					return (PKG_EFORMAT);
				}
				if (character == 0x7f) {
					return (PKG_EFORMAT);
				}
			}
		} else {
			begin = i;
			while (i < size && data[i] != ';' && data[i] != ' ' &&
			    data[i] != '\t') {
				i++;
			}
			if (!http_token(data + begin, i - begin)) {
				return (PKG_EFORMAT);
			}
		}
		while (i < size && (data[i] == ' ' || data[i] == '\t')) {
			i++;
		}
		if (i < size && data[i] != ';') {
			return (PKG_EFORMAT);
		}
	}
	*number = value;
	return (PKG_OK);
}

static int
http_trailer(const unsigned char *data, size_t size)
{
	const unsigned char *colon;
	size_t name_size, value_size;

	if (size == 0 || data[0] == ' ' || data[0] == '\t') {
		return (PKG_EFORMAT);
	}
	colon = memchr(data, ':', size);
	if (colon == NULL) {
		return (PKG_EFORMAT);
	}
	name_size = (size_t)(colon - data);
	value_size = size - name_size - 1;
	if (!http_token(data, name_size) ||
	    !http_field_value(colon + 1, value_size) ||
	    http_case_equal((const char *)data, name_size, "Content-Length") ||
	    http_case_equal((const char *)data, name_size,
	    "Transfer-Encoding")) {
		return (PKG_EFORMAT);
	}
	return (PKG_OK);
}

static int
http_chunked(const unsigned char *data, size_t size, unsigned char **body,
    size_t *body_size)
{
	const unsigned char *line;
	unsigned char *output, *grown;
	size_t offset, length, chunk, total, next;
	int ret;

	offset = 0;
	total = 0;
	output = NULL;
	for (;;) {
		ret = http_line(data, size, &offset, &line, &length);
		if (ret != PKG_OK) {
			goto fail;
		}
		ret = http_chunk_size(line, length, &chunk);
		if (ret != PKG_OK) {
			goto fail;
		}
		if (chunk == 0) {
			for (;;) {
				ret = http_line(data, size, &offset, &line,
				    &length);
				if (ret != PKG_OK) {
					goto fail;
				}
				if (length == 0) {
					break;
				}
				ret = http_trailer(line, length);
				if (ret != PKG_OK) {
					goto fail;
				}
			}
			if (offset != size) {
				ret = PKG_EFORMAT;
				goto fail;
			}
			break;
		}
		if (chunk > size - offset || size - offset - chunk < 2 ||
		    data[offset + chunk] != '\r' ||
		    data[offset + chunk + 1] != '\n') {
			ret = PKG_EFORMAT;
			goto fail;
		}
		if (total == SIZE_MAX || chunk > SIZE_MAX - total - 1) {
			ret = PKG_EOVERFLOW;
			goto fail;
		}
		next = total + chunk;
		grown = realloc(output, next + 1);
		if (grown == NULL) {
			ret = PKG_ENOMEM;
			goto fail;
		}
		output = grown;
		memcpy(output + total, data + offset, chunk);
		total = next;
		offset += chunk + 2;
	}
	if (output == NULL) {
		output = malloc(1);
		if (output == NULL) {
			return (PKG_ENOMEM);
		}
	}
	output[total] = 0;
	*body = output;
	*body_size = total;
	return (PKG_OK);

fail:
	free(output);
	return (ret);
}

static int
http_body_copy(const unsigned char *data, size_t size, unsigned char **body)
{
	unsigned char *copy;

	if (size == SIZE_MAX) {
		return (PKG_EOVERFLOW);
	}
	copy = malloc(size + 1);
	if (copy == NULL) {
		return (PKG_ENOMEM);
	}
	memcpy(copy, data, size);
	copy[size] = 0;
	*body = copy;
	return (PKG_OK);
}

int
pm_http_response_parse(const void *data, size_t size,
    struct pm_http_response *response)
{
	struct http_headers headers;
	const unsigned char *bytes, *body;
	size_t offset, body_size;
	unsigned int status;
	int ret;

	if (data == NULL || response == NULL) {
		return (PKG_EINVAL);
	}
	memset(response, 0, sizeof(*response));
	bytes = data;
	offset = 0;
	for (;;) {
		ret = http_headers(bytes, size, &offset, &status, &headers);
		if (ret != PKG_OK) {
			return (ret);
		}
		if (status == 101) {
			free(headers.location);
			return (PKG_EUNSUPPORTED);
		}
		if (status >= 200) {
			break;
		}
		if (headers.has_content_length || headers.chunked) {
			free(headers.location);
			return (PKG_EFORMAT);
		}
		free(headers.location);
	}
	body = bytes + offset;
	body_size = size - offset;
	if (status == 204 || status == 304) {
		if (status == 204 &&
		    (headers.has_content_length || headers.chunked)) {
			ret = PKG_EFORMAT;
			goto fail;
		}
		if (body_size != 0) {
			ret = PKG_EFORMAT;
			goto fail;
		}
		ret = http_body_copy(body, 0, &response->body);
		response->body_size = 0;
	} else if (headers.chunked) {
		ret = http_chunked(body, body_size, &response->body,
		    &response->body_size);
	} else if (headers.has_content_length) {
		if (body_size != headers.content_length) {
			ret = PKG_EFORMAT;
			goto fail;
		}
		ret = http_body_copy(body, body_size, &response->body);
		response->body_size = body_size;
	} else {
		ret = http_body_copy(body, body_size, &response->body);
		response->body_size = body_size;
	}
	if (ret != PKG_OK) {
		goto fail;
	}
	response->status = status;
	response->location = headers.location;
	return (PKG_OK);

fail:
	free(headers.location);
	pm_http_response_free(response);
	return (ret);
}

void
pm_http_response_free(struct pm_http_response *response)
{
	if (response == NULL) {
		return;
	}
	free(response->body);
	free(response->location);
	memset(response, 0, sizeof(*response));
}
