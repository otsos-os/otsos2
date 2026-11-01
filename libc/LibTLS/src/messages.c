/* !DEFINES!

$define %type tls_writer as bounds checked handshake writer
$define %type tls_reader as bounds checked handshake reader
$define %type tls_server_hello as parsed ServerHello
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
$define %func tls_hs_write as procedure with args writer, type, body, body length
$define %func tls_is_hello_retry as function with args random
$define %func tls_build_client_hello as function with args writer, config, params, binder offset
$define %func tls_parse_server_hello as function with args body, length, out
$define %func tls_parse_encrypted_extensions as function with args body, length, out
$define %func tls_cert_next as function with args reader, der, der length
$define %func tls_cert12_next as function with args reader, der, der length
$define %func tls12_parse_ske as function with args body, length, out
$define %func signature_scheme as function with args hash, signature

*/

/* !SPACE!

$space %internal tls_w_init, tls_w8, tls_w16, tls_w24, tls_w32
$space %internal tls_wbytes, tls_wmark, tls_wpatch16, tls_wpatch24
$space %internal tls_woverflow
$space %internal tls_r_init, tls_r8, tls_r16, tls_r24, tls_r32
$space %internal tls_rbytes, tls_rleft, tls_rfailed
$space %internal tls_hs_write, tls_is_hello_retry
$space %internal tls_build_client_hello, tls_parse_server_hello
$space %internal tls_parse_encrypted_extensions, tls_cert_next
$space %internal tls_cert12_next, cert_next
$space %internal tls12_parse_ske, signature_scheme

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

/*
 * Handshake message encoding and decoding (RFC 8446 section 4).
 *
 * The reader and writer set a sticky failure flag instead of returning
 * errors from every call: a parse function can then read a whole structure
 * in a straight line and check once, which keeps the message layout
 * visible in the code rather than buried in error handling.
 */

#include "messages_int.h"

#include <libcrypto.h>
#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * The HelloRetryRequest random value: a ServerHello carrying it is not a
 * ServerHello but a request to try again (RFC 8446 section 4.1.3).
 */
static const uint8_t	g_hrr_random[32] = {
	0xcf, 0x21, 0xad, 0x74, 0xe5, 0x9a, 0x61, 0x11,
	0xbe, 0x1d, 0x8c, 0x02, 0x1e, 0x65, 0xb8, 0x91,
	0xc2, 0xa2, 0x11, 0x16, 0x7a, 0xbb, 0x8c, 0x5e,
	0x07, 0x9e, 0x09, 0xe2, 0xc8, 0xa8, 0x33, 0x9c
};

/* Preference order: the three mandatory suites, fastest first here. */
/*
 * Signature schemes offered.  The RSA PKCS#1 entries are present because
 * certificate signatures use them; TLS 1.3 itself never signs a
 * CertificateVerify with them, and the handshake layer enforces that.
 */
static const uint16_t	g_default_sigs[] = {
	TLS_SIG_ECDSA_SECP256R1_SHA256,
	TLS_SIG_ECDSA_SECP384R1_SHA384,
	TLS_SIG_RSA_PSS_RSAE_SHA256,
	TLS_SIG_RSA_PSS_RSAE_SHA384,
	TLS_SIG_RSA_PSS_RSAE_SHA512,
	TLS_SIG_RSA_PSS_PSS_SHA256,
	TLS_SIG_RSA_PSS_PSS_SHA384,
	TLS_SIG_RSA_PSS_PSS_SHA512,
	TLS_SIG_ED25519,
	TLS_SIG_RSA_PKCS1_SHA256,
	TLS_SIG_RSA_PKCS1_SHA384,
	TLS_SIG_RSA_PKCS1_SHA512
};

void
tls_w_init(tls_writer_t *w, uint8_t *buf, size_t cap)
{
	w->buf = buf;
	w->cap = cap;
	w->len = 0;
	w->overflow = 0;
}

void
tls_w8(tls_writer_t *w, uint8_t value)
{
	if (w->len + 1 > w->cap) {
		w->overflow = 1;
		return;
	}
	w->buf[w->len++] = value;
}

void
tls_w16(tls_writer_t *w, uint16_t value)
{
	tls_w8(w, (uint8_t)(value >> 8));
	tls_w8(w, (uint8_t)value);
}

