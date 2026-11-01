/* !DEFINES!

$define %type tls_conn as TLS 1.3 client connection
$define %func conn_gen_keyshare as function with args conn, group
$define %func conn_build_ch as function with args conn, cookie, cookie length, buffer, capacity, out length
$define %func conn_binder_key as function with args conn, hash length, out
$define %func conn_psk_age as function with args conn
$define %func conn_send_raw as function with args conn, message, length
$define %func conn_send_empty_cert as function with args conn, body, length
$define %func conn_handle_ticket as function with args conn, body, length
$define %func conn_offer_session as procedure with args conn
$define %func conn_transcript as procedure with args conn, data, length
$define %func conn_queue as function with args conn, type, data, length, protect
$define %func conn_flush as function with args conn
$define %func conn_fill as function with args conn
$define %func conn_hs_next as function with args conn, type, body, body length, may read
$define %func conn_hs_consume as procedure with args conn, length
$define %func conn_protect as function with args conn
$define %func conn_versions as procedure with args conn, min, max
$define %func conn_send_msg as function with args conn, type, body, body length
$define %func conn_send_alert as function with args conn, level, description
$define %func conn_start_handshake as function with args conn
$define %func conn_handle_server_hello as function with args conn, body, length
$define %func conn_handle_hrr as function with args conn, hello
$define %func conn_install_handshake_keys as function with args conn, hello
$define %func conn_handle_ee as function with args conn, body, length
$define %func conn_handle_certificate as function with args conn, body, length
$define %func conn_send_finished12 as function with args conn
$define %func conn_resume12 as function with args conn, const tls_suite_t *, hello
$define %func conn_drop_resume12 as procedure with args conn
$define %func conn_handle_ticket12 as function with args conn, body, length
$define %func conn_store_session12 as function with args conn
$define %func conn_handle_certificate12 as function with args conn, body, length
$define %func conn_handle_ske12 as function with args conn, body, length
$define %func conn_send_client_flight12 as function with args conn
$define %func conn_handle_finished12 as function with args conn, body, length
$define %func conn_handle_cert_verify as function with args conn, body, length
$define %func conn_handle_finished as function with args conn, body, length
$define %func conn_handle_key_update as function with args conn, body, length
$define %func conn_handle_alert as function with args conn, level, description
$define %func conn_pre_append as function with args conn, data, length
$define %func conn_dispatch as function with args conn, type, data, length
$define %func conn_process_record as function with args conn, body length
$define %func conn_finished_mac as function with args conn, secret, transcript hash, out
$define %func conn_post_handshake as function with args conn, may read
$define %func conn_fail as function with args conn, err, description
$define %func conn_shared_secret as function with args conn, hello, out, out length
$define %func tls_conn_new as function with args config, io
$define %func tls_conn_free as procedure with args conn
$define %func tls_handshake as function with args conn
$define %func tls_read as function with args conn, buf, length
$define %func tls_write as function with args conn, buf, length
$define %func tls_close as function with args conn
$define %func tls_conn_suite as function with args conn
$define %func tls_conn_alpn as function with args conn
$define %func tls_conn_peer as function with args conn
$define %func tls_conn_server_name as function with args conn
$define %func tls_conn_resumed as function with args conn

*/

/* !SPACE!

$space %internal conn_gen_keyshare, conn_transcript, conn_queue, conn_flush
$space %internal conn_protect, conn_versions, conn_build_ch
$space %internal conn_binder_key, conn_psk_age
$space %internal conn_send_raw
$space %internal conn_send_empty_cert
$space %internal conn_handle_certificate12, conn_handle_ske12
$space %internal conn_send_client_flight12, conn_handle_finished12
$space %internal conn_send_finished12, conn_resume12
$space %internal conn_handle_ticket12, conn_store_session12
$space %internal conn_drop_resume12
$space %internal conn_handle_ticket, conn_offer_session
$space %internal conn_fill, conn_hs_next, conn_hs_consume, conn_send_msg
$space %internal conn_send_alert, conn_start_handshake, conn_handle_hrr
$space %internal conn_handle_server_hello, conn_install_handshake_keys
$space %internal conn_handle_ee, conn_handle_certificate
$space %internal conn_handle_cert_verify, conn_handle_finished
$space %internal conn_handle_key_update, conn_handle_alert
$space %internal conn_pre_append, conn_dispatch, conn_process_record
$space %internal conn_finished_mac, conn_fail, conn_shared_secret
$space %internal conn_post_handshake
$space %export tls_conn_new, tls_conn_free, tls_handshake
$space %export tls_read, tls_write, tls_close
$space %export tls_conn_suite, tls_conn_alpn, tls_conn_peer
$space %export tls_conn_server_name, tls_conn_resumed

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
 * TLS 1.3 client connection: record layer and handshake state machine.
 *
 * The whole thing is resumable.  Nothing blocks: when the transport has no
 * more bytes, the current step returns TLS_ERR_AGAIN and the caller calls
 * again later.  State that a step needs after a pause lives in the
 * connection, not on the stack, which is why the handshake is a switch
 * over states rather than a sequence of calls.
 *
 * Two bounds are deliberate and reported as protocol errors rather than
 * absorbed: a handshake message longer than TLS_HANDSHAKE_MAX, and a
 * record larger than a TLS record may be.  Both are what a peer controls.
 */

#include "libtls_int.h"
#include "messages_int.h"
#include "session_int.h"

#include <libcrypto.h>
#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define TLS_STATE_START			0
#define TLS_STATE_HELLO_SENT		1
#define TLS_STATE_WAIT_EE		2
#define TLS_STATE_WAIT_CERT		3
#define TLS_STATE_WAIT_CERT_VERIFY	4
#define TLS_STATE_WAIT_FINISHED		5
#define TLS_STATE_DONE			6
#define TLS_STATE_ERROR			7

/*
 * TLS 1.2 runs its own sequence after the ServerHello: the certificate,
 * the server key exchange, then whatever the server wants before
 * ServerHelloDone, and after the client's flight a ChangeCipherSpec and
 * the server's Finished.
 */
#define TLS_STATE_WAIT_12_CERT		8
#define TLS_STATE_WAIT_12_SKE		9
#define TLS_STATE_WAIT_12_DONE		10
#define TLS_STATE_WAIT_12_CCS		11
#define TLS_STATE_WAIT_12_FINISHED	12

/*
 * How long a TLS 1.2 session known only by its session id is kept.  RFC
 * 5246 gives a server no way to say, so this is the lifetime such an id
 * usually has on the server; quoting a retired one back costs a full
 * handshake and nothing else.
 */
#define TLS12_SESSION_ID_LIFETIME	300

#define TLS_ALERT_LEVEL_WARNING		1
#define TLS_ALERT_LEVEL_FATAL		2

#define TLS_ALERT_CLOSE_NOTIFY		0
#define TLS_ALERT_UNEXPECTED_MESSAGE	10
#define TLS_ALERT_BAD_RECORD_MAC	20
#define TLS_ALERT_RECORD_OVERFLOW	22
#define TLS_ALERT_HANDSHAKE_FAILURE	40
#define TLS_ALERT_ILLEGAL_PARAMETER	47
#define TLS_ALERT_DECODE_ERROR		50
#define TLS_ALERT_DECRYPT_ERROR		51
#define TLS_ALERT_PROTOCOL_VERSION	70
#define TLS_ALERT_INTERNAL_ERROR	80
#define TLS_ALERT_MISSING_EXTENSION	109
#define TLS_ALERT_UNSUPPORTED_EXTENSION	110
#define TLS_ALERT_CERTIFICATE_REQUIRED	116
#define TLS_ALERT_NO_APPLICATION_PROTOCOL 120

#define TLS_CERT_VERIFY_CONTEXT		"TLS 1.3, server CertificateVerify"
#define TLS_RESUMPTION_LABEL		"resumption"
#define TLS_RES_BINDER_LABEL		"res binder"
#define TLS_RES_MASTER_LABEL		"res master"

/* A ticket is cached for at most this long, RFC 8446 section 4.6.1. */
#define TLS_TICKET_MAX_LIFETIME		604800

#define TLS_CH1_MAX			2048
#define TLS_APP_BUF			(TLS_MAX_PLAINTEXT * 2)
#define TLS_KEY_SHARE_MAX		2

struct tls_conn {
	tls_transport_t		io;
	tls_config_t		config;
	char			server_name[256];
	const char		*alpn[TLS_ALPN_MAX];
	char			alpn_own[TLS_ALPN_MAX][TLS_ALPN_NAME_MAX];
	size_t			alpn_count;
	uint16_t		suites[TLS_KEY_SHARE_MAX + 4];
	size_t			suite_count;
	uint16_t		groups[TLS_KEY_SHARE_MAX];
	size_t			group_count;

	tls_key_schedule_t	ks;
	tls_record_keys_t	rx;
	tls_record_keys_t	tx;
	tls_record_keys_t	tx_app;
	int			have_rx;
	int			have_tx;
	int			have_rx_app;
	int			have_tx_app;
	const tls_suite_t	*suite;
	uint16_t		suite_id;

	uint8_t			random[32];
	uint8_t			session_id[TLS_SESSION_ID_MAX];
	size_t			session_id_len;
	uint8_t			hs_secret[TLS_SECRET_MAX];
	uint8_t			ap_secret[TLS_SECRET_MAX];

	uint16_t		group;
	uint8_t			our_priv[LC_CURVE25519_SCALAR_SIZE];
	size_t			our_priv_len;
	uint8_t			our_share[TLS_EC_POINT_MAX];
	size_t			our_share_len;
	uint8_t			ch1[TLS_CH1_MAX];
	size_t			ch1_len;
	int			hrr_done;
	int			transcript_live;
	uint8_t			pre[TLS_HANDSHAKE_MAX];
	size_t			pre_len;
	uint8_t			srv_hello[1024];
	size_t			srv_hello_len;
	uint8_t			rx_secret[TLS_SECRET_MAX];
	uint8_t			tx_secret[TLS_SECRET_MAX];

	uint8_t			in_raw[TLS_RECORD_HEADER_SIZE +
				    TLS_MAX_CIPHERTEXT];
	size_t			in_raw_have;
	uint8_t			plain[TLS_MAX_PLAINTEXT + 256];
	uint8_t			in_hs[TLS_HANDSHAKE_MAX];
	size_t			in_hs_len;
	size_t			in_hs_off;
	uint8_t			in_cert[TLS_HANDSHAKE_MAX];
	uint8_t			out[TLS_RECORD_HEADER_SIZE +
				    TLS_MAX_PLAINTEXT + 256];
	size_t			out_len;
	size_t			out_off;
	uint8_t			app[TLS_APP_BUF];
	size_t			app_len;
	size_t			app_off;
	uint8_t			hs_out[TLS_HANDSHAKE_MAX];
	uint8_t			msg[TLS_HANDSHAKE_MAX];

	tls_x509_cert_t		chain[TLS_X509_MAX_CHAIN];
	size_t			chain_count;
	char			negotiated_alpn[TLS_ALPN_NAME_MAX];
	int			state;
	int			close_sent;
	int			close_received;
	/*
	 * Set when the peer's own alert is what ended the connection.  A
	 * party that has received a fatal alert closes the connection; it
	 * does not answer the alert with one of its own, which would only
	 * be noise on a connection that is over.
	 */
	int			peer_alert;
	int			key_update_sent;
	int			error;

	/*
	 * Resumption: the session offered in the ClientHello, what the
	 * server did with it, and the secret the tickets it issues are
	 * derived from.
	 */
	/*
	 * TLS 1.2 state.  The master secret and the two record key sets are
	 * kept because they are derived in the middle of the flight, and the
	 * server's random and its ephemeral point are what the master secret
	 * is built from.
	 */
	uint16_t		version;
	tls_record12_keys_t	rx12;
	tls_record12_keys_t	tx12;
	uint8_t			master[TLS_MASTER_SECRET_SIZE];
	uint8_t			server_random[32];
	uint8_t			ske_point[TLS_EC_POINT_MAX];
	size_t			ske_point_len;
	uint16_t		ske_group;
	int			have_rx12;
	int			have_tx12;
	int			need_client_cert;
	int			have_ske;

	/*
	 * TLS 1.2 resumption.  A session ticket arrives either just before
	 * the server's ChangeCipherSpec in a full handshake or, when it is
	 * being renewed, after the Finished of an abbreviated one, so it is
	 * held here until the handshake ends and only then put in the
	 * cache, together with the session id the server chose.
	 */
	uint8_t			ticket12[TLS_TICKET_MAX];
	size_t			ticket12_len;
	uint8_t			srv_session_id[TLS_SESSION_ID_MAX];
	size_t			srv_session_id_len;
	uint32_t		ticket12_lifetime;
	int			have_ticket12;
	int			offered_ticket12;

	tls_session_t		session;
	uint8_t			res_master[TLS_SECRET_MAX];
	int			have_psk;
	int			offered_psk;
	int			resumed;
	int			have_res_master;
};

/*
 * Forward declarations.  The record layer and the state machine call each
 * other (queueing a record may flush, flushing may have to wait for the
 * transport, and the state machine drains records the layer handed up), so
 * the helpers are declared once here and defined below in the order that
 * reads best.
 */
static int	conn_flush(tls_conn_t *conn);
static int	conn_pre_append(tls_conn_t *conn, const void *data,
		    size_t len);
static int	conn_hs_next(tls_conn_t *conn, uint8_t *type,
		    const uint8_t **body, size_t *body_len, int may_read);
