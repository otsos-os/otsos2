/* !DEFINES!

$define %type tls_der_cursor as remaining DER bytes to walk
$define %type tls_der_elem as one parsed DER element
$define %func der_tag as function with args cursor, elem
$define %func der_length as function with args cursor, size_t *
$define %func der_days_from_civil as function with args year, month, day
$define %func der_digits as function with args text, count, uint32_t *
$define %func tls_der_next as function with args cursor, elem
$define %func tls_der_seq as function with args elem, cursor
$define %func tls_der_expect as function with args elem, tag
$define %func tls_der_has as function with args elem, tag
$define %func tls_der_integer as function with args elem, value, length
$define %func tls_der_bits as function with args elem, value, length
$define %func tls_der_bits_raw as function with args elem, value, length, unused
$define %func tls_der_octets as function with args elem, value, length
$define %func tls_der_bool as function with args elem, value
$define %func tls_der_oid as function with args elem, value, length
$define %func tls_der_time as function with args elem, seconds

*/

/* !SPACE!

$space %internal der_tag, der_length, der_days_from_civil, der_digits
$space %export tls_der_next, tls_der_seq, tls_der_expect, tls_der_has
$space %export tls_der_integer, tls_der_bits, tls_der_bits_raw, tls_der_octets
$space %export tls_der_bool, tls_der_oid, tls_der_time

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
 * DER reader.  This is deliberately strict: indefinite lengths and
 * non-minimal length encodings are rejected, because every structure that
 * reaches it (certificates, signatures, handshake extensions) is required
 * by its own specification to be DER, and accepting BER here would mean
 * two different byte strings can describe the same structure, which is
 * exactly the ambiguity certificate signatures must not have.
 *
 * Tags are parsed in full, including the high tag number form, even though
 * X.509 never uses it: a parser that silently mis-reads a tag it does not
 * expect is worse than one that rejects it.
 */

#include "asn1_int.h"

#include <stddef.h>
#include <stdint.h>

#define DER_MAX_TAG_BYTES	5
#define DER_MAX_LENGTH_BYTES	4

static int
der_tag(tls_der_cursor_t *cursor, tls_der_elem_t *elem)
{
	uint32_t	tag;
	uint8_t		b;
	size_t		consumed;

	if (cursor->len == 0) {
		return (-1);
	}
	b = cursor->p[0];
	elem->cls = (uint8_t)((b >> 6) & 0x03);
	elem->constructed = (b & 0x20) != 0;
	tag = (uint32_t)(b & 0x1f);
	cursor->p++;
	cursor->len--;
	consumed = 1;

	if (tag == 0x1f) {
		/* High tag number form: base 128, high bit continues. */
		tag = 0;
		do {
			if (cursor->len == 0 ||
			    consumed >= DER_MAX_TAG_BYTES) {
				return (-1);
			}
			b = cursor->p[0];
			cursor->p++;
			cursor->len--;
			consumed++;
			tag = (tag << 7) | (uint32_t)(b & 0x7f);
			if (tag > 0xffff) {
				return (-1);
			}
		} while ((b & 0x80) != 0);
	}
	elem->tag = tag;
	return (0);
}

static int
der_length(tls_der_cursor_t *cursor, size_t *out)
{
	uint8_t		b;
	size_t		len, i, bytes;

	if (cursor->len == 0) {
		return (-1);
	}
	b = cursor->p[0];
	cursor->p++;
	cursor->len--;
	if ((b & 0x80) == 0) {
		*out = b;
		return (0);
	}
	bytes = (size_t)(b & 0x7f);
	if (bytes == 0 || bytes > DER_MAX_LENGTH_BYTES) {
		return (-1);		/* indefinite or absurdly long */
	}
	if (cursor->len < bytes) {
		return (-1);
	}
	if (cursor->p[0] == 0) {
		return (-1);		/* not the minimal encoding */
	}
	len = 0;
	for (i = 0; i < bytes; i++) {
		len = (len << 8) | cursor->p[i];
	}
	cursor->p += bytes;
	cursor->len -= bytes;
	if (len < 128) {
		return (-1);		/* should have used the short form */
	}
	if (len > cursor->len) {
		return (-1);
	}
	*out = len;
	return (0);
}