void
tls_w24(tls_writer_t *w, uint32_t value)
{
	tls_w8(w, (uint8_t)(value >> 16));
	tls_w8(w, (uint8_t)(value >> 8));
	tls_w8(w, (uint8_t)value);
}

void
tls_w32(tls_writer_t *w, uint32_t value)
{
	tls_w8(w, (uint8_t)(value >> 24));
	tls_w8(w, (uint8_t)(value >> 16));
	tls_w8(w, (uint8_t)(value >> 8));
	tls_w8(w, (uint8_t)value);
}

void
tls_wbytes(tls_writer_t *w, const void *data, size_t len)
{
	if (len == 0) {
		return;
	}
	if (data == NULL || w->len + len > w->cap) {
		w->overflow = 1;
		return;
	}
	memcpy(w->buf + w->len, data, len);
	w->len += len;
}

size_t
tls_wmark(const tls_writer_t *w)
{
	return (w->len);
}

void
tls_wpatch16(tls_writer_t *w, size_t mark)
{
	size_t	body_len;

	if (w->overflow || mark + 2 > w->len) {
		w->overflow = 1;
		return;
	}
	body_len = w->len - mark - 2;
	if (body_len > 0xffff) {
		w->overflow = 1;
		return;
	}
	w->buf[mark] = (uint8_t)(body_len >> 8);
	w->buf[mark + 1] = (uint8_t)body_len;
}

void
tls_wpatch24(tls_writer_t *w, size_t mark)
{
	size_t	body_len;

	if (w->overflow || mark + 3 > w->len) {
		w->overflow = 1;
		return;
	}
	body_len = w->len - mark - 3;
	if (body_len > 0xffffff) {
		w->overflow = 1;
		return;
	}
	w->buf[mark] = (uint8_t)(body_len >> 16);
	w->buf[mark + 1] = (uint8_t)(body_len >> 8);
	w->buf[mark + 2] = (uint8_t)body_len;
}

int
tls_woverflow(const tls_writer_t *w)
{
	return (w->overflow);
}

void
tls_r_init(tls_reader_t *r, const uint8_t *p, size_t len)
{
	r->p = p;
	r->len = len;
	r->off = 0;
	r->bad = 0;
}

uint8_t
tls_r8(tls_reader_t *r)
{
	if (r->bad || r->off + 1 > r->len) {
		r->bad = 1;
		return (0);
	}
	return (r->p[r->off++]);
}

uint16_t
tls_r16(tls_reader_t *r)
{
	uint16_t	value;

	value = (uint16_t)tls_r8(r) << 8;
	value |= tls_r8(r);
	return (value);
}

uint32_t
tls_r24(tls_reader_t *r)
{
	uint32_t	value;

	value = (uint32_t)tls_r8(r) << 16;
	value |= (uint32_t)tls_r8(r) << 8;
	value |= tls_r8(r);
	return (value);
}

uint32_t
tls_r32(tls_reader_t *r)
{
	uint32_t	value;

	value = (uint32_t)tls_r8(r) << 24;
	value |= (uint32_t)tls_r8(r) << 16;
	value |= (uint32_t)tls_r8(r) << 8;
	value |= tls_r8(r);
	return (value);
}

const uint8_t *
tls_rbytes(tls_reader_t *r, size_t len)
{
	const uint8_t	*p;

	if (r->bad || r->off + len > r->len) {
		r->bad = 1;
		return (NULL);
	}
	p = r->p + r->off;
	r->off += len;
	return (p);
}

size_t
tls_rleft(const tls_reader_t *r)
{
	if (r->bad || r->off > r->len) {
		return (0);
	}
	return (r->len - r->off);
}

int
tls_rfailed(const tls_reader_t *r)
{
	return (r->bad);
}

void
tls_hs_write(tls_writer_t *w, uint8_t type, const void *body, size_t body_len)
{
	tls_w8(w, type);
	tls_w24(w, (uint32_t)body_len);
	tls_wbytes(w, body, body_len);
}

int
tls_is_hello_retry(const uint8_t random[32])
{
	return (memcmp(random, g_hrr_random, sizeof(g_hrr_random)) == 0 ? 1 : 0);
}

