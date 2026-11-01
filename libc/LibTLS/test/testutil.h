/* !DEFINES!

$define %type vecblock as one key=value block from a vector file
$define %func check as procedure with args condition, what
$define %func vec_open as function with args path
$define %func vec_next as function with args file, block
$define %func vec_free as procedure with args block
$define %func vec_get as function with args block, name
$define %func vec_num as function with args block, name, fallback
$define %func vec_hex as function with args block, name, out, limit
$define %func hex2bin as function with args hex, out, limit
$define %func report as function with args section

*/

/* !SPACE!

$space %internal vec_open, vec_next, vec_free, vec_get, vec_num, vec_hex
$space %export check, hex2bin, report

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
 * The test harness: a check counter, a tiny reader for the vector files
 * the oracle writes, and hex conversion.  Nothing here is part of LibTLS.
 */

#ifndef TLS_TEST_UTIL_H
#define TLS_TEST_UTIL_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define TEST_VEC_FIELDS	16
#define TEST_VEC_NAME	32

typedef struct vecblock {
	char	names[TEST_VEC_FIELDS][TEST_VEC_NAME];
	char	*values[TEST_VEC_FIELDS];
	int	count;
} vecblock_t;

extern int		g_checks;
extern int		g_failed;

void	check(int ok, const char *what);
FILE	*vec_open(const char *path);
int	vec_next(FILE *f, vecblock_t *b);
void	vec_free(vecblock_t *b);
const char *vec_get(const vecblock_t *b, const char *name);
long	vec_num(const vecblock_t *b, const char *name, long fallback);
size_t	vec_hex(const vecblock_t *b, const char *name, uint8_t *out,
	    size_t limit);
size_t	hex2bin(const char *hex, uint8_t *out, size_t limit);
int	report(const char *section);

#endif
