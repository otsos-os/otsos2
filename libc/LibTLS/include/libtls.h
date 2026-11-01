/* !DEFINES!

$define %type tls_hash_state as union of every hash state TLS uses
$define %type tls_transcript as running handshake transcript hash
$define %type tls_suite as TLS 1.3 cipher suite description
$define %type tls_key_schedule as TLS 1.3 key schedule state
$define %type tls_record_keys as traffic keys and sequence for one direction
$define %func tls_strerror as function with args int
$define %func tls_hash_len as function with args uint16_t
$define %func tls_transcript_init as procedure with args tls_transcript *, uint16_t
$define %func tls_transcript_update as procedure with args tls_transcript *, const void *, size_t
$define %func tls_transcript_hash as function with args const tls_transcript *, uint8_t *
$define %func tls_hkdf_expand_label as function with args hash, out, out length, secret, label, context, context length
$define %func tls_derive_secret as function with args hash, out, secret, label, transcript hash
$define %func tls_suite_count as function with args void
$define %func tls_suite_at as function with args size_t
$define %func tls_suite_find as function with args uint16_t
$define %func tls_ks_init as procedure with args tls_key_schedule *, uint16_t
$define %func tls_ks_update as procedure with args tls_key_schedule *, const void *, size_t
$define %func tls_ks_hash as function with args const tls_key_schedule *, uint8_t *
$define %func tls_ks_early as function with args tls_key_schedule *, const void *, size_t
$define %func tls_ks_handshake as function with args tls_key_schedule *, const void *, size_t
$define %func tls_ks_master as function with args tls_key_schedule *
$define %func tls_ks_handshake_traffic as function with args const tls_key_schedule *, const char *, uint8_t *
$define %func tls_ks_application_traffic as function with args const tls_key_schedule *, const char *, uint8_t *
$define %func tls_ks_wipe as procedure with args tls_key_schedule *
$define %func tls_record_keys_init as function with args tls_record_keys *, const tls_suite *, const uint8_t *
$define %func tls_record_keys_wipe as procedure with args tls_record_keys *
$define %func tls_record_aad as procedure with args uint8_t *, uint8_t, size_t
$define %func tls_record_seal as function with args keys, opaque type, plaintext, plaintext length, ciphertext, tag
$define %func tls_record_open as function with args keys, opaque type, ciphertext, ciphertext length, tag, plaintext
$define %func tls_record12_keys_init as procedure with args keys, const tls_suite_t *, key, iv
$define %func tls_record12_wipe as procedure with args keys
$define %func tls_record12_seal as function with args keys, type, plaintext, plaintext length, out, out length
$define %func tls_record12_open as function with args keys, type, fragment, fragment length, plaintext
$define %func tls_prf as function with args hash, out, out length, secret, secret length, label, seed, seed length
$define %func tls12_master_secret as function with args hash, out, premaster, premaster length, client random, server random, session hash, session hash length
$define %func tls12_key_block as function with args hash, out, out length, master, client random, server random
$define %func tls12_verify_data as function with args hash, out, master, label, transcript hash
$define %func tls12_derive as function with args hash, suite, premaster, premaster length, client random, server random, session hash, session hash length, master, tx, rx
$define %func tls12_keys_from_master as function with args hash, suite, master, client random, server random, tx, rx
$define %func tls12_ske_verify as function with args cert, ske, client random, server random
$define %func tls_ec_public as function with args group, private key, private length, public key, public length
$define %func tls_ecdh as function with args group, private key, private length, peer, peer length, shared, shared length
$define %func tls_ecdsa_verify as function with args group, point, point length, hash, hash length, sig, sig length
$define %func tls_rsa_verify_pkcs1 as function with args key, hash, hash value, hash length, sig, sig length
$define %func tls_rsa_verify_pss as function with args key, hash, hash value, hash length, sig, sig length, salt length
$define %func tls_signature_verify as function with args scheme, key, message, message length, sig, sig length
$define %func tls_signature_verify_cert as function with args scheme, key, message, message length, sig, sig length
$define %func tls_ec_point_valid as function with args group, point, point length
$define %func tls_x509_parse as function with args der, der length, cert
$define %func tls_x509_valid_at as function with args cert, now
$define %func tls_x509_check_host as function with args cert, host
$define %func tls_x509_verify_signed_by as function with args cert, issuer
$define %func tls_trust_store_new as function with args void
$define %func tls_trust_store_free as procedure with args store
$define %func tls_trust_store_count as function with args store
$define %func tls_trust_store_add_der as function with args store, der, der length
$define %func tls_trust_store_add_pem as function with args store, pem, pem length
$define %func tls_trust_store_verify as function with args store, chain, count, host, now
$define %func tls_pem_next as function with args pem, pem length, label, out, out length, consumed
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
$define %func tls_session_cache_new as function with args max entries
$define %func tls_session_cache_free as procedure with args cache
$define %func tls_session_cache_count as function with args cache
$define %func tls_session_cache_clear as function with args cache

*/

