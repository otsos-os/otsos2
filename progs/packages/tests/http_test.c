/* !DEFINES!

$define %func test_fail as procedure with args name
$define %func test_check as procedure with args condition, name
$define %func test_url as procedure with args text, host, path, port, tls
$define %func test_resolve as procedure with args base, reference, path
$define %func test_response as procedure with args text, status, body, location
$define %func test_response_error as procedure with args data, size, error, name
$define %func test_urls as procedure with args void
$define %func test_requests as procedure with args void
$define %func test_responses as procedure with args void
$define %func test_allocations as procedure with args void
$define %func main as start with args void

*/

/* !SPACE!

$space %internal test_fail, test_check, test_url, test_resolve
$space %internal test_response, test_response_error
$space %internal test_urls, test_requests, test_responses, test_allocations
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

#include <pm_http.h>

#include "../../../libc/LibPkg/tests/host_fault.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int test_count;

static void
test_fail(const char *name)
{
	fprintf(stderr, "HTTP test failed: %s\n", name);
	exit(1);
}

static void
test_check(int condition, const char *name)
{
	test_count++;
	if (!condition) {
		test_fail(name);
	}
}

static void
test_url(const char *text, const char *host, const char *path, uint16_t port,
    int tls)
{
	struct pm_url url;
	int ret;

	ret = pm_url_parse(text, &url);
	test_check(ret == PKG_OK, text);
	test_check(strcmp(url.host, host) == 0, "URL host");
	test_check(strcmp(url.path, path) == 0, "URL path");
	test_check(url.port == port, "URL port");
	test_check(url.tls == tls, "URL TLS");
	pm_url_free(&url);
}

static void
test_resolve(const struct pm_url *base, const char *reference,
    const char *path)
{
	struct pm_url url;
	int ret;

	ret = pm_url_resolve(base, reference, &url);
	test_check(ret == PKG_OK, reference);
	test_check(strcmp(url.path, path) == 0, "redirect path");
	if (reference[0] != '/' || reference[1] != '/') {
		test_check(strcmp(url.host, base->host) == 0, "redirect host");
	}
	pm_url_free(&url);
}

static void
test_response(const char *text, unsigned int status, const char *body,
    const char *location)
{
	struct pm_http_response response;
	int ret;

	ret = pm_http_response_parse(text, strlen(text), &response);
	test_check(ret == PKG_OK, "response parse");
	test_check(response.status == status, "response status");
	test_check(response.body_size == strlen(body), "response body size");
	test_check(memcmp(response.body, body, response.body_size) == 0,
	    "response body");
	if (location == NULL) {
		test_check(response.location == NULL,
		    "response location absent");
	} else {
		test_check(response.location != NULL &&
		    strcmp(response.location, location) == 0,
		    "response location");
	}
	pm_http_response_free(&response);
}

static void
test_response_error(const void *data, size_t size, int error,
    const char *name)
{
	struct pm_http_response response;
	int ret;

	ret = pm_http_response_parse(data, size, &response);
	test_check(ret == error, name);
}

static void
test_urls(void)
{
	struct pm_url base, url;
	const char *invalid[] = {
		"", "h", "http:", "ftp://example.org/file",
		"http://bad_host/file", "http://-bad.example/file",
		"http://example.org:0/file", "http://example.org:65536/file",
		"http://user@example.org/file", "http://example.org/a b",
		"http://example.org/a\r\nInjected: yes"
	};
	size_t i;
	int ret;

	test_url("http://example.org", "example.org", "/", 80, 0);
	test_url("HTTPS://example.org:8443/a/./b/../c/?x=1#fragment",
	    "example.org", "/a/c/?x=1", 8443, 1);
	test_url("https://example.org/a/.", "example.org", "/a/", 443, 1);
	test_url("https://example.org/a/b/..", "example.org", "/a/", 443,
	    1);
	for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
		ret = pm_url_parse(invalid[i], &url);
		test_check(ret != PKG_OK, invalid[i]);
		pm_url_free(&url);
	}
	ret = pm_url_parse("https://example.org:8443/a/b/file?x=/wrong",
	    &base);
	test_check(ret == PKG_OK, "redirect base");
	test_resolve(&base, "../Packages", "/a/Packages");
	test_resolve(&base, "/x/./y/../z", "/x/z");
	test_resolve(&base, "?new=1", "/a/b/file?new=1");
	test_resolve(&base, "#section", "/a/b/file?x=/wrong");
	test_resolve(&base, "", "/a/b/file?x=/wrong");
	ret = pm_url_resolve(&base, "//mirror.example/dists", &url);
	test_check(ret == PKG_OK, "network redirect");
	test_check(strcmp(url.host, "mirror.example") == 0,
	    "network redirect host");
	test_check(url.tls == 1 && url.port == 443,
	    "network redirect scheme");
	pm_url_free(&url);
	ret = pm_url_resolve(&base, "http://other.example/p", &url);
	test_check(ret == PKG_OK, "absolute redirect");
	test_check(url.tls == 0 && strcmp(url.host, "other.example") == 0,
	    "absolute redirect target");
	pm_url_free(&url);
	ret = pm_url_resolve(&base, "ftp://other.example/p", &url);
	test_check(ret == PKG_EUNSUPPORTED, "unsupported redirect scheme");
	pm_url_free(&base);
}

static void
test_requests(void)
{
	struct pm_url url;
	char *request;
	const char *expected;
	size_t size;
	int ret;

	ret = pm_url_parse("https://example.org:8443/dists/test/InRelease",
	    &url);
	test_check(ret == PKG_OK, "request URL");
	ret = pm_http_request(&url, &request, &size);
	test_check(ret == PKG_OK, "request build");
	expected = "GET /dists/test/InRelease HTTP/1.1\r\n"
	    "Host: example.org:8443\r\nUser-Agent: otsos-apt/0.1\r\n"
	    "Accept: */*\r\nAccept-Encoding: identity\r\n"
	    "Connection: close\r\n\r\n";
	test_check(size == strlen(expected) && strcmp(request, expected) == 0,
	    "request bytes");
	free(request);
	pm_url_free(&url);
	memset(&url, 0, sizeof(url));
	url.host = "example.org";
	url.path = "/bad\r\nInjected: yes";
	url.port = 80;
	ret = pm_http_request(&url, &request, &size);
	test_check(ret == PKG_EFORMAT, "request injection");
	url.path = "/bad%2";
	ret = pm_http_request(&url, &request, &size);
	test_check(ret == PKG_EFORMAT, "request bad percent escape");
}

