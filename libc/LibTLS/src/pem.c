/* !DEFINES!

$define %func pem_search as function with args hay, hay length, needle, needle length
$define %func pem_b64_value as function with args char
$define %func pem_b64_decode as function with args src, src length, out, out length
$define %func pem_marker as function with args prefix, prefix length, label, label length, out
$define %func tls_pem_next as function with args pem, pem length, label, out, out length, consumed

*/

/* !SPACE!

$space %internal pem_search, pem_b64_value, pem_b64_decode, pem_marker
$space %export tls_pem_next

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
 * SUBSTITUTE GOODS OR SERVICES; LOSS, USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * PEM: a labelled base64 block, as used by CA bundles.
 *
 * Decoding is strict about base64 itself (only the standard alphabet,
 * padding only at the end, the leftover bits of the last group must be
 * zero) and lenient about line structure, which is what implementations
 * are in practice: whitespace is skipped wherever it appears, so wrapped
 * and unwrapped blocks both decode, and the input does not have to be NUL
 * terminated.
 *
 * Iteration is by consumed length rather than by an end pointer, so that
 * a caller walking a bundle keeps both the cursor and the remaining length
 * in sync without the library guessing where the buffer ends.
 */

#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define PEM_BEGIN_PREFIX	"-----BEGIN "
#define PEM_END_PREFIX		"-----END "
#define PEM_SUFFIX		"-----"
#define PEM_BEGIN_LEN		(sizeof(PEM_BEGIN_PREFIX) - 1)
#define PEM_END_LEN		(sizeof(PEM_END_PREFIX) - 1)
#define PEM_SUFFIX_LEN		(sizeof(PEM_SUFFIX) - 1)
#define PEM_MARKER_MAX		(11 + 90 + 5 + 1)

static const char *
pem_search(const char *hay, size_t hay_len, const char *needle,
    size_t needle_len)
{
	size_t	i;

	if (hay == NULL || needle == NULL || needle_len == 0 ||
	    hay_len < needle_len) {
		return (NULL);
	}
	for (i = 0; i + needle_len <= hay_len; i++) {
		if (hay[i] == needle[0] &&
		    memcmp(hay + i, needle, needle_len) == 0) {
			return (hay + i);
		}
	}
	return (NULL);
}

static int
pem_b64_value(char c)
{
	if (c >= 'A' && c <= 'Z') {
		return (c - 'A');
	}
	if (c >= 'a' && c <= 'z') {
		return (c - 'a' + 26);
	}
	if (c >= '0' && c <= '9') {
		return (c - '0' + 52);
	}
	if (c == '+') {
		return (62);
	}
	if (c == '/') {
		return (63);
	}
	return (-1);
}

static int
pem_b64_decode(const char *src, size_t src_len, uint8_t *out,
    size_t *out_len)
{
	uint32_t	acc;
	size_t		cap, written, i;
	int		bits, value, pad;

	if (src == NULL || out == NULL || out_len == NULL) {
		return (TLS_ERR_INVAL);
	}
	cap = *out_len;
	written = 0;
	acc = 0;
	bits = 0;
	pad = 0;
	for (i = 0; i < src_len; i++) {
		char c = src[i];

		if (c == '\r' || c == '\n' || c == ' ' || c == '\t' ||
		    c == '\f' || c == '\v') {
			continue;
		}
		if (c == '=') {
			pad++;
			continue;
		}
		if (pad != 0) {
			return (TLS_ERR_INVAL);	/* data after padding */
		}
		value = pem_b64_value(c);
		if (value < 0) {
			return (TLS_ERR_INVAL);
		}
		acc = (acc << 6) | (uint32_t)value;
		bits += 6;
		if (bits >= 8) {
			bits -= 8;
			if (written >= cap) {
				return (TLS_ERR_NOMEM);
			}
			out[written++] = (uint8_t)((acc >> bits) & 0xffU);
		}
	}
	if (pad > 2 || bits >= 6) {
		return (TLS_ERR_INVAL);
	}
	if (bits > 0 && (acc & (((uint32_t)1 << bits) - 1)) != 0) {
		return (TLS_ERR_INVAL);		/* non-zero padding bits */
	}
	*out_len = written;
	return (TLS_OK);
}

static size_t
pem_marker(const char *prefix, size_t prefix_len, const char *label,
    size_t label_len, char *out)
{
	size_t	off;

	off = 0;
	memcpy(out + off, prefix, prefix_len);
	off += prefix_len;
	memcpy(out + off, label, label_len);
	off += label_len;
	memcpy(out + off, PEM_SUFFIX, PEM_SUFFIX_LEN);
	off += PEM_SUFFIX_LEN;
	out[off] = '\0';
	return (off);
}

int
tls_pem_next(const char *pem, size_t pem_len, const char *label,
    uint8_t *out, size_t *out_len, size_t *consumed)
{
	char		begin[PEM_MARKER_MAX];
	char		end[PEM_MARKER_MAX];
	const char	*pos, *body_end;
	size_t		label_len, begin_len, end_len, body_len, used;
	int		ret;

	if (pem == NULL || label == NULL || out == NULL ||
	    out_len == NULL || consumed == NULL) {
		return (TLS_ERR_INVAL);
	}
	label_len = strlen(label);
	if (label_len == 0 || label_len > 90) {
		return (TLS_ERR_INVAL);
	}
	begin_len = pem_marker(PEM_BEGIN_PREFIX, PEM_BEGIN_LEN, label,
	    label_len, begin);
	end_len = pem_marker(PEM_END_PREFIX, PEM_END_LEN, label, label_len,
	    end);

	pos = pem_search(pem, pem_len, begin, begin_len);
	if (pos == NULL) {
		return (0);
	}
	pos += begin_len;
	body_end = pem_search(pos, pem_len - (size_t)(pos - pem),
	    end, end_len);
	if (body_end == NULL) {
		return (TLS_ERR_INVAL);		/* begin without an end */
	}
	body_len = (size_t)(body_end - pos);
	ret = pem_b64_decode(pos, body_len, out, out_len);
	if (ret != TLS_OK) {
		return (ret);
	}
	used = (size_t)(body_end + end_len - pem);
	*consumed = used;
	return (1);
}