/* !SPACE!

$space %export tls_hash_state, tls_transcript, tls_suite
$space %export tls_key_schedule, tls_record_keys
$space %export tls_strerror, tls_hash_len
$space %export tls_transcript_init, tls_transcript_update, tls_transcript_hash
$space %export tls_hkdf_expand_label, tls_derive_secret
$space %export tls_suite_count, tls_suite_at, tls_suite_find
$space %export tls_ks_init, tls_ks_update, tls_ks_hash
$space %export tls_ks_early, tls_ks_handshake, tls_ks_master
$space %export tls_ks_handshake_traffic, tls_ks_application_traffic
$space %export tls_ks_wipe
$space %export tls_record_keys_init, tls_record_keys_wipe
$space %export tls_record_aad, tls_record_seal, tls_record_open
$space %export tls_record12_keys_init, tls_record12_wipe
$space %export tls_record12_seal, tls_record12_open
$space %export tls_prf, tls12_master_secret, tls12_key_block
$space %export tls12_derive, tls12_keys_from_master, tls12_ske_verify
$space %export tls12_verify_data
$space %export tls_ec_public, tls_ecdh, tls_ecdsa_verify
$space %export tls_rsa_verify_pkcs1, tls_rsa_verify_pss
$space %export tls_signature_verify, tls_signature_verify_cert
$space %export tls_ec_point_valid
$space %export tls_x509_parse, tls_x509_valid_at, tls_x509_check_host
$space %export tls_x509_verify_signed_by
$space %export tls_trust_store_new, tls_trust_store_free
$space %export tls_trust_store_count
$space %export tls_trust_store_add_der, tls_trust_store_add_pem
$space %export tls_trust_store_verify
$space %export tls_pem_next
$space %export tls_conn_new, tls_conn_free, tls_handshake
$space %export tls_read, tls_write, tls_close
$space %export tls_conn_suite, tls_conn_alpn, tls_conn_peer
$space %export tls_conn_server_name, tls_conn_resumed
$space %export tls_session_cache_new, tls_session_cache_free
$space %export tls_session_cache_count, tls_session_cache_clear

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

#ifndef LIBTLS_H
#define LIBTLS_H

/*
 * LibTLS is a TLS client for the native otsos ABI, speaking TLS 1.3 and
 * TLS 1.2.  It builds on LibCrypto for the primitives and owns everything
 * the protocols themselves need: the handshake transcripts, both key
 * schedules, both record layers, the state machine and X.509.
 *
 * The header is split by layer.  Everything exported here is a complete
 * implementation, not a placeholder: the handshake, session resumption
 * and X.509 layers are built on top of these primitives rather than
 * stubbed into them.
 *
 * TLS 1.2 is deliberately narrower than the protocol allows.  Only the
 * AEAD suites are implemented -- the ECDHE-ECDSA and ECDHE-RSA AES-GCM
 * and ChaCha20-Poly1305 ones -- so the CBC, RC4, 3DES and static RSA key
 * exchange suites of RFC 5246 and its ancestors are absent by design, and
 * so are the finite-field DHE suites: this client offers X25519 and the
 * NIST curves and nothing else.  A server that can only answer with a
 * suite this client does not offer is refused with its own alert, which
 * is the correct outcome for a client that will not negotiate a broken
 * cipher.
 *
 * Two protections are requirements rather than options here: the extended
 * master secret extension (RFC 7627) must be echoed by a server doing a
 * full TLS 1.2 handshake, and renegotiation_info (RFC 5746) is always
 * sent, so no connection this library makes can be forced to renegotiate
 * or to share a master secret across handshakes.
 */

#include <libcrypto.h>

#include <stddef.h>
#include <stdint.h>

#define TLS_VERSION_1_3			0x0304u
#define TLS_VERSION_1_2			0x0303u
#define TLS_LEGACY_VERSION		0x0303u

/*
 * Where the system keeps the trust anchors a peer's chain is checked
 * against.  The library never opens it: a caller reads the file and hands
 * the PEM over, which is what keeps this layer free of file I/O.  The path
 * is here because it is part of the shape of the system rather than of any
 * one program, and every TLS client on it looks in the same place.
 *
 * Nothing ships at that path.  A trust store is a list of public keys
 * belonging to somebody else, so the system does not carry one: it is
 * fetched once by whoever wants it (dcerts --tls does exactly
 * that) and read from then on.
 */
#define TLS_CA_FILE			"/usr/security/certs/roots.pem"

/*
 * Record and handshake limits from RFC 8446.  The record layer never
 * produces a TLSCiphertext larger than 2^14 + 256 bytes, and the
 * plaintext of a record is capped at 2^14.
 */
