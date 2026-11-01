/* !DEFINES!

$define %func tls_test_crypto as function with args directory
$define %func tls_test_pki as function with args directory
$define %func tls_test_net as function with args host, port, path, bundle

*/

/* !SPACE!

$space %export tls_test_crypto, tls_test_pki, tls_test_net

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
 * Host test suite entry points.  Each returns 0 when every check passed
 * and the number of failures otherwise.
 */

#ifndef TLS_TEST_H
#define TLS_TEST_H

#include <stddef.h>
#include <stdint.h>

/*
 * A suite list to force a version or a single cipher suite.  NULL offers
 * everything this implementation has, which is what a browser does; the
 * network test sets it from its last argument so that each TLS 1.2 suite
 * can be exercised on its own.
 */
extern const uint16_t	*g_test_suites;
extern size_t		g_test_suites_count;
extern uint16_t		g_test_max_version;
/*
 * Set by an "insecure" selector: the handshake runs with no trust store and
 * no verification.  That is not a mode for a program to use, but it is the
 * one the browser's certificate download needs, because a trust store is
 * what verification is built from and there is nothing to check the first
 * one against; proving the library can do it against a real server is worth
 * a selector.
 */
extern int		g_test_insecure;

int	tls_test_crypto(const char *directory);
int	tls_test_pki(const char *directory);
int	tls_test_net(const char *host, int port, const char *path,
	    const char *bundle);

#endif