/*
 * ClientHello (RFC 8446 section 4.1.2).  version, random, session id and
 * ciphers are fixed; the extensions carry everything that negotiates, and
 * only the ones this client acts on are sent.  A second ClientHello after
 * HelloRetryRequest calls this again with the single requested group and
 * the cookie.
 *
 * When a resumption ticket is offered the builder leaves the binder entry
 * zeroed and reports where it is, because the binder covers the hash of
 * the ClientHello prefix and can only be computed once the message is
 * byte complete: every length field in it is written as if a real binder
 * were present, so the prefix hashes to exactly the truncated transcript
 * the server will hash.  pre_shared_key is the last extension for the
 * same reason -- it is the only one whose bytes depend on the rest.
 */
int
tls_build_client_hello(tls_writer_t *w, const tls_config_t *config,
    const tls_ch_params_t *params, size_t *binder_off)
{
	const uint16_t	*suites;
	size_t		suite_count, hash_len;
	size_t		i, name_len, ext_mark, mark, list_mark;
	int		offer13, offer12;

	if (w == NULL || config == NULL || params == NULL ||
	    params->random == NULL || params->groups == NULL ||
	    params->keys == NULL || params->key_lens == NULL ||
	    params->session_id_len > TLS_SESSION_ID_MAX ||
	    params->group_count == 0 ||
	    (params->psk_ticket == NULL && params->psk_ticket_len != 0) ||
	    (params->psk_ticket != NULL && (params->psk_ticket_len == 0 ||
	    params->psk_ticket_len > 0xffff)) ||
	    (params->ticket12 == NULL && params->ticket12_len != 0) ||
	    (params->ticket12 != NULL && (params->ticket12_len == 0 ||
	    params->ticket12_len > TLS_TICKET_MAX))) {
		return (TLS_ERR_INVAL);
	}
	if (binder_off != NULL) {
		*binder_off = 0;
	}
	if (params->psk_ticket != NULL) {
		hash_len = tls_hash_len(params->psk_hash);
		if (hash_len == 0 || hash_len > 255 || binder_off == NULL) {
			return (TLS_ERR_INVAL);
		}
	}
	suites = config->suites;
	suite_count = config->suite_count;
	if (suites == NULL || suite_count == 0) {
		return (TLS_ERR_INVAL);
	}

	tls_w16(w, TLS_LEGACY_VERSION);
	tls_wbytes(w, params->random, 32);
	tls_w8(w, (uint8_t)params->session_id_len);
	tls_wbytes(w, params->session_id, params->session_id_len);
	mark = tls_wmark(w);
	tls_w16(w, 0);
	for (i = 0; i < suite_count; i++) {
		tls_w16(w, suites[i]);
	}
	tls_wpatch16(w, mark);
	tls_w8(w, 1);			/* compression methods */
	tls_w8(w, 0);			/* null compression only */

	ext_mark = tls_wmark(w);
	tls_w16(w, 0);			/* extensions */

	/* server_name */
	if (config->server_name != NULL) {
		name_len = strlen(config->server_name);
		if (name_len == 0 || name_len > 0xffff) {
			return (TLS_ERR_INVAL);
		}
		tls_w16(w, TLS_EXT_SERVER_NAME);
		mark = tls_wmark(w);		/* extension data length */
		tls_w16(w, 0);
		list_mark = tls_wmark(w);	/* ServerNameList length */
		tls_w16(w, 0);
		tls_w8(w, 0);		/* host_name */
		tls_w16(w, (uint16_t)name_len);
		tls_wbytes(w, config->server_name, name_len);
		tls_wpatch16(w, list_mark);
		tls_wpatch16(w, mark);
	}

	/* supported_groups */
	tls_w16(w, TLS_EXT_SUPPORTED_GROUPS);
	mark = tls_wmark(w);
	tls_w16(w, 0);
	list_mark = tls_wmark(w);
	tls_w16(w, 0);
	for (i = 0; i < params->group_count; i++) {
		tls_w16(w, params->groups[i]);
	}
	tls_wpatch16(w, list_mark);
	tls_wpatch16(w, mark);

	/* signature_algorithms */
	tls_w16(w, TLS_EXT_SIGNATURE_ALGORITHMS);
	mark = tls_wmark(w);
	tls_w16(w, 0);
	list_mark = tls_wmark(w);
	tls_w16(w, 0);
	for (i = 0; i < sizeof(g_default_sigs) / sizeof(g_default_sigs[0]);
	    i++) {
		tls_w16(w, g_default_sigs[i]);
	}
	tls_wpatch16(w, list_mark);
	tls_wpatch16(w, mark);

	/* application_layer_protocol_negotiation */
	if (config->alpn != NULL && config->alpn_count > 0) {
		tls_w16(w, TLS_EXT_ALPN);
		list_mark = tls_wmark(w);
		tls_w16(w, 0);
		mark = tls_wmark(w);
		tls_w16(w, 0);
		for (i = 0; i < config->alpn_count; i++) {
			if (config->alpn[i] == NULL) {
				continue;
			}
			name_len = strlen(config->alpn[i]);
			if (name_len == 0 || name_len > 255) {
				continue;
			}
			tls_w8(w, (uint8_t)name_len);
			tls_wbytes(w, config->alpn[i], name_len);
		}
		tls_wpatch16(w, mark);
		tls_wpatch16(w, list_mark);
	}

	/*
	 * supported_versions, newest first.  Every version this client
	 * was told it may use is listed, normally both of them: a server
	 * that only does TLS 1.2 reads this extension, finds no version it
	 * knows if 1.3 is the only entry, and answers with a
	 * protocol_version alert instead of the TLS 1.2 handshake it could
	 * have run.  A client pinned to one version says so here, which is
	 * how a caller reaches the older path against a server that would
	 * otherwise answer with the newer one.
	 */
	offer13 = (params->max_version == 0 ||
	    params->max_version >= TLS_VERSION_1_3) &&
	    (params->min_version == 0 ||
	    params->min_version <= TLS_VERSION_1_3);
	offer12 = (params->min_version == 0 ||
	    params->min_version <= TLS_VERSION_1_2) &&
	    (params->max_version == 0 ||
	    params->max_version >= TLS_VERSION_1_2);
	if (!offer13 && !offer12) {
		return (TLS_ERR_INVAL);
	}
	tls_w16(w, TLS_EXT_SUPPORTED_VERSIONS);
	list_mark = tls_wmark(w);
	tls_w16(w, 0);
	tls_w8(w, (uint8_t)(offer13 && offer12 ? 4 : 2));
	if (offer13) {
		tls_w16(w, TLS_VERSION_1_3);
	}
	if (offer12) {
		tls_w16(w, TLS_VERSION_1_2);
	}
	tls_wpatch16(w, list_mark);

	/*
	 * key_share is a TLS 1.3 extension, so it is only sent when 1.3
	 * is on the table; a client pinned to 1.2 still generates the key
	 * pair, because the same one goes into its ClientKeyExchange.
	 */
	if (offer13) {
		tls_w16(w, TLS_EXT_KEY_SHARE);
		list_mark = tls_wmark(w);
		tls_w16(w, 0);
		mark = tls_wmark(w);
		tls_w16(w, 0);
		for (i = 0; i < params->group_count; i++) {
			if (params->key_lens[i] == 0 || params->keys[i] == NULL) {
				continue;
			}
			tls_w16(w, params->groups[i]);
			tls_w16(w, (uint16_t)params->key_lens[i]);
			tls_wbytes(w, params->keys[i], params->key_lens[i]);
		}
		tls_wpatch16(w, mark);
		tls_wpatch16(w, list_mark);
	}

	/* cookie, only in the second ClientHello */
	if (params->cookie != NULL && params->cookie_len > 0) {
		tls_w16(w, TLS_EXT_COOKIE);
		list_mark = tls_wmark(w);
		tls_w16(w, 0);
		tls_w16(w, (uint16_t)params->cookie_len);
		tls_wbytes(w, params->cookie, params->cookie_len);
		tls_wpatch16(w, list_mark);
	}

	/*
	 * ec_point_formats is required from a TLS 1.2 client that offers
	 * ECDHE suites, and uncompressed is the only format anyone uses
	 * (RFC 8422 section 5.1.2).
	 */
	tls_w16(w, TLS_EXT_EC_POINT_FORMATS);
	tls_w16(w, 2);			/* one format, and its length byte */
	tls_w8(w, 1);
	tls_w8(w, 0);			/* uncompressed */

	/*
	 * renegotiation_info with an empty renegotiated_connection: a
	 * TLS 1.2 server refuses a client that does not offer it, because
	 * without it the connection is open to the renegotiation attack
	 * of RFC 5746.  Nothing here ever renegotiates, which is exactly
	 * what the empty value says.
	 */
	tls_w16(w, TLS_EXT_RENEGOTIATION_INFO);
	tls_w16(w, 1);
	tls_w8(w, 0);

	/*
	 * extended_master_secret (RFC 7627).  A TLS 1.2 server that
	 * echoes it binds the master secret to the handshake transcript,
	 * which is what closes the triple handshake attack; this client
	 * insists on it, so the extension is always offered.
	 */
	tls_w16(w, TLS_EXT_EXTENDED_MASTER_SECRET);
	tls_w16(w, 0);

	/*
	 * session_ticket (RFC 5077).  Empty when no TLS 1.2 session is
	 * being resumed, which is still worth sending: TLS 1.3 issues
	 * tickets without being asked, but servers in the wild send them
	 * only to clients that advertise support, exactly as browsers do.
	 * When a TLS 1.2 ticket is being offered it is the whole body, and
	 * a server that accepts it answers with an empty extension of its
	 * own.
	 */
	tls_w16(w, TLS_EXT_SESSION_TICKET);
	if (params->ticket12 == NULL) {
		tls_w16(w, 0);
	} else {
		tls_w16(w, (uint16_t)params->ticket12_len);
		tls_wbytes(w, params->ticket12, params->ticket12_len);
	}

	/*
	 * psk_key_exchange_modes says how a ticket may be combined with a
	 * key exchange.  Only psk_dhe_ke is offered, so a resumed
	 * handshake still runs an ephemeral exchange and keeps forward
	 * secrecy.
	 *
	 * It is sent even when no ticket is being offered, which is what
	 * browsers do and what the extension is for from the server's
	 * point of view: a server that sends tickets only to clients that
	 * could use them looks for exactly this signal.  Leaving it out
	 * until a ticket is already cached means the first connection
	 * never gets one, and there is never a second.
	 */
	if (offer13) {
		tls_w16(w, TLS_EXT_PSK_KEY_EXCHANGE_MODES);
		tls_w16(w, 2);		/* one mode, and its length byte */
		tls_w8(w, 1);		/* one mode */
		tls_w8(w, TLS_PSK_MODE_DHE_KE);
	}

	/* pre_shared_key, and it must be the last extension */
	if (offer13 && params->psk_ticket != NULL) {
		tls_w16(w, TLS_EXT_PRE_SHARED_KEY);
		mark = tls_wmark(w);
		tls_w16(w, 0);
		list_mark = tls_wmark(w);
		tls_w16(w, 0);		/* identities */
		tls_w16(w, (uint16_t)params->psk_ticket_len);
		tls_wbytes(w, params->psk_ticket, params->psk_ticket_len);
		tls_w32(w, params->psk_age);
		tls_wpatch16(w, list_mark);
		*binder_off = tls_wmark(w);
		list_mark = tls_wmark(w);
		tls_w16(w, 0);		/* binders */
		tls_w8(w, (uint8_t)hash_len);
		for (i = 0; i < hash_len; i++) {
			tls_w8(w, 0);
		}
		tls_wpatch16(w, list_mark);
		tls_wpatch16(w, mark);
	}

	tls_wpatch16(w, ext_mark);
	return (tls_woverflow(w) ? TLS_ERR_NOMEM : TLS_OK);
}