#define TLS_MAX_PLAINTEXT		16384
#define TLS_MAX_CIPHERTEXT		(TLS_MAX_PLAINTEXT + 256)
#define TLS_RECORD_HEADER_SIZE		5
#define TLS_RECORD_AAD_SIZE		5
#define TLS_AEAD_TAG_MAX		16

/*
 * TLS 1.2 protects a record with the sequence number, so its additional
 * data is the five byte header preceded by that number, and AES-GCM there
 * puts an eight byte explicit nonce on the wire in front of the
 * ciphertext (RFC 5246 section 6.2.3.3, RFC 5288 section 3).
 */
#define TLS_RECORD12_AAD_SIZE		13
#define TLS_RECORD12_EXPLICIT_SIZE	8

#define TLS_SECRET_MAX			LC_SHA384_DIGEST_SIZE

/* Content types, including the ones TLS 1.3 keeps for compatibility. */
#define TLS_CONTENT_CHANGE_CIPHER_SPEC	20
#define TLS_CONTENT_ALERT		21
#define TLS_CONTENT_HANDSHAKE		22
#define TLS_CONTENT_APPLICATION_DATA	23

/* Alert levels and the descriptions the record layer can raise. */
#define TLS_ALERT_WARNING		1
#define TLS_ALERT_FATAL			2

/* Error codes.  Every entry has a string in tls_strerror. */
#define TLS_OK				0
#define TLS_ERR_INVAL			(-1)
#define TLS_ERR_NOMEM			(-2)
#define TLS_ERR_AGAIN			(-3)
#define TLS_ERR_IO			(-4)
#define TLS_ERR_PROTO			(-5)
#define TLS_ERR_CRYPTO			(-6)
#define TLS_ERR_AUTH			(-7)
#define TLS_ERR_CERT			(-8)
#define TLS_ERR_UNSUPPORTED		(-9)
#define TLS_ERR_RECORD_LIMIT		(-10)
#define TLS_ERR_CLOSED			(-11)
#define TLS_ERR_INTERNAL		(-12)

/* Hash identifiers used by the key schedule and the suite table. */
#define TLS_HASH_SHA256			1
#define TLS_HASH_SHA384			2

/*
 * SHA-512 is never the hash of a TLS 1.3 cipher suite, so it never drives
 * the key schedule; it exists because RSA signatures may use it, and the
 * signature layer hashes through the same table as everything else.
 */
#define TLS_HASH_SHA512			3

/* AEAD identifiers used by the record layer. */
#define TLS_AEAD_AES_128_GCM		1
#define TLS_AEAD_AES_256_GCM		2
#define TLS_AEAD_CHACHA20_POLY1305	3

/* The three cipher suites mandatory for TLS 1.3 (RFC 8446 section 9.1). */
#define TLS_SUITE_AES_128_GCM_SHA256		0x1301u
#define TLS_SUITE_AES_256_GCM_SHA384		0x1302u
#define TLS_SUITE_CHACHA20_POLY1305_SHA256	0x1303u

/*
 * The TLS 1.2 suites this implementation offers.  All of them use
 * ephemeral ECDHE for forward secrecy and an AEAD for the record layer;
 * CBC suites are left out on purpose, because their padding makes them a
 * padding oracle waiting to happen, and so is RSA key exchange, which has
 * no forward secrecy at all.
 */
#define TLS_SUITE_ECDHE_ECDSA_AES_128_GCM_SHA256	0xc02bu
#define TLS_SUITE_ECDHE_ECDSA_AES_256_GCM_SHA384	0xc02cu
#define TLS_SUITE_ECDHE_RSA_AES_128_GCM_SHA256		0xc02fu
#define TLS_SUITE_ECDHE_RSA_AES_256_GCM_SHA384		0xc030u
#define TLS_SUITE_ECDHE_RSA_CHACHA20_POLY1305_SHA256	0xcca8u
#define TLS_SUITE_ECDHE_ECDSA_CHACHA20_POLY1305_SHA256	0xcca9u

/* Named groups (RFC 8446 section 4.2.7). */
#define TLS_GROUP_SECP256R1		0x0017u
#define TLS_GROUP_SECP384R1		0x0018u
#define TLS_GROUP_X25519		0x001du

/* Signature schemes (RFC 8446 section 4.2.3). */
#define TLS_SIG_RSA_PKCS1_SHA256	0x0401u
#define TLS_SIG_ECDSA_SECP256R1_SHA256	0x0403u
#define TLS_SIG_RSA_PKCS1_SHA384	0x0501u
#define TLS_SIG_ECDSA_SECP384R1_SHA384	0x0503u
#define TLS_SIG_RSA_PKCS1_SHA512	0x0601u
#define TLS_SIG_RSA_PSS_RSAE_SHA256	0x0804u
#define TLS_SIG_RSA_PSS_RSAE_SHA384	0x0805u
#define TLS_SIG_RSA_PSS_RSAE_SHA512	0x0806u
#define TLS_SIG_ED25519			0x0807u
#define TLS_SIG_RSA_PSS_PSS_SHA256	0x0809u
#define TLS_SIG_RSA_PSS_PSS_SHA384	0x080au
#define TLS_SIG_RSA_PSS_PSS_SHA512	0x080bu

