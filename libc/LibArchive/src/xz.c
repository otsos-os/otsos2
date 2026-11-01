/* !DEFINES!

$define %type xz_input as bounded buffered XZ stream input
$define %type xz_record as verified XZ block size pair
$define %type xz_decoder as LZMA2 range decoder and dictionary
$define %func xz_byte as function with args input
$define %func xz_full as function with args input, buffer, size
$define %func xz_vli as function with args input, value
$define %func xz_le32 as function with args bytes
$define %func xz_crc64 as function with args crc, bytes, size
$define %func xz_flush as function with args decoder
$define %func xz_emit as function with args decoder, byte
$define %func xz_range_byte as function with args decoder
$define %func xz_normalize as procedure with args decoder
$define %func xz_bit as function with args decoder, probability
$define %func xz_tree as function with args decoder, probabilities, bits
$define %func xz_reverse as function with args decoder, probabilities, bits
$define %func xz_length as function with args decoder, probabilities, position
$define %func xz_reset as procedure with args decoder
$define %func xz_prob_reset as procedure with args probabilities, count
$define %func xz_properties as function with args decoder, property
$define %func xz_lzma as function with args decoder, unpacked, packed
$define %func xz_lzma2 as function with args decoder
$define %func xz_header_vli as function with args bytes, size, offset, value
$define %func xz_block as function with args decoder, first, check, record
$define %func la_xz_stream as function with args read, context, size, write, arg

*/

