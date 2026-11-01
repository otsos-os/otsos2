/* !DEFINES!

$define %func browser_now_ms as function with args void
$define %func browser_url_normalize as procedure with args const char *, char *,
	size_t
$define %func browser_url_parse as function with args const char *, char *,
	size_t, int *, char *, size_t, int *
$define %func browser_url_resolve as procedure with args const char *, const
	char *, char *, size_t
$define %func browser_http_request as function with args char *, size_t, const
	char *, int, const char *
$define %func http_header_len as function with args const char *, size_t
$define %func browser_http_status as function with args const char *, size_t
$define %func browser_http_header as function with args const char *, size_t,
	const char *, char *, size_t
$define %func browser_http_location as function with args const char *, size_t,
	char *, size_t
$define %func browser_http_body_offset as function with args const char *,
	size_t

*/

/* !SPACE!

$space %export browser_now_ms
$space %export browser_url_normalize
$space %export browser_url_parse
$space %export browser_url_resolve
$space %export browser_http_request
$space %internal http_header_len
$space %export browser_http_status
$space %export browser_http_header
$space %export browser_http_location
$space %export browser_http_body_offset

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

#include <browser.h>
#include <ctype.h>
#include <errno.h>
#include <native.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HTTP_PORT 80
#define HTTPS_PORT 443

/*
 * Milliseconds since boot.  sysTimeInfo can fail, and a clock that returns a
 * constant would freeze every deadline in the loader - so on failure the last
 * value is advanced by one tick instead.  Timeouts then still expire, just
 * more slowly, rather than never.
 */
uint64_t
browser_now_ms(void)
{
	struct api_timeinfo ti;
	static uint64_t last;

	memset(&ti, 0, sizeof(ti));
	if (sysTimeInfo(&ti) != 0) {
		last++;
		return (last);
	}
	last = ti.uptime_sec * 1000u + ti.uptime_nsec / 1000000u;
	return (last);
}

void
browser_url_normalize(const char *url, char *out, size_t max_out)
{
	const char *p;

	if (out == NULL || max_out == 0) {
		return;
	}
	out[0] = '\0';
	if (url == NULL) {
		return;
	}

	p = url;
	while (*p != '\0' && isspace((unsigned char)*p)) {
		p++;
	}
	if (*p == '\0') {
		return;
	}

	if (strncasecmp(p, "http://", 7) == 0 ||
	    strncasecmp(p, "https://", 8) == 0 ||
	    strncasecmp(p, "file://", 7) == 0 || *p == '/') {
		snprintf(out, max_out, "%s", p);
		return;
	}
	snprintf(out, max_out, "http://%s", p);
}

int
browser_url_parse(const char *url, char *host, size_t max_host, int *port,
		  char *path, size_t max_path, int *is_https)
{
	const char *p, *colon, *slash, *at, *hash;
	size_t hlen;

	if (url == NULL || host == NULL || port == NULL || path == NULL ||
	    max_host == 0 || max_path == 0) {
		return (-1);
	}

	host[0] = '\0';
	snprintf(path, max_path, "/");
	*port = HTTP_PORT;
	if (is_https != NULL) {
		*is_https = 0;
	}

	p = url;
	if (strncasecmp(p, "http://", 7) == 0) {
		p += 7;
	} else if (strncasecmp(p, "https://", 8) == 0) {
		p += 8;
		*port = HTTPS_PORT;
		if (is_https != NULL) {
			*is_https = 1;
		}
	}

	slash = strchr(p, '/');

	/* userinfo@host is legal; drop it, we never authenticate. */
	at = strchr(p, '@');
	if (at != NULL && (slash == NULL || at < slash)) {
		p = at + 1;
		slash = strchr(p, '/');
	}

	colon = strchr(p, ':');
	if (colon != NULL && (slash == NULL || colon < slash)) {
		hlen = (size_t)(colon - p);
		*port = atoi(colon + 1);
		if (*port <= 0 || *port > 65535) {
			return (-1);
		}
	} else if (slash != NULL) {
		hlen = (size_t)(slash - p);
	} else {
		hlen = strlen(p);
	}

	if (hlen == 0 || hlen >= max_host) {
		return (-1);
	}
	memcpy(host, p, hlen);
	host[hlen] = '\0';

	if (slash != NULL) {
		snprintf(path, max_path, "%s", slash);
		/* A fragment is client-side only and must not go on the wire. */
		hash = strchr(path, '#');
		if (hash != NULL) {
			path[hash - path] = '\0';
		}
		if (path[0] == '\0') {
			snprintf(path, max_path, "/");
		}
	}
	return (0);
}

/*
 * Enough of RFC 3986 5.2 to follow real redirects: absolute references pass
 * through, "//host/x" inherits the scheme, "/x" inherits the authority, and
 * anything else is taken relative to the base's directory.
 */
