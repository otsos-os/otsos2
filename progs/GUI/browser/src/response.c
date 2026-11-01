/* !DEFINES!
$define %func browser_http_decode as function with args browser_loader_t *
$define %func response_header as procedure with args loader, name, buffer, size
$define %func response_unchunk as function with args body, size, decoded size
$define %func response_copy_headers as function with args output, input, size
$define %func response_decode as function with args loader, encoding, chunked
*/
/* !SPACE!
$space %export browser_http_decode
$space %internal response_header, response_unchunk, response_copy_headers
$space %internal response_decode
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
#include <libarchive.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void
response_header(browser_loader_t *ld, const char *name, char *out, size_t cap)
{
	size_t len;

	(void)browser_http_header(ld->response, ld->response_len, name, out,
				  cap);
	len = strlen(out);
	while (len != 0 && (out[len - 1] == ' ' || out[len - 1] == '\t'))
		out[--len] = '\0';
}

/* Decode in place: the write cursor always trails the read cursor. */
static int
response_unchunk(char *body, size_t len, size_t *out_len)
{
	size_t pos, used, chunk, line;
	int digit, digits;

	pos = used = 0;
	for (;;) {
		chunk = 0;
		digits = 0;
		while (pos < len) {
			digit = body[pos];
			if (digit >= '0' && digit <= '9')
				digit -= '0';
			else if (digit >= 'a' && digit <= 'f')
				digit -= 'a' - 10;
			else if (digit >= 'A' && digit <= 'F')
				digit -= 'A' - 10;
			else
				break;
			if (chunk > (BROWSER_MAX_RESPONSE - digit) / 16)
				return (-1);
			chunk = chunk * 16 + digit;
			pos++;
			digits++;
		}
		if (!digits || pos >= len ||
		    (body[pos] != ';' && body[pos] != '\r'))
			return (-1);
		/* Skip optional chunk extensions. */
		while (pos < len && body[pos] != '\r' && body[pos] != '\n')
			pos++;
		if (len - pos < 2 || body[pos] != '\r' || body[pos + 1] != '\n')
			return (-1);
		pos += 2;
		if (chunk == 0) {
			/* Trailers must end in an empty CRLF line. */
			for (;;) {
				line = pos;
				while (pos < len && body[pos] != '\r' &&
				       body[pos] != '\n')
					pos++;
				if (len - pos < 2 || body[pos] != '\r' ||
				    body[pos + 1] != '\n')
					return (-1);
				pos += 2;
				if (pos == line + 2) {
					*out_len = used;
					return (0);
				}
			}
		}
		if (chunk > len - pos || len - pos - chunk < 2 ||
		    body[pos + chunk] != '\r' || body[pos + chunk + 1] != '\n')
			return (-1);
		memmove(body + used, body + pos, chunk);
		used += chunk;
		pos += chunk + 2;
	}
}

/* Preserve status/type/charset; remove framing for the encoded wire body. */
static size_t
response_copy_headers(char *out, const char *in, size_t len)
{
	size_t pos, end, used;

	pos = used = 0;
	while (pos < len) {
		end = pos;
		while (end < len && in[end] != '\n')
			end++;
		if (end < len)
			end++;
		if (!((end - pos >= 15 &&
		       strncasecmp(in + pos, "Content-Length:", 15) == 0) ||
		      (end - pos >= 17 &&
		       strncasecmp(in + pos, "Content-Encoding:", 17) == 0) ||
		      (end - pos >= 18 &&
		       strncasecmp(in + pos, "Transfer-Encoding:", 18) == 0))) {
			memmove(out + used, in + pos, end - pos);
			used += end - pos;
		}
		pos = end;
	}
	return (used);
}

