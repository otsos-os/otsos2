/* !DEFINES!

$define %type tls_session_cache as client side ticket cache
$define %func session_name_eq as function with args a, b
$define %func session_alpn_match as function with args session, alpn, alpn count
$define %func session_expired as function with args session, now
$define %func tls_session_cache_store as function with args cache, session
$define %func tls_session_cache_lookup as function with args cache, name, alpn, alpn count, now, session
$define %func tls_session_cache_new as function with args max entries
$define %func tls_session_cache_free as procedure with args cache
$define %func tls_session_cache_count as function with args cache
$define %func tls_session_cache_clear as function with args cache

*/

/* !SPACE!

$space %internal session_name_eq, session_alpn_match, session_expired
$space %internal tls_session_cache_store
$space %internal tls_session_cache_lookup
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
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * Client side session cache.
 *
 * A ticket is only ever offered back to the server that issued it, with
 * the name and the ALPN it was issued for, while it is still inside its
 * lifetime, and only for as many entries as the owner asked for.  Every
 * one of those conditions is checked here rather than at the call site,
 * because a mismatch is not an error the caller should have to think
 * about: the handshake simply starts from scratch instead.
 *
 * The cache never touches the filesystem and never allocates per entry
 * after creation, so a ticket lasts exactly as long as the process that
 * holds it.  That split is deliberate: an OS process may have no
 * writable filesystem, and a library that silently wrote ticket files
 * would be a surprise, while a caller that does have somewhere to put
 * them can keep the cache alive for as long as it likes.
 */

#include "session_int.h"
#include "libtls_int.h"

#include <libtls.h>

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* A cache larger than this is a caller mistake, not a use case. */
#define TLS_SESSION_CACHE_MAX		256

struct tls_session_cache {
	tls_session_t	*entries;
	size_t		cap;
	size_t		count;
	size_t		next;
};

/*
 * Host names are compared without regard to case, the way DNS resolves
 * them, so a ticket for "Example.COM" is found again when the same name
 * is spelled differently.
 */
static int
session_name_eq(const char *a, const char *b)
{
	unsigned char	ca, cb;

	if (a == NULL || b == NULL) {
		return (0);
	}
	for (;;) {
		ca = (unsigned char)*a++;
		cb = (unsigned char)*b++;
		if (ca >= 'A' && ca <= 'Z') {
			ca = (unsigned char)(ca - 'A' + 'a');
		}
		if (cb >= 'A' && cb <= 'Z') {
			cb = (unsigned char)(cb - 'A' + 'a');
		}
		if (ca != cb) {
			return (0);
		}
		if (ca == '\0') {
			return (1);
		}
	}
}

/*
 * A ticket is tied to the protocol the connection negotiated.  Resuming
 * it with a different application protocol would hand the server a PSK
 * that authenticated a different kind of session, so the recorded name
 * has to be one of the names now offered, and a session that recorded no
 * ALPN can only be used when none is offered.
 */
static int
session_alpn_match(const tls_session_t *session, const char *const *alpn,
    size_t alpn_count)
{
	size_t	i;

	if (session->alpn[0] == '\0') {
		return (alpn_count == 0 || alpn == NULL);
	}
	if (alpn == NULL) {
		return (0);
	}
	for (i = 0; i < alpn_count; i++) {
		if (alpn[i] != NULL && strcmp(alpn[i], session->alpn) == 0) {
			return (1);
		}
	}
	return (0);
}

/*
 * The server's lifetime is a promise, not a guarantee: it may reject the
 * ticket anyway, which the handshake handles as a full handshake.  An
 * entry whose lifetime has run out, or whose timestamp is in the future
 * because the clock moved backwards, is treated as if it were not there.
 */
static int
session_expired(const tls_session_t *session, int64_t now)
{
	if (session->lifetime == 0) {
		return (1);
	}
	if (session->received_at > now) {
		return (1);
	}
	if (now - session->received_at > (int64_t)session->lifetime) {
		return (1);
	}
	return (0);
}

tls_session_cache_t *
tls_session_cache_new(size_t max_entries)
{
	tls_session_cache_t	*cache;

	if (max_entries == 0) {
		max_entries = TLS_SESSION_CACHE_DEFAULT;
	}
	if (max_entries > TLS_SESSION_CACHE_MAX) {
		max_entries = TLS_SESSION_CACHE_MAX;
	}
	cache = calloc(1, sizeof(*cache));
	if (cache == NULL) {
		return (NULL);
	}
	cache->entries = calloc(max_entries, sizeof(*cache->entries));
	if (cache->entries == NULL) {
		free(cache);
		return (NULL);
	}
	cache->cap = max_entries;
	return (cache);
}