/* !SPACE!

$space %internal xz_byte, xz_full, xz_vli, xz_le32, xz_crc64
$space %internal xz_flush, xz_emit, xz_range_byte, xz_normalize, xz_bit
$space %internal xz_tree, xz_reverse, xz_length, xz_reset, xz_properties
$space %internal xz_lzma, xz_lzma2, xz_header_vli, xz_block
$space %internal xz_prob_reset
$space %export la_xz_stream

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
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

#include <archive_stream.h>
#include <libcrypto.h>
#include <stdlib.h>
#include <string.h>

struct xz_input {
	uint8_t buffer[4096];
	la_read_fn read;
	void *context;
	uint64_t remaining, position;
	size_t offset, size;
	uint32_t crc;
	int error;
};

struct xz_record {
	uint64_t unpadded;
	uint64_t unpacked;
};

struct xz_decoder {
	uint16_t match[12][16], rep[12], rep_g0[12], rep_g1[12], rep_g2[12];
	uint16_t rep_short[12][16], slot[4][64], special[114], align[16];
	uint16_t length[514], rep_length[514];
	uint8_t output[4096];
	lc_sha256_ctx sha;
	struct xz_input *input;
	la_write_fn write;
	void *argument;
	uint16_t *literal;
	uint8_t *dictionary;
	uint64_t chunk_end, produced, dictionary_position, crc64;
	size_t dictionary_size, output_size;
	uint32_t range, code, distances[4], crc32;
	unsigned int lc, lp, pb, state;
	int error;
};

static int
xz_byte(struct xz_input *input)
{
	long got;
	size_t want;
	uint8_t byte;

	if (input->error != 0) {
		return (0);
	}
	if (input->offset == input->size) {
		want = input->remaining < sizeof(input->buffer)
			   ? (size_t)input->remaining
			   : sizeof(input->buffer);
		if (want == 0) {
			input->error = LA_INF_CORRUPT;
			return (0);
		}
		got = input->read(input->context, input->buffer, want);
		if (got <= 0 || (size_t)got > want) {
			input->error = got < 0 ? LA_INF_IO : LA_INF_CORRUPT;
			return (0);
		}
		input->size = (size_t)got;
		input->offset = 0;
		input->remaining -= (uint64_t)got;
	}
	byte = input->buffer[input->offset++];
	input->position++;
	input->crc = la_crc32_update(input->crc, &byte, 1);
	return ((int)byte);
}

static int
xz_full(struct xz_input *input, void *buffer, size_t size)
{
	uint8_t *bytes;
	size_t i;

	bytes = buffer;
	for (i = 0; i < size; i++) {
		bytes[i] = (uint8_t)xz_byte(input);
		if (input->error != 0) {
			return (input->error);
		}
	}
	return (LA_INF_OK);
}

static int
xz_vli(struct xz_input *input, uint64_t *value)
{
	uint64_t result;
	unsigned int i, byte;

	result = 0;
	for (i = 0; i < 9; i++) {
		byte = (unsigned int)xz_byte(input);
		if (input->error != 0) {
			return (input->error);
		}
		result |= (uint64_t)(byte & 127) << (i * 7);
		if ((byte & 128) == 0) {
			if (i != 0 && byte == 0) {
				return (LA_INF_CORRUPT);
			}
			*value = result;
			return (LA_INF_OK);
		}
	}
	return (LA_INF_CORRUPT);
}

static uint32_t
xz_le32(const uint8_t *bytes)
{
	return ((uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
		((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24));
}

static uint64_t
xz_crc64(uint64_t crc, const void *data, size_t size)
{
	const uint8_t *bytes;
	size_t i;
	unsigned int bit;

	bytes = data;
	for (i = 0; i < size; i++) {
		crc ^= bytes[i];
		for (bit = 0; bit < 8; bit++) {
			crc =
			    (crc >> 1) ^
			    ((crc & 1) != 0 ? UINT64_C(0xC96C5795D7870F42) : 0);
		}
	}
	return (crc);
}

static int
xz_flush(struct xz_decoder *decoder)
{
	int ret;

	if (decoder->output_size == 0) {
		return (LA_INF_OK);
	}
	decoder->crc32 = la_crc32_update(decoder->crc32, decoder->output,
					 decoder->output_size);
	decoder->crc64 =
	    xz_crc64(decoder->crc64, decoder->output, decoder->output_size);
	lc_sha256_update(&decoder->sha, decoder->output, decoder->output_size);
	ret = decoder->write(decoder->argument, decoder->output,
			     decoder->output_size);
	decoder->output_size = 0;
	return (ret);
}

static int
xz_emit(struct xz_decoder *decoder, uint8_t byte)
{
	int ret;

	decoder->dictionary[decoder->dictionary_position %
			    decoder->dictionary_size] = byte;
	decoder->dictionary_position++;
	decoder->produced++;
	decoder->output[decoder->output_size++] = byte;
	if (decoder->output_size == sizeof(decoder->output)) {
		ret = xz_flush(decoder);
		if (ret != 0) {
			decoder->error = ret;
			return (ret);
		}
	}
	return (LA_INF_OK);
}

static uint8_t
xz_range_byte(struct xz_decoder *decoder)
{
	if (decoder->input->position >= decoder->chunk_end) {
		decoder->error = LA_INF_CORRUPT;
		return (0);
	}
	return ((uint8_t)xz_byte(decoder->input));
}

static void
xz_normalize(struct xz_decoder *decoder)
{
	if (decoder->range < 0x01000000U) {
		decoder->range <<= 8;
		decoder->code = (decoder->code << 8) | xz_range_byte(decoder);
	}
}

static unsigned int
xz_bit(struct xz_decoder *decoder, uint16_t *probability)
{
	uint32_t bound;
	unsigned int bit;

	xz_normalize(decoder);
	bound = (decoder->range >> 11) * *probability;
	if (decoder->code < bound) {
		decoder->range = bound;
		*probability += (2048 - *probability) >> 5;
		bit = 0;
	} else {
		decoder->range -= bound;
		decoder->code -= bound;
		*probability -= *probability >> 5;
		bit = 1;
	}
	return (bit);
}

static unsigned int
xz_tree(struct xz_decoder *decoder, uint16_t *probabilities, unsigned int bits)
{
	unsigned int symbol, i;

	symbol = 1;
	for (i = 0; i < bits; i++) {
		symbol = symbol * 2 + xz_bit(decoder, &probabilities[symbol]);
	}
	return (symbol - (1U << bits));
}

static unsigned int
xz_reverse(struct xz_decoder *decoder, uint16_t *probabilities,
	   unsigned int bits)
{
	unsigned int symbol, result, i, bit;

	symbol = 1;
	result = 0;
	for (i = 0; i < bits; i++) {
		bit = xz_bit(decoder, &probabilities[symbol]);
		symbol = symbol * 2 + bit;
		result |= bit << i;
	}
	return (result);
}

static unsigned int
xz_length(struct xz_decoder *decoder, uint16_t *probabilities,
	  unsigned int position)
{
	if (xz_bit(decoder, &probabilities[0]) == 0) {
		return (2 +
			xz_tree(decoder, probabilities + 2 + position * 8, 3));
	}
	if (xz_bit(decoder, &probabilities[1]) == 0) {
		return (10 + xz_tree(decoder,
				     probabilities + 130 + position * 8, 3));
	}
	return (18 + xz_tree(decoder, probabilities + 258, 8));
}

static void
xz_prob_reset(uint16_t *probabilities, size_t count)
{
	size_t i;

	for (i = 0; i < count; i++) {
		probabilities[i] = 1024;
	}
}

static void
xz_reset(struct xz_decoder *decoder)
{
	size_t i;

	for (i = 0; i < 12; i++) {
		xz_prob_reset(decoder->match[i], 16);
		xz_prob_reset(decoder->rep_short[i], 16);
	}
	for (i = 0; i < 4; i++) {
		xz_prob_reset(decoder->slot[i], 64);
	}
	xz_prob_reset(decoder->rep, 12);
	xz_prob_reset(decoder->rep_g0, 12);
	xz_prob_reset(decoder->rep_g1, 12);
	xz_prob_reset(decoder->rep_g2, 12);
	xz_prob_reset(decoder->special, 114);
	xz_prob_reset(decoder->align, 16);
	xz_prob_reset(decoder->length, 514);
	xz_prob_reset(decoder->rep_length, 514);
	xz_prob_reset(decoder->literal,
		      (size_t)768 << (decoder->lc + decoder->lp));
	decoder->state = 0;
	memset(decoder->distances, 0, sizeof(decoder->distances));
}

static int
xz_properties(struct xz_decoder *decoder, unsigned int property)
{
	uint16_t *probabilities;
	size_t count;

	if (property > 224) {
		return (LA_INF_CORRUPT);
	}
	decoder->lc = property % 9;
	property /= 9;
	decoder->lp = property % 5;
	decoder->pb = property / 5;
	if (decoder->lc + decoder->lp > 4) {
		return (LA_INF_CORRUPT);
	}
	count = (size_t)768 << (decoder->lc + decoder->lp);
	probabilities =
	    realloc(decoder->literal, count * sizeof(*probabilities));
	if (probabilities == NULL) {
		return (LA_INF_NOMEM);
	}
	decoder->literal = probabilities;
	return (LA_INF_OK);
}

static int
xz_lzma(struct xz_decoder *decoder, uint32_t unpacked, uint32_t packed)
{
	uint16_t *probabilities;
	uint64_t end, position;
	uint32_t distance;
	unsigned int i, pos_state, symbol, byte, matched, bit, length, slot,
	    bits;
	int offset, ret;

	decoder->chunk_end = decoder->input->position + packed;
	decoder->range = UINT32_MAX;
	decoder->code = 0;
	if (packed < 5 || xz_range_byte(decoder) != 0) {
		return (LA_INF_CORRUPT);
	}
	for (i = 0; i < 4; i++) {
		decoder->code = (decoder->code << 8) | xz_range_byte(decoder);
	}
	end = decoder->produced + unpacked;
	while (decoder->produced < end && decoder->error == 0 &&
	       decoder->input->error == 0) {
		position = decoder->dictionary_position;
		pos_state = (unsigned int)position & ((1U << decoder->pb) - 1);
		if (xz_bit(decoder,
			   &decoder->match[decoder->state][pos_state]) == 0) {
			byte =
			    position == 0
				? 0
				: decoder->dictionary[(position - 1) %
						      decoder->dictionary_size];
			i = (((unsigned int)position &
			      ((1U << decoder->lp) - 1))
			     << decoder->lc) +
			    (byte >> (8 - decoder->lc));
			probabilities = decoder->literal + i * 768;
			symbol = 1;
			if (decoder->state >= 7) {
				distance = decoder->distances[0];
				if ((uint64_t)distance >= position ||
				    distance >= decoder->dictionary_size) {
					return (LA_INF_CORRUPT);
				}
				matched =
				    decoder
					->dictionary[(position - distance - 1) %
						     decoder->dictionary_size];
				do {
					bit = (matched >> 7) & 1;
					matched <<= 1;
					i = xz_bit(
					    decoder,
					    &probabilities[((1 + bit) << 8) +
							   symbol]);
					symbol = symbol * 2 + i;
					if (i != bit) {
						break;
					}
				} while (symbol < 256);
			}
			while (symbol < 256) {
				symbol =
				    symbol * 2 +
				    xz_bit(decoder, &probabilities[symbol]);
			}
			ret = xz_emit(decoder, (uint8_t)symbol);
			if (ret != 0) {
				return (ret);
			}
			decoder->state = decoder->state < 4 ? 0
					 : decoder->state < 10
					     ? decoder->state - 3
					     : decoder->state - 6;
			continue;
		}
		if (xz_bit(decoder, &decoder->rep[decoder->state]) != 0) {
			length = 0;
			if (xz_bit(decoder, &decoder->rep_g0[decoder->state]) ==
			    0) {
				if (xz_bit(decoder,
					   &decoder->rep_short[decoder->state]
							      [pos_state]) ==
				    0) {
					length = 1;
					decoder->state =
					    decoder->state < 7 ? 9 : 11;
				}
			} else {
				if (xz_bit(decoder,
					   &decoder->rep_g1[decoder->state]) ==
				    0) {
					distance = decoder->distances[1];
				} else {
					if (xz_bit(decoder,
						   &decoder->rep_g2
							[decoder->state]) ==
					    0) {
						distance =
						    decoder->distances[2];
					} else {
						distance =
						    decoder->distances[3];
						decoder->distances[3] =
						    decoder->distances[2];
					}
					decoder->distances[2] =
					    decoder->distances[1];
				}
				decoder->distances[1] = decoder->distances[0];
				decoder->distances[0] = distance;
			}
			if (length == 0) {
				length = xz_length(decoder, decoder->rep_length,
						   pos_state);
				decoder->state = decoder->state < 7 ? 8 : 11;
			}
		} else {
			decoder->distances[3] = decoder->distances[2];
			decoder->distances[2] = decoder->distances[1];
			decoder->distances[1] = decoder->distances[0];
			length = xz_length(decoder, decoder->length, pos_state);
			decoder->state = decoder->state < 7 ? 7 : 10;
			i = length - 2 < 4 ? length - 2 : 3;
			slot = xz_tree(decoder, decoder->slot[i], 6);
			if (slot < 4) {
				distance = slot;
			} else {
				bits = (slot >> 1) - 1;
				distance = (2U | (slot & 1)) << bits;
				if (slot < 14) {
					offset = (int)distance - (int)slot - 1;
					symbol = 1;
					for (i = 0; i < bits; i++) {
						bit =
						    xz_bit(decoder,
							   &decoder->special
								[offset +
								 (int)symbol]);
						symbol = symbol * 2 + bit;
						distance |= bit << i;
					}
				} else {
					for (i = bits; i > 4; i--) {
						xz_normalize(decoder);
						decoder->range >>= 1;
						bit = decoder->code >=
						      decoder->range;
						if (bit != 0) {
							decoder->code -=
							    decoder->range;
						}
						distance |= bit << (i - 1);
					}
					distance |= xz_reverse(
					    decoder, decoder->align, 4);
				}
			}
			decoder->distances[0] = distance;
		}
		distance = decoder->distances[0];
		if ((uint64_t)distance >= decoder->dictionary_position ||
		    distance >= decoder->dictionary_size ||
		    length > end - decoder->produced) {
			return (LA_INF_CORRUPT);
		}
		for (i = 0; i < length; i++) {
			byte =
			    decoder->dictionary[(decoder->dictionary_position -
						 distance - 1) %
						decoder->dictionary_size];
			ret = xz_emit(decoder, (uint8_t)byte);
			if (ret != 0) {
				return (ret);
			}
		}
	}
	xz_normalize(decoder);
	if (decoder->error != 0 || decoder->input->error != 0) {
		return (decoder->error != 0 ? decoder->error
					    : decoder->input->error);
	}
	if (decoder->input->position != decoder->chunk_end ||
	    decoder->code != 0) {
		return (LA_INF_CORRUPT);
	}
	return (LA_INF_OK);
}

static int
xz_lzma2(struct xz_decoder *decoder)
{
	uint32_t packed, unpacked;
	unsigned int control, property, i;
	int ret, dictionary_ready, properties_ready, state_ready;

	dictionary_ready = 0;
	properties_ready = 0;
	state_ready = 0;
	for (;;) {
		control = (unsigned int)xz_byte(decoder->input);
		if (decoder->input->error != 0) {
			return (decoder->input->error);
		}
		if (control == 0) {
			return (xz_flush(decoder));
		}
		if (control == 1 || control >= 224) {
			decoder->dictionary_position = 0;
			dictionary_ready = 1;
		}
		if (!dictionary_ready || (control > 2 && control < 128)) {
			return (LA_INF_CORRUPT);
		}
		unpacked = (uint32_t)xz_byte(decoder->input) << 8;
		unpacked |= (uint32_t)xz_byte(decoder->input);
		unpacked++;
		if (control <= 2) {
			for (i = 0; i < unpacked; i++) {
				ret = xz_emit(decoder,
					      (uint8_t)xz_byte(decoder->input));
				if (ret != 0 || decoder->input->error != 0) {
					return (ret != 0
						    ? ret
						    : decoder->input->error);
				}
			}
			state_ready = 0;
			continue;
		}
		unpacked += (control & 31) << 16;
		packed = (uint32_t)xz_byte(decoder->input) << 8;
		packed |= (uint32_t)xz_byte(decoder->input);
		packed++;
		if (control >= 192) {
			property = (unsigned int)xz_byte(decoder->input);
			ret = xz_properties(decoder, property);
			if (ret != 0) {
				return (ret);
			}
			properties_ready = 1;
		}
		if (!properties_ready || (control < 160 && !state_ready)) {
			return (LA_INF_CORRUPT);
		}
		if (control >= 160) {
			xz_reset(decoder);
			state_ready = 1;
		}
		ret = xz_lzma(decoder, unpacked, packed);
		if (ret != 0) {
			return (ret);
		}
	}
}

static int
xz_header_vli(const uint8_t *data, size_t size, size_t *offset, uint64_t *value)
{
	uint64_t result;
	unsigned int i, byte;

	result = 0;
	for (i = 0; i < 9 && *offset < size; i++) {
		byte = data[(*offset)++];
		result |= (uint64_t)(byte & 127) << (i * 7);
		if ((byte & 128) == 0) {
			if (i != 0 && byte == 0) {
				return (LA_INF_CORRUPT);
			}
			*value = result;
			return (LA_INF_OK);
		}
	}
	return (LA_INF_CORRUPT);
}

static int
xz_block(struct xz_decoder *decoder, unsigned int first, unsigned int check,
	 struct xz_record *record)
{
	uint8_t header[1024], digest[32], expected[32];
	uint8_t *dictionary;
	uint64_t compressed, unpacked, filter, property_size, start, size, crc;
	size_t length, offset, check_size, i;
	unsigned int property;
	int ret;

	length = (first + 1) * 4;
	header[0] = (uint8_t)first;
	ret = xz_full(decoder->input, header + 1, length - 1);
	if (ret != 0 ||
	    xz_le32(header + length - 4) != la_crc32(header, length - 4)) {
		return (ret != 0 ? ret : LA_INF_CORRUPT);
	}
	/* LZMA2 is the mandatory final filter; filter chains are explicit. */
	if ((header[1] & 0x3F) != 0) {
		return (LA_INF_UNSUPPORTED);
	}
	offset = 2;
	compressed = UINT64_MAX;
	unpacked = UINT64_MAX;
	if ((header[1] & 64) != 0) {
		ret = xz_header_vli(header, length - 4, &offset, &compressed);
		if (ret != 0) {
			return (ret);
		}
	}
	if ((header[1] & 128) != 0) {
		ret = xz_header_vli(header, length - 4, &offset, &unpacked);
		if (ret != 0) {
			return (ret);
		}
	}
	ret = xz_header_vli(header, length - 4, &offset, &filter);
	if (ret == 0) {
		ret =
		    xz_header_vli(header, length - 4, &offset, &property_size);
	}
	if (ret != 0 || filter != 0x21 || property_size != 1 ||
	    offset >= length - 4) {
		return (ret != 0 ? ret : LA_INF_UNSUPPORTED);
	}
	property = header[offset++];
	if (property > 40) {
		return (LA_INF_CORRUPT);
	}
	size = property == 40
		   ? UINT32_MAX
		   : (uint64_t)(2U | (property & 1)) << (property / 2 + 11);
	if (size > SIZE_MAX) {
		return (LA_INF_OVERFLOW);
	}
	while (offset < length - 4) {
		if (header[offset++] != 0) {
			return (LA_INF_CORRUPT);
		}
	}
	dictionary = realloc(decoder->dictionary, (size_t)size);
	if (dictionary == NULL) {
		return (LA_INF_NOMEM);
	}
	decoder->dictionary = dictionary;
	decoder->dictionary_size = (size_t)size;
	decoder->dictionary_position = 0;
	decoder->output_size = 0;
	decoder->produced = 0;
	decoder->crc32 = UINT32_MAX;
	decoder->crc64 = UINT64_MAX;
	lc_sha256_init(&decoder->sha);
	start = decoder->input->position;
	ret = xz_lzma2(decoder);
	if (ret != 0) {
		return (ret);
	}
	size = decoder->input->position - start;
	if ((compressed != UINT64_MAX && compressed != size) ||
	    (unpacked != UINT64_MAX && unpacked != decoder->produced)) {
		return (LA_INF_CORRUPT);
	}
	for (i = 0; i < ((4 - (size & 3)) & 3); i++) {
		if (xz_byte(decoder->input) != 0) {
			return (LA_INF_CORRUPT);
		}
	}
	check_size = check == 0 ? 0 : check == 1 ? 4 : check == 4 ? 8 : 32;
	ret = xz_full(decoder->input, expected, check_size);
	if (ret != 0) {
		return (ret);
	}
	if (check == 1 && xz_le32(expected) != (decoder->crc32 ^ UINT32_MAX)) {
		return (LA_INF_CORRUPT);
	}
	if (check == 4) {
		crc = decoder->crc64 ^ UINT64_MAX;
		for (i = 0; i < 8; i++) {
			if (expected[i] != (uint8_t)(crc >> (i * 8))) {
				return (LA_INF_CORRUPT);
			}
		}
	}
	if (check == 10) {
		lc_sha256_final(&decoder->sha, digest);
		if (memcmp(digest, expected, 32) != 0) {
			return (LA_INF_CORRUPT);
		}
	}
	record->unpadded = length + size + check_size;
	record->unpacked = decoder->produced;
	return (LA_INF_OK);
}