static int
parse_server_extensions(tls_reader_t *r, tls_server_hello_t *out)
{
	uint16_t	type, len;

	while (tls_rleft(r) > 0) {
		type = tls_r16(r);
		len = tls_r16(r);
		if (tls_rfailed(r) || (size_t)len > tls_rleft(r)) {
			return (TLS_ERR_PROTO);
		}
		if (type == TLS_EXT_SUPPORTED_VERSIONS) {
			if (len != 2) {
				return (TLS_ERR_PROTO);
			}
			out->selected_version = tls_r16(r);
		} else if (type == TLS_EXT_COOKIE) {
			uint16_t	cookie_len;

			cookie_len = tls_r16(r);
			if (tls_rfailed(r) || cookie_len == 0 ||
			    cookie_len > sizeof(out->cookie) ||
			    (size_t)cookie_len != tls_rleft(r)) {
				return (TLS_ERR_PROTO);
			}
			memcpy(out->cookie, tls_rbytes(r, cookie_len),
			    cookie_len);
			out->cookie_len = cookie_len;
		} else if (type == TLS_EXT_EXTENDED_MASTER_SECRET) {
			if (len != 0) {
				return (TLS_ERR_PROTO);
			}
			out->have_ems = 1;
		} else if (type == TLS_EXT_SESSION_TICKET) {
			/*
			 * Empty means "resume with the ticket you sent"
			 * (RFC 5077 section 3.3).  A non-empty body is a
			 * ticket, which a server has no business sending
			 * in a ServerHello; either way the bytes are
			 * consumed so the rest of the block can be read.
			 */
			if (len != 0) {
				return (TLS_ERR_PROTO);
			}
			out->have_session_ticket = 1;
		} else if (type == TLS_EXT_RENEGOTIATION_INFO) {
			if (len != 1) {
				return (TLS_ERR_PROTO);
			}
			out->have_renegotiation = 1;
			(void)tls_rbytes(r, len);
		} else if (type == TLS_EXT_PRE_SHARED_KEY) {
			if (len != 2) {
				return (TLS_ERR_PROTO);
			}
			out->selected_psk = tls_r16(r);
			out->have_psk = 1;
		} else if (type == TLS_EXT_KEY_SHARE) {
			uint16_t	key_len;

			out->key_share_group = tls_r16(r);
			key_len = tls_r16(r);
			if (tls_rfailed(r) || key_len == 0 ||
			    key_len > sizeof(out->key_share) ||
			    (size_t)key_len > tls_rleft(r)) {
				return (TLS_ERR_PROTO);
			}
			memcpy(out->key_share, tls_rbytes(r, key_len),
			    key_len);
			out->key_share_len = key_len;
		} else {
			(void)tls_rbytes(r, len);
		}
		if (tls_rfailed(r)) {
			return (TLS_ERR_PROTO);
		}
	}
	return (TLS_OK);
}