static void
test_responses(void)
{
	static const unsigned char nul_header[] = {
		'H', 'T', 'T', 'P', '/', '1', '.', '1', ' ', '2', '0', '0', ' ',
		'O', 'K', '\r', '\n', 'X', ':', ' ', 0, '\r', '\n', '\r', '\n'
	};
	const char *invalid[] = {
		"HTTP/1.1 200 OK\n\n",
		"HTTP/1.1 200 OK\r\nContent-Length: 1\r\n"
		    "Transfer-Encoding: chunked\r\n\r\n0\r\n\r\n",
		"HTTP/1.1 200 OK\r\nContent-Length: 1\r\n"
		    "Content-Length: 2\r\n\r\na",
		"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n"
		    "Transfer-Encoding: chunked\r\n\r\n0\r\n\r\n",
		"HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\n\r\n",
		"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n"
		    "1;bad=\"unterminated\r\na\r\n0\r\n\r\n",
		"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n"
		    "1\r\na\r\n0\r\nContent-Length: 1\r\n\r\n",
		"HTTP/1.1 101 Switching Protocols\r\n\r\n",
		"HTTP/1.1 100 Continue\r\nContent-Length: 0\r\n\r\n"
		    "HTTP/1.1 200 OK\r\n\r\n",
		"HTTP/1.1 204 No Content\r\nContent-Length: 0\r\n\r\n",
		"HTTP/1.1 099 Bad\r\n\r\n",
		"HTTP/1.1 600 Bad\r\n\r\n",
		"HTTP/1.1 200 OK\r\nContent-Length: 1\r\n\r\nab"
	};
	size_t i;

	test_response("HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello",
	    200, "hello", NULL);
	test_response("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n"
	    "\r\n4; name=token\r\nWiki\r\n5;quoted=\"x\\\"y\"\r\n"
	    "pedia\r\n0\r\nX-Checksum: yes\r\n\r\n", 200, "Wikipedia", NULL);
	test_response("HTTP/1.1 100 Continue\r\nX-Info: yes\r\n\r\n"
	    "HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok",
	    200, "ok", NULL);
	test_response("HTTP/1.1 204 No Content\r\n\r\n", 204, "", NULL);
	test_response("HTTP/1.1 304 Not Modified\r\nContent-Length: 42\r\n"
	    "\r\n", 304, "", NULL);
	test_response("HTTP/1.0 302 Found\r\nLocation: ../stable\r\n"
	    "Content-Length: 0\r\n\r\n", 302, "", "../stable");
	test_response("HTTP/1.1 200 OK\r\n\r\nclose body", 200,
	    "close body", NULL);
	for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
		test_response_error(invalid[i], strlen(invalid[i]),
		    i == 4 || i == 7 ? PKG_EUNSUPPORTED : PKG_EFORMAT,
		    invalid[i]);
	}
	test_response_error(nul_header, sizeof(nul_header), PKG_EFORMAT,
	    "NUL header");
}

static void
test_allocations(void)
{
	struct pm_http_response response;
	struct pm_url url;
	char *request;
	const char *chunked;
	size_t size;
	long i;
	int ret;

	for (i = 0; i <= 3; i++) {
		host_fault_alloc(i);
		ret = pm_url_parse("https://example.org/a", &url);
		test_check(ret == (i < 3 ? PKG_ENOMEM : PKG_OK),
		    "URL allocation failure");
		pm_url_free(&url);
	}
	host_fault_alloc(-1);
	ret = pm_url_parse("https://example.org/a", &url);
	test_check(ret == PKG_OK, "request allocation URL");
	for (i = 0; i <= 1; i++) {
		host_fault_alloc(i);
		ret = pm_http_request(&url, &request, &size);
		test_check(ret == (i == 0 ? PKG_ENOMEM : PKG_OK),
		    "request allocation failure");
		if (ret == PKG_OK) {
			free(request);
		}
	}
	pm_url_free(&url);
	chunked = "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n"
	    "1\r\na\r\n1\r\nb\r\n0\r\n\r\n";
	for (i = 0; i <= 2; i++) {
		host_fault_alloc(i);
		ret = pm_http_response_parse(chunked, strlen(chunked),
		    &response);
		test_check(ret == (i < 2 ? PKG_ENOMEM : PKG_OK),
		    "chunk allocation failure");
		pm_http_response_free(&response);
	}
	host_fault_alloc(-1);
}

int
main(void)
{
	test_urls();
	test_requests();
	test_responses();
	test_allocations();
	printf("HTTP: %u URL, framing and allocation checks passed\n",
	    test_count);
	return (0);
}
