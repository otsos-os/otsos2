/* !DEFINES!

$define %func hex_digit as function with args char c
$define %func main as start with args int argc, char **argv

*/

/* !SPACE!

$space %internal hex_digit
$space %export main

*/

/*
 * BSD 2-Clause License
 *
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

#include <errno.h>
#include <native.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "yabox.h"

static int
hex_digit(char c)
{
	if (c >= '0' && c <= '9') {
		return (c - '0');
	}
	if (c >= 'a' && c <= 'f') {
		return (c - 'a' + 10);
	}
	if (c >= 'A' && c <= 'F') {
		return (c - 'A' + 10);
	}
	return (-1);
}

int
main(int argc, char **argv)
{
	char buf[32];
	const char *hex;
	int d[6];
	int r, g, b, i, pos;

	if (argc > 2) {
		fprintf(stderr, "usage: color [RRGGBB | reset]\n");
		return (2);
	}
	if (argc < 2 || !strcmp(argv[1], "reset")) {
		printf("\033[0m\033[39m");
		return (0);
	}

	hex = argv[1];
	if (hex[0] == '#') {
		hex++;
	}
	if (hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X')) {
		hex += 2;
	}
	if (strlen(hex) != 6) {
		puts("color: need 6 hex digits (e.g. FF0000)");
		return (1);
	}
	for (i = 0; i < 6; i++) {
		d[i] = hex_digit(hex[i]);
		if (d[i] < 0) {
			puts("color: invalid hex");
			return (1);
		}
	}
	r = (d[0] << 4) | d[1];
	g = (d[2] << 4) | d[3];
	b = (d[4] << 4) | d[5];
	pos = snprintf(buf, sizeof(buf), "\033[38;2;%d;%d;%dm", r, g, b);
	if (pos > 0) {
		return (dataWriteFull(ioGetStandard(IO_STANDARD_OUTPUT),
		    buf, (size_t)pos) != 0);
	}
	return (0);
}
