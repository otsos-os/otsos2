/* !DEFINES!

$define %func sysRandom as function with args buffer, length

*/

/* !SPACE!

$space %internal sysRandom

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
 * Host implementation of the one native call the libraries make: fill a
 * buffer with random bytes.  getrandom(2) is the host's own source, so the
 * test measures the libraries and not a fake random generator.
 */

#include <native.h>

#include <errno.h>
#include <stddef.h>
#include <sys/random.h>

int
sysRandom(void *buf, size_t len)
{
	ssize_t	got;
	size_t	off;

	if (buf == NULL || len == 0) {
		errno = EINVAL;
		return (-1);
	}
	off = 0;
	while (off < len) {
		got = getrandom((char *)buf + off, len - off, 0);
		if (got < 0) {
			if (errno == EINTR) {
				continue;
			}
			return (-1);
		}
		off += (size_t)got;
	}
	return ((int)len);
}