int
tls_der_next(tls_der_cursor_t *cursor, tls_der_elem_t *elem)
{
	size_t	len;

	if (cursor == NULL || elem == NULL) {
		return (-1);
	}
	elem->start = cursor->p;
	elem->body = NULL;
	elem->next = NULL;
	elem->rest = 0;
	elem->body_len = 0;
	if (der_tag(cursor, elem) != 0) {
		return (-1);
	}
	if (der_length(cursor, &len) != 0) {
		return (-1);
	}
	if (len > cursor->len) {
		return (-1);
	}
	elem->body = cursor->p;
	elem->body_len = len;
	elem->next = cursor->p + len;
	elem->rest = cursor->len - len;
	cursor->p = elem->next;
	cursor->len = elem->rest;
	return (0);
}

int
tls_der_seq(const tls_der_elem_t *elem, tls_der_cursor_t *cursor)
{
	if (elem == NULL || cursor == NULL) {
		return (-1);
	}
	if (elem->cls != TLS_DER_CLASS_UNIVERSAL ||
	    (elem->tag != TLS_DER_SEQUENCE && elem->tag != TLS_DER_SET) ||
	    !elem->constructed) {
		return (-1);
	}
	cursor->p = elem->body;
	cursor->len = elem->body_len;
	return (0);
}

int
tls_der_expect(const tls_der_elem_t *elem, uint32_t tag)
{
	if (elem == NULL) {
		return (-1);
	}
	if (elem->tag != tag) {
		return (-1);
	}
	return (0);
}

int
tls_der_has(const tls_der_elem_t *elem, uint32_t tag)
{
	if (elem == NULL) {
		return (0);
	}
	return (elem->tag == tag ? 1 : 0);
}

/*
 * INTEGER.  DER integers are signed and big-endian with no leading zero
 * byte unless the top bit of the first byte is set, so a leading zero is
 * stripped here and a negative value is refused: nothing in a certificate
 * or in TLS is negative, and silently treating a negative as positive
 * would let a malleable signature through.
 */
int
tls_der_integer(const tls_der_elem_t *elem, const uint8_t **value,
    size_t *length)
{
	const uint8_t	*p;
	size_t		len;

	if (elem == NULL || value == NULL || length == NULL) {
		return (-1);
	}
	if (elem->cls != TLS_DER_CLASS_UNIVERSAL ||
	    elem->tag != TLS_DER_INTEGER || elem->constructed) {
		return (-1);
	}
	p = elem->body;
	len = elem->body_len;
	if (len == 0) {
		return (-1);
	}
	if ((p[0] & 0x80) != 0) {
		return (-1);		/* negative */
	}
	if (len > 1 && p[0] == 0) {
		p++;
		len--;
		if ((p[0] & 0x80) == 0) {
			return (-1);	/* not minimal */
		}
	}
	*value = p;
	*length = len;
	return (0);
}

/*
 * BIT STRING with the unused bit count reported.  The count is not an
 * error in DER: a keyUsage extension legitimately ends mid-byte.  Callers
 * that require a whole number of bytes use tls_der_bits, which insists on
 * a zero count.
 */
int
tls_der_bits_raw(const tls_der_elem_t *elem, const uint8_t **value,
    size_t *length, int *unused)
{
	if (elem == NULL || value == NULL || length == NULL ||
	    unused == NULL) {
		return (-1);
	}
	if (elem->cls != TLS_DER_CLASS_UNIVERSAL ||
	    elem->tag != TLS_DER_BIT_STRING || elem->constructed) {
		return (-1);
	}
	if (elem->body_len < 1 || elem->body[0] > 7) {
		return (-1);
	}
	*unused = elem->body[0];
	*value = elem->body + 1;
	*length = elem->body_len - 1;
	return (0);
}

int
tls_der_bits(const tls_der_elem_t *elem, const uint8_t **value,
    size_t *length)
{
	int	unused;

	if (tls_der_bits_raw(elem, value, length, &unused) != 0) {
		return (-1);
	}
	if (unused != 0) {
		return (-1);
	}
	return (0);
}

