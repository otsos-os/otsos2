/* !DEFINES!

$define %type tls_writer as bounds checked handshake writer
$define %type tls_reader as bounds checked handshake reader
$define %type tls_server_hello as parsed ServerHello
$define %type tls_ch_params as everything a ClientHello carries beyond the config
$define %type tls_parsed_ee as parsed EncryptedExtensions
$define %func tls_w_init as procedure with args writer, buf, cap
$define %func tls_w8 as procedure with args writer, value
$define %func tls_w16 as procedure with args writer, value
$define %func tls_w24 as procedure with args writer, value
$define %func tls_w32 as procedure with args writer, value
$define %func tls_wbytes as procedure with args writer, data, length
$define %func tls_wmark as function with args writer
$define %func tls_wpatch16 as procedure with args writer, mark
$define %func tls_wpatch24 as procedure with args writer, mark
$define %func tls_woverflow as function with args writer
$define %func tls_r_init as procedure with args reader, buf, length
$define %func tls_r8 as function with args reader
$define %func tls_r16 as function with args reader
$define %func tls_r24 as function with args reader
$define %func tls_r32 as function with args reader
$define %func tls_rbytes as function with args reader, length
$define %func tls_rleft as function with args reader
$define %func tls_rfailed as function with args reader
$define %func tls_build_client_hello as function with args writer, config, params, binder offset
$define %func tls_parse_server_hello as function with args body, length, out
$define %func tls_parse_encrypted_extensions as function with args body, length, out
$define %func tls_cert_next as function with args reader, der, der length
$define %func tls_cert12_next as function with args reader, der, der length
$define %func tls12_parse_ske as function with args body, length, out
$define %func tls_is_hello_retry as function with args random
$define %func tls_hs_write as procedure with args writer, type, body, body length

*/

/* !SPACE!

$space %internal tls_w_init, tls_w8, tls_w16, tls_w24, tls_w32
$space %internal tls_wbytes, tls_wmark, tls_wpatch16, tls_wpatch24
$space %internal tls_woverflow
$space %internal tls_r_init, tls_r8, tls_r16, tls_r24, tls_r32
$space %internal tls_rbytes, tls_rleft, tls_rfailed
$space %internal tls_build_client_hello, tls_parse_server_hello
$space %internal tls_parse_encrypted_extensions, tls_cert_next
$space %internal tls_cert12_next, tls12_parse_ske
$space %internal tls_is_hello_retry, tls_hs_write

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

#ifndef LIBTLS_MESSAGES_INT_H
#define LIBTLS_MESSAGES_INT_H

#include <libtls.h>

#include <stddef.h>
#include <stdint.h>

/*
 * A writer that cannot run past its buffer: every write is bounds checked
 * and an overflow only sets a flag, so a caller can build a message with
 * straight-line code and check once at the end.  A reader works the same
 * way in reverse.
 */
typedef struct tls_writer {
	uint8_t	*buf;
	size_t	cap;
	size_t	len;
	int	overflow;
} tls_writer_t;

typedef struct tls_reader {
	const uint8_t	*p;
	size_t		len;
	size_t		off;
	int		bad;
} tls_reader_t;

/*
 * Everything a ClientHello carries that is not part of the configuration:
 * the per connection random and session id, the key shares, the cookie of
 * a second ClientHello after HelloRetryRequest, and the resumption ticket
 * being offered.  A struct keeps the builder's argument list from growing
 * one parameter per new extension.
 */
typedef struct tls_ch_params {
	const uint8_t	*random;
	const uint8_t	*session_id;
	size_t		session_id_len;
	const uint16_t	*groups;
	size_t		group_count;
	const uint8_t	*const *keys;
	const size_t	*key_lens;
	const uint8_t	*cookie;
	size_t		cookie_len;
	const uint8_t	*psk_ticket;
	size_t		psk_ticket_len;
	uint32_t	psk_age;
	uint16_t	psk_hash;
	/*
	 * The TLS 1.2 session ticket being offered, if any.  It goes into
	 * the same ext_session_ticket extension, whose body is the ticket
	 * verbatim under RFC 5077 and empty otherwise; it is never the PSK
	 * identity above, which belongs to TLS 1.3.
	 */
	const uint8_t	*ticket12;
	size_t		ticket12_len;
	/*
	 * The version range to advertise.  Zero in either field means the
	 * default end of it, and the two together decide whether the
	 * TLS 1.3 extensions are sent at all: offering a key share or a
	 * PSK mode while refusing to speak 1.3 would be a lie about what
	 * this client can do.
	 */
	uint16_t	min_version;
	uint16_t	max_version;
} tls_ch_params_t;