/* Public key types. */
#define TLS_PK_RSA			1
#define TLS_PK_EC			2
#define TLS_PK_ED25519			3

/*
 * A handshake message is buffered in full before it is parsed, because
 * parsing reads structurally (a certificate list, an extension block) and
 * a message can be split across records.  The bound is a deliberate limit
 * rather than an open-ended allocation: 32 KiB is far above any real
 * certificate chain, and exceeding it fails the handshake instead of
 * letting a peer make the client grow without limit.
 */
#define TLS_HANDSHAKE_MAX		32768
#define TLS_TICKET_MAX			1024
#define TLS_SESSION_CACHE_DEFAULT	16
#define TLS_SESSION_ID_MAX		32
/*
 * A TLS 1.2 master secret is always 48 bytes whatever the suite's PRF
 * hash is (RFC 5246 section 8.1), so it is the one secret whose size is
 * not the hash length.
 */
#define TLS_MASTER_SECRET_SIZE		48
/* Every TLS 1.2 Finished message carries twelve bytes of verify_data. */
#define TLS_VERIFY_DATA_SIZE		12
/*
 * Bounds on the HelloRetryRequest cookie.  RFC 8446 allows the server to
 * send up to 2^16-1 bytes, but a cookie is a few dozen bytes in practice,
 * and a client that buffers an arbitrary one hands the peer a way to make
 * it allocate: anything larger than this is refused as a protocol error.
 */
#define TLS_COOKIE_MAX			512
#define TLS_ALPN_MAX			16
#define TLS_ALPN_NAME_MAX		64

/* Handshake message types (RFC 8446 section 4, RFC 5246 section 7.4). */
#define TLS_HS_CLIENT_HELLO		1
#define TLS_HS_SERVER_HELLO		2
#define TLS_HS_NEW_SESSION_TICKET	4
#define TLS_HS_END_OF_EARLY_DATA	5
#define TLS_HS_ENCRYPTED_EXTENSIONS	8
#define TLS_HS_CERTIFICATE		11
#define TLS_HS_SERVER_KEY_EXCHANGE	12
#define TLS_HS_CERTIFICATE_REQUEST	13
#define TLS_HS_SERVER_HELLO_DONE	14
#define TLS_HS_CERTIFICATE_VERIFY	15
#define TLS_HS_CLIENT_KEY_EXCHANGE	16
#define TLS_HS_FINISHED		20
#define TLS_HS_KEY_UPDATE		24
#define TLS_HS_MESSAGE_HASH		254

/* Extensions this client cares about (RFC 8446 section 4.2, RFC 5246). */
#define TLS_EXT_SERVER_NAME		0
#define TLS_EXT_SUPPORTED_GROUPS	10
#define TLS_EXT_EC_POINT_FORMATS	11
#define TLS_EXT_SIGNATURE_ALGORITHMS	13
#define TLS_EXT_ALPN			16
#define TLS_EXT_EXTENDED_MASTER_SECRET	23
#define TLS_EXT_SESSION_TICKET		35
#define TLS_EXT_PRE_SHARED_KEY		41
#define TLS_EXT_SUPPORTED_VERSIONS	43
#define TLS_EXT_COOKIE			44
#define TLS_EXT_PSK_KEY_EXCHANGE_MODES	45
#define TLS_EXT_KEY_SHARE		51
#define TLS_EXT_RENEGOTIATION_INFO	0xff01

/*
 * psk_key_exchange_modes (RFC 8446 section 4.2.9).  Only the DHE mode is
 * ever offered: a resumed handshake still runs an ephemeral key exchange,
 * so it keeps forward secrecy exactly like a full one.
 */
#define TLS_PSK_MODE_DHE_KE		1

/*
 * X.509 limits: SAN entries per certificate, DNS name length, chain depth.
 * Real certificates carry far more names than one might expect -- the
 * Wikimedia one has forty -- so the limit is set where a genuine
 * certificate fits: matching a host against a list that was silently
 * truncated would fail on a name the certificate does hold.
 */
#define TLS_X509_SAN_MAX		48
#define TLS_X509_DNS_MAX		128
#define TLS_X509_MAX_CHAIN		8

/*
 * Key usage bits that matter for a TLS server certificate (RFC 5280
 * section 4.2.1.3).
 */
#define TLS_KU_DIGITAL_SIGNATURE	0x0001
#define TLS_KU_KEY_ENCIPHERMENT		0x0004
#define TLS_KU_KEY_CERT_SIGN		0x0020
#define TLS_KU_CRL_SIGN			0x0040