void
tls_session_cache_free(tls_session_cache_t *cache)
{
	if (cache == NULL) {
		return;
	}
	if (cache->entries != NULL) {
		lc_wipe(cache->entries,
		    cache->cap * sizeof(*cache->entries));
		free(cache->entries);
	}
	lc_wipe(cache, sizeof(*cache));
	free(cache);
}

size_t
tls_session_cache_count(const tls_session_cache_t *cache)
{
	if (cache == NULL) {
		return (0);
	}
	return (cache->count);
}

int
tls_session_cache_clear(tls_session_cache_t *cache)
{
	if (cache == NULL) {
		return (TLS_ERR_INVAL);
	}
	lc_wipe(cache->entries, cache->cap * sizeof(*cache->entries));
	cache->count = 0;
	cache->next = 0;
	return (TLS_OK);
}

/*
 * A ticket for a name and protocol that is already stored replaces the
 * one there: servers issue a fresh ticket after every handshake, and
 * keeping the stale ones around would push out the entries for other
 * servers.  Otherwise a free slot is used, and failing that the oldest
 * slot in round robin order.
 */
int
tls_session_cache_store(tls_session_cache_t *cache,
    const tls_session_t *session)
{
	tls_session_t	*dst;
	size_t		i, target;
	int		live;

	if (cache == NULL || session == NULL ||
	    session->ticket_len > TLS_TICKET_MAX ||
	    session->session_id_len > TLS_SESSION_ID_MAX ||
	    session->name[0] == '\0') {
		return (TLS_ERR_INVAL);
	}
	/*
	 * What makes an entry usable differs by version.  A TLS 1.3 one is
	 * a PSK and the ticket identity that goes with it; a TLS 1.2 one
	 * carries a master secret and is found either by its ticket or by
	 * the session id the server chose, so it needs at least one of
	 * those and nothing else.
	 */
	if (session->version == TLS_VERSION_1_2) {
		if (tls_suite_find(session->suite) == NULL ||
		    tls_hash_ops(session->hash) == NULL) {
			return (TLS_ERR_INVAL);
		}
		if (session->ticket_len == 0 &&
		    session->session_id_len == 0) {
			return (TLS_ERR_INVAL);
		}
	} else if (session->ticket_len == 0 || session->psk_len == 0 ||
	    session->psk_len > TLS_SECRET_MAX) {
		return (TLS_ERR_INVAL);
	}
	target = cache->cap;
	live = 0;
	for (i = 0; i < cache->cap; i++) {
		dst = &cache->entries[i];
		if (dst->live && session_name_eq(dst->name, session->name) &&
		    strcmp(dst->alpn, session->alpn) == 0) {
			target = i;
			live = 1;
			break;
		}
		if (!dst->live && target == cache->cap) {
			target = i;
		}
	}
	if (target == cache->cap) {
		target = cache->next;
		cache->next = (cache->next + 1) % cache->cap;
		live = cache->entries[target].live;
	}
	dst = &cache->entries[target];
	lc_wipe(dst, sizeof(*dst));
	*dst = *session;
	(void)strncpy(dst->name, session->name, sizeof(dst->name) - 1);
	dst->name[sizeof(dst->name) - 1] = '\0';
	(void)strncpy(dst->alpn, session->alpn, sizeof(dst->alpn) - 1);
	dst->alpn[sizeof(dst->alpn) - 1] = '\0';
	dst->live = 1;
	if (!live) {
		cache->count++;
	}
	return (TLS_OK);
}

/*
 * Returns 1 and fills out the best usable session for this name, or 0
 * when there is none and the connection has to start from scratch.  An
 * expired entry is dropped rather than left behind, so a long lived
 * process does not keep paying for tickets a server has already retired.
 */
int
tls_session_cache_lookup(tls_session_cache_t *cache, const char *name,
    const char *const *alpn, size_t alpn_count, int64_t now,
    tls_session_t *out)
{
	tls_session_t	*entry;
	size_t		i;

	if (cache == NULL || name == NULL || out == NULL) {
		return (0);
	}
	for (i = 0; i < cache->cap; i++) {
		entry = &cache->entries[i];
		if (!entry->live) {
			continue;
		}
		if (session_expired(entry, now)) {
			lc_wipe(entry, sizeof(*entry));
			if (cache->count > 0) {
				cache->count--;
			}
			continue;
		}
		if (!session_name_eq(entry->name, name) ||
		    !session_alpn_match(entry, alpn, alpn_count)) {
			continue;
		}
		*out = *entry;
		return (1);
	}
	return (0);
}
