/* !DEFINES!

$define %func main as function with args arguments, argument vector
$define %func select_suites as procedure with args what

*/

/* !SPACE!

$space %internal select_suites
$space %export main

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
 * Host test runner:
 *   tls_test <vector-dir> [host [port [path [ca-bundle]]]]
 * Without a host only the offline sections run.
 */

#include "test.h"
#include "testutil.h"

#include <libtls.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * The TLS 1.2 suites, so that a run can pin the client to one of them and
 * the handshake, the PRF hash and the record framing of that suite are all
 * exercised for real.
 */
static const uint16_t	g_suites12_all[] = {
	0xc02bu, 0xc02cu, 0xc02fu, 0xc030u, 0xcca8u, 0xcca9u
};
static const uint16_t	g_suite12_ecdsa_aes128[] = { 0xc02bu };
static const uint16_t	g_suite12_ecdsa_aes256[] = { 0xc02cu };
static const uint16_t	g_suite12_rsa_aes128[] = { 0xc02fu };
static const uint16_t	g_suite12_rsa_aes256[] = { 0xc030u };
static const uint16_t	g_suite12_rsa_chacha[] = { 0xcca8u };
static const uint16_t	g_suite12_ecdsa_chacha[] = { 0xcca9u };

const uint16_t	*g_test_suites;
size_t		g_test_suites_count;
/*
 * When a selector pins the TLS 1.2 suites it pins the protocol version
 * with them.  A client that offered TLS 1.3 alongside two TLS 1.2 suites
 * would have a server answer with 1.3 and no suite in common, which says
 * nothing about the code under test; pinning the version is what makes
 * the TLS 1.2 handshake, its tickets and its resumption the thing being
 * exercised, against a local server and a real one alike.
 */
uint16_t	g_test_max_version;
int		g_test_insecure;

static void
select_suites(const char *what)
{
	if (what == NULL) {
		return;
	}
	/*
	 * A leading "insecure" turns verification off and leaves the rest of
	 * the selector to pick the suites, so "insecure" alone runs the
	 * default offer without a trust store.
	 */
	if (strncmp(what, "insecure", 8) == 0) {
		g_test_insecure = 1;
		what += 8;
		if (*what == '-') {
			what++;
		}
		if (*what == '\0') {
			return;
		}
	}
	if (strcmp(what, "12") == 0) {
		g_test_suites = g_suites12_all;
		g_test_suites_count =
		    sizeof(g_suites12_all) / sizeof(g_suites12_all[0]);
		g_test_max_version = TLS_VERSION_1_2;
	} else if (strcmp(what, "12-ecdsa-aes128") == 0) {
		g_test_suites = g_suite12_ecdsa_aes128;
		g_test_max_version = TLS_VERSION_1_2;
	} else if (strcmp(what, "12-ecdsa-aes256") == 0) {
		g_test_suites = g_suite12_ecdsa_aes256;
		g_test_max_version = TLS_VERSION_1_2;
	} else if (strcmp(what, "12-rsa-aes128") == 0) {
		g_test_suites = g_suite12_rsa_aes128;
		g_test_max_version = TLS_VERSION_1_2;
	} else if (strcmp(what, "12-rsa-aes256") == 0) {
		g_test_suites = g_suite12_rsa_aes256;
		g_test_max_version = TLS_VERSION_1_2;
	} else if (strcmp(what, "12-rsa-chacha") == 0) {
		g_test_suites = g_suite12_rsa_chacha;
		g_test_max_version = TLS_VERSION_1_2;
	} else if (strcmp(what, "12-ecdsa-chacha") == 0) {
		g_test_suites = g_suite12_ecdsa_chacha;
		g_test_max_version = TLS_VERSION_1_2;
	} else {
		printf("unknown suite selector '%s'\n", what);
		exit(2);
	}
	if (g_test_suites_count == 0) {
		g_test_suites_count = 1;
	}
}

int
main(int argc, char **argv)
{
	const char	*dir;
	const char	*host;
	const char	*path;
	const char	*bundle;
	int		port, failures;

	dir = argc > 1 ? argv[1] : "vectors";
	host = argc > 2 ? argv[2] : NULL;
	port = argc > 3 ? atoi(argv[3]) : 443;
	path = argc > 4 ? argv[4] : "/";
	bundle = argc > 5 ? argv[5] : "/etc/ssl/certs/ca-certificates.crt";
	select_suites(argc > 6 ? argv[6] : NULL);
	failures = 0;
	failures += tls_test_crypto(dir);
	failures += tls_test_pki(dir);
	if (host != NULL) {
		failures += tls_test_net(host, port, path, bundle);
	}
	printf("\n%s: %d checks, %d failed\n",
	    failures == 0 ? "ALL PASSED" : "FAILURES", g_checks, g_failed);
	return (failures == 0 ? 0 : 1);
}