static int	conn_post_handshake(tls_conn_t *conn, int may_read);
static void	conn_hs_consume(tls_conn_t *conn, size_t total_len);
static int	conn_protect(const tls_conn_t *conn);
static int	conn_send_finished12(tls_conn_t *conn);
static int	conn_resume12(tls_conn_t *conn, const tls_suite_t *suite,
		    const tls_server_hello_t *hello);
static int	conn_handle_ticket12(tls_conn_t *conn, const uint8_t *body,
		    size_t len);
static int	conn_store_session12(tls_conn_t *conn);

static void
conn_transcript(tls_conn_t *conn, const void *data, size_t len)
{
	tls_ks_update(&conn->ks, data, len);
}

/* Generate a private key and a public key share for one group. */
static int
conn_gen_keyshare(tls_conn_t *conn, uint16_t group)
{
	size_t	i;

	conn->group = 0;
	conn->our_share_len = 0;
	if (group == TLS_GROUP_X25519) {
		if (lc_random(conn->our_priv, LC_CURVE25519_SCALAR_SIZE) != 0) {
			return (TLS_ERR_INTERNAL);
		}
		if (lc_curve25519_public(conn->our_share,
		    conn->our_priv) != 0) {
			return (TLS_ERR_CRYPTO);
		}
		conn->our_priv_len = LC_CURVE25519_SCALAR_SIZE;
		conn->our_share_len = LC_CURVE25519_POINT_SIZE;
		conn->group = group;
		return (TLS_OK);
	}
	if (group == TLS_GROUP_SECP256R1 || group == TLS_GROUP_SECP384R1) {
		size_t	field_len = group == TLS_GROUP_SECP256R1 ? 32 : 48;
		size_t	share_len = 1 + 2 * field_len;

		/*
		 * The private scalar must be in [1, n-1]; retry on a value
		 * that is not, rather than reducing it, because reducing a
		 * random 48 byte value would bias the low end.
		 */
		for (i = 0; i < 16; i++) {
			if (lc_random(conn->our_priv, field_len) != 0) {
				return (TLS_ERR_INTERNAL);
			}
			conn->our_priv_len = field_len;
			if (tls_ec_public(group, conn->our_priv, field_len,
			    conn->our_share, &share_len) == TLS_OK) {
				conn->our_share_len = share_len;
				conn->group = group;
				return (TLS_OK);
			}
		}
		return (TLS_ERR_CRYPTO);
	}
	return (TLS_ERR_UNSUPPORTED);
}

static int
conn_queue(tls_conn_t *conn, uint8_t type, const uint8_t *data, size_t len,
    int protect)
{
	size_t	off, chunk, need;
	int	ret;

	if (conn->error != TLS_OK) {
		return (conn->error);
	}
	off = 0;
	do {
		chunk = len - off;
		if (chunk > TLS_MAX_PLAINTEXT) {
			chunk = TLS_MAX_PLAINTEXT;
		}
		if (conn->version == TLS_VERSION_1_2 && conn->have_tx12) {
			uint8_t	frag[TLS_MAX_PLAINTEXT];
			size_t	frag_len;

			/*
			 * TLS 1.2 keeps the real content type in the record
			 * header and encrypts the fragment as it stands, so
			 * there is no inner type byte and no padding to
			 * strip; the length in the header is the fragment
			 * length, which AES-GCM's explicit nonce is part of.
			 */
			if (chunk > sizeof(frag)) {
				return (TLS_ERR_INTERNAL);
			}
			memcpy(frag, data + off, chunk);
			need = TLS_RECORD_HEADER_SIZE +
			    TLS_RECORD12_EXPLICIT_SIZE + chunk +
			    conn->tx12.tag_len;
			if (conn->out_len + need > sizeof(conn->out)) {
				ret = conn_flush(conn);
				if (ret != TLS_OK) {
					return (ret);
				}
			}
			frag_len = sizeof(frag);
			ret = tls_record12_seal(&conn->tx12, type, frag, chunk,
			    conn->out + conn->out_len +
			    TLS_RECORD_HEADER_SIZE, &frag_len);
			if (ret != TLS_OK) {
				return (ret);
			}
			conn->out[conn->out_len] = type;
			conn->out[conn->out_len + 1] = 0x03;
			conn->out[conn->out_len + 2] = 0x03;
			conn->out[conn->out_len + 3] =
			    (uint8_t)(frag_len >> 8);
			conn->out[conn->out_len + 4] = (uint8_t)frag_len;
			conn->out_len += TLS_RECORD_HEADER_SIZE + frag_len;
		} else if (protect) {
			uint8_t	record[TLS_MAX_PLAINTEXT + 1];
			uint8_t	tag[TLS_AEAD_TAG_MAX];

			if (chunk + 1 > sizeof(record)) {
				return (TLS_ERR_INTERNAL);
			}
			memcpy(record, data + off, chunk);
			record[chunk] = type;
			/*
			 * The plaintext is the fragment with the real content
			 * type appended, so the record carries chunk + 1
			 * bytes plus the tag.  The length in the header is
			 * what the AAD is built from, so an off by one here
			 * is not a cosmetic error: the peer would compute a
			 * different AAD and reject the record.
			 */
			need = TLS_RECORD_HEADER_SIZE + chunk + 1 +
			    conn->tx.tag_len;
			if (conn->out_len + need > sizeof(conn->out)) {
				ret = conn_flush(conn);
				if (ret != TLS_OK) {
					return (ret);
				}
			}
			conn->out[conn->out_len] = TLS_CONTENT_APPLICATION_DATA;
			conn->out[conn->out_len + 1] = 0x03;
			conn->out[conn->out_len + 2] = 0x03;
			conn->out[conn->out_len + 3] =
			    (uint8_t)((chunk + 1 + conn->tx.tag_len) >> 8);
			conn->out[conn->out_len + 4] =
			    (uint8_t)(chunk + 1 + conn->tx.tag_len);
			ret = tls_record_seal(&conn->tx,
			    TLS_CONTENT_APPLICATION_DATA, record, chunk + 1,
			    conn->out + conn->out_len + TLS_RECORD_HEADER_SIZE,
			    tag);
			if (ret != TLS_OK) {
				return (ret);
			}
			memcpy(conn->out + conn->out_len +
			    TLS_RECORD_HEADER_SIZE + chunk + 1, tag,
			    conn->tx.tag_len);
			conn->out_len += need;
		} else {
			need = TLS_RECORD_HEADER_SIZE + chunk;
			if (conn->out_len + need > sizeof(conn->out)) {
				ret = conn_flush(conn);
				if (ret != TLS_OK) {
					return (ret);
				}
			}
			conn->out[conn->out_len] = type;
			conn->out[conn->out_len + 1] = 0x03;
			conn->out[conn->out_len + 2] = 0x03;
			conn->out[conn->out_len + 3] = (uint8_t)(chunk >> 8);
			conn->out[conn->out_len + 4] = (uint8_t)chunk;
			memcpy(conn->out + conn->out_len + TLS_RECORD_HEADER_SIZE,
			    data + off, chunk);
			conn->out_len += need;
		}
		off += chunk;
	} while (off < len);
	return (TLS_OK);
}

static int
conn_flush(tls_conn_t *conn)
{
	int	moved;

	while (conn->out_off < conn->out_len) {
		moved = conn->io.write(conn->io.ctx, conn->out + conn->out_off,
		    conn->out_len - conn->out_off);
		if (moved == TLS_ERR_AGAIN) {
			return (TLS_ERR_AGAIN);
		}
		if (moved <= 0) {
			return (moved < 0 ? moved : TLS_ERR_IO);
		}
		conn->out_off += (size_t)moved;
	}
	conn->out_len = 0;
	conn->out_off = 0;
	return (TLS_OK);
}

static void
conn_send_alert(tls_conn_t *conn, uint8_t level, uint8_t description)
{
	uint8_t	alert[2];

	alert[0] = level;
	alert[1] = description;
	(void)conn_queue(conn, TLS_CONTENT_ALERT, alert, sizeof(alert),
	    conn_protect(conn));
	(void)conn_flush(conn);
}

/*
 * Whether an outgoing record has to be protected yet.  The two versions
 * keep their keys in different places and switch them on at different
 * moments, so this is asked rather than assumed: in TLS 1.2 the write keys
 * come alive when the client's Finished is sent, in TLS 1.3 when the
 * handshake keys are installed.
 */
static int
conn_protect(const tls_conn_t *conn)
{
	if (conn->version == TLS_VERSION_1_2) {
		return (conn->have_tx12);
	}
	return (conn->have_tx);
}

/*
 * The protocol versions this connection may use.  Zero in the
 * configuration means the default end of the range, so a caller that says
 * nothing gets a client that offers TLS 1.3 and accepts TLS 1.2.
 */
static void
conn_versions(const tls_conn_t *conn, uint16_t *min, uint16_t *max)
{
	*min = conn->config.min_version != 0 ? conn->config.min_version :
	    TLS_VERSION_1_2;
	*max = conn->config.max_version != 0 ? conn->config.max_version :
	    TLS_VERSION_1_3;
}

static int
conn_send_msg(tls_conn_t *conn, uint8_t type, const uint8_t *body,
    size_t body_len)
{
	tls_writer_t	w;
	size_t		msg_len;
	int		ret;

	tls_w_init(&w, conn->msg, sizeof(conn->msg));
	tls_hs_write(&w, type, body, body_len);
	if (tls_woverflow(&w)) {
		return (TLS_ERR_NOMEM);
	}
	msg_len = w.len;
	conn_transcript(conn, conn->msg, msg_len);
	ret = conn_queue(conn, TLS_CONTENT_HANDSHAKE, conn->msg, msg_len,
	    conn_protect(conn));
	return (ret);
}

/*
 * The obfuscated age of a ticket is its real age in milliseconds plus the
 * offset the server chose when it issued it, modulo 2^32 (RFC 8446
 * section 4.2.11.1).  The offset is what keeps an age from identifying
 * the client across connections, and it is added in 32 bits because that
 * is the width of the field.
 */
static uint32_t
conn_psk_age(const tls_conn_t *conn)
{
	int64_t	age;

	age = conn->config.now - conn->session.received_at;
	if (age < 0) {
		age = 0;
	}
	age *= 1000;
	if (age > (int64_t)0xffffffff) {
		age = (int64_t)0xffffffff;
	}
	return ((uint32_t)age + conn->session.age_add);
}

/*
 * The key the binder is computed under.  The early secret is extracted
 * from the PSK, Derive-Secret with the label "res binder" over an empty
 * transcript gives the binder key, and that key is then run through the
 * same "finished" expansion the Finished message uses, because a binder
 * is computed exactly like a Finished (RFC 8446 sections 4.2.11.2 and
 * 4.4.4).  Skipping that last expansion produces a binder that looks
 * random and verifies nowhere.
 */
static int
conn_binder_key(const tls_conn_t *conn, uint8_t *out, size_t hash_len)
{
	tls_transcript_t	empty;
	uint8_t			early[TLS_SECRET_MAX];
	uint8_t			zeros[TLS_SECRET_MAX];
	uint8_t			binder_key[TLS_SECRET_MAX];
	uint8_t			empty_hash[LC_SHA512_DIGEST_SIZE];
	const tls_hash_ops_t	*ops;
	int			ret;

	if (conn->session.psk_len == 0 ||
	    conn->session.psk_len > TLS_SECRET_MAX) {
		return (TLS_ERR_INVAL);
	}
	ops = tls_hash_ops(conn->session.hash);
	if (ops == NULL || hash_len != ops->digest_len ||
	    hash_len > TLS_SECRET_MAX) {
		return (TLS_ERR_INTERNAL);
	}
	memset(zeros, 0, hash_len);
	if (ops->extract(early, zeros, hash_len, conn->session.psk,
	    conn->session.psk_len) != 0) {
		return (TLS_ERR_CRYPTO);
	}
	tls_transcript_init(&empty, conn->session.hash);
	ret = tls_transcript_hash(&empty, empty_hash);
	if (ret == TLS_OK) {
		ret = tls_derive_secret(conn->session.hash, binder_key, early,
		    TLS_RES_BINDER_LABEL, empty_hash);
	}
	if (ret == TLS_OK) {
		ret = tls_hkdf_expand_label(conn->session.hash, out, hash_len,
		    binder_key, "finished", NULL, 0);
	}
	lc_wipe(early, sizeof(early));
	lc_wipe(binder_key, sizeof(binder_key));
	lc_wipe(empty_hash, sizeof(empty_hash));
	return (ret);
}

/*
 * Build one ClientHello, handshake header included, and report its
 * length.  The same routine serves the first ClientHello and the one that
 * follows a HelloRetryRequest: a binder covers a prefix of the message it
 * sits in, so after a retry it is recomputed over the new message rather
 * than carried over (RFC 8446 section 4.1.4).
 */
