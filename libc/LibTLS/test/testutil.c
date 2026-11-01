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
$define %func hex_digit as function with args character
$define %func vec_add as procedure with args block, token, length
$define %func report as function with args section

*/

/* !SPACE!

$space %internal vec_open, vec_next, vec_free, vec_get, vec_num, vec_hex
$space %internal hex_digit, vec_add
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
 * Harness support for the host tests.
 *
 * A vector file is a sequence of blocks separated by blank lines.  Every
 * line holds whitespace separated key=value fields, so a header line such
 * as "sig name=x code=0x0401 type=1" and a payload line such as
 * "n=00ff..." are read the same way.
 */

#include "testutil.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int	g_checks;
int	g_failed;

static int	hex_digit(int c);

void
check(int ok, const char *what)
{
	g_checks++;
	if (ok) {
		printf("  ok   %s\n", what);
		return;
	}
	g_failed++;
	printf("  FAIL %s\n", what);
}

int
report(const char *section)
{
	printf("%-14s %d checks, %d failed\n", section, g_checks, g_failed);
	return (g_failed);
}

static int
hex_digit(int c)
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

size_t
hex2bin(const char *hex, uint8_t *out, size_t limit)
{
	size_t	len, i;
	int	hi, lo;

	if (hex == NULL) {
		return (0);
	}
	len = strlen(hex);
	if (len % 2 != 0 || len / 2 > limit) {
		return (0);
	}
	for (i = 0; i < len / 2; i++) {
		hi = hex_digit(hex[2 * i]);
		lo = hex_digit(hex[2 * i + 1]);
		if (hi < 0 || lo < 0) {
			return (0);
		}
		out[i] = (uint8_t)((hi << 4) | lo);
	}
	return (len / 2);
}

FILE *
vec_open(const char *path)
{
	FILE	*f;

	f = fopen(path, "r");
	if (f == NULL) {
		printf("  FAIL cannot open %s\n", path);
		g_failed++;
	}
	return (f);
}

void
vec_free(vecblock_t *b)
{
	int	i;

	for (i = 0; i < b->count; i++) {
		free(b->values[i]);
		b->values[i] = NULL;
	}
	b->count = 0;
}

static void
vec_add(vecblock_t *b, const char *token, size_t len)
{
	const char	*eq;
	size_t		name_len, value_len;
	char		*value;

	eq = memchr(token, '=', len);
	if (eq == NULL || b->count >= TEST_VEC_FIELDS) {
		return;
	}
	name_len = (size_t)(eq - token);
	value_len = len - name_len - 1;
	if (name_len == 0 || name_len >= TEST_VEC_NAME) {
		return;
	}
	value = malloc(value_len + 1);
	if (value == NULL) {
		return;
	}
	memcpy(value, eq + 1, value_len);
	value[value_len] = '\0';
	memcpy(b->names[b->count], token, name_len);
	b->names[b->count][name_len] = '\0';
	b->values[b->count] = value;
	b->count++;
}

int
vec_next(FILE *f, vecblock_t *b)
{
	char	line[65536];
	char	*start, *end;
	int	fields;

	b->count = 0;
	for (;;) {
		if (fgets(line, sizeof(line), f) == NULL) {
			return (b->count > 0 ? 1 : 0);
		}
		fields = 0;
		start = line;
		while (*start != '\0') {
			while (*start == ' ' || *start == '\t' ||
			    *start == '\n' || *start == '\r') {
				start++;
			}
			if (*start == '\0') {
				break;
			}
			end = start;
			while (*end != '\0' && *end != ' ' && *end != '\t' &&
			    *end != '\n' && *end != '\r') {
				end++;
			}
			vec_add(b, start, (size_t)(end - start));
			fields++;
			start = end;
		}
		/*
		 * A blank line ends a block; the first line of a block is its
		 * header and the lines after it are payload, so the two are
		 * only told apart by the blank line between blocks.
		 */
		if (fields == 0 && b->count > 0) {
			return (1);
		}
	}
}

const char *
vec_get(const vecblock_t *b, const char *name)
{
	int	i;

	for (i = 0; i < b->count; i++) {
		if (strcmp(b->names[i], name) == 0) {
			return (b->values[i]);
		}
	}
	return (NULL);
}

long
vec_num(const vecblock_t *b, const char *name, long fallback)
{
	const char	*v;

	v = vec_get(b, name);
	if (v == NULL) {
		return (fallback);
	}
	return (strtol(v, NULL, 0));
}

size_t
vec_hex(const vecblock_t *b, const char *name, uint8_t *out, size_t limit)
{
	const char	*v;

	v = vec_get(b, name);
	if (v == NULL) {
		return (0);
	}
	return (hex2bin(v, out, limit));
}