void
browser_url_resolve(const char *base, const char *ref, char *out,
		    size_t max_out)
{
	char path[1024];
	char host[256];
	const char *scheme;
	char *last;
	int port, https;

	if (out == NULL || max_out == 0) {
		return;
	}
	out[0] = '\0';
	if (ref == NULL || ref[0] == '\0') {
		return;
	}

	if (strncasecmp(ref, "http://", 7) == 0 ||
	    strncasecmp(ref, "https://", 8) == 0) {
		snprintf(out, max_out, "%s", ref);
		return;
	}

	if (base == NULL ||
	    browser_url_parse(base, host, sizeof(host), &port, path,
			      sizeof(path), &https) != 0) {
		browser_url_normalize(ref, out, max_out);
		return;
	}
	scheme = https ? "https" : "http";

	if (ref[0] == '/' && ref[1] == '/') {
		snprintf(out, max_out, "%s:%s", scheme, ref);
		return;
	}

	if (ref[0] == '/') {
		if (port == HTTP_PORT || port == HTTPS_PORT) {
			snprintf(out, max_out, "%s://%s%s", scheme, host, ref);
		} else {
			snprintf(out, max_out, "%s://%s:%d%s", scheme, host,
				 port, ref);
		}
		return;
	}

	/* Relative: replace the last path segment. */
	last = strrchr(path, '/');
	if (last != NULL) {
		last[1] = '\0';
	} else {
		snprintf(path, sizeof(path), "/");
	}
	if (port == HTTP_PORT || port == HTTPS_PORT) {
		snprintf(out, max_out, "%s://%s%s%s", scheme, host, path, ref);
	} else {
		snprintf(out, max_out, "%s://%s:%d%s%s", scheme, host, port,
			 path, ref);
	}
}

int
browser_http_request(char *out, size_t max_out, const char *host, int port,
		     const char *path)
{
	int n;

	if (out == NULL || max_out == 0 || host == NULL || path == NULL) {
		return (-1);
	}

	/*
	 * HTTP/1.0 with Connection: close.  The loader reads to EOF, so it
	 * needs the server to close rather than keep-alive; asking for 1.1
	 * would invite chunked encoding, which nothing here decodes.
	 */
	if (port == HTTP_PORT) {
		n = snprintf(out, max_out,
			     "GET %s HTTP/1.0\r\n"
			     "Host: %s\r\n"
			     "User-Agent: otsos2-browser/" BROWSER_VERSION
			     "\r\n"
			     "Accept: text/html,text/plain,*/*\r\n"
			     "Accept-Encoding: identity\r\n"
			     "Connection: close\r\n\r\n",
			     path, host);
	} else {
		n = snprintf(out, max_out,
			     "GET %s HTTP/1.0\r\n"
			     "Host: %s:%d\r\n"
			     "User-Agent: otsos2-browser/" BROWSER_VERSION
			     "\r\n"
			     "Accept: text/html,text/plain,*/*\r\n"
			     "Accept-Encoding: identity\r\n"
			     "Connection: close\r\n\r\n",
			     path, host, port);
	}

	if (n < 0 || (size_t)n >= max_out) {
		return (-1);
	}
	return (n);
}

/*
 * Length of the HTTP header block.  Header scans are clamped to this so a body
 * containing the text "Location:" cannot be mistaken for a redirect.
 */
static size_t
http_header_len(const char *resp, size_t len)
{
	size_t i;

	for (i = 0; i + 1 < len; i++) {
		if (resp[i] == '\n' && resp[i + 1] == '\n') {
			return (i + 1);
		}
		if (i + 3 < len && resp[i] == '\r' && resp[i + 1] == '\n' &&
		    resp[i + 2] == '\r' && resp[i + 3] == '\n') {
			return (i + 2);
		}
	}
	return (len);
}

int
browser_http_status(const char *resp, size_t len)
{
	size_t i;

	if (resp == NULL || len < 12 || strncmp(resp, "HTTP/", 5) != 0) {
		return (-1);
	}
	for (i = 5; i < len && resp[i] != ' '; i++) {
		if (resp[i] == '\r' || resp[i] == '\n') {
			return (-1);
		}
	}
	if (i + 3 >= len) {
		return (-1);
	}
	i++;
	if (!isdigit((unsigned char)resp[i])) {
		return (-1);
	}
	return ((resp[i] - '0') * 100 + (resp[i + 1] - '0') * 10 +
		(resp[i + 2] - '0'));
}

int
browser_http_header(const char *resp, size_t len, const char *name, char *out,
		    size_t max_out)
{
	size_t hdr, i, start, n, name_len;

	if (resp == NULL || name == NULL || out == NULL || max_out == 0) {
		return (-1);
	}
	out[0] = '\0';
	name_len = strlen(name);
	if (name_len == 0) {
		return (-1);
	}
	hdr = http_header_len(resp, len);

	for (i = 0; i + name_len < hdr; i++) {
		/* Header names are case-insensitive; only match line starts. */
		if (i != 0 && resp[i - 1] != '\n') {
			continue;
		}
		if (strncasecmp(resp + i, name, name_len) != 0) {
			continue;
		}
		start = i + name_len;
		while (start < hdr &&
		       (resp[start] == ' ' || resp[start] == '\t')) {
			start++;
		}
		n = 0;
		while (start + n < hdr && resp[start + n] != '\r' &&
		       resp[start + n] != '\n' && n + 1 < max_out) {
			n++;
		}
		if (n == 0) {
			return (-1);
		}
		memcpy(out, resp + start, n);
		out[n] = '\0';
		return (0);
	}
	return (-1);
}

int
browser_http_location(const char *resp, size_t len, char *out, size_t max_out)
{
	return (browser_http_header(resp, len, "Location:", out, max_out));
}

size_t
browser_http_body_offset(const char *resp, size_t len)
{
	size_t i;

	if (resp == NULL) {
		return (0);
	}
	for (i = 0; i + 3 < len; i++) {
		if (resp[i] == '\r' && resp[i + 1] == '\n' &&
		    resp[i + 2] == '\r' && resp[i + 3] == '\n') {
			return (i + 4);
		}
	}
	for (i = 0; i + 1 < len; i++) {
		if (resp[i] == '\n' && resp[i + 1] == '\n') {
			return (i + 2);
		}
	}
	/*
	 * No header terminator: a bare body, or a truncated response.  Treating
	 * the whole buffer as body beats showing raw headers as page text.
	 */
	return (0);
}