static int
conn_build_ch(tls_conn_t *conn, const uint8_t *cookie, size_t cookie_len,
    uint8_t *buf, size_t cap, size_t *out_len)
{
	tls_ch_params_t		params;
	tls_writer_t		w;
	tls_transcript_t	prefix;
	const tls_hash_ops_t	*ops;
	const uint8_t		*keys[TLS_KEY_SHARE_MAX];
	size_t			key_lens[TLS_KEY_SHARE_MAX];
	size_t			binder_off, hash_len, i;
	uint8_t			binder[TLS_SECRET_MAX];
	uint8_t			binder_key[TLS_SECRET_MAX];
	uint8_t			digest[LC_SHA512_DIGEST_SIZE];
	int			ret;

	for (i = 0; i < TLS_KEY_SHARE_MAX; i++) {
		keys[i] = NULL;
		key_lens[i] = 0;
	}
	keys[0] = conn->our_share;
	key_lens[0] = conn->our_share_len;
	memset(&params, 0, sizeof(params));
	params.random = conn->random;
	params.session_id = conn->session_id;
	params.session_id_len = conn->session_id_len;
	params.groups = conn->groups;
	params.group_count = conn->group_count;
	params.keys = keys;
	params.key_lens = key_lens;
	params.cookie = cookie;
	params.cookie_len = cookie_len;
	conn_versions(conn, &params.min_version, &params.max_version);
	if (conn->have_psk && params.max_version >= TLS_VERSION_1_3 &&
	    params.min_version <= TLS_VERSION_1_3) {
		params.psk_ticket = conn->session.ticket;
		params.psk_ticket_len = conn->session.ticket_len;
		params.psk_age = conn_psk_age(conn);
		params.psk_hash = conn->session.hash;
	}
	if (conn->have_ticket12 && conn->session.ticket_len > 0) {
		params.ticket12 = conn->session.ticket;
		params.ticket12_len = conn->session.ticket_len;
	}
	binder_off = 0;
	tls_w_init(&w, buf, cap);
	tls_w8(&w, TLS_HS_CLIENT_HELLO);
	tls_w24(&w, 0);
	ret = tls_build_client_hello(&w, &conn->config, &params, &binder_off);
	if (ret != TLS_OK) {
		return (ret);
	}
	if (tls_woverflow(&w)) {
		return (TLS_ERR_NOMEM);
	}
	tls_wpatch24(&w, 1);
	if (binder_off == 0) {
		*out_len = w.len;
		return (TLS_OK);
	}
	hash_len = tls_hash_len(conn->session.hash);
	ops = tls_hash_ops(conn->session.hash);
	if (ops == NULL || hash_len == 0 ||
	    binder_off + 3 + hash_len > w.len) {
		return (TLS_ERR_INTERNAL);
	}
	ret = conn_binder_key(conn, binder_key, hash_len);
	if (ret != TLS_OK) {
		return (ret);
	}
	/*
	 * The binder is an HMAC over the hash of the truncated ClientHello
	 * keyed by the binder key, which is the same as HKDF-Extract with
	 * the binder key as salt and that hash as the input keying
	 * material.
	 */
	tls_transcript_init(&prefix, conn->session.hash);
	tls_transcript_update(&prefix, buf, binder_off);
	ret = tls_transcript_hash(&prefix, digest);
	if (ret == TLS_OK &&
	    ops->extract(binder, binder_key, hash_len, digest, hash_len) != 0) {
		ret = TLS_ERR_CRYPTO;
	}
	lc_wipe(binder_key, sizeof(binder_key));
	lc_wipe(digest, sizeof(digest));
	if (ret != TLS_OK) {
		return (ret);
	}
	memcpy(buf + binder_off + 3, binder, hash_len);
	lc_wipe(binder, sizeof(binder));
	*out_len = w.len;
	return (TLS_OK);
}

/*
 * Send a handshake message that is already complete, header and all.  The
 * ClientHello is built that way because its own bytes are what the PSK
 * binder hashes before the message goes out.
 */
static int
conn_send_raw(tls_conn_t *conn, const uint8_t *msg, size_t len)
{
	conn_transcript(conn, msg, len);
	return (conn_queue(conn, TLS_CONTENT_HANDSHAKE, msg, len,
	    conn->have_tx));
}

/*
 * Adopt a cached ticket for this name and protocol, if there is one.  No
 * ticket is offered when there is no cache, when the entry is missing or
 * past its lifetime, or when the ALPN does not match: the handshake then
 * starts from scratch, which is always a correct outcome and never an
 * error the caller has to handle.
 */
static void
conn_offer_session(tls_conn_t *conn)
{
	if (conn->config.cache == NULL) {
		return;
	}
	if (!tls_session_cache_lookup(conn->config.cache, conn->server_name,
	    conn->alpn, conn->alpn_count, conn->config.now, &conn->session)) {
		return;
	}
	if (conn->session.psk_len > TLS_SECRET_MAX ||
	    conn->session.ticket_len > TLS_TICKET_MAX ||
	    conn->session.session_id_len > TLS_SESSION_ID_MAX ||
	    tls_suite_find(conn->session.suite) == NULL ||
	    tls_hash_ops(conn->session.hash) == NULL) {
		return;
	}
	if (conn->session.version == TLS_VERSION_1_2) {
		/*
		 * A TLS 1.2 session is resumed with the master secret it
		 * was created with, which is offered implicitly and never
		 * travels: the server either unseals it from the ticket or
		 * looks it up under the session id.
		 *
		 * A ticket is presented under a session id this client
		 * picks now, and the server answers with the same id when
		 * it accepts the ticket (RFC 5077 section 3.4); that echo
		 * is the only unambiguous signal, because a server that
		 * rejects the ticket and starts a full handshake answers
		 * with an id of its own.  A session with no ticket is the
		 * other way round: the id the server chose *is* the key,
		 * so it is quoted back verbatim.
		 */
		if (conn->session.ticket_len > 0) {
			conn->have_ticket12 = 1;
			return;
		}
		if (conn->session.session_id_len > 0) {
			memcpy(conn->session_id, conn->session.session_id,
			    conn->session.session_id_len);
			conn->session_id_len = conn->session.session_id_len;
			conn->have_ticket12 = 1;
		}
		return;
	}
	if (conn->session.psk_len == 0 || conn->session.ticket_len == 0 ||
	    conn->session.psk_len > TLS_SECRET_MAX) {
		return;
	}
	conn->have_psk = 1;
}

static int
conn_start_handshake(tls_conn_t *conn)
{
	size_t	len;
	int	ret;

	/*
	 * One key share for the most preferred group, with every group
	 * listed as supported: a server that wants another one answers
	 * with HelloRetryRequest, which is exactly what it is for, and the
	 * client then holds a single private key instead of a table of
	 * them with the risk of using the wrong one.
	 */
	ret = conn_gen_keyshare(conn, conn->groups[0]);
	if (ret != TLS_OK) {
		return (ret);
	}
	ret = conn_build_ch(conn, NULL, 0, conn->ch1, sizeof(conn->ch1),
	    &len);
	if (ret != TLS_OK) {
		return (ret);
	}
	conn->ch1_len = len;
	conn->offered_psk = conn->have_psk;
	conn->offered_ticket12 = conn->have_ticket12;
	if (conn->transcript_live) {
		conn_transcript(conn, conn->ch1, conn->ch1_len);
	} else {
		ret = conn_pre_append(conn, conn->ch1, conn->ch1_len);
		if (ret != TLS_OK) {
			return (ret);
		}
	}
	ret = conn_queue(conn, TLS_CONTENT_HANDSHAKE, conn->ch1,
	    conn->ch1_len, 0);
	if (ret != TLS_OK) {
		return (ret);
	}
	conn->state = TLS_STATE_HELLO_SENT;
	return (conn_flush(conn));
}

static int
conn_pre_append(tls_conn_t *conn, const void *data, size_t len)
{
	if (conn->pre_len + len > sizeof(conn->pre)) {
		return (TLS_ERR_PROTO);
	}
	memcpy(conn->pre + conn->pre_len, data, len);
	conn->pre_len += len;
	return (TLS_OK);
}

/*
 * Finished verify_data: HMAC over the transcript hash with the finished
 * key, which is the traffic secret expanded under the label "finished"
 * (RFC 8446 sections 4.4.4 and 7.1).
 */
static int
conn_finished_mac(tls_conn_t *conn, const uint8_t *secret,
    const uint8_t *transcript_hash, uint8_t *out)
{
	uint8_t	key[TLS_SECRET_MAX];
	size_t	len;
	int	ret;

	len = tls_hash_len(conn->ks.hash);
	ret = tls_hkdf_expand_label(conn->ks.hash, key, len, secret,
	    "finished", NULL, 0);
	if (ret != TLS_OK) {
		return (ret);
	}
	if (conn->ks.hash == TLS_HASH_SHA256) {
		lc_hmac_sha256(key, len, transcript_hash, len, out);
	} else if (conn->ks.hash == TLS_HASH_SHA384) {
		lc_hmac_sha384(key, len, transcript_hash, len, out);
	} else {
		lc_wipe(key, sizeof(key));
		return (TLS_ERR_UNSUPPORTED);
	}
	lc_wipe(key, sizeof(key));
	return (TLS_OK);
}

static int
conn_fail(tls_conn_t *conn, int err, uint8_t description)
{
	if (err != TLS_ERR_AGAIN && err != TLS_OK) {
		if (!conn->peer_alert) {
			conn_send_alert(conn, TLS_ALERT_LEVEL_FATAL,
			    description);
		}
		conn->state = TLS_STATE_ERROR;
		conn->error = err;
	}
	return (err);
}

/*
 * The (EC)DHE shared secret.  X25519 output that is all zero means the
 * peer sent a low order point, which produces a shared secret the peer
 * could predict; it is refused rather than used (RFC 7748 section 6.1).
 */
static int
conn_shared_secret(tls_conn_t *conn, const tls_server_hello_t *hello,
    uint8_t *out, size_t *out_len)
{
	size_t	i;
	int	zero;

	if (conn->group == TLS_GROUP_X25519) {
		if (hello->key_share_len != LC_CURVE25519_POINT_SIZE) {
			return (TLS_ERR_PROTO);
		}
		if (lc_curve25519(out, conn->our_priv,
		    hello->key_share) != 0) {
			return (TLS_ERR_CRYPTO);
		}
		zero = 1;
		for (i = 0; i < LC_CURVE25519_POINT_SIZE; i++) {
			if (out[i] != 0) {
				zero = 0;
			}
		}
		if (zero) {
			return (TLS_ERR_CRYPTO);
		}
		*out_len = LC_CURVE25519_POINT_SIZE;
		return (TLS_OK);
	}
	if (conn->group == TLS_GROUP_SECP256R1 ||
	    conn->group == TLS_GROUP_SECP384R1) {
		return (tls_ecdh(conn->group, conn->our_priv,
		    conn->our_priv_len, hello->key_share,
		    hello->key_share_len, out, out_len));
	}
	return (TLS_ERR_UNSUPPORTED);
}

static int
conn_install_handshake_keys(tls_conn_t *conn, const tls_server_hello_t *hello)
{
	uint8_t	shared[TLS_EC_POINT_MAX];
	uint8_t	server_secret[TLS_SECRET_MAX];
	uint8_t	client_secret[TLS_SECRET_MAX];
	size_t	shared_len;
	int	ret;

	shared_len = 0;
	ret = conn_shared_secret(conn, hello, shared, &shared_len);
	if (ret != TLS_OK) {
		return (ret);
	}
	/*
	 * With a resumption ticket the early secret is extracted from the
	 * PSK the server accepted instead of from nothing, which is the
	 * only difference between a resumed and a full handshake from here
	 * on (RFC 8446 section 7.1).
	 */
	if (conn->resumed) {
		ret = tls_ks_early(&conn->ks, conn->session.psk,
		    conn->session.psk_len);
	} else {
		ret = tls_ks_early(&conn->ks, NULL, 0);
	}
	if (ret == TLS_OK) {
		ret = tls_ks_handshake(&conn->ks, shared, shared_len);
	}
	if (ret == TLS_OK) {
		ret = tls_ks_handshake_traffic(&conn->ks, "c hs traffic",
		    client_secret);
	}
	if (ret == TLS_OK) {
		ret = tls_ks_handshake_traffic(&conn->ks, "s hs traffic",
		    server_secret);
	}
	if (ret == TLS_OK) {
		ret = tls_record_keys_init(&conn->tx, conn->suite,
		    client_secret);
	}
	if (ret == TLS_OK) {
		ret = tls_record_keys_init(&conn->rx, conn->suite,
		    server_secret);
	}
	if (ret == TLS_OK) {
		memcpy(conn->tx_secret, client_secret, sizeof(conn->tx_secret));
		memcpy(conn->rx_secret, server_secret, sizeof(conn->rx_secret));
		conn->have_tx = 1;
		conn->have_rx = 1;
	}
	lc_wipe(shared, sizeof(shared));
	lc_wipe(server_secret, sizeof(server_secret));
	lc_wipe(client_secret, sizeof(client_secret));
	return (ret);
}

/*
 * HelloRetryRequest: the transcript is restarted around a message_hash of
 * the first ClientHello, the requested group's key share is generated and
 * a second ClientHello goes out (RFC 8446 section 4.1.4).  Only one
 * retry is allowed, and the requested group must be one we offered.
 */