int
tls_parse_server_hello(const uint8_t *body, size_t len,
    tls_server_hello_t *out)
{
	tls_reader_t	r;
	uint16_t	version, suite, ext_len;
	uint8_t		session_len, compression;
	const uint8_t	*random, *session;

	if (body == NULL || out == NULL) {
		return (TLS_ERR_INVAL);
	}
	memset(out, 0, sizeof(*out));
	tls_r_init(&r, body, len);
	version = tls_r16(&r);
	random = tls_rbytes(&r, 32);
	session_len = tls_r8(&r);
	session = tls_rbytes(&r, session_len);
	suite = tls_r16(&r);
	compression = tls_r8(&r);
	ext_len = tls_r16(&r);
	if (tls_rfailed(&r) || version != TLS_LEGACY_VERSION ||
	    random == NULL || session == NULL || compression != 0 ||
	    ext_len > tls_rleft(&r) || tls_rleft(&r) - ext_len != 0) {
		return (TLS_ERR_PROTO);
	}
	if (session_len > sizeof(out->session_id)) {
		return (TLS_ERR_PROTO);
	}
	memcpy(out->random, random, 32);
	memcpy(out->session_id, session, session_len);
	out->session_id_len = session_len;
	out->suite = suite;
	out->hrr = tls_is_hello_retry(out->random);
	if (parse_server_extensions(&r, out) != TLS_OK) {
		return (TLS_ERR_PROTO);
	}
	/*
	 * A server that understands TLS 1.3 answers 0x0303 in the legacy
	 * version field and names 0x0304 in supported_versions; one that
	 * does not, or that chooses 1.2, leaves the field as the version
	 * it negotiated.  Whether a key share must be present therefore
	 * depends on the version, and the check belongs to the caller.
	 */
	out->version = out->selected_version != 0 ? out->selected_version :
	    version;
	if (out->hrr == 0 && out->version == TLS_VERSION_1_3 &&
	    out->key_share_len == 0) {
		return (TLS_ERR_PROTO);
	}
	return (TLS_OK);
}