/* An RSA modulus this implementation accepts is capped at 4096 bits. */
#define TLS_RSA_MAX_MODULUS		512
#define TLS_EC_POINT_MAX		(1 + 2 * 48)

/*
 * The largest HkdfLabel LibTLS will build: two length bytes, a one byte
 * label length, the six byte "tls13 " prefix, a label of up to 249 bytes,
 * a one byte context length and a context of up to 255 bytes.
 */
#define TLS_HKDF_LABEL_MAX		249
#define TLS_HKDF_INFO_MAX		514

typedef union tls_hash_state {
	lc_sha256_ctx	sha256;
	lc_sha384_ctx	sha384;
	lc_sha512_ctx	sha512;
} tls_hash_state_t;

/*
 * The running transcript hash.  It is fed every handshake message exactly
 * as it appears on the wire, and it can be snapshotted at any point
 * without disturbing the running state, which is what Derive-Secret needs
 * at each stage of the key schedule.
 */
typedef struct tls_transcript {
	tls_hash_state_t	state;
	uint16_t		hash;
} tls_transcript_t;

typedef struct tls_suite {
	uint16_t	id;
	const char	*name;
	uint16_t	version;
	uint16_t	aead;
	uint16_t	hash;
	uint16_t	key_len;
	uint16_t	iv_len;
	uint16_t	tag_len;
	uint16_t	hash_len;
} tls_suite_t;

/*
 * TLS 1.3 key schedule (RFC 8446 section 7.1).  The three secrets are kept
 * so that each stage can derive its traffic secrets, and the transcript is
 * kept inside so that every Derive-Secret uses exactly the messages seen
 * so far.
 */
typedef struct tls_key_schedule {
	tls_transcript_t	transcript;
	uint16_t		hash;
	uint8_t			early[TLS_SECRET_MAX];
	uint8_t			handshake[TLS_SECRET_MAX];
	uint8_t			master[TLS_SECRET_MAX];
} tls_key_schedule_t;

/*
 * Traffic keys for one direction.  TLS 1.3 derives the AEAD key and the
 * static IV from the traffic secret, and builds each record nonce by
 * exclusive-oring the record sequence number into the IV.
 */
typedef struct tls_rsa_key {
	uint8_t		modulus[TLS_RSA_MAX_MODULUS];
	size_t		modulus_len;
	uint32_t	exponent;
} tls_rsa_key_t;

/*
 * A public key in the shape the signature schemes need.  Only one of the
 * three members is meaningful, chosen by type, and the EC point is kept in
 * the uncompressed form exactly as it appeared in the certificate or in
 * the peer's key share.
 */
typedef struct tls_pubkey {
	uint8_t		rsa_modulus[TLS_RSA_MAX_MODULUS];
	uint8_t		ec_point[TLS_EC_POINT_MAX];
	uint8_t		ed_key[LC_ED25519_PUBLIC_KEY_SIZE];
	size_t		rsa_modulus_len;
	size_t		ec_point_len;
	uint16_t	type;
	uint16_t	group;
	uint16_t	bits;
	uint32_t	rsa_exponent;
} tls_pubkey_t;

/*
 * A parsed certificate.  The structure owns nothing: der, tbs, issuer,
 * subject and sig all point into the caller's DER buffer, which must stay
 * alive as long as the parsed form is used.  The raw byte ranges are kept
 * because a certificate signature is computed over the exact encoding of
 * the TBSCertificate, not over a re-encoding of it.
 */
typedef struct tls_x509_cert {
	const uint8_t	*der;
	size_t		der_len;
	const uint8_t	*tbs;
	size_t		tbs_len;
	const uint8_t	*issuer;
	size_t		issuer_len;
	const uint8_t	*subject;
	size_t		subject_len;
	const uint8_t	*sig;
	size_t		sig_len;
	tls_pubkey_t	key;
	int64_t		not_before;
	int64_t		not_after;
	uint16_t	sig_scheme;
	uint8_t		serial[20];
	size_t		serial_len;
	int		is_ca;
	int		path_len;
	int		key_usage;
	int		eku_present;
	int		eku_server_auth;
	int		san_count;
	char		san[TLS_X509_SAN_MAX][TLS_X509_DNS_MAX];
} tls_x509_cert_t;

/*
 * The transport is two callbacks over an opaque context, so the library
 * never includes the kernel's network ABI: the browser passes its own
 * netRecv/netSend wrappers.  A callback returns the number of bytes moved,
 * TLS_ERR_AGAIN when it would block, or any other TLS_ERR_* on failure.
 */
typedef struct tls_transport {
	int	(*read)(void *ctx, void *buf, size_t len);
	int	(*write)(void *ctx, const void *buf, size_t len);
	void	*ctx;
} tls_transport_t;

/*
 * Two types are only ever handled through pointers: the trust store,
 * because nothing outside the library needs to look inside a root
 * certificate, and the session cache, because a resumption ticket is
 * opaque to the caller.  Both are declared here because the connection
 * configuration refers to them.
 */