static int
conn_handle_hrr(tls_conn_t *conn, const tls_server_hello_t *hello)
{
	uint8_t		digest[LC_SHA512_DIGEST_SIZE];
	uint8_t		wrapper[4 + LC_SHA512_DIGEST_SIZE];
	tls_transcript_t	scratch;
	size_t		ch_len, i, found;
	int		ret;

	if (conn->hrr_done) {
		return (TLS_ERR_PROTO);
	}
	if (conn->suite != NULL) {
		return (TLS_ERR_PROTO);
	}
	conn->hrr_done = 1;
	conn->suite = tls_suite_find(hello->suite);
	if (conn->suite == NULL) {
		return (TLS_ERR_UNSUPPORTED);
	}
	if (conn->have_psk && conn->suite->hash != conn->session.hash) {
		/*
		 * A ticket may only be resumed under a suite with the same
		 * hash, because the binder and the early secret are tied to
		 * it (RFC 8446 section 4.2.11).
		 */
		return (TLS_ERR_PROTO);
	}
	found = 0;
	for (i = 0; i < conn->group_count; i++) {
		if (conn->groups[i] == hello->key_share_group) {
			found = 1;
		}
	}
	if (!found) {
		return (TLS_ERR_PROTO);
	}
	ret = conn_gen_keyshare(conn, hello->key_share_group);
	if (ret != TLS_OK) {
		return (ret);
	}
	/*
	 * Transcript-Hash(CH1, HRR, ...) replaces CH1 with a message_hash
	 * of CH1 under the suite's hash, which is why the suite has to be
	 * taken from the HelloRetryRequest itself.
	 */
	tls_ks_init(&conn->ks, conn->suite->hash);
	tls_transcript_init(&scratch, conn->suite->hash);
	tls_transcript_update(&scratch, conn->ch1, conn->ch1_len);
	if (tls_transcript_hash(&scratch, digest) != TLS_OK) {
		return (TLS_ERR_CRYPTO);
	}
	lc_wipe(&scratch, sizeof(scratch));
	wrapper[0] = TLS_HS_MESSAGE_HASH;
	wrapper[1] = 0;
	wrapper[2] = 0;
	wrapper[3] = (uint8_t)tls_hash_len(conn->suite->hash);
	memcpy(wrapper + 4, digest, tls_hash_len(conn->suite->hash));
	conn->pre_len = 0;
	ret = conn_pre_append(conn, wrapper,
	    4 + tls_hash_len(conn->suite->hash));
	if (ret != TLS_OK) {
		return (ret);
	}
	ret = conn_pre_append(conn, conn->srv_hello, conn->srv_hello_len);
	if (ret != TLS_OK) {
		return (ret);
	}
	/* Feed what is buffered and go live. */
	ret = tls_ks_early(&conn->ks, NULL, 0);
	if (ret != TLS_OK) {
		return (ret);
	}
	conn_transcript(conn, conn->pre, conn->pre_len);
	conn->pre_len = 0;
	conn->transcript_live = 1;
	ret = conn_build_ch(conn, hello->cookie, hello->cookie_len,
	    conn->hs_out, sizeof(conn->hs_out), &ch_len);
	if (ret != TLS_OK) {
		return (ret);
	}
	ret = conn_send_raw(conn, conn->hs_out, ch_len);
	if (ret != TLS_OK) {
		return (ret);
	}
	conn->state = TLS_STATE_HELLO_SENT;
	return (conn_flush(conn));
}

static int
conn_handle_server_hello(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	tls_server_hello_t	hello;
	const tls_suite_t	*offered;
	size_t			i;
	uint16_t		min_version, max_version;
	int			resumed, ret;

	ret = tls_parse_server_hello(body, len, &hello);
	if (ret != TLS_OK) {
		return (ret);
	}
	if (hello.hrr) {
		return (conn_handle_hrr(conn, &hello));
	}
	conn_versions(conn, &min_version, &max_version);
	if (hello.version < min_version || hello.version > max_version) {
		/*
		 * A version this client was told not to use, or one it
		 * never offered, is a protocol error rather than something
		 * to fall back from.
		 */
		return (TLS_ERR_PROTO);
	}
	/*
	 * Two versions can come back.  A TLS 1.3 ServerHello names 1.3 in
	 * supported_versions and echoes the session id this client sent,
	 * which is a middlebox compatibility check; a TLS 1.2 one leaves
	 * the legacy version field at 0x0303 and answers with a session id
	 * of its own, which is what session resumption there is keyed on.
	 */
	if (hello.version == TLS_VERSION_1_3) {
		if (hello.selected_version != TLS_VERSION_1_3 ||
		    hello.session_id_len != conn->session_id_len ||
		    memcmp(hello.session_id, conn->session_id,
		    conn->session_id_len) != 0) {
			return (TLS_ERR_PROTO);
		}
	} else if (hello.version != TLS_VERSION_1_2) {
		return (TLS_ERR_PROTO);
	}
	offered = tls_suite_find(hello.suite);
	if (offered == NULL) {
		return (TLS_ERR_PROTO);
	}
	for (i = 0; i < conn->suite_count; i++) {
		if (conn->suites[i] == hello.suite) {
			break;
		}
	}
	if (i == conn->suite_count) {
		return (TLS_ERR_PROTO);	/* a suite we never offered */
	}
	if (conn->suite != NULL && conn->suite->id != hello.suite) {
		return (TLS_ERR_PROTO);	/* changed since the retry */
	}
	conn->suite = offered;
	conn->suite_id = offered->id;
	conn->version = hello.version;
	if (hello.version == TLS_VERSION_1_2) {
		/*
		 * A TLS 1.2 suite, chosen from the ones offered.  A full
		 * handshake has to echo extended_master_secret: it is what
		 * binds the master secret to the transcript and closes the
		 * triple handshake attack.  An abbreviated one does not:
		 * the master secret is the one of the session being
		 * resumed, so there is nothing to re-derive, and RFC 7627
		 * section 5.3 explicitly allows a server to leave the
		 * extension out when it resumes.
		 */
		if (offered->version != TLS_VERSION_1_2) {
			return (TLS_ERR_PROTO);
		}
		resumed = 0;
		if (conn->offered_ticket12) {
			/*
			 * The session id this client put in the
			 * ClientHello coming back unchanged is what says
			 * the server took the ticket (RFC 5077 section
			 * 3.4).  An empty session_ticket extension says
			 * the same thing, and is sent when the server
			 * renews the ticket as well.
			 */
			if (hello.have_session_ticket) {
				resumed = 1;
			} else if (conn->session_id_len > 0 &&
			    hello.session_id_len == conn->session_id_len &&
			    memcmp(hello.session_id, conn->session_id,
			    hello.session_id_len) == 0) {
				resumed = 1;
			}
		}
		if (!resumed && !hello.have_ems) {
			return (TLS_ERR_PROTO);
		}
		memcpy(conn->server_random, hello.random, 32);
		if (!conn->transcript_live) {
			tls_ks_init(&conn->ks, offered->hash);
			conn_transcript(conn, conn->pre, conn->pre_len);
			conn->pre_len = 0;
			conn->transcript_live = 1;
		}
		conn_transcript(conn, body - 4, len + 4);
		if (resumed) {
			return (conn_resume12(conn, offered, &hello));
		}
		if (hello.session_id_len > sizeof(conn->srv_session_id)) {
			return (TLS_ERR_PROTO);
		}
		memcpy(conn->srv_session_id, hello.session_id,
		    hello.session_id_len);
		conn->srv_session_id_len = hello.session_id_len;
		conn->state = TLS_STATE_WAIT_12_CERT;
		return (TLS_OK);
	}
	if (offered->version != TLS_VERSION_1_3) {
		return (TLS_ERR_PROTO);
	}
	conn->ks.hash = offered->hash;
	/*
	 * A ticket is resumed only if the server picked the one identity
	 * this client offered, under a suite with the same hash.  A server
	 * that ignored the ticket is not an error: the handshake continues
	 * as a full one, and the ticket is dropped because it has been
	 * rejected once already.
	 */
	if (hello.have_psk) {
		if (!conn->offered_psk || hello.selected_psk != 0 ||
		    offered->hash != conn->session.hash) {
			return (TLS_ERR_PROTO);
		}
		conn->resumed = 1;
	} else if (conn->offered_psk) {
		conn->have_psk = 0;
		lc_wipe(&conn->session, sizeof(conn->session));
	}
	if (!conn->transcript_live) {
		/*
		 * Without a retry the suite is known only now, so the
		 * transcript starts here: CH1 (buffered) followed by this
		 * ServerHello.
		 */
		tls_ks_init(&conn->ks, offered->hash);
		conn_transcript(conn, conn->pre, conn->pre_len);
		conn->pre_len = 0;
		conn->transcript_live = 1;
	}
	conn_transcript(conn, body - 4, len + 4);
	if (hello.key_share_group != conn->group) {
		return (TLS_ERR_PROTO);
	}
	ret = conn_install_handshake_keys(conn, &hello);
	if (ret != TLS_OK) {
		return (ret);
	}
	conn->state = TLS_STATE_WAIT_EE;
	return (TLS_OK);
}

static int
conn_handle_ee(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	tls_parsed_ee_t	ee;
	int		ret;

	ret = tls_parse_encrypted_extensions(body, len, &ee);
	if (ret != TLS_OK) {
		return (ret);
	}
	conn_transcript(conn, body - 4, len + 4);
	if (ee.have_alpn) {
		(void)memcpy(conn->negotiated_alpn, ee.alpn,
		    sizeof(conn->negotiated_alpn));
	} else if (conn->alpn_count > 0) {
		/*
		 * ALPN was offered and the server did not choose a protocol.
		 * RFC 7301 leaves this to the client: a server that speaks
		 * the default protocol is perfectly usable, so the handshake
		 * continues and tls_conn_alpn() reports that nothing was
		 * negotiated.  A caller that cannot work without ALPN checks
		 * that itself, which is where the policy belongs.
		 */
		conn->negotiated_alpn[0] = '\0';
	}
	if (conn->resumed && strcmp(conn->negotiated_alpn,
	    conn->session.alpn) != 0) {
		/*
		 * A resumed ticket is bound to the protocol it was issued
		 * for, so a server that resumes it under another one would
		 * be handing that PSK to a different protocol (RFC 8446
		 * section 4.2.11).
		 */
		lc_wipe(&conn->session, sizeof(conn->session));
		return (TLS_ERR_PROTO);
	}
	/*
	 * A resumed handshake authenticates with the PSK, so there is
	 * nothing between EncryptedExtensions and the server's Finished
	 * (RFC 8446 section 2.2).
	 */
	conn->state = conn->resumed ? TLS_STATE_WAIT_FINISHED :
	    TLS_STATE_WAIT_CERT;
	return (TLS_OK);
}


/*
 * The TLS 1.2 Certificate message: a plain list of certificates.  The leaf
 * comes first and the rest is the chain, exactly as in TLS 1.3, but the
 * encoding is the older one.
 */
static int
conn_handle_certificate12(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	tls_reader_t	r;
	uint32_t	list_len;
	const uint8_t	*der;
	size_t		der_len;
	int		ret;

	if (len > sizeof(conn->in_cert)) {
		return (TLS_ERR_PROTO);
	}
	memcpy(conn->in_cert, body, len);
	tls_r_init(&r, conn->in_cert, len);
	list_len = tls_r24(&r);
	if (tls_rfailed(&r) || (size_t)list_len != tls_rleft(&r)) {
		return (TLS_ERR_PROTO);
	}
	conn->chain_count = 0;
	while (conn->chain_count < TLS_X509_MAX_CHAIN) {
		ret = tls_cert12_next(&r, &der, &der_len);
		if (ret != TLS_OK) {
			return (ret);
		}
		if (der == NULL) {
			break;
		}
		ret = tls_x509_parse(der, der_len,
		    &conn->chain[conn->chain_count]);
		if (ret != TLS_OK) {
			return (TLS_ERR_CERT);
		}
		conn->chain_count++;
	}
	if (conn->chain_count == 0) {
		return (TLS_ERR_CERT);
	}
	conn_transcript(conn, body - 4, len + 4);
	conn->state = TLS_STATE_WAIT_12_SKE;
	return (TLS_OK);
}

/*
 * ServerKeyExchange: the server's ephemeral point and its signature.  The
 * curve has to be one that was offered, and the signature has to verify
 * under the certificate that was just sent, which is what ties the
 * ephemeral exchange to the identity.
 */
static int
conn_handle_ske12(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	tls12_ske_t	ske;
	size_t		i, found;
	int		ret;

	if (conn->chain_count == 0) {
		return (TLS_ERR_PROTO);
	}
	ret = tls12_parse_ske(body, len, &ske);
	if (ret != TLS_OK) {
		return (ret);
	}
	found = 0;
	for (i = 0; i < conn->group_count; i++) {
		if (conn->groups[i] == ske.group) {
			found = 1;
		}
	}
	if (!found || ske.group != conn->group) {
		/* The point must be on the curve the key exchange uses. */
		return (TLS_ERR_PROTO);
	}
	ret = tls12_ske_verify(&conn->chain[0], &ske, conn->random,
	    conn->server_random);
	if (ret != TLS_OK) {
		return (TLS_ERR_CERT);
	}
	if (ske.point_len > sizeof(conn->ske_point)) {
		return (TLS_ERR_PROTO);
	}
	memcpy(conn->ske_point, ske.point, ske.point_len);
	conn->ske_point_len = ske.point_len;
	conn->ske_group = ske.group;
	conn->have_ske = 1;
	conn_transcript(conn, body - 4, len + 4);
	conn->state = TLS_STATE_WAIT_12_DONE;
	return (TLS_OK);
}

/*
 * The client's half of a TLS 1.2 key exchange: ClientKeyExchange, then the
 * master secret and the key block, then ChangeCipherSpec and Finished.
 *
 * The order matters.  The extended master secret is the hash of every
 * handshake message up to and including ClientKeyExchange, so it is taken
 * after that message has gone into the transcript and before the Finished
 * is computed over the same transcript.
 */