/*
 * The TLS 1.2 SignatureAndHashAlgorithm pair (RFC 5246 section 7.4.1.4.1)
 * as a scheme code.  The pair carries the hash and the signature
 * algorithm separately, unlike the single code of TLS 1.3, so this
 * translates one into the other: hash 4 is SHA-256, 5 is SHA-384 and 6 is
 * SHA-512, and the signature type is 1 for RSA and 3 for ECDSA.  Anything
 * else -- SHA-1 in particular -- has no code here and is refused.
 */
static uint16_t
signature_scheme(uint8_t hash, uint8_t signature)
{
	uint16_t	scheme;

	/*
	 * The two bytes are an RFC 5246 SignatureAndHashAlgorithm, and
	 * the pair is also the RFC 8446 SignatureScheme value: (4, 1) is
	 * rsa_pkcs1_sha256, (4, 3) is ecdsa_secp256r1_sha256, and so on.
	 * The newer schemes have no hash of their own and are written
	 * with the "Intrinsic" marker 8 in the first byte, so (8, 4) is
	 * rsa_pss_rsae_sha256; RFC 8446 section 4.2.3 says a TLS 1.2
	 * peer encodes them exactly that way, which is what a server with
	 * an RSA certificate does when it signs the key exchange with
	 * PSS.  Reassembling the pair covers both forms, and the list of
	 * schemes this implementation can actually check is what decides
	 * the rest -- SHA-1 in particular is deliberately absent.
	 */
	scheme = (uint16_t)(((uint16_t)hash << 8) | signature);
	switch (scheme) {
	case TLS_SIG_RSA_PKCS1_SHA256:
	case TLS_SIG_RSA_PKCS1_SHA384:
	case TLS_SIG_RSA_PKCS1_SHA512:
	case TLS_SIG_ECDSA_SECP256R1_SHA256:
	case TLS_SIG_ECDSA_SECP384R1_SHA384:
	case TLS_SIG_RSA_PSS_RSAE_SHA256:
	case TLS_SIG_RSA_PSS_RSAE_SHA384:
	case TLS_SIG_RSA_PSS_RSAE_SHA512:
	case TLS_SIG_RSA_PSS_PSS_SHA256:
	case TLS_SIG_RSA_PSS_PSS_SHA384:
	case TLS_SIG_RSA_PSS_PSS_SHA512:
	case TLS_SIG_ED25519:
		return (scheme);
	default:
		return (0);
	}
}