int
tls_der_octets(const tls_der_elem_t *elem, const uint8_t **value,
    size_t *length)
{
	if (elem == NULL || value == NULL || length == NULL) {
		return (-1);
	}
	if (elem->cls != TLS_DER_CLASS_UNIVERSAL ||
	    elem->tag != TLS_DER_OCTET_STRING || elem->constructed) {
		return (-1);
	}
	*value = elem->body;
	*length = elem->body_len;
	return (0);
}

int
tls_der_bool(const tls_der_elem_t *elem, int *value)
{
	if (elem == NULL || value == NULL) {
		return (-1);
	}
	if (elem->cls != TLS_DER_CLASS_UNIVERSAL ||
	    elem->tag != TLS_DER_BOOLEAN || elem->body_len != 1) {
		return (-1);
	}
	*value = elem->body[0] != 0 ? 1 : 0;
	return (0);
}

int
tls_der_oid(const tls_der_elem_t *elem, const uint8_t **value,
    size_t *length)
{
	if (elem == NULL || value == NULL || length == NULL) {
		return (-1);
	}
	if (elem->cls != TLS_DER_CLASS_UNIVERSAL ||
	    elem->tag != TLS_DER_OID || elem->constructed ||
	    elem->body_len == 0) {
		return (-1);
	}
	*value = elem->body;
	*length = elem->body_len;
	return (0);
}

static int
der_digits(const uint8_t *text, size_t count, uint32_t *out)
{
	size_t	i;
	uint32_t	value;

	value = 0;
	for (i = 0; i < count; i++) {
		if (text[i] < '0' || text[i] > '9') {
			return (-1);
		}
		value = value * 10 + (uint32_t)(text[i] - '0');
	}
	*out = value;
	return (0);
}

/*
 * Days since 1970-01-01 for a proleptic Gregorian date, by the standard
 * civil-from-days algorithm inverted.  Certificate validity is compared in
 * whole seconds, so leap years have to be right.
 */
static int64_t
der_days_from_civil(int64_t year, unsigned month, unsigned day)
{
	int64_t	era, yoe, doy, doe;

	yoe = year - (month <= 2 ? 1 : 0);
	era = (yoe >= 0 ? yoe : yoe - 399) / 400;
	yoe -= era * 400;
	doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
	doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return (era * 146097 + doe - 719468);
}

/*
 * UTCTime is YYMMDDHHMMSSZ (RFC 5280 forbids the missing-seconds form),
 * GeneralizedTime is YYYYMMDDHHMMSSZ.  Offsets other than Z are legal in
 * BER but not in DER for certificates, so they are refused.
 */
int
tls_der_time(const tls_der_elem_t *elem, int64_t *seconds)
{
	const uint8_t	*p;
	uint32_t	year, month, day, hour, minute, second;
	size_t		len, year_digits;
	int64_t		days;

	if (elem == NULL || seconds == NULL) {
		return (-1);
	}
	p = elem->body;
	len = elem->body_len;
	if (elem->cls != TLS_DER_CLASS_UNIVERSAL || elem->constructed ||
	    len < 13 || p[len - 1] != 'Z') {
		return (-1);
	}
	if (elem->tag == TLS_DER_UTC_TIME) {
		year_digits = 2;
	} else if (elem->tag == TLS_DER_GENERALIZED_TIME) {
		year_digits = 4;
	} else {
		return (-1);
	}
	if (len != year_digits + 11) {
		return (-1);
	}
	if (der_digits(p, year_digits, &year) != 0 ||
	    der_digits(p + year_digits, 2, &month) != 0 ||
	    der_digits(p + year_digits + 2, 2, &day) != 0 ||
	    der_digits(p + year_digits + 4, 2, &hour) != 0 ||
	    der_digits(p + year_digits + 6, 2, &minute) != 0 ||
	    der_digits(p + year_digits + 8, 2, &second) != 0) {
		return (-1);
	}
	if (year_digits == 2) {
		year += year < 50 ? 2000 : 1900;
	}
	if (month < 1 || month > 12 || day < 1 || day > 31 ||
	    hour > 23 || minute > 59 || second > 60) {
		return (-1);
	}
	days = der_days_from_civil((int64_t)year, month, day);
	*seconds = days * 86400 + (int64_t)hour * 3600 +
	    (int64_t)minute * 60 + (int64_t)second;
	return (0);
}