typedef struct tls_server_hello {
	uint8_t		random[32];
	uint8_t		session_id[TLS_SESSION_ID_MAX];
	size_t		session_id_len;
	uint16_t	suite;
	int		hrr;
	uint16_t	selected_version;
	uint16_t	key_share_group;
	uint8_t		key_share[TLS_EC_POINT_MAX];
	size_t		key_share_len;
	uint8_t		cookie[TLS_COOKIE_MAX];
	size_t		cookie_len;
	int		have_psk;
	uint16_t	selected_psk;
	/* TLS 1.2: the version the ServerHello itself claims, and the two
	 * extensions that decide how the master secret is derived. */
	uint16_t	version;
	int		have_ems;
	int		have_renegotiation;
	/*
	 * An empty session_ticket extension in a TLS 1.2 ServerHello is how
	 * a server says it accepted the ticket the client offered and is
	 * resuming the session (RFC 5077 section 3.3).
	 */
	int		have_session_ticket;
} tls_server_hello_t;

/*
 * ServerKeyExchange for ECDHE (RFC 4492 section 5.4, RFC 8422 section
 * 5.4): the curve, the server's public point, and a signature over both
 * randoms and those parameters.  The signed bytes are kept as a range
 * because the signature covers them exactly as they appeared.
 */
typedef struct tls12_ske {
	uint16_t	group;
	uint8_t		point[TLS_EC_POINT_MAX];
	size_t		point_len;
	uint16_t scheme;
	const uint8_t	*signed_bytes;
	size_t		signed_len;
	const uint8_t	*sig;
	size_t		sig_len;
} tls12_ske_t;

typedef struct tls_parsed_ee {
	char	alpn[TLS_ALPN_NAME_MAX];
	int	have_alpn;
} tls_parsed_ee_t;

void	tls_w_init(tls_writer_t *w, uint8_t *buf, size_t cap);
void	tls_w8(tls_writer_t *w, uint8_t value);
void	tls_w16(tls_writer_t *w, uint16_t value);
void	tls_w24(tls_writer_t *w, uint32_t value);
void	tls_w32(tls_writer_t *w, uint32_t value);
void	tls_wbytes(tls_writer_t *w, const void *data, size_t len);
size_t	tls_wmark(const tls_writer_t *w);
void	tls_wpatch16(tls_writer_t *w, size_t mark);
void	tls_wpatch24(tls_writer_t *w, size_t mark);
int	tls_woverflow(const tls_writer_t *w);

void	tls_r_init(tls_reader_t *r, const uint8_t *p, size_t len);
uint8_t	tls_r8(tls_reader_t *r);
uint16_t tls_r16(tls_reader_t *r);
uint32_t tls_r24(tls_reader_t *r);
uint32_t tls_r32(tls_reader_t *r);
const uint8_t *tls_rbytes(tls_reader_t *r, size_t len);
size_t	tls_rleft(const tls_reader_t *r);
int	tls_rfailed(const tls_reader_t *r);

int	tls_build_client_hello(tls_writer_t *w, const tls_config_t *config,
	    const tls_ch_params_t *params, size_t *binder_off);
int	tls_parse_server_hello(const uint8_t *body, size_t len,
	    tls_server_hello_t *out);
int	tls_parse_encrypted_extensions(const uint8_t *body, size_t len,
	    tls_parsed_ee_t *out);
int	tls_cert_next(tls_reader_t *r, const uint8_t **der, size_t *der_len);
int	tls_cert12_next(tls_reader_t *r, const uint8_t **der,
	    size_t *der_len);
int	tls12_parse_ske(const uint8_t *body, size_t len, tls12_ske_t *out);
int	tls_is_hello_retry(const uint8_t random[32]);
void	tls_hs_write(tls_writer_t *w, uint8_t type, const void *body,
	    size_t body_len);

#endif
