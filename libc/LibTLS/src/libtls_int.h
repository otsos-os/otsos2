/* !DEFINES!

$define %type tls_hash_ops as hash operations the key schedule needs
$define %func tls_hash_ops as function with args uint16_t

*/

/* !SPACE!

$space %internal tls_hash_ops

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

#ifndef LIBTLS_INT_H
#define LIBTLS_INT_H

#include <libtls.h>

#include <stddef.h>
#include <stdint.h>

/*
 * A cipher suite pins both an AEAD and a hash.  The hash is used in three
 * places (the transcript, HMAC inside HKDF, and the key schedule labels),
 * so it is described once as a table of operations and every caller goes
 * through tls_hash_ops instead of switching on the hash id.
 */
typedef struct tls_hash_ops {
	size_t	digest_len;
	void	(*init)(tls_hash_state_t *state);
	void	(*update)(tls_hash_state_t *state, const void *data,
		    size_t len);
	void	(*final)(tls_hash_state_t *state, uint8_t *out);
	int	(*extract)(uint8_t *prk, const void *salt, size_t salt_len,
		    const void *ikm, size_t ikm_len);
	int	(*expand)(uint8_t *out, size_t out_len, const uint8_t *prk,
		    const void *info, size_t info_len);
} tls_hash_ops_t;

const tls_hash_ops_t	*tls_hash_ops(uint16_t hash);

#endif
