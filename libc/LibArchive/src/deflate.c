/* !DEFINES!

$define %type deflater as buffered zlib output and pending DEFLATE bits
$define %func emit as procedure with args struct deflater *, uint32_t, unsigned
$define %func symbol as procedure with args struct deflater *, unsigned
$define %func repeat as procedure with args struct deflater *, unsigned
$define %func la_zlib_deflate as function with args const void *, size_t,
    la_write_fn, void *

*/

/* !SPACE!

$space %internal emit, symbol, repeat
$space %export la_zlib_deflate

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
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <libarchive.h>
#include <stdlib.h>

struct deflater {
	la_write_fn write;
	void *arg;
	size_t used;
	uint32_t bits;
	unsigned count;
	int error;
	uint8_t buffer[32768];
};

/* Each call adds at most 9 bits to the pending partial byte. */
static void
emit(struct deflater *out, uint32_t value, unsigned count)
{
	out->bits |= value << out->count;
	out->count += count;
	while (out->count >= 8) {
		out->buffer[out->used++] = (uint8_t)out->bits;
		out->bits >>= 8;
		out->count -= 8;
		if (out->used == sizeof(out->buffer)) {
			if (!out->error && out->write(out->arg, out->buffer,
			    out->used) != 0) {
				out->error = LA_INF_IO;
			}
			out->used = 0;
		}
	}
}

/* RFC 1951 fixed codes are transmitted most significant bit first. */
static void
symbol(struct deflater *out, unsigned code)
{
	unsigned bits, reversed, i;

	if (code < 144) {
		code += 48;
		bits = 8;
	} else if (code < 256) {
		code += 256;
		bits = 9;
	} else if (code < 280) {
		code -= 256;
		bits = 7;
	} else {
		code -= 88;
		bits = 8;
	}
	reversed = 0;
	for (i = 0; i < bits; i++) {
		reversed = (reversed << 1) | (code & 1);
		code >>= 1;
	}
	emit(out, reversed, bits);
}

/* Encode a run of 3..258 copies of the last byte at distance one. */
static void
repeat(struct deflater *out, unsigned length)
{
	static const uint16_t base[] = {
		3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27,
		31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195,
		227, 258
	};
	unsigned i, extra;

	i = 28;
	while (length < base[i]) {
		i--;
	}
	symbol(out, 257 + i);
	extra = (i < 8 || i == 28) ? 0 : i / 4 - 1;
	emit(out, length - base[i], extra);
	emit(out, 0, 5);
}

int
la_zlib_deflate(const void *data, size_t size, la_write_fn write, void *arg)
{
	struct deflater *out;
	const uint8_t *bytes;
	size_t pos;
	uint32_t checksum;
	unsigned run;
	int result;

	if (data == NULL || write == NULL) {
		return (LA_INF_INVAL);
	}
	out = calloc(1, sizeof(*out));
	if (out == NULL) {
		return (LA_INF_NOMEM);
	}
	out->write = write;
	out->arg = arg;
	bytes = data;
	emit(out, 0x78, 8);
	emit(out, 0x01, 8);
	emit(out, 3, 3);	/* Final block, fixed Huffman codes. */
	for (pos = 0; pos < size && !out->error;) {
		run = 0;
		while (pos && run < 258 && run < size - pos &&
		    bytes[pos + run] == bytes[pos - 1]) {
			run++;
		}
		if (run >= 3) {
			repeat(out, run);
			pos += run;
		} else {
			symbol(out, bytes[pos++]);
		}
	}
	if (!out->error) {
		symbol(out, 256);
		emit(out, 0, (8 - out->count) & 7);
		checksum = la_adler32(data, size);
		emit(out, checksum >> 24, 8);
		emit(out, (checksum >> 16) & 255, 8);
		emit(out, (checksum >> 8) & 255, 8);
		emit(out, checksum & 255, 8);
	}
	result = out->error;
	if (!result && out->used && write(arg, out->buffer, out->used)) {
		result = LA_INF_IO;
	}
	free(out);
	return (result);
}