/*
 * The TLS 1.2 Certificate message (RFC 5246 section 7.4.2) is a list of
 * length-prefixed certificates with no request context and no per
 * certificate extensions, so it needs its own walk.  Each call returns the
 * next entry, with der_len == 0 marking the end.
 */

/*
 * ServerKeyExchange for ECDHE (RFC 8422 section 5.4):
 *
 *   ECParameters  curve_type = named_curve(3), named_curve
 *   ECPoint       opaque point<1..2^8-1>
 *   SignatureAndHashAlgorithm, then opaque signature<0..2^16-1>
 *
 * The signature covers the two randoms followed by the parameters and the
 * point exactly as they appear here, which is why the range is reported
 * instead of being rebuilt by the caller.
 */
int
tls12_parse_ske(const uint8_t *body, size_t len, tls12_ske_t *out)
{
	tls_reader_t	r;
	uint8_t		curve_type, point_len, hash, sig_type;
	uint16_t	sig_len;
	const uint8_t	*point;

	if (body == NULL || out == NULL) {
		return (TLS_ERR_INVAL);
	}
	memset(out, 0, sizeof(*out));
	tls_r_init(&r, body, len);
	curve_type = tls_r8(&r);
	out->group = tls_r16(&r);
	point_len = tls_r8(&r);
	point = tls_rbytes(&r, point_len);
	if (tls_rfailed(&r) || curve_type != 3 || point == NULL ||
	    point_len == 0 || point_len > sizeof(out->point)) {
		return (TLS_ERR_PROTO);
	}
	out->signed_bytes = body;
	out->signed_len = len - tls_rleft(&r);
	out->point_len = point_len;
	memcpy(out->point, point, point_len);

	hash = tls_r8(&r);
	sig_type = tls_r8(&r);
	sig_len = tls_r16(&r);
	out->sig = tls_rbytes(&r, sig_len);
	if (tls_rfailed(&r) || out->sig == NULL || sig_len == 0 ||
	    tls_rleft(&r) != 0) {
		return (TLS_ERR_PROTO);
	}
	out->sig_len = sig_len;
	out->scheme = signature_scheme(hash, sig_type);
	if (out->scheme == 0) {
		return (TLS_ERR_UNSUPPORTED);
	}
	return (TLS_OK);
}