typedef struct tls_trust_store tls_trust_store_t;

/*
 * A resumption ticket is opaque to the caller: the cache keeps the ticket
 * bytes, the PSK derived from it and the metadata that decides whether it
 * may be offered again (name, ALPN, suite, age, lifetime).  The cache is
 * owned by the caller and passed in the config, so the library never
 * touches the filesystem.
 */
typedef struct tls_session_cache tls_session_cache_t;

typedef struct tls_config {
	const char	*server_name;
	const char	*const *alpn;
	size_t		alpn_count;
	tls_trust_store_t *store;
	tls_session_cache_t *cache;
	int		verify;
	int64_t		now;
	const uint16_t	*suites;
	size_t		suite_count;
	const uint16_t	*groups;
	size_t		group_count;
	/*
	 * The oldest and the newest protocol version this connection may
	 * use, either TLS_VERSION_1_2 or TLS_VERSION_1_3.  Zero means the
	 * default: as new as TLS 1.3 and as old as TLS 1.2, so a caller
	 * that says nothing gets the same offer a browser makes.  Asking
	 * for a single version is a normal thing to want -- an appliance
	 * that has to talk to one old server, or a test that needs to
	 * exercise the older path against a server that would otherwise
	 * answer with the newer one.
	 */
	uint16_t	min_version;
	uint16_t	max_version;
} tls_config_t;

typedef struct tls_record_keys {
	uint16_t	suite;
	uint16_t	aead;
	uint16_t	hash;
	uint16_t	key_len;
	uint16_t	iv_len;
	uint16_t	tag_len;
	uint64_t	sequence;
	uint8_t		key[LC_AES_MAX_KEY_SIZE];
	uint8_t		iv[LC_CHACHA20_POLY1305_NONCE_SIZE];
} tls_record_keys_t;

/*
 * TLS 1.2 record keys.  The differences from the TLS 1.3 ones are all in
 * how a record is framed, not in the AEAD: the sequence number is part of
 * the additional data, so it has to be tracked here, and AES-GCM carries
 * an explicit nonce on the wire while ChaCha20-Poly1305 does not, because
 * its nonce is the static IV exclusive-ored with that same sequence
 * number (RFC 5288 section 3, RFC 7905 section 2).
 */
typedef struct tls_record12_keys {
	uint16_t	suite;
	uint16_t	aead;
	uint16_t	hash;
	uint16_t	key_len;
	uint16_t	iv_len;
	uint16_t	tag_len;
	uint64_t	sequence;
	uint8_t		key[LC_AES_MAX_KEY_SIZE];
	/*
	 * The static IV out of the key block.  AES-GCM uses four bytes of
	 * it and carries the other eight on the wire as the explicit
	 * nonce; ChaCha20-Poly1305 uses all twelve and sends none, because
	 * its nonce is this IV exclusive-ored with the sequence number
	 * (RFC 5288 section 3, RFC 7905 section 2).
	 */
	uint8_t		iv[LC_CHACHA20_POLY1305_NONCE_SIZE];
} tls_record12_keys_t;

const char	*tls_strerror(int err);

size_t		tls_hash_len(uint16_t hash);

void		tls_transcript_init(tls_transcript_t *transcript, uint16_t hash);
void		tls_transcript_update(tls_transcript_t *transcript,
		    const void *data, size_t len);
int		tls_transcript_hash(const tls_transcript_t *transcript,
		    uint8_t *out);

int		tls_hkdf_expand_label(uint16_t hash, uint8_t *out,
		    size_t out_len, const uint8_t *secret, const char *label,
		    const void *context, size_t context_len);
int		tls_derive_secret(uint16_t hash, uint8_t *out,
		    const uint8_t *secret, const char *label,
		    const void *transcript_hash);

size_t		tls_suite_count(void);
const tls_suite_t	*tls_suite_at(size_t index);
const tls_suite_t	*tls_suite_find(uint16_t id);

void		tls_ks_init(tls_key_schedule_t *ks, uint16_t hash);
void		tls_ks_update(tls_key_schedule_t *ks, const void *data,
		    size_t len);
int		tls_ks_hash(const tls_key_schedule_t *ks, uint8_t *out);
int		tls_ks_early(tls_key_schedule_t *ks, const void *psk,
		    size_t psk_len);
int		tls_ks_handshake(tls_key_schedule_t *ks, const void *shared,
		    size_t shared_len);
int		tls_ks_master(tls_key_schedule_t *ks);
int		tls_ks_handshake_traffic(const tls_key_schedule_t *ks,
		    const char *label, uint8_t *out);
int		tls_ks_application_traffic(const tls_key_schedule_t *ks,
		    const char *label, uint8_t *out);
void		tls_ks_wipe(tls_key_schedule_t *ks);

int		tls_record_keys_init(tls_record_keys_t *keys,
		    const tls_suite_t *suite, const uint8_t *secret);
