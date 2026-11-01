/* !DEFINES!

$define %type tls_session as stored resumption session
$define %func tls_session_cache_store as function with args cache, session
$define %func tls_session_cache_lookup as function with args cache, name, alpn, alpn count, now, session

*/

/* !SPACE!

$space %internal tls_session_cache_store, tls_session_cache_lookup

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

#ifndef LIBTLS_SESSION_INT_H
#define LIBTLS_SESSION_INT_H

#include <libtls.h>

#include <stddef.h>
#include <stdint.h>

/*
 * What is kept for a possible resumption.  The PSK is stored instead of
 * the resumption master secret, so a ticket that a server never honours
 * still costs nothing beyond bytes that are useless on their own: a PSK
 * is bound to the ticket nonce and cannot be replayed against another
 * connection without the matching ticket identity.
 *
 * The ticket bytes are kept verbatim because the identity in the next
 * ClientHello must be exactly what the server issued, and the age fields
 * are kept so the obfuscated age can be recomputed when the ticket is
 * offered again.
 *
 * A TLS 1.2 session is remembered differently.  There is no PSK to derive:
 * RFC 5077 hands the whole session state to the server inside the ticket,
 * and a resumed handshake simply goes on using the master secret of the
 * original one, so that is what is stored, together with the session id
 * the server chose in case it resumes by id instead of by ticket.  The
 * version field says which of the two kinds of resumption an entry is for,
 * because the two are never mixed: a TLS 1.3 ticket is a PSK identity, a
 * TLS 1.2 one is an opaque blob, and offering either under the wrong
 * version is a protocol error.
 */
typedef struct tls_session {
	char		name[256];
	char		alpn[TLS_ALPN_NAME_MAX];
	uint8_t		psk[TLS_SECRET_MAX];
	uint8_t		ticket[TLS_TICKET_MAX];
	uint8_t		master[TLS_MASTER_SECRET_SIZE];
	uint8_t		session_id[TLS_SESSION_ID_MAX];
	size_t		ticket_len;
	size_t		psk_len;
	size_t		session_id_len;
	uint16_t	suite;
	uint16_t	hash;
	uint16_t	version;
	uint32_t	age_add;
	uint32_t	lifetime;
	int64_t		received_at;
	int		live;
} tls_session_t;

int	tls_session_cache_store(tls_session_cache_t *cache,
	    const tls_session_t *session);
int	tls_session_cache_lookup(tls_session_cache_t *cache, const char *name,
	    const char *const *alpn, size_t alpn_count, int64_t now,
	    tls_session_t *out);
#endif