/*
 * EncryptedExtensions: only ALPN is acted on, and every other extension is
 * skipped.  An extension this client required but did not get (ALPN, when
 * it offered one) is checked by the caller, which knows what it asked for.
 */
int
tls_parse_encrypted_extensions(const uint8_t *body, size_t len,
    tls_parsed_ee_t *out)
{
	tls_reader_t	r;
	uint16_t	ext_len, type, elen, list_len, name_len;

	if (body == NULL || out == NULL) {
		return (TLS_ERR_INVAL);
	}
	memset(out, 0, sizeof(*out));
	tls_r_init(&r, body, len);
	ext_len = tls_r16(&r);
	if (tls_rfailed(&r) || ext_len > tls_rleft(&r) ||
	    tls_rleft(&r) - ext_len != 0) {
		return (TLS_ERR_PROTO);
	}
	while (tls_rleft(&r) > 0) {
		type = tls_r16(&r);
		elen = tls_r16(&r);
		if (tls_rfailed(&r) || (size_t)elen > tls_rleft(&r)) {
			return (TLS_ERR_PROTO);
		}
		if (type != TLS_EXT_ALPN) {
			(void)tls_rbytes(&r, elen);
			continue;
		}
		list_len = tls_r16(&r);
		if (list_len == 0 || (size_t)list_len != tls_rleft(&r)) {
			return (TLS_ERR_PROTO);
		}
		name_len = tls_r8(&r);
		if (tls_rfailed(&r) || name_len == 0 ||
		    (size_t)name_len + 1 != (size_t)list_len ||
		    name_len >= TLS_ALPN_NAME_MAX) {
			return (TLS_ERR_PROTO);
		}
		memcpy(out->alpn, tls_rbytes(&r, name_len), name_len);
		out->alpn[name_len] = '\0';
		out->have_alpn = 1;
	}
	return (tls_rfailed(&r) ? TLS_ERR_PROTO : TLS_OK);
}

/*
 * Certificate message (RFC 8446 section 4.4.2): a request context and a
 * list of length-prefixed DER certificates.  Each call returns the next
 * entry; der_len == 0 marks the end of the list.
 */
/*
 * One entry of a Certificate message.  The two versions differ in exactly
 * one place: a TLS 1.3 entry carries its own extensions vector after the
 * DER, which is empty in practice but still has to be stepped over so the
 * cursor lands on the next entry -- resetting the reader to the end of an
 * entry, as an earlier version did, loses every certificate after the
 * first.
 */
static int
cert_next(tls_reader_t *r, int has_extensions, const uint8_t **der,
    size_t *der_len)
{
	uint32_t	len;
	const uint8_t	*data;
	uint16_t	ext_len;

	if (r == NULL || der == NULL || der_len == NULL) {
		return (TLS_ERR_INVAL);
	}
	*der = NULL;
	*der_len = 0;
	if (tls_rleft(r) == 0) {
		return (TLS_OK);
	}
	len = tls_r24(r);
	data = tls_rbytes(r, len);
	if (tls_rfailed(r) || data == NULL || len < 3) {
		return (TLS_ERR_PROTO);
	}
	if (has_extensions) {
		ext_len = tls_r16(r);
		if (tls_rfailed(r) || (size_t)ext_len > tls_rleft(r)) {
			return (TLS_ERR_PROTO);
		}
		(void)tls_rbytes(r, ext_len);
		if (tls_rfailed(r)) {
			return (TLS_ERR_PROTO);
		}
	}
	*der = data;
	*der_len = len;
	return (TLS_OK);
}

int
tls_cert_next(tls_reader_t *r, const uint8_t **der, size_t *der_len)
{
	return (cert_next(r, 1, der, der_len));
}

int
tls_cert12_next(tls_reader_t *r, const uint8_t **der, size_t *der_len)
{
	return (cert_next(r, 0, der, der_len));
}