void		tls_record_keys_wipe(tls_record_keys_t *keys);
void		tls_record_aad(uint8_t aad[TLS_RECORD_AAD_SIZE],
		    uint8_t opaque_type, size_t ciphertext_len);
int		tls_record_seal(tls_record_keys_t *keys, uint8_t opaque_type,
		    const void *plaintext, size_t plaintext_len,
		    void *ciphertext, uint8_t tag[TLS_AEAD_TAG_MAX]);
int		tls_record_open(tls_record_keys_t *keys, uint8_t opaque_type,
		    const void *ciphertext, size_t ciphertext_len,
		    const uint8_t tag[TLS_AEAD_TAG_MAX], void *plaintext);

/*
 * TLS 1.2 record layer.  Sealing writes the fragment as it goes on the
 * wire and reports its length, because AES-GCM prepends the explicit
 * nonce; opening takes the fragment as received and returns the plaintext
 * length, or a negative TLS_ERR_*.
 */
void		tls_record12_keys_init(tls_record12_keys_t *keys,
		    const tls_suite_t *suite, const uint8_t *key,
		    const uint8_t *iv);
void		tls_record12_wipe(tls_record12_keys_t *keys);
int		tls_record12_seal(tls_record12_keys_t *keys, uint8_t type,
		    const void *plaintext, size_t plaintext_len, void *out,
		    size_t *out_len);
int		tls_record12_open(tls_record12_keys_t *keys, uint8_t type,
		    const void *fragment, size_t fragment_len, void *plaintext);

/*
 * The TLS 1.2 PRF (RFC 5246 section 5) and the secrets derived from it.
 * It is not HKDF: it is P_hash over the suite's HMAC, and every TLS 1.2
 * secret comes out of it.
 */
int		tls_prf(uint16_t hash, uint8_t *out, size_t out_len,
		    const uint8_t *secret, size_t secret_len, const char *label,
		    const void *seed, size_t seed_len);
int		tls12_master_secret(uint16_t hash, uint8_t *out,
		    const uint8_t *premaster, size_t premaster_len,
		    const uint8_t client_random[32],
		    const uint8_t server_random[32], const uint8_t *session_hash,
		    size_t session_hash_len);
int		tls12_key_block(uint16_t hash, uint8_t *out, size_t out_len,
		    const uint8_t *master, const uint8_t client_random[32],
		    const uint8_t server_random[32]);
int		tls12_verify_data(uint16_t hash, uint8_t out[12],
		    const uint8_t *master, const char *label,
		    const uint8_t *transcript_hash);

/*
 * The rest of the TLS 1.2 handshake: deriving the master secret, the key
 * block and the two record key sets in one step, and checking the one
 * signature a server has to produce to prove it holds the certificate it
 * sent.  Both live in the handshake layer, not in the record layer.
 */
typedef struct tls12_ske tls12_ske_t;

int		tls12_derive(uint16_t hash, const tls_suite_t *suite,
		    const uint8_t *premaster, size_t premaster_len,
		    const uint8_t *client_random, const uint8_t *server_random,
		    const uint8_t *session_hash, size_t session_hash_len,
		    uint8_t *master, tls_record12_keys_t *tx,
		    tls_record12_keys_t *rx);
/*
 * The second half of the same derivation, for a resumed handshake: the
 * master secret is already known, and only the key block has to come out
 * of it and the two randoms of this connection (RFC 5246 section 8.1).
 */
int		tls12_keys_from_master(uint16_t hash, const tls_suite_t *suite,
		    const uint8_t *master, const uint8_t *client_random,
		    const uint8_t *server_random, tls_record12_keys_t *tx,
		    tls_record12_keys_t *rx);
int		tls12_ske_verify(const tls_x509_cert_t *cert,
		    const tls12_ske_t *ske, const uint8_t client_random[32],
		    const uint8_t server_random[32]);

int		tls_ec_public(uint16_t group, const uint8_t *private_key,
		    size_t private_len, uint8_t *public_key, size_t *public_len);
int		tls_ecdh(uint16_t group, const uint8_t *private_key,
		    size_t private_len, const uint8_t *peer, size_t peer_len,
		    uint8_t *shared, size_t *shared_len);
int		tls_ecdsa_verify(uint16_t group, const uint8_t *point,
		    size_t point_len, const uint8_t *hash, size_t hash_len,
		    const uint8_t *sig, size_t sig_len);

int		tls_rsa_verify_pkcs1(const tls_rsa_key_t *key, uint16_t hash,
		    const uint8_t *hash_value, size_t hash_len,
		    const uint8_t *sig, size_t sig_len);
int		tls_rsa_verify_pss(const tls_rsa_key_t *key, uint16_t hash,
		    const uint8_t *hash_value, size_t hash_len,
		    const uint8_t *sig, size_t sig_len, size_t salt_len);