static int
conn_send_client_flight12(tls_conn_t *conn)
{
	uint8_t	exchange[1 + TLS_EC_POINT_MAX];
	uint8_t	premaster[TLS_EC_POINT_MAX];
	uint8_t	session_hash[LC_SHA512_DIGEST_SIZE];
	size_t	premaster_len, hash_len;
	uint16_t hash;
	int	ret;

	hash = conn->suite->hash;
	hash_len = tls_hash_len(hash);
	if (conn->our_share_len == 0 || conn->our_share_len > 255 ||
	    hash_len == 0 || hash_len > sizeof(session_hash)) {
		return (TLS_ERR_INTERNAL);
	}
	exchange[0] = (uint8_t)conn->our_share_len;
	memcpy(exchange + 1, conn->our_share, conn->our_share_len);
	ret = conn_send_msg(conn, TLS_HS_CLIENT_KEY_EXCHANGE, exchange,
	    1 + conn->our_share_len);
	if (ret != TLS_OK) {
		return (ret);
	}

	premaster_len = sizeof(premaster);
	ret = tls_ecdh(conn->ske_group, conn->our_priv, conn->our_priv_len,
	    conn->ske_point, conn->ske_point_len, premaster, &premaster_len);
	if (ret != TLS_OK) {
		lc_wipe(premaster, sizeof(premaster));
		return (ret);
	}
	ret = tls_ks_hash(&conn->ks, session_hash);
	if (ret == TLS_OK) {
		ret = tls12_derive(hash, conn->suite, premaster,
		    premaster_len, conn->random, conn->server_random,
		    session_hash, hash_len, conn->master, &conn->tx12,
		    &conn->rx12);
	}
	if (ret != TLS_OK) {
		lc_wipe(premaster, sizeof(premaster));
		return (ret);
	}

	lc_wipe(premaster, sizeof(premaster));
	ret = conn_send_finished12(conn);
	if (ret != TLS_OK) {
		return (ret);
	}
	conn->state = TLS_STATE_WAIT_12_CCS;
	return (conn_flush(conn));
}

/*
 * The client's Finished over whatever the transcript holds at the moment
 * it is called, preceded by the ChangeCipherSpec that switches the write
 * keys on: in a full handshake that is everything through ClientKeyExchange,
 * in a resumed one the two hellos and the server's Finished.  The order
 * matters in both cases -- ChangeCipherSpec is in the clear and belongs to
 * no transcript, and the Finished that follows it is the first record the
 * new keys protect.
 */
static int
conn_send_finished12(tls_conn_t *conn)
{
	uint8_t	transcript[LC_SHA512_DIGEST_SIZE];
	uint8_t	verify[TLS_VERIFY_DATA_SIZE];
	uint8_t	ccs = 1;
	int	ret;

	ret = tls_ks_hash(&conn->ks, transcript);
	if (ret == TLS_OK) {
		ret = tls12_verify_data(conn->suite->hash, verify,
		    conn->master, "client finished", transcript);
	}
	if (ret != TLS_OK) {
		return (ret);
	}
	ret = conn_queue(conn, TLS_CONTENT_CHANGE_CIPHER_SPEC, &ccs, 1, 0);
	if (ret != TLS_OK) {
		return (ret);
	}
	conn->have_tx12 = 1;
	return (conn_send_msg(conn, TLS_HS_FINISHED, verify,
	    sizeof(verify)));
}

/*
 * The server's Finished closes a TLS 1.2 handshake.  Its verify_data covers
 * every handshake message up to and including the client's Finished, which
 * is what the transcript holds by the time this runs.
 */
static int
conn_handle_finished12(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	uint8_t	transcript[LC_SHA512_DIGEST_SIZE];
	uint8_t	expected[12];
	uint16_t hash;
	int	ret;

	if (len != sizeof(expected)) {
		return (TLS_ERR_PROTO);
	}
	hash = conn->suite->hash;
	ret = tls_ks_hash(&conn->ks, transcript);
	if (ret == TLS_OK) {
		ret = tls12_verify_data(hash, expected, conn->master,
		    "server finished", transcript);
	}
	if (ret != TLS_OK) {
		return (ret);
	}
	if (lc_memeq(expected, body, sizeof(expected)) != 1) {
		return (TLS_ERR_AUTH);
	}
	conn_transcript(conn, body - 4, len + 4);
	/*
	 * A full handshake has already sent the client's Finished and is
	 * only waiting for this one; an abbreviated handshake answers it
	 * now, because in that order the client speaks last.
	 */
	if (conn->resumed) {
		ret = conn_send_finished12(conn);
		if (ret != TLS_OK) {
			return (ret);
		}
	}
	conn->state = TLS_STATE_DONE;
	ret = conn_store_session12(conn);
	if (ret != TLS_OK) {
		return (ret);
	}
	(void)conn_flush(conn);
	return (TLS_OK);
}

/*
 * The abbreviated handshake: the server accepted a session this client had
 * kept, so the master secret is the one from that session and there is no
 * key exchange and no certificate.  What is left is the key block, which
 * is cut again from the same master secret and the two randoms of *this*
 * connection, and then the two Finished messages.
 */
static int
conn_resume12(tls_conn_t *conn, const tls_suite_t *suite,
    const tls_server_hello_t *hello)
{
	int	ret;

	/*
	 * The session that is resumed has to have been made the same way.
	 * A server that came back with a different suite, and so a
	 * different PRF hash, would be reusing the master secret under a
	 * derivation it never agreed to.
	 */
	if (conn->session.version != TLS_VERSION_1_2 ||
	    conn->session.suite != suite->id ||
	    conn->session.hash != suite->hash) {
		return (TLS_ERR_PROTO);
	}
	memcpy(conn->master, conn->session.master, TLS_MASTER_SECRET_SIZE);
	ret = tls12_keys_from_master(suite->hash, suite, conn->master,
	    conn->random, conn->server_random, &conn->tx12, &conn->rx12);
	if (ret != TLS_OK) {
		lc_wipe(conn->master, sizeof(conn->master));
		return (ret);
	}
	(void)memcpy(conn->srv_session_id, hello->session_id,
	    hello->session_id_len);
	conn->srv_session_id_len = hello->session_id_len;
	conn->resumed = 1;
	conn->state = TLS_STATE_WAIT_12_CCS;
	return (TLS_OK);
}

/*
 * The server answered the ServerHello in a way that read as "ticket
 * accepted" and then ran a full handshake anyway.  RFC 5077 section 3.4
 * leaves the client a choice of how to tell the two apart -- the echoed
 * session id, or the messages that follow -- and adds that a server only
 * has to echo the id when it really is resuming.  Some servers echo it
 * unconditionally, and a client that trusts the echo alone then waits for a
 * ChangeCipherSpec that never comes and rejects a connection that is
 * perfectly good: DuckDuckGo does exactly this.
 *
 * The messages are the more reliable of the two signals, so the guess is
 * dropped and the handshake continues in its full form.  The master secret
 * and the keys that were cut for the resumed path go with it; they are
 * recomputed from the key exchange that is about to happen.
 */
static void
conn_drop_resume12(tls_conn_t *conn)
{
	conn->resumed = 0;
	conn->have_tx12 = 0;
	conn->have_rx12 = 0;
	tls_record12_wipe(&conn->tx12);
	tls_record12_wipe(&conn->rx12);
	lc_wipe(conn->master, sizeof(conn->master));
}

/*
 * A TLS 1.2 NewSessionTicket (RFC 5077 section 3.3) is a lifetime hint and
 * an opaque ticket.  In a full handshake it arrives in the clear just
 * before the server's ChangeCipherSpec; when a session is resumed and the
 * server renews it, it arrives after the Finished, protected by the new
 * keys.  Either way the bytes are kept until the handshake has finished,
 * because a ticket is only worth caching next to the master secret it
 * belongs to.
 */
static int
conn_handle_ticket12(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	tls_reader_t	r;
	const uint8_t	*ticket;
	uint32_t	lifetime;
	uint16_t	ticket_len;

	tls_r_init(&r, body, len);
	lifetime = tls_r32(&r);
	ticket_len = tls_r16(&r);
	ticket = tls_rbytes(&r, ticket_len);
	if (tls_rfailed(&r) || tls_rleft(&r) != 0 ||
	    (ticket == NULL && ticket_len != 0) ||
	    ticket_len > sizeof(conn->ticket12)) {
		return (TLS_ERR_PROTO);
	}
	conn->ticket12_len = ticket_len;
	conn->ticket12_lifetime = lifetime;
	if (ticket_len > 0) {
		(void)memcpy(conn->ticket12, ticket, ticket_len);
	}
	return (TLS_OK);
}

/*
 * Put the finished TLS 1.2 handshake in the session cache.  A session is
 * worth keeping when the server handed out a usable ticket, or, failing
 * that, when it named a session id this client can quote back.  A resumed
 * handshake only has something new to store when the server renewed the
 * ticket: a repeated session id does not extend an entry, and doing it
 * anyway would push out the entries for other servers.
 */
static int
conn_store_session12(tls_conn_t *conn)
{
	tls_session_t	session;
	int		have_ticket, have_id;

	if (conn->config.cache == NULL || conn->server_name[0] == '\0') {
		return (TLS_OK);
	}
	/*
	 * A ticket_lifetime_hint of zero says the ticket is for this
	 * connection only (RFC 5077 section 3.3), so it is not a ticket
	 * this client may offer again; the session id, if there is one,
	 * still is.
	 */
	have_ticket = conn->ticket12_len > 0 && conn->ticket12_lifetime > 0;
	have_id = conn->srv_session_id_len > 0;
	if (!have_ticket && !have_id) {
		return (TLS_OK);
	}
	if (conn->resumed && !have_ticket) {
		return (TLS_OK);
	}
	memset(&session, 0, sizeof(session));
	(void)strncpy(session.name, conn->server_name,
	    sizeof(session.name) - 1);
	(void)strncpy(session.alpn, conn->negotiated_alpn,
	    sizeof(session.alpn) - 1);
	(void)memcpy(session.master, conn->master, TLS_MASTER_SECRET_SIZE);
	session.suite = conn->suite_id;
	session.hash = conn->suite->hash;
	session.version = TLS_VERSION_1_2;
	session.received_at = conn->config.now;
	if (have_ticket) {
		/*
		 * A client that is given a ticket discards the session id
		 * that came with it (RFC 5077 section 3.4), because the
		 * ticket, not the id, is what the server will resume
		 * from, and the id to quote back is picked afresh next
		 * time.
		 */
		(void)memcpy(session.ticket, conn->ticket12,
		    conn->ticket12_len);
		session.ticket_len = conn->ticket12_len;
		session.lifetime = conn->ticket12_lifetime;
	} else {
		(void)memcpy(session.session_id, conn->srv_session_id,
		    conn->srv_session_id_len);
		session.session_id_len = conn->srv_session_id_len;
		/*
		 * Nothing the server said bounds a session id, so the
		 * entry is given the usual lifetime such an id has on a
		 * server; quoting a retired one back only costs a full
		 * handshake.
		 */
		session.lifetime = TLS12_SESSION_ID_LIFETIME;
	}
	return (tls_session_cache_store(conn->config.cache, &session));
}

/*
 * No client certificate is configured, so RFC 8446 section 4.4.2 asks for
 * an empty Certificate: the request's context echoed back, then an empty
 * certificate list.  A server that required one answers with its own
 * alert, which is the correct outcome for a client that has none.
 */
static int
conn_send_empty_cert(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	uint8_t	empty[1 + 255 + 3];
	size_t	context_len;

	context_len = len > 0 ? body[0] : 0;
	if (body == NULL || context_len + 1 > len ||
	    context_len + 4 > sizeof(empty)) {
		return (TLS_ERR_PROTO);
	}
	empty[0] = (uint8_t)context_len;
	(void)memcpy(empty + 1, body + 1, context_len);
	empty[1 + context_len] = 0;
	empty[2 + context_len] = 0;
	empty[3 + context_len] = 0;
	return (conn_send_msg(conn, TLS_HS_CERTIFICATE, empty,
	    context_len + 4));
}

static int
conn_handle_certificate(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	tls_reader_t	r;
	uint32_t	list_len;
	uint16_t	context_len;
	const uint8_t	*der;
	size_t		der_len;
	int		ret;

	if (len > sizeof(conn->in_cert)) {
		return (TLS_ERR_PROTO);
	}
	memcpy(conn->in_cert, body, len);
	tls_r_init(&r, conn->in_cert, len);
	context_len = tls_r8(&r);
	(void)tls_rbytes(&r, context_len);
	list_len = tls_r24(&r);
	if (tls_rfailed(&r) || (size_t)list_len != tls_rleft(&r)) {
		return (TLS_ERR_PROTO);
	}
	conn->chain_count = 0;
	while (conn->chain_count < TLS_X509_MAX_CHAIN) {
		ret = tls_cert_next(&r, &der, &der_len);
		if (ret != TLS_OK) {
			return (ret);
		}
		if (der == NULL) {
			break;
		}
		ret = tls_x509_parse(der, der_len,
		    &conn->chain[conn->chain_count]);
		if (ret != TLS_OK) {
			return (TLS_ERR_CERT);
		}
		conn->chain_count++;
	}
	if (conn->chain_count == 0) {
		return (TLS_ERR_CERT);	/* no certificate at all */
	}
	conn_transcript(conn, body - 4, len + 4);
	conn->state = TLS_STATE_WAIT_CERT_VERIFY;
	return (TLS_OK);
}

