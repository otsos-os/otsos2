/* !DEFINES!

$define %type tls_der_cursor as remaining DER bytes to walk
$define %type tls_der_elem as one parsed DER element
$define %func tls_der_next as function with args cursor, elem
$define %func tls_der_seq as function with args elem, cursor
$define %func tls_der_expect as function with args elem, tag
$define %func tls_der_integer as function with args elem, value, length
$define %func tls_der_bits as function with args elem, value, length
$define %func tls_der_bits_raw as function with args elem, value, length, unused
$define %func tls_der_octets as function with args elem, value, length
$define %func tls_der_bool as function with args elem, value
$define %func tls_der_oid as function with args elem, value, length
$define %func tls_der_time as function with args elem, seconds
$define %func tls_der_has as function with args elem, tag

*/

/* !SPACE!

$space %internal tls_der_next, tls_der_seq, tls_der_expect
$space %internal tls_der_integer, tls_der_bits, tls_der_bits_raw
$space %internal tls_der_octets
$space %internal tls_der_bool, tls_der_oid, tls_der_time, tls_der_has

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

#ifndef LIBTLS_ASN1_INT_H
#define LIBTLS_ASN1_INT_H

#include <stddef.h>
#include <stdint.h>

/* Universal tags used by X.509 and by the TLS handshake structures. */
#define TLS_DER_BOOLEAN		0x01
#define TLS_DER_INTEGER		0x02
#define TLS_DER_BIT_STRING	0x03
#define TLS_DER_OCTET_STRING	0x04
#define TLS_DER_NULL		0x05
#define TLS_DER_OID		0x06
#define TLS_DER_UTF8_STRING	0x0c
#define TLS_DER_PRINTABLE_STRING 0x13
#define TLS_DER_IA5_STRING	0x16
#define TLS_DER_UTC_TIME	0x17
#define TLS_DER_GENERALIZED_TIME 0x18
#define TLS_DER_SEQUENCE	0x10
#define TLS_DER_SET		0x11

/* Tag classes. */
#define TLS_DER_CLASS_UNIVERSAL	0
#define TLS_DER_CLASS_CONTEXT	2

/*
 * One parsed element.  body points at the contents, next at the first byte
 * after the element, and rest is what remains after it, so a caller can
 * walk a sequence without re-deriving its end.
 */
typedef struct tls_der_elem {
	const uint8_t	*start;
	const uint8_t	*body;
	const uint8_t	*next;
	size_t		rest;
	size_t		body_len;
	uint32_t	tag;
	uint8_t		cls;
	int		constructed;
} tls_der_elem_t;

typedef struct tls_der_cursor {
	const uint8_t	*p;
	size_t		len;
} tls_der_cursor_t;

int	tls_der_next(tls_der_cursor_t *cursor, tls_der_elem_t *elem);
int	tls_der_seq(const tls_der_elem_t *elem, tls_der_cursor_t *cursor);
int	tls_der_expect(const tls_der_elem_t *elem, uint32_t tag);
int	tls_der_has(const tls_der_elem_t *elem, uint32_t tag);
int	tls_der_integer(const tls_der_elem_t *elem, const uint8_t **value,
	    size_t *length);
int	tls_der_bits(const tls_der_elem_t *elem, const uint8_t **value,
	    size_t *length);
int	tls_der_bits_raw(const tls_der_elem_t *elem, const uint8_t **value,
	    size_t *length, int *unused);
int	tls_der_octets(const tls_der_elem_t *elem, const uint8_t **value,
	    size_t *length);
int	tls_der_bool(const tls_der_elem_t *elem, int *value);
int	tls_der_oid(const tls_der_elem_t *elem, const uint8_t **value,
	    size_t *length);
int	tls_der_time(const tls_der_elem_t *elem, int64_t *seconds);

#endif