static const char *
response_decode(browser_loader_t *ld, const char *encoding, int chunked)
{
	const unsigned char *body;
	char *decoded, *grown;
	size_t off, len, cap, limit, header, out_len, stored_size;
	int gzip, raw, result;

	off = browser_http_body_offset(ld->response, ld->response_len);
	if (off == 0 || off >= BROWSER_MAX_RESPONSE)
		return ("invalid encoded HTTP response");
	len = ld->response_len - off;
	if (chunked && response_unchunk(ld->response + off, len, &len) != 0)
		return ("incomplete or corrupt chunked HTTP response");
	body = (const unsigned char *)ld->response + off;
	if (encoding[0] == '\0' || strcasecmp(encoding, "identity") == 0) {
		header = response_copy_headers(ld->response, ld->response, off);
		memmove(ld->response + header, body, len);
		ld->response_len = header + len;
		ld->response[ld->response_len] = '\0';
		ld->response_body = header;
		ld->response_expected = len;
		ld->response_sized = 1;
		return (NULL);
	}
	gzip = strcasecmp(encoding, "gzip") == 0 ||
	       strcasecmp(encoding, "x-gzip") == 0;
	if (!gzip && strcasecmp(encoding, "deflate") != 0)
		return ("unsupported HTTP Content-Encoding");
	limit = BROWSER_MAX_RESPONSE - off;
	cap = limit < 16384 ? limit : 16384;
	if (gzip && len >= 18) {
		stored_size = (size_t)body[len - 4] |
			      ((size_t)body[len - 3] << 8) |
			      ((size_t)body[len - 2] << 16) |
			      ((size_t)body[len - 1] << 24);
		if (stored_size > limit)
			return ("decoded HTTP response exceeds size limit");
		if (stored_size > cap)
			cap = stored_size;
	}
	/* HTTP deflate is zlib-wrapped; accept legacy raw DEFLATE as well. */
	raw = len < 2 || (body[0] & 15) != 8 || (body[0] >> 4) > 7 ||
	      (((unsigned)body[0] << 8) | body[1]) % 31 != 0;
	decoded = malloc(off + cap + 1);
	if (decoded == NULL)
		return ("out of memory decoding HTTP response");
	header = response_copy_headers(decoded, ld->response, off);
	for (;;) {
		if (gzip)
			result = la_gzip_inflate(body, len, decoded + header,
						 cap, &out_len);
		else if (raw)
			result = la_inflate(body, len, decoded + header, cap,
					    &out_len);
		else
			result = la_zlib_inflate(body, len, decoded + header,
						 cap, &out_len);
		if (result != LA_INF_TOO_LARGE || cap == limit)
			break;
		cap = cap > limit / 2 ? limit : cap * 2;
		grown = realloc(decoded, off + cap + 1);
		if (grown == NULL) {
			free(decoded);
			return ("out of memory decoding HTTP response");
		}
		decoded = grown;
	}
	if (result != LA_INF_OK) {
		free(decoded);
		return (la_inflate_strerror(result));
	}
	free(ld->response);
	ld->response = decoded;
	ld->response_len = header + out_len;
	ld->response_cap = off + cap + 1;
	ld->response[ld->response_len] = '\0';
	ld->response_body = header;
	ld->response_expected = out_len;
	ld->response_headers = ld->response_sized = 1;
	return (NULL);
}

const char *
browser_http_decode(browser_loader_t *ld)
{
	char encoding[128], transfer[128];
	const char *error;
	uint64_t start, elapsed;
	size_t wire_bytes;
	int chunked;

	response_header(ld, "Content-Encoding:", encoding, sizeof(encoding));
	response_header(ld, "Transfer-Encoding:", transfer, sizeof(transfer));
	chunked = strcasecmp(transfer, "chunked") == 0;
	if (transfer[0] != '\0' && !chunked &&
	    strcasecmp(transfer, "identity") != 0)
		return ("unsupported HTTP Transfer-Encoding");
	if (!chunked &&
	    (encoding[0] == '\0' || strcasecmp(encoding, "identity") == 0))
		return (NULL);
	wire_bytes = ld->response_len;
	if (browser_log_enabled) {
		fprintf(stderr,
			"[HTTP %s] body.decode begin encoding=%s "
			"chunked=%d wire=%lu B\n",
			ld->host, encoding[0] != '\0' ? encoding : "identity",
			chunked, (unsigned long)wire_bytes);
		fflush(stderr);
	}
	start = browser_debug_now();
	error = response_decode(ld, encoding, chunked);
	elapsed = browser_debug_now() - start;
	if (browser_log_enabled) {
		fprintf(stderr,
			"[HTTP %s] body.decode end %llu us decoded=%lu B "
			"result=%s\n",
			ld->host, (unsigned long long)elapsed,
			(unsigned long)ld->response_expected,
			error != NULL ? error : "ok");
		fflush(stderr);
	}
	return (error);
}
