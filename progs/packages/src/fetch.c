/* !DEFINES!

$define %type fetch_seen as redirect cycle detector
$define %func fetch_url_equal as function with args left, right
$define %func fetch_url_copy as function with args source, destination
$define %func fetch_seen_free as procedure with args seen
$define %func fetch_seen_add as function with args seen, URL
$define %func pm_fetch as function with args transport, URL, body, size,
	status
$define %func pm_repository_url as function with args repository, relative,
	URL

*/

/* !SPACE!

$space %internal fetch_url_equal, fetch_url_copy
$space %internal fetch_seen_free, fetch_seen_add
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

#include <pm_fetch.h>
#include <pm_release.h>

#include <stdlib.h>
#include <string.h>

struct fetch_seen {
	struct pm_url *urls;
	size_t count, capacity;
};

static int
fetch_url_equal(const struct pm_url *left, const struct pm_url *right)
{
	return (left->port == right->port && left->tls == right->tls &&
	    strcmp(left->host, right->host) == 0 &&
	    strcmp(left->path, right->path) == 0);
}

static int
fetch_url_copy(const struct pm_url *source, struct pm_url *destination)
{
	struct pkg_slice slice;
	int ret;

	memset(destination, 0, sizeof(*destination));
	slice.data = source->host;
	slice.size = strlen(source->host);
	ret = pkg_slice_copy(slice, &destination->host);
	if (ret == PKG_OK) {
		slice.data = source->path;
		slice.size = strlen(source->path);
		ret = pkg_slice_copy(slice, &destination->path);
	}
	if (ret != PKG_OK) {
		pm_url_free(destination);
		return (ret);
	}
	destination->port = source->port;
	destination->tls = source->tls;
	return (PKG_OK);
}

static void
fetch_seen_free(struct fetch_seen *seen)
{
	size_t i;

	for (i = 0; i < seen->count; i++) {
		pm_url_free(&seen->urls[i]);
	}
	free(seen->urls);
	memset(seen, 0, sizeof(*seen));
}

static int
fetch_seen_add(struct fetch_seen *seen, const struct pm_url *url)
{
	struct pm_url *grown;
	size_t i, capacity;
	int ret;

	for (i = 0; i < seen->count; i++) {
		if (fetch_url_equal(&seen->urls[i], url)) {
			return (PKG_EVERIFY);
		}
	}
	if (seen->count == seen->capacity) {
		capacity = seen->capacity == 0 ? 4 : seen->capacity * 2;
		if (capacity < seen->capacity ||
		    capacity > SIZE_MAX / sizeof(*grown)) {
			return (PKG_EOVERFLOW);
		}
		grown = realloc(seen->urls, capacity * sizeof(*grown));
		if (grown == NULL) {
			return (PKG_ENOMEM);
		}
		seen->urls = grown;
		seen->capacity = capacity;
	}
	ret = fetch_url_copy(url, &seen->urls[seen->count]);
	if (ret == PKG_OK) {
		seen->count++;
	}
	return (ret);
}

int
pm_fetch(struct pm_transport *transport, const struct pm_url *initial,
    unsigned char **body, size_t *body_size, unsigned int *status)
{
	struct pm_http_response response;
	struct fetch_seen seen;
	struct pm_url current, next;
	unsigned char *raw;
	size_t raw_size;
	int ret, redirect;

	if (transport == NULL || initial == NULL || body == NULL ||
	    body_size == NULL || status == NULL) {
		return (PKG_EINVAL);
	}
	*body = NULL;
	*body_size = 0;
	*status = 0;
	memset(&seen, 0, sizeof(seen));
	ret = fetch_url_copy(initial, &current);
	while (ret == PKG_OK) {
		ret = fetch_seen_add(&seen, &current);
		if (ret != PKG_OK) {
			break;
		}
		ret = pm_transport_get(transport, &current, &raw, &raw_size);
		if (ret != PKG_OK) {
			break;
		}
		ret = pm_http_response_parse(raw, raw_size, &response);
		free(raw);
		if (ret != PKG_OK) {
			break;
		}
		redirect = response.status == 301 || response.status == 302 ||
		    response.status == 303 || response.status == 307 ||
		    response.status == 308;
		if (!redirect) {
			*body = response.body;
			*body_size = response.body_size;
			*status = response.status;
			response.body = NULL;
			pm_http_response_free(&response);
			break;
		}
		if (response.location == NULL) {
			pm_http_response_free(&response);
			ret = PKG_EFORMAT;
			break;
		}
		ret = pm_url_resolve(&current, response.location, &next);
		pm_http_response_free(&response);
		if (ret != PKG_OK) {
			break;
		}
		pm_url_free(&current);
		current = next;
	}
	pm_url_free(&current);
	fetch_seen_free(&seen);
	return (ret);
}

int
pm_repository_url(const struct pm_repository *repository,
    const char *relative, struct pm_url *url)
{
	char *path;
	size_t base, relative_size, separator;
	int ret;

	if (repository == NULL || !pm_repository_path_valid(relative)) {
		return (PKG_EFORMAT);
	}
	ret = pm_url_parse(repository->uri, url);
	if (ret != PKG_OK) {
		return (ret);
	}
	if (strchr(url->path, '?') != NULL) {
		pm_url_free(url);
		return (PKG_EFORMAT);
	}
	base = strlen(url->path);
	while (base > 1 && url->path[base - 1] == '/') {
		base--;
	}
	relative_size = strlen(relative);
	separator = url->path[base - 1] == '/' ? 0 : 1;
	if (base > SIZE_MAX - separator || base + separator >
	    SIZE_MAX - relative_size - 1) {
		pm_url_free(url);
		return (PKG_EOVERFLOW);
	}
	path = malloc(base + separator + relative_size + 1);
	if (path == NULL) {
		pm_url_free(url);
		return (PKG_ENOMEM);
	}
	memcpy(path, url->path, base);
	if (separator != 0) {
		path[base++] = '/';
	}
	memcpy(path + base, relative, relative_size + 1);
	free(url->path);
	url->path = path;
	return (PKG_OK);
}