static int
conn_handle_cert_verify(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	static const char	context[] = TLS_CERT_VERIFY_CONTEXT;
	uint8_t			signed_input[64 + sizeof(context) + 1 +
				    LC_SHA512_DIGEST_SIZE];
	tls_reader_t		r;
	uint16_t		scheme, sig_len;
	const uint8_t		*sig;
	size_t			transcript_len, off;
	int			ret;

	if (conn->chain_count == 0) {
		return (TLS_ERR_PROTO);
	}
	tls_r_init(&r, body, len);
	scheme = tls_r16(&r);
	sig_len = tls_r16(&r);
	sig = tls_rbytes(&r, sig_len);
	if (tls_rfailed(&r) || sig == NULL || tls_rleft(&r) != 0 ||
	    sig_len == 0) {
		return (TLS_ERR_PROTO);
	}
	/*
	 * The signature covers 64 spaces, a context string, a zero byte and
	 * the transcript hash up to but not including this message
	 * (RFC 8446 section 4.4.3).
	 */
	transcript_len = tls_hash_len(conn->ks.hash);
	memset(signed_input, 0x20, 64);
	off = 64;
	memcpy(signed_input + off, context, strlen(context));
	off += strlen(context);
	signed_input[off] = 0x00;
	off += 1;
	ret = tls_ks_hash(&conn->ks, signed_input + off);
	if (ret != TLS_OK) {
		return (ret);
	}
	off += transcript_len;
	{
		int dbg = tls_signature_verify(scheme, &conn->chain[0].key,
		    signed_input, off, sig, sig_len);
		if (dbg != TLS_OK) {
			return (TLS_ERR_CERT);
		}
	}
	if (conn->config.verify) {
		if (conn->config.store == NULL) {
			return (TLS_ERR_CERT);
		}
		ret = tls_trust_store_verify(conn->config.store, conn->chain,
		    conn->chain_count, conn->config.server_name,
		    conn->config.now);
		if (ret != TLS_OK) {
			return (ret);
		}
	}
	conn_transcript(conn, body - 4, len + 4);
	conn->state = TLS_STATE_WAIT_FINISHED;
	return (TLS_OK);
}

static int
conn_handle_finished(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	uint8_t	expected[LC_SHA512_DIGEST_SIZE];
	uint8_t	transcript[LC_SHA512_DIGEST_SIZE];
	uint8_t	client_ap[TLS_SECRET_MAX];
	uint8_t	server_ap[TLS_SECRET_MAX];
	size_t	hash_len;
	int	ret;

	hash_len = tls_hash_len(conn->ks.hash);
	if (len != hash_len) {
		return (TLS_ERR_PROTO);
	}
	ret = tls_ks_hash(&conn->ks, transcript);
	if (ret == TLS_OK) {
		ret = conn_finished_mac(conn, conn->rx_secret, transcript,
		    expected);
	}
	if (ret != TLS_OK) {
		return (ret);
	}
	if (lc_memeq(expected, body, hash_len) != 1) {
		return (TLS_ERR_AUTH);
	}
	conn_transcript(conn, body - 4, len + 4);

	/* Master secret and application traffic secrets (RFC 8446 7.1). */
	ret = tls_ks_master(&conn->ks);
	if (ret == TLS_OK) {
		ret = tls_ks_application_traffic(&conn->ks, "c ap traffic",
		    client_ap);
	}
	if (ret == TLS_OK) {
		ret = tls_ks_application_traffic(&conn->ks, "s ap traffic",
		    server_ap);
	}
	{
		size_t hl = tls_hash_len(conn->ks.hash);
		for (size_t dbg = 0; dbg < 32; dbg++) {
		}
		for (size_t dbg = 0; dbg < hl; dbg++) {
		}
		for (size_t dbg = 0; dbg < hl; dbg++) {
		}
		for (size_t dbg = 0; dbg < hl; dbg++) {
		}
		for (size_t dbg = 0; dbg < hl; dbg++) {
		}
	}
	if (ret == TLS_OK) {
		ret = tls_record_keys_init(&conn->rx, conn->suite,
		    server_ap);
	}
	if (ret == TLS_OK) {
		ret = tls_record_keys_init(&conn->tx_app, conn->suite,
		    client_ap);
	}
	if (ret != TLS_OK) {
		lc_wipe(client_ap, sizeof(client_ap));
		lc_wipe(server_ap, sizeof(server_ap));
		return (ret);
	}
	/*
	 * The server may already be sending application data (0.5 RTT), so
	 * the read keys switch over immediately.  The write keys must not:
	 * our own Finished is computed and protected with the client
	 * handshake traffic secret, and only after it has gone out does the
	 * application traffic secret take over.
	 */
	memcpy(conn->rx_secret, server_ap, sizeof(conn->rx_secret));

	ret = tls_ks_hash(&conn->ks, transcript);
	if (ret == TLS_OK) {
		ret = conn_finished_mac(conn, conn->tx_secret, transcript,
		    expected);
	}
	if (ret != TLS_OK) {
		lc_wipe(client_ap, sizeof(client_ap));
		lc_wipe(server_ap, sizeof(server_ap));
		return (ret);
	}
	for (size_t dbg = 0; dbg < hash_len; dbg++) {
	}
	for (size_t dbg = 0; dbg < hash_len; dbg++) {
	}
	ret = conn_send_msg(conn, TLS_HS_FINISHED, expected, hash_len);
	if (ret != TLS_OK) {
		lc_wipe(client_ap, sizeof(client_ap));
		lc_wipe(server_ap, sizeof(server_ap));
		return (ret);
	}
	memcpy(conn->tx_secret, client_ap, sizeof(conn->tx_secret));
	lc_wipe(client_ap, sizeof(client_ap));
	lc_wipe(server_ap, sizeof(server_ap));
	/*
	 * The resumption master secret covers the handshake up to and
	 * including this Finished, and every ticket the server sends from
	 * now on is derived from it (RFC 8446 section 7.1).  It is the
	 * last thing the transcript is used for: post-handshake messages
	 * are not part of it.
	 */
	ret = tls_ks_application_traffic(&conn->ks, TLS_RES_MASTER_LABEL,
	    conn->res_master);
	if (ret != TLS_OK) {
		return (ret);
	}
	conn->have_res_master = 1;
	/* From here on application data uses the application keys. */
	conn->tx = conn->tx_app;
	conn->have_tx = 1;
	conn->state = TLS_STATE_DONE;
	return (conn_flush(conn));
}

static int
conn_handle_key_update(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	uint8_t	next[TLS_SECRET_MAX];
	uint16_t hash;
	int	ret;

	if (len != 1 || body[0] > 1) {
		return (TLS_ERR_PROTO);
	}
	hash = conn->ks.hash;
	ret = tls_hkdf_expand_label(hash, next, tls_hash_len(hash),
	    conn->rx_secret, "traffic upd", NULL, 0);
	if (ret != TLS_OK) {
		return (ret);
	}
	memcpy(conn->rx_secret, next, sizeof(conn->rx_secret));
	ret = tls_record_keys_init(&conn->rx, conn->suite, conn->rx_secret);
	lc_wipe(next, sizeof(next));
	if (ret != TLS_OK) {
		return (ret);
	}
	if (body[0] == 1) {
		uint8_t	update = 0;

		/*
		 * The peer asked for an update of our keys too, so send a
		 * KeyUpdate with update_not_requested and switch.
		 */
		ret = tls_hkdf_expand_label(hash, next, tls_hash_len(hash),
		    conn->tx_secret, "traffic upd", NULL, 0);
		if (ret != TLS_OK) {
			return (ret);
		}
		memcpy(conn->tx_secret, next, sizeof(conn->tx_secret));
		lc_wipe(next, sizeof(next));
		ret = tls_record_keys_init(&conn->tx, conn->suite,
		    conn->tx_secret);
		if (ret != TLS_OK) {
			return (ret);
		}
		ret = conn_send_msg(conn, TLS_HS_KEY_UPDATE, &update, 1);
		if (ret != TLS_OK) {
			return (ret);
		}
		conn->key_update_sent = 1;
	}
	return (conn_flush(conn));
}

/*
 * NewSessionTicket (RFC 8446 section 4.6.1).  The ticket itself is opaque
 * to the client: what matters is the nonce that turns the resumption
 * master secret into a PSK, the lifetime the server promises, and the age
 * offset that will obfuscate the age when the ticket is offered again.
 *
 * The PSK is derived and stored now rather than kept as a nonce, because
 * the resumption master secret is not retained once the handshake is
 * over.  A server that issues a ticket the client has nowhere to put, or
 * one with no lifetime left, is not an error: the ticket is simply
 * dropped.
 */
static int
conn_handle_ticket(tls_conn_t *conn, const uint8_t *body, size_t len)
{
	tls_session_t	session;
	tls_reader_t	r;
	const uint8_t	*ticket, *nonce_p;
	uint8_t		nonce[255];
	uint8_t		nonce_len;
	uint16_t	ticket_len, ext_len, hash_len;
	uint32_t	lifetime, age_add;
	int		ret;

	if (!conn->have_res_master) {
		return (TLS_ERR_PROTO);
	}
	tls_r_init(&r, body, len);
	lifetime = tls_r32(&r);
	age_add = tls_r32(&r);
	nonce_len = tls_r8(&r);
	nonce_p = tls_rbytes(&r, nonce_len);
	if (nonce_p == NULL && nonce_len != 0) {
		return (TLS_ERR_PROTO);
	}
	if (nonce_len > 0) {
		(void)memcpy(nonce, nonce_p, nonce_len);
	}
	ticket_len = tls_r16(&r);
	ticket = tls_rbytes(&r, ticket_len);
	ext_len = tls_r16(&r);
	if (tls_rfailed(&r) || ext_len > tls_rleft(&r) ||
	    tls_rleft(&r) - ext_len != 0 || ticket == NULL ||
	    ticket_len == 0) {
		return (TLS_ERR_PROTO);
	}
	if (conn->config.cache == NULL || lifetime == 0 ||
	    ticket_len > TLS_TICKET_MAX) {
		return (TLS_OK);
	}
	/* RFC 8446 section 4.6.1 caps how long a client may cache one. */
	if (lifetime > TLS_TICKET_MAX_LIFETIME) {
		lifetime = TLS_TICKET_MAX_LIFETIME;
	}
	hash_len = (uint16_t)tls_hash_len(conn->ks.hash);
	if (hash_len == 0 || hash_len > TLS_SECRET_MAX) {
		return (TLS_ERR_INTERNAL);
	}
	memset(&session, 0, sizeof(session));
	(void)strncpy(session.name, conn->server_name,
	    sizeof(session.name) - 1);
	(void)strncpy(session.alpn, conn->negotiated_alpn,
	    sizeof(session.alpn) - 1);
	(void)memcpy(session.ticket, ticket, ticket_len);
	session.ticket_len = ticket_len;
	ret = tls_hkdf_expand_label(conn->ks.hash, session.psk, hash_len,
	    conn->res_master, TLS_RESUMPTION_LABEL, nonce, nonce_len);
	if (ret != TLS_OK) {
		lc_wipe(&session, sizeof(session));
		return (ret);
	}
	session.psk_len = hash_len;
	session.suite = conn->suite_id;
	session.hash = conn->ks.hash;
	session.age_add = age_add;
	session.lifetime = lifetime;
	session.received_at = conn->config.now;
	session.live = 1;
	ret = tls_session_cache_store(conn->config.cache, &session);
	lc_wipe(&session, sizeof(session));
	lc_wipe(nonce, sizeof(nonce));
	return (ret);
}

static int
conn_handle_alert(tls_conn_t *conn, uint8_t level, uint8_t description)
{
	if (description == TLS_ALERT_CLOSE_NOTIFY) {
		conn->close_received = 1;
		return (TLS_OK);
	}
	if (level == TLS_ALERT_LEVEL_WARNING) {
		return (TLS_OK);	/* no other warning survives TLS 1.3 */
	}
	conn->peer_alert = 1;
	switch (description) {
	case TLS_ALERT_BAD_RECORD_MAC:
	case TLS_ALERT_DECRYPT_ERROR:
		return (TLS_ERR_AUTH);
	case TLS_ALERT_CERTIFICATE_REQUIRED:
	case TLS_ALERT_HANDSHAKE_FAILURE:
	case TLS_ALERT_ILLEGAL_PARAMETER:
	case TLS_ALERT_DECODE_ERROR:
	case TLS_ALERT_PROTOCOL_VERSION:
	case TLS_ALERT_MISSING_EXTENSION:
	case TLS_ALERT_UNSUPPORTED_EXTENSION:
	case TLS_ALERT_NO_APPLICATION_PROTOCOL:
	case TLS_ALERT_UNEXPECTED_MESSAGE:
	default:
		return (TLS_ERR_PROTO);
	}
}

/* Route one decrypted or plaintext record's content by its inner type. */
static int
conn_dispatch(tls_conn_t *conn, uint8_t type, const uint8_t *data, size_t len)
{
	if (len > TLS_MAX_PLAINTEXT) {
		return (TLS_ERR_PROTO);
	}
	if (type == TLS_CONTENT_HANDSHAKE) {
		if (conn->in_hs_len + len > sizeof(conn->in_hs)) {
			return (TLS_ERR_PROTO);
		}
		memcpy(conn->in_hs + conn->in_hs_len, data, len);
		conn->in_hs_len += len;
		return (TLS_OK);
	}
	if (type == TLS_CONTENT_APPLICATION_DATA) {
		if (conn->app_off > 0) {
			memmove(conn->app, conn->app + conn->app_off,
			    conn->app_len - conn->app_off);
			conn->app_len -= conn->app_off;
			conn->app_off = 0;
		}
		if (conn->app_len + len > sizeof(conn->app)) {
			return (TLS_ERR_PROTO);
		}
		memcpy(conn->app + conn->app_len, data, len);
		conn->app_len += len;
		return (TLS_OK);
	}
	if (type == TLS_CONTENT_ALERT) {
		if (len != 2) {
			return (TLS_ERR_PROTO);
		}
		return (conn_handle_alert(conn, data[0], data[1]));
	}
	return (TLS_ERR_PROTO);
}