int
la_xz_stream(la_read_fn read, void *context, uint64_t compressed_size,
	     la_write_fn write, void *argument)
{
	uint8_t header[12], footer[12];
	struct xz_input *input;
	struct xz_decoder *decoder;
	struct xz_record *records, *grown;
	uint64_t count, unpadded, unpacked, index_start, index_size;
	size_t record_count, record_capacity, capacity, i;
	uint32_t crc;
	uint8_t crc_bytes[4];
	unsigned int first;
	int ret;
	uint8_t zero;

	if (read == NULL || write == NULL || compressed_size < 32) {
		return (LA_INF_INVAL);
	}
	input = calloc(1, sizeof(*input));
	decoder = calloc(1, sizeof(*decoder));
	if (input == NULL || decoder == NULL) {
		free(input);
		free(decoder);
		return (LA_INF_NOMEM);
	}
	input->read = read;
	input->context = context;
	input->remaining = compressed_size;
	decoder->input = input;
	decoder->write = write;
	decoder->argument = argument;
	records = NULL;
	record_count = 0;
	record_capacity = 0;
	ret = xz_full(input, header, sizeof(header));
	if (ret != 0 ||
	    memcmp(header,
		   "\xFD"
		   "7zXZ\0",
		   6) != 0 ||
	    header[6] != 0 ||
	    (header[7] != 0 && header[7] != 1 && header[7] != 4 &&
	     header[7] != 10) ||
	    xz_le32(header + 8) != la_crc32(header + 6, 2)) {
		ret = ret != 0 ? ret : LA_INF_CORRUPT;
		goto out;
	}
	for (;;) {
		index_start = input->position;
		input->crc = UINT32_MAX;
		first = (unsigned int)xz_byte(input);
		if (input->error != 0) {
			ret = input->error;
			goto out;
		}
		if (first == 0) {
			break;
		}
		if (record_count == record_capacity) {
			if (record_capacity > SIZE_MAX / sizeof(*records) / 2) {
				ret = LA_INF_OVERFLOW;
				goto out;
			}
			capacity =
			    record_capacity == 0 ? 16 : record_capacity * 2;
			grown = realloc(records, capacity * sizeof(*records));
			if (grown == NULL) {
				ret = LA_INF_NOMEM;
				goto out;
			}
			records = grown;
			record_capacity = capacity;
		}
		ret = xz_block(decoder, first, header[7],
			       &records[record_count++]);
		if (ret != 0) {
			goto out;
		}
	}
	ret = xz_vli(input, &count);
	if (ret != 0 || count != record_count) {
		ret = ret != 0 ? ret : LA_INF_CORRUPT;
		goto out;
	}
	for (i = 0; i < record_count; i++) {
		ret = xz_vli(input, &unpadded);
		if (ret == 0) {
			ret = xz_vli(input, &unpacked);
		}
		if (ret != 0 || records[i].unpadded != unpadded ||
		    records[i].unpacked != unpacked) {
			ret = ret != 0 ? ret : LA_INF_CORRUPT;
			goto out;
		}
	}
	while ((input->position & 3) != 0) {
		if (xz_byte(input) != 0) {
			ret = LA_INF_CORRUPT;
			goto out;
		}
	}
	crc = input->crc ^ UINT32_MAX;
	ret = xz_full(input, crc_bytes, 4);
	index_size = input->position - index_start;
	if (ret != 0 || xz_le32(crc_bytes) != crc) {
		ret = ret != 0 ? ret : LA_INF_CORRUPT;
		goto out;
	}
	ret = xz_full(input, footer, sizeof(footer));
	if (ret != 0 || memcmp(footer + 10, "YZ", 2) != 0 ||
	    xz_le32(footer) != la_crc32(footer + 4, 6) ||
	    memcmp(header + 6, footer + 8, 2) != 0 ||
	    ((uint64_t)xz_le32(footer + 4) + 1) * 4 != index_size) {
		ret = ret != 0 ? ret : LA_INF_CORRUPT;
		goto out;
	}
	while (input->position < compressed_size) {
		zero = (uint8_t)xz_byte(input);
		if (zero != 0 || input->error != 0) {
			ret = input->error != 0 ? input->error : LA_INF_CORRUPT;
			goto out;
		}
	}
	ret = (input->position & 3) == 0 ? LA_INF_OK : LA_INF_CORRUPT;
out:
	free(records);
	free(decoder->dictionary);
	free(decoder->literal);
	free(decoder);
	free(input);
	return (ret);
}
