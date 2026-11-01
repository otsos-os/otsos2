/* !DEFINES!

$define %func tls_strerror as function with args int

*/

/* !SPACE!

$space %export tls_strerror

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
 * Every code the library can return has a string here.  Codes are
 * negative, so the switch is on exact values rather than ranges.
 */

#include <libtls.h>

const char *
tls_strerror(int err)
{
	switch (err) {
	case TLS_OK:
		return ("ok");
	case TLS_ERR_INVAL:
		return ("invalid argument");
	case TLS_ERR_NOMEM:
		return ("out of memory");
	case TLS_ERR_AGAIN:
		return ("would block");
	case TLS_ERR_IO:
		return ("transport error");
	case TLS_ERR_PROTO:
		return ("protocol violation");
	case TLS_ERR_CRYPTO:
		return ("cryptographic failure");
	case TLS_ERR_AUTH:
		return ("record authentication failed");
	case TLS_ERR_CERT:
		return ("certificate rejected");
	case TLS_ERR_UNSUPPORTED:
		return ("unsupported by this suite");
	case TLS_ERR_RECORD_LIMIT:
		return ("record limit for the key reached");
	case TLS_ERR_CLOSED:
		return ("connection closed");
	case TLS_ERR_INTERNAL:
		return ("internal inconsistency");
	default:
		return ("unknown error");
	}
}