/*
 * One record, already complete in in_raw.  A protected record is opened
 * with the traffic keys, its zero padding is stripped and the last
 * non-zero byte is the real content type (RFC 8446 section 5.4).
 */
static int
conn_process_record(tls_conn_t *conn, size_t body_len)
{
	uint8_t		type;
	size_t		ct_len, plain_len;
	int		ret;

	type = conn->in_raw[0];
	/*
	 * The record layer version is 0x0303 for everything TLS 1.3 sends,
	 * but a peer that has not agreed on a version yet may use 0x0301:
	 * OpenSSL does exactly that for the alert it sends when it refuses
	 * a ClientHello.  Anything in 0x0301..0x0303 is accepted, the rest
	 * is not a TLS record at all.
	 */
	if (conn->in_raw[1] != 0x03 ||
	    conn->in_raw[2] < 0x01 || conn->in_raw[2] > 0x03) {
		return (TLS_ERR_PROTO);
	}
	if (body_len > TLS_MAX_CIPHERTEXT) {
		return (TLS_ERR_PROTO);
	}
	/*
	 * In TLS 1.2 the wire content type is the real one, so every
	 * record after the ChangeCipherSpec is decrypted and dispatched as
	 * what its header says.
	 */
	if (conn->version == TLS_VERSION_1_2 && conn->have_rx12 &&
	    (type == TLS_CONTENT_HANDSHAKE || type == TLS_CONTENT_ALERT ||
	    type == TLS_CONTENT_APPLICATION_DATA)) {
		int	n;

		n = tls_record12_open(&conn->rx12, type,
		    conn->in_raw + TLS_RECORD_HEADER_SIZE, body_len,
		    conn->plain);
		if (n < 0) {
			return (n);
		}
		return (conn_dispatch(conn, type, conn->plain, (size_t)n));
	}
	if (type == TLS_CONTENT_APPLICATION_DATA) {
		if (!conn->have_rx || body_len <= conn->rx.tag_len) {
			return (TLS_ERR_PROTO);
		}
		ct_len = body_len - conn->rx.tag_len;
		if (ct_len > sizeof(conn->plain)) {
			return (TLS_ERR_PROTO);
		}
		ret = tls_record_open(&conn->rx, type, conn->in_raw +
		    TLS_RECORD_HEADER_SIZE, ct_len, conn->in_raw +
		    TLS_RECORD_HEADER_SIZE + ct_len, conn->plain);
		if (ret != TLS_OK) {
			return (ret);
		}
		plain_len = ct_len;
		while (plain_len > 0 && conn->plain[plain_len - 1] == 0) {
			plain_len--;
		}
		if (plain_len == 0) {
			return (TLS_ERR_PROTO);
		}
		type = conn->plain[plain_len - 1];
		plain_len--;
		return (conn_dispatch(conn, type, conn->plain, plain_len));
	}
	if (type == TLS_CONTENT_ALERT) {
		if (body_len != 2) {
			return (TLS_ERR_PROTO);
		}
		return (conn_handle_alert(conn, conn->in_raw[5],
		    conn->in_raw[6]));
	}
	if (type == TLS_CONTENT_CHANGE_CIPHER_SPEC) {
		if (body_len != 1 || conn->in_raw[5] != 0x01) {
			return (TLS_ERR_PROTO);
		}
		if (conn->version == TLS_VERSION_1_2) {
			/*
			 * In TLS 1.2 the ChangeCipherSpec is what turns the
			 * read keys on, and it has to arrive exactly where
			 * the handshake expects it: after the client's
			 * flight, before the server's Finished.
			 */
			if (conn->state != TLS_STATE_WAIT_12_CCS) {
				return (TLS_ERR_PROTO);
			}
			conn->have_rx12 = 1;
			conn->state = TLS_STATE_WAIT_12_FINISHED;
			return (TLS_OK);
		}
		/* TLS 1.3: a middlebox compatibility record, ignored. */
		if (conn->version == TLS_VERSION_1_3) {
			return (TLS_OK);
		}
		return (TLS_ERR_PROTO);
	}
	if (type != TLS_CONTENT_HANDSHAKE || conn->have_rx) {
		return (TLS_ERR_PROTO);
	}
	return (conn_dispatch(conn, type, conn->in_raw + TLS_RECORD_HEADER_SIZE,
	    body_len));
}

/*
 * After the handshake, KeyUpdate and NewSessionTicket arrive as handshake
 * records under the application keys.  They are drained from the same
 * paths that read data, so a connection that is only writing still reacts
 * to a key update.
 */
static int
conn_post_handshake(tls_conn_t *conn, int may_read)
{
	uint8_t		type;
	const uint8_t	*body;
	size_t		body_len, total;
	int		ret;

	while (conn->state == TLS_STATE_DONE) {
		/*
		 * Application data that is already buffered belongs to the
		 * caller, and more of it must not be read in while draining:
		 * a server that answers a request with a long response would
		 * otherwise fill the receive buffer from inside a routine
		 * that is only looking for handshake messages.
		 */
		if (conn->app_off < conn->app_len) {
			return (TLS_OK);
		}
		ret = conn_hs_next(conn, &type, &body, &body_len, may_read);
		if (ret == TLS_ERR_AGAIN) {
			return (TLS_OK);
		}
		if (ret != TLS_OK) {
			return (ret);
		}
		total = body_len + 4;
		if (type == TLS_HS_KEY_UPDATE && conn->version != TLS_VERSION_1_2) {
			ret = conn_handle_key_update(conn, body, body_len);
		} else if (type == TLS_HS_NEW_SESSION_TICKET) {
			/*
			 * TLS 1.3 tickets derive a new PSK; a TLS 1.2 one
			 * replaces the ticket of the session it renews, so
			 * the cache entry is rewritten in place.  A
			 * renewal is the only ticket a resumed handshake
			 * produces, and it is the only reason to touch the
			 * entry at all: the lifetime the server gave the
			 * old one still runs.
			 */
			if (conn->version == TLS_VERSION_1_2) {
				ret = conn_handle_ticket12(conn, body,
				    body_len);
				if (ret == TLS_OK) {
					ret = conn_store_session12(conn);
				}
			} else {
				ret = conn_handle_ticket(conn, body,
				    body_len);
			}
		} else {
			ret = TLS_ERR_PROTO;
		}
		conn_hs_consume(conn, total);
		if (ret != TLS_OK) {
			return (ret);
		}
	}
	return (TLS_OK);
}

static int
conn_more(tls_conn_t *conn)
{
	int	moved;

	if (conn->in_raw_have >= sizeof(conn->in_raw)) {
		return (TLS_ERR_PROTO);
	}
	moved = conn->io.read(conn->io.ctx, conn->in_raw + conn->in_raw_have,
	    sizeof(conn->in_raw) - conn->in_raw_have);
	if (moved == TLS_ERR_AGAIN) {
		return (TLS_ERR_AGAIN);
	}
	if (moved <= 0) {
		return (moved < 0 ? moved : TLS_ERR_IO);
	}
	conn->in_raw_have += (size_t)moved;
	return (TLS_OK);
}

static int
conn_fill(tls_conn_t *conn)
{
	size_t	body_len, need;
	int	ret;

	for (;;) {
		if (conn->in_raw_have < TLS_RECORD_HEADER_SIZE) {
			ret = conn_more(conn);
			if (ret != TLS_OK) {
				return (ret);
			}
			continue;
		}
		body_len = ((size_t)conn->in_raw[3] << 8) |
		    (size_t)conn->in_raw[4];
		need = TLS_RECORD_HEADER_SIZE + body_len;
		if (conn->in_raw_have < need) {
			ret = conn_more(conn);
			if (ret != TLS_OK) {
				return (ret);
			}
			continue;
		}
		ret = conn_process_record(conn, body_len);
		memmove(conn->in_raw, conn->in_raw + need,
		    conn->in_raw_have - need);
		conn->in_raw_have -= need;
		if (ret != TLS_OK) {
			return (ret);
		}
		/*
		 * Exactly one record per call.  A peer may put the
		 * ServerHello and the record that follows it in the same
		 * TCP segment, and the second one can only be interpreted
		 * once the state machine has processed the first: reading
		 * ahead here would try to decrypt the encrypted handshake
		 * with keys that have not been installed yet.  Every caller
		 * loops, so nothing is lost by returning early.
		 */
		return (TLS_OK);
	}
}

static void
conn_hs_consume(tls_conn_t *conn, size_t total_len)
{
	if (total_len > conn->in_hs_len - conn->in_hs_off) {
		conn->in_hs_len = 0;
		conn->in_hs_off = 0;
		return;
	}
	conn->in_hs_off += total_len;
	if (conn->in_hs_off == conn->in_hs_len) {
		conn->in_hs_len = 0;
		conn->in_hs_off = 0;
	}
}

static int
conn_hs_next(tls_conn_t *conn, uint8_t *type, const uint8_t **body,
    size_t *body_len, int may_read)
{
	size_t	have, msg_len;
	int	ret;

	for (;;) {
		have = conn->in_hs_len - conn->in_hs_off;
		if (have >= 4) {
			msg_len = ((size_t)conn->in_hs[conn->in_hs_off + 1]
			    << 16) |
			    ((size_t)conn->in_hs[conn->in_hs_off + 2] << 8) |
			    (size_t)conn->in_hs[conn->in_hs_off + 3];
			if (msg_len > sizeof(conn->in_hs) - 4) {
				return (TLS_ERR_PROTO);
			}
			if (have >= 4 + msg_len) {
				*type = conn->in_hs[conn->in_hs_off];
				*body = conn->in_hs + conn->in_hs_off + 4;
				*body_len = msg_len;
				return (TLS_OK);
			}
		}
		/*
		 * A caller that is writing has no business waiting for the
		 * network: it drains whatever handshake messages have
		 * already arrived and leaves the rest for the next read.
		 */
		if (!may_read) {
			return (TLS_ERR_AGAIN);
		}
		/*
		 * Application data that is already buffered is the caller's,
		 * and reading on for a handshake message would pile more of
		 * it up behind a caller that is waiting for it: a server that
		 * answers a request with a long response before it gets round
		 * to sending a ticket would overflow the buffer.  The next
		 * call, after the data has been delivered, finds the message.
		 */
		if (conn->app_off < conn->app_len) {
			return (TLS_ERR_AGAIN);
		}
		ret = conn_fill(conn);
		if (ret != TLS_OK) {
			if (conn->in_hs_off > 0 && conn->in_hs_off ==
			    conn->in_hs_len) {
				conn->in_hs_len = 0;
				conn->in_hs_off = 0;
			} else if (conn->in_hs_off > 0) {
				memmove(conn->in_hs,
				    conn->in_hs + conn->in_hs_off,
				    conn->in_hs_len - conn->in_hs_off);
				conn->in_hs_len -= conn->in_hs_off;
				conn->in_hs_off = 0;
			}
			return (ret);
		}
	}
}

tls_conn_t *
tls_conn_new(const tls_config_t *config, const tls_transport_t *io)
{
	tls_conn_t	*conn;
	size_t		i;

	if (config == NULL || io == NULL || io->read == NULL ||
	    io->write == NULL || config->server_name == NULL ||
	    config->server_name[0] == '\0') {
		return (NULL);
	}
	if (config->verify && config->store == NULL) {
		return (NULL);
	}
	conn = calloc(1, sizeof(*conn));
	if (conn == NULL) {
		return (NULL);
	}
	conn->io = *io;
	conn->config = *config;
	if (strlen(config->server_name) >= sizeof(conn->server_name)) {
		free(conn);
		return (NULL);
	}
	(void)strncpy(conn->server_name, config->server_name,
	    sizeof(conn->server_name) - 1);
	conn->config.server_name = conn->server_name;
	if (config->alpn != NULL) {
		for (i = 0; i < config->alpn_count && i < TLS_ALPN_MAX; i++) {
			if (config->alpn[i] == NULL) {
				continue;
			}
			if (strlen(config->alpn[i]) >= TLS_ALPN_NAME_MAX) {
				continue;
			}
			(void)strncpy(conn->alpn_own[i], config->alpn[i],
			    sizeof(conn->alpn_own[i]) - 1);
			conn->alpn[conn->alpn_count] = conn->alpn_own[i];
			conn->alpn_count++;
		}
	}
	conn->config.alpn = conn->alpn;
	conn->config.alpn_count = conn->alpn_count;
	/*
	 * The offered suites are always materialised here, even when the
	 * caller left them out: the ClientHello and the check that the
	 * server picked one of them must read the same list, and a default
	 * that lives in two places is a default that drifts.
	 */
	if (config->suites != NULL && config->suite_count > 0) {
		for (i = 0; i < config->suite_count &&
		    i < sizeof(conn->suites) / sizeof(conn->suites[0]); i++) {
			conn->suites[i] = config->suites[i];
		}
		conn->suite_count = i;
	} else {
		for (i = 0; i < tls_suite_count() &&
		    i < sizeof(conn->suites) / sizeof(conn->suites[0]); i++) {
			conn->suites[i] = tls_suite_at(i)->id;
		}
		conn->suite_count = i;
	}
	conn->config.suites = conn->suites;
	conn->config.suite_count = conn->suite_count;
	if (config->groups != NULL && config->group_count > 0) {
		for (i = 0; i < config->group_count &&
		    i < TLS_KEY_SHARE_MAX; i++) {
			conn->groups[i] = config->groups[i];
		}
		conn->group_count = i;
	} else {
		conn->groups[0] = TLS_GROUP_X25519;
		conn->groups[1] = TLS_GROUP_SECP256R1;
		conn->group_count = 2;
	}
	conn->config.groups = conn->groups;
	conn->config.group_count = conn->group_count;
	/*
	 * The two randoms come first, because offering a cached session may
	 * replace the session id with the one the server issued for it, and
	 * a random one is only the fallback: a TLS 1.2 server resumes by
	 * finding the id it chose echoed back, and the thirty-two random
	 * bytes are what TLS 1.3 wants there for middlebox compatibility.
	 */
	if (lc_random(conn->random, sizeof(conn->random)) != 0 ||
	    lc_random(conn->session_id, sizeof(conn->session_id)) != 0) {
		free(conn);
		return (NULL);
	}
	conn->session_id_len = sizeof(conn->session_id);
	/*
	 * A ticket for this name and protocol is offered from the first
	 * ClientHello, so it is picked here, before anything is sent.
	 */
	conn_offer_session(conn);
	tls_ks_init(&conn->ks, TLS_HASH_SHA256);
	conn->state = TLS_STATE_START;
	conn->error = TLS_OK;
	return (conn);
}