/*
 * tls_signature_verify enforces the TLS 1.3 scheme and key pairing, which
 * is what a CertificateVerify must obey: an ecdsa_secp256r1_sha256
 * signature over a P-384 key is a peer error and is refused.
 *
 * X.509 is more relaxed: RFC 5758 lets a certificate on any of the named
 * curves be signed with ecdsa-with-SHA256, and real CA certificates do
 * exactly that, so tls_signature_verify_cert checks the same signature
 * without pinning the curve to the scheme.  Certificate chains use this
 * one; the handshake never does.
 */
int		tls_signature_verify(uint16_t scheme, const tls_pubkey_t *key,
		    const void *message, size_t message_len,
		    const void *sig, size_t sig_len);
int		tls_signature_verify_cert(uint16_t scheme,
		    const tls_pubkey_t *key, const void *message,
		    size_t message_len, const void *sig, size_t sig_len);
int		tls_ec_point_valid(uint16_t group, const uint8_t *point,
		    size_t point_len);

int		tls_x509_parse(const uint8_t *der, size_t der_len,
		    tls_x509_cert_t *cert);
int		tls_x509_valid_at(const tls_x509_cert_t *cert, int64_t now);
/*
 * Returns TLS_OK when one of the certificate's subjectAltName entries
 * matches the host, and TLS_ERR_CERT when none does: a wildcard matches
 * exactly one label, an IP address is not a DNS name, and a certificate
 * with no SAN never matches.  The common name is not consulted.
 */
int		tls_x509_check_host(const tls_x509_cert_t *cert, const char *host);
int		tls_x509_verify_signed_by(const tls_x509_cert_t *cert,
		    const tls_x509_cert_t *issuer);

/*
 * The trust store owns copies of the root certificates it is given, so
 * the caller's buffers can go away; verification parses a root on demand.
 */
tls_trust_store_t	*tls_trust_store_new(void);
void		tls_trust_store_free(tls_trust_store_t *store);
/*
 * How many anchors the store actually holds.  A bundle can contain a
 * certificate this implementation refuses (a non-CA, or an encoding it
 * cannot read), so the count is the only honest answer to "how many roots
 * did that file give me".
 */
size_t		tls_trust_store_count(const tls_trust_store_t *store);
int		tls_trust_store_add_der(tls_trust_store_t *store,
		    const uint8_t *der, size_t der_len);
int		tls_trust_store_add_pem(tls_trust_store_t *store, const void *pem,
		    size_t pem_len);
int		tls_trust_store_verify(tls_trust_store_t *store,
		    const tls_x509_cert_t *chain, size_t count, const char *host,
		    int64_t now);

/*
 * PEM decoding, used for the trust store and for anything else that reads
 * a "-----BEGIN <label>-----" block.  tls_pem_next returns 1 when it
 * decoded a block, 0 when the input holds no further block of that label,
 * and a negative TLS_ERR_* on a malformed block.
 */
int		tls_pem_next(const char *pem, size_t pem_len, const char *label,
		    uint8_t *out, size_t *out_len, size_t *consumed);

/*
 * A TLS 1.3 client connection.  The handshake and the record layer are
 * resumable: every entry point returns TLS_ERR_AGAIN when the transport
 * has nothing more to give right now, and the same call is made again
 * once there is.  No call blocks and no thread is owned by the library.
 */
typedef struct tls_conn tls_conn_t;

tls_conn_t	*tls_conn_new(const tls_config_t *config,
		    const tls_transport_t *io);
void		tls_conn_free(tls_conn_t *conn);
int		tls_handshake(tls_conn_t *conn);
int		tls_read(tls_conn_t *conn, void *buf, size_t len);
int		tls_write(tls_conn_t *conn, const void *buf, size_t len);
int		tls_close(tls_conn_t *conn);

const tls_suite_t	*tls_conn_suite(const tls_conn_t *conn);
const char	*tls_conn_alpn(const tls_conn_t *conn);
const tls_x509_cert_t	*tls_conn_peer(const tls_conn_t *conn);
const char	*tls_conn_server_name(const tls_conn_t *conn);
int		tls_conn_resumed(const tls_conn_t *conn);

/*
 * Session cache.  One cache can be shared by every connection a process
 * makes; like the rest of the library it is not thread safe, so a program
 * with several threads either gives each one its own cache or serialises
 * access to a shared one.
 *
 * A ticket is only ever offered back to the server, host name and
 * protocol it was issued for, and only while the lifetime the server gave
 * it lasts.  A cache that is full discards entries in the order they were
 * added.  Nothing is written to disk: tickets live as long as the cache.
 */
tls_session_cache_t	*tls_session_cache_new(size_t max_entries);
void		tls_session_cache_free(tls_session_cache_t *cache);
size_t		tls_session_cache_count(const tls_session_cache_t *cache);
int		tls_session_cache_clear(tls_session_cache_t *cache);

#endif