void
tls_conn_free(tls_conn_t *conn)
{
	if (conn == NULL) {
		return;
	}
	tls_ks_wipe(&conn->ks);
	tls_record_keys_wipe(&conn->rx);
	tls_record_keys_wipe(&conn->tx);
	tls_record_keys_wipe(&conn->tx_app);
	lc_wipe(&conn->session, sizeof(conn->session));
	lc_wipe(conn->res_master, sizeof(conn->res_master));
	(void)memset(conn->our_priv, 0, sizeof(conn->our_priv));
	(void)memset(conn->rx_secret, 0, sizeof(conn->rx_secret));
	(void)memset(conn->tx_secret, 0, sizeof(conn->tx_secret));
	(void)memset(conn, 0, sizeof(*conn));
	free(conn);
}

/*
 * The handshake as a switch over states: each iteration handles exactly
 * one step, and a step that needs more bytes returns TLS_ERR_AGAIN with
 * everything it has already done left in the connection.
 */
int
tls_handshake(tls_conn_t *conn)
{
	uint8_t		type;
	const uint8_t	*body;
	size_t		body_len, total;
	int		ret;

	if (conn == NULL) {
		return (TLS_ERR_INVAL);
	}
	/*
	 * A finished handshake may still have its last flight buffered: the
	 * final flush can run out of transport room, and the caller must be
	 * able to come back for it rather than have it wait for the next
	 * write.
	 */
	if (conn->state == TLS_STATE_DONE) {
		return (conn_flush(conn));
	}
	if (conn->state == TLS_STATE_ERROR) {
		return (conn->error);
	}
	for (;;) {
		if (conn->state == TLS_STATE_START) {
			ret = conn_start_handshake(conn);
			if (ret == TLS_ERR_AGAIN) {
				return (ret);
			}
			if (ret != TLS_OK) {
				return (conn_fail(conn, ret,
				    TLS_ALERT_INTERNAL_ERROR));
			}
			continue;
		}
		ret = conn_hs_next(conn, &type, &body, &body_len, 1);
		if (ret == TLS_ERR_AGAIN) {
			return (ret);
		}
		if (ret != TLS_OK) {
			return (conn_fail(conn, ret, TLS_ALERT_DECODE_ERROR));
		}
		total = body_len + 4;
		ret = TLS_ERR_PROTO;
		switch (conn->state) {
		case TLS_STATE_HELLO_SENT:
			if (type == TLS_HS_SERVER_HELLO) {
				/*
				 * Keep the raw message for the retry
				 * transcript before it is consumed.
				 */
				if (total > sizeof(conn->srv_hello)) {
					ret = TLS_ERR_PROTO;
					break;
				}
				conn->srv_hello_len = total;
				memcpy(conn->srv_hello, body - 4, total);
				ret = conn_handle_server_hello(conn, body,
				    body_len);
			}
			break;
		case TLS_STATE_WAIT_EE:
			if (type == TLS_HS_ENCRYPTED_EXTENSIONS) {
				ret = conn_handle_ee(conn, body, body_len);
			}
			break;
		case TLS_STATE_WAIT_CERT:
			if (type == TLS_HS_CERTIFICATE_REQUEST) {
				ret = conn_send_empty_cert(conn, body,
				    body_len);
			} else if (type == TLS_HS_CERTIFICATE) {
				ret = conn_handle_certificate(conn, body,
				    body_len);
			}
			break;
		case TLS_STATE_WAIT_CERT_VERIFY:
			if (type == TLS_HS_CERTIFICATE_VERIFY) {
				ret = conn_handle_cert_verify(conn, body,
				    body_len);
			}
			break;
		case TLS_STATE_WAIT_FINISHED:
			if (type == TLS_HS_FINISHED) {
				ret = conn_handle_finished(conn, body,
				    body_len);
			} else if (type == TLS_HS_CERTIFICATE_REQUEST) {
				ret = conn_send_empty_cert(conn, body,
				    body_len);
			}
			break;
		case TLS_STATE_WAIT_12_CERT:
			if (type == TLS_HS_CERTIFICATE) {
				ret = conn_handle_certificate12(conn, body,
				    body_len);
			}
			break;
		case TLS_STATE_WAIT_12_SKE:
			if (type == TLS_HS_SERVER_KEY_EXCHANGE) {
				ret = conn_handle_ske12(conn, body, body_len);
			}
			break;
		case TLS_STATE_WAIT_12_DONE:
			if (type == TLS_HS_CERTIFICATE_REQUEST) {
				/*
				 * No client certificate is configured, so
				 * the answer is an empty one, and the
				 * handshake goes on waiting for
				 * ServerHelloDone.
				 */
				static const uint8_t empty[3] = { 0, 0, 0 };

				conn_transcript(conn, body - 4, total);
				conn->need_client_cert = 1;
				ret = conn_send_msg(conn, TLS_HS_CERTIFICATE,
				    empty, sizeof(empty));
			} else if (type == TLS_HS_SERVER_HELLO_DONE) {
				if (!conn->have_ske) {
					ret = TLS_ERR_PROTO;
					break;
				}
				/*
				 * ServerHelloDone is the last message the
				 * session hash of RFC 7627 covers on the
				 * server's side and the last one before the
				 * Finished, so it has to reach the
				 * transcript too; dropping it changes the
				 * extended master secret and every key
				 * derived from it.
				 */
				conn_transcript(conn, body - 4, total);
				ret = conn_send_client_flight12(conn);
			}
			break;
		case TLS_STATE_WAIT_12_FINISHED:
			if (type == TLS_HS_FINISHED) {
				ret = conn_handle_finished12(conn, body,
				    body_len);
			}
			break;
		case TLS_STATE_WAIT_12_CCS:
			/*
			 * The server may issue one or more tickets between
			 * the client's Finished and its own, and a
			 * NewSessionTicket is a handshake message like any
			 * other: it goes into the transcript the server's
			 * Finished is computed over.  The ChangeCipherSpec
			 * is handled by the record layer, so it never shows
			 * up here.
			 */
			if (type == TLS_HS_NEW_SESSION_TICKET) {
				conn_transcript(conn, body - 4, total);
				ret = conn_handle_ticket12(conn, body,
				    body_len);
			} else if (conn->resumed &&
			    type == TLS_HS_CERTIFICATE) {
				conn_drop_resume12(conn);
				ret = conn_handle_certificate12(conn, body,
				    body_len);
			} else if (conn->resumed &&
			    type == TLS_HS_SERVER_KEY_EXCHANGE) {
				/*
				 * A key exchange with no certificate ahead of
				 * it is not a full handshake either: the suite
				 * in use always sends one first.
				 */
				ret = TLS_ERR_PROTO;
			}
			break;
		case TLS_STATE_DONE:
			if (type == TLS_HS_KEY_UPDATE &&
			    conn->version != TLS_VERSION_1_2) {
				ret = conn_handle_key_update(conn, body,
				    body_len);
			} else if (type == TLS_HS_NEW_SESSION_TICKET) {
				if (conn->version == TLS_VERSION_1_2) {
					ret = conn_handle_ticket12(conn, body,
					    body_len);
					if (ret == TLS_OK) {
						ret = conn_store_session12(conn);
					}
				} else {
					ret = conn_handle_ticket(conn, body,
					    body_len);
				}
			} else {
				ret = TLS_ERR_PROTO;
			}
			break;
		default:
			break;
		}
		conn_hs_consume(conn, total);
		if (ret == TLS_ERR_AGAIN) {
			return (ret);
		}
		if (ret != TLS_OK) {
			return (conn_fail(conn, ret,
			    ret == TLS_ERR_AUTH ? TLS_ALERT_BAD_RECORD_MAC :
			    TLS_ALERT_DECODE_ERROR));
		}
		if (conn->state == TLS_STATE_DONE) {
			return (conn_flush(conn));
		}
	}
}

int
tls_read(tls_conn_t *conn, void *buf, size_t len)
{
	size_t	n;
	int	ret;

	if (conn == NULL || buf == NULL || len == 0) {
		return (TLS_ERR_INVAL);
	}
	if (conn->state != TLS_STATE_DONE) {
		return (TLS_ERR_PROTO);
	}
	for (;;) {
		/*
		 * Anything still waiting to go out goes first: a peer that is
		 * waiting for it will not send anything to read.
		 */
		if (conn->out_off < conn->out_len) {
			ret = conn_flush(conn);
			if (ret != TLS_OK) {
				return (ret);
			}
		}
		if (conn->app_off < conn->app_len) {
			n = conn->app_len - conn->app_off;
			if (n > len) {
				n = len;
			}
			memcpy(buf, conn->app + conn->app_off, n);
			conn->app_off += n;
			if (conn->app_off == conn->app_len) {
				conn->app_off = 0;
				conn->app_len = 0;
			}
			return ((int)n);
		}
		if (conn->close_received) {
			return (0);
		}
		ret = conn_fill(conn);
		if (ret == TLS_OK) {
			/*
			 * Drain messages from the record just received.  AGAIN
			 * from conn_fill must return to the caller: retrying an
			 * empty nonblocking socket here spins and prevents the
			 * event loop from checking its receive deadline.
			 */
			ret = conn_post_handshake(conn, 0);
			if (ret != TLS_OK && ret != TLS_ERR_AGAIN) {
				return (ret);
			}
			continue;
		}
		return (ret);
	}
}

int
tls_write(tls_conn_t *conn, const void *buf, size_t len)
{
	size_t	space, n;
	int	ret;

	if (conn == NULL || buf == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (conn->state != TLS_STATE_DONE) {
		return (TLS_ERR_PROTO);
	}
	if (conn->close_sent) {
		return (TLS_ERR_CLOSED);
	}
	if (len == 0) {
		return (0);
	}
	ret = conn_post_handshake(conn, 0);
	if (ret != TLS_OK && ret != TLS_ERR_AGAIN) {
		return (ret);
	}
	if (conn->out_off < conn->out_len) {
		ret = conn_flush(conn);
		if (ret == TLS_ERR_AGAIN) {
			return (ret);
		}
		if (ret != TLS_OK) {
			return (ret);
		}
	}
	/*
	 * Room for one full record, so a record is never split across two
	 * calls to tls_write: the return value is how many bytes were
	 * accepted, and the caller sends the rest.
	 */
	space = sizeof(conn->out) - TLS_RECORD_HEADER_SIZE -
	    conn->tx.tag_len - 1;
	if (space > TLS_MAX_PLAINTEXT) {
		space = TLS_MAX_PLAINTEXT;
	}
	n = len < space ? len : space;
	ret = conn_queue(conn, TLS_CONTENT_APPLICATION_DATA, buf, n, 1);
	if (ret != TLS_OK) {
		return (ret);
	}
	ret = conn_flush(conn);
	if (ret == TLS_ERR_AGAIN) {
		return ((int)n);	/* accepted; flush again later */
	}
	if (ret != TLS_OK) {
		return (ret);
	}
	return ((int)n);
}

int
tls_close(tls_conn_t *conn)
{
	uint8_t	alert[2];

	if (conn == NULL) {
		return (TLS_ERR_INVAL);
	}
	if (conn->close_sent) {
		return (TLS_OK);
	}
	alert[0] = TLS_ALERT_LEVEL_WARNING;
	alert[1] = TLS_ALERT_CLOSE_NOTIFY;
	(void)conn_queue(conn, TLS_CONTENT_ALERT, alert, sizeof(alert),
	    conn_protect(conn) || conn->state == TLS_STATE_DONE);
	conn->close_sent = 1;
	return (conn_flush(conn));
}

const tls_suite_t *
tls_conn_suite(const tls_conn_t *conn)
{
	return (conn != NULL ? conn->suite : NULL);
}

const char *
tls_conn_alpn(const tls_conn_t *conn)
{
	if (conn == NULL || conn->negotiated_alpn[0] == '\0') {
		return (NULL);
	}
	return (conn->negotiated_alpn);
}

const tls_x509_cert_t *
tls_conn_peer(const tls_conn_t *conn)
{
	if (conn == NULL || conn->chain_count == 0) {
		return (NULL);
	}
	return (&conn->chain[0]);
}

/*
 * Whether the handshake that just finished resumed a previous session.
 * The peer's certificate is absent in that case, which is not an error:
 * the PSK is what authenticated the server.
 */
int
tls_conn_resumed(const tls_conn_t *conn)
{
	if (conn == NULL) {
		return (0);
	}
	return (conn->resumed);
}

const char *
tls_conn_server_name(const tls_conn_t *conn)
{
	return (conn != NULL ? conn->server_name : NULL);
}
