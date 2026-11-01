/* !DEFINES!
$define %type jpeg_decoder as bounded sequential or progressive JPEG state
$define %type jpeg_component as sampled coefficient and pixel planes
$define %type jpeg_huffman as canonical entropy table
$define %func li_jpeg_load as function with args data, length, image
*/

/* !SPACE!
$space %internal jpeg_u16, jpeg_marker, jpeg_bits, jpeg_symbol, jpeg_extend
$space %internal jpeg_quant, jpeg_tables, jpeg_frame, jpeg_block, jpeg_scan
$space %internal jpeg_ac_first, jpeg_ac_refine, jpeg_refine, jpeg_idct
$space %internal jpeg_pixels, jpeg_clamp, jpeg_destroy
$space %export li_jpeg_load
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
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <libimage.h>
#include <stdlib.h>
#include <string.h>

#define JPEG_COMPONENTS 3
#define JPEG_COEFF_LIMIT (1 << 20)

typedef struct jpeg_huffman {
	int32_t min[17], max[17], offset[17];
	uint8_t symbols[256];
	int valid;
} jpeg_huffman_t;

typedef struct jpeg_component {
	int32_t *coeff;
	uint8_t *pixels;
	uint32_t bw, bh, aw, ah;
	int32_t predictor;
	uint8_t id, h, v, quant, dc, ac;
	int8_t approx[64];
} jpeg_component_t;

typedef struct jpeg_decoder {
	jpeg_huffman_t tables[8];
	jpeg_component_t comp[JPEG_COMPONENTS];
	const uint8_t *data;
	size_t pos, length;
	uint16_t quant[4][64];
	uint32_t width, height, mw, mh, eob_run;
	uint32_t restart;
	int error, count, hmax, vmax, progressive, scanned, rgb;
	int qmask, bit_count;
	uint8_t byte;
} jpeg_decoder_t;

static const uint8_t jpeg_zigzag[64] = {
	0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
	12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
	35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
	58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
};

/* C(u) cos((2x+1)u pi/16), scaled by 4096 for separable integer IDCT. */
static const int16_t jpeg_basis[8][8] = {
	{2896, 4017, 3784, 3406, 2896, 2276, 1567, 799},
	{2896, 3406, 1567, -799, -2896, -4017, -3784, -2276},
	{2896, 2276, -1567, -4017, -2896, 799, 3784, 3406},
	{2896, 799, -3784, -2276, 2896, 3406, -1567, -4017},
	{2896, -799, -3784, 2276, 2896, -3406, -1567, 4017},
	{2896, -2276, -1567, 4017, -2896, -799, 3784, -3406},
	{2896, -3406, 1567, 799, -2896, 4017, -3784, 2276},
	{2896, -4017, 3784, -3406, 2896, -2276, 1567, -799}
};

static uint32_t
jpeg_u16(const uint8_t *p)
{
	return ((uint32_t)p[0] << 8 | p[1]);
}

static int
jpeg_marker(jpeg_decoder_t *j)
{
	int marker;

	if (j->pos >= j->length || j->data[j->pos++] != 0xff) {
		return (-1);
	}
	while (j->pos < j->length && j->data[j->pos] == 0xff) {
		j->pos++;
	}
	if (j->pos >= j->length) {
		return (-1);
	}
	marker = j->data[j->pos++];
	return (marker != 0 ? marker : -1);
}

static uint32_t
jpeg_bits(jpeg_decoder_t *j, int count)
{
	uint32_t value;
	int next;

	value = 0;
	while (count-- > 0 && j->error == LI_OK) {
		if (j->bit_count == 0) {
			if (j->pos >= j->length) {
				j->error = LI_ERR_CORRUPT;
				return (0);
			}
			j->byte = j->data[j->pos++];
			if (j->byte == 0xff) {
				if (j->pos >= j->length) {
					j->error = LI_ERR_CORRUPT;
					return (0);
				}
				next = j->data[j->pos++];
				if (next != 0) {
					j->error = LI_ERR_CORRUPT;
					return (0);
				}
			}
			j->bit_count = 8;
		}
		j->bit_count--;
		value = (value << 1) | ((j->byte >> j->bit_count) & 1);
	}
	return (value);
}

static int
jpeg_symbol(jpeg_decoder_t *j, const jpeg_huffman_t *table)
{
	int code, length;

	if (!table->valid) {
		j->error = LI_ERR_CORRUPT;
		return (0);
	}
	code = 0;
	for (length = 1; length <= 16; length++) {
		code = (code << 1) | jpeg_bits(j, 1);
		if (table->max[length] >= 0 && code >= table->min[length] &&
		    code <= table->max[length]) {
			return (table->symbols[code + table->offset[length]]);
		}
	}
	j->error = LI_ERR_CORRUPT;
	return (0);
}

static int32_t
jpeg_extend(jpeg_decoder_t *j, int count)
{
	uint32_t value;

	if (count == 0) {
		return (0);
	}
	value = jpeg_bits(j, count);
	return (value < (1U << (count - 1)) ?
	    (int32_t)value - (int32_t)(1U << count) + 1 : (int32_t)value);
}

static int
jpeg_quant(jpeg_decoder_t *j, const uint8_t *p, size_t length)
{
	uint32_t value;
	size_t pos;
	int table, wide, i;

	pos = 0;
	while (pos < length) {
		table = p[pos] & 15;
		wide = p[pos++] >> 4;
		if (table > 3 || wide > 1 || length - pos < 64U * (wide + 1)) {
			return (LI_ERR_CORRUPT);
		}
		for (i = 0; i < 64; i++) {
			value = wide ? jpeg_u16(p + pos) : p[pos];
			pos += wide + 1;
			if (value == 0) {
				return (LI_ERR_CORRUPT);
			}
			j->quant[table][jpeg_zigzag[i]] = value;
		}
		j->qmask |= 1 << table;
	}
	return (LI_OK);
}

static int
jpeg_tables(jpeg_decoder_t *j, const uint8_t *p, size_t length)
{
	jpeg_huffman_t *table;
	size_t pos;
	int kind, index, code, total, count, i;

	pos = 0;
	while (pos < length) {
		kind = p[pos] >> 4;
		index = p[pos++] & 15;
		if (kind > 1 || index > 3 || length - pos < 16) {
			return (LI_ERR_CORRUPT);
		}
		table = &j->tables[kind * 4 + index];
		code = total = 0;
		for (i = 1; i <= 16; i++) {
			count = p[pos++];
			if (code + count > (1 << i) || total + count > 256) {
				return (LI_ERR_CORRUPT);
			}
			table->min[i] = count != 0 ? code : -1;
			table->max[i] = count != 0 ? code + count - 1 : -1;
			table->offset[i] = total - code;
			code = (code + count) << 1;
			total += count;
		}
		if (total == 0 || (size_t)total > length - pos) {
			return (LI_ERR_CORRUPT);
		}
		memcpy(table->symbols, p + pos, total);
		table->valid = 1;
		pos += total;
	}
	return (LI_OK);
}

static int
jpeg_frame(jpeg_decoder_t *j, const uint8_t *p, size_t length, int marker)
{
	jpeg_component_t *c;
	size_t coefficients;
	uint32_t sampling;
	int i, k;

	if (length < 6 || j->count != 0 || p[0] != 8) {
		return (LI_ERR_UNSUPPORTED);
	}
	j->height = jpeg_u16(p + 1);
	j->width = jpeg_u16(p + 3);
	j->count = p[5];
	if (j->count != 1 && j->count != 3) {
		j->count = 0;
		return (LI_ERR_UNSUPPORTED);
	}
	if (length != 6U + 3U * j->count || j->width == 0 || j->height == 0) {
		return (LI_ERR_CORRUPT);
	}
	if (j->width > LI_MAX_DIM || j->height > LI_MAX_DIM ||
	    (uint64_t)j->width * j->height > LI_MAX_PIXELS) {
		return (LI_ERR_TOO_LARGE);
	}
	j->progressive = marker == 0xc2;
	j->hmax = j->vmax = 1;
	sampling = 0;
	for (i = 0; i < j->count; i++) {
		c = &j->comp[i];
		c->id = p[6 + 3 * i];
		c->h = p[7 + 3 * i] >> 4;
		c->v = p[7 + 3 * i] & 15;
		c->quant = p[8 + 3 * i];
		if (c->h == 0 || c->v == 0 || c->h > 4 || c->v > 4 ||
		    c->quant > 3) {
			return (LI_ERR_CORRUPT);
		}
		for (k = 0; k < i; k++) {
			if (j->comp[k].id == c->id) {
				return (LI_ERR_CORRUPT);
			}
		}
		if (c->h > j->hmax) {
			j->hmax = c->h;
		}
		if (c->v > j->vmax) {
			j->vmax = c->v;
		}
		sampling += c->h * c->v;
		memset(c->approx, -1, sizeof(c->approx));
	}
	if (sampling > 10) {
		return (LI_ERR_CORRUPT);
	}
	j->mw = (j->width + j->hmax * 8 - 1) / (j->hmax * 8);
	j->mh = (j->height + j->vmax * 8 - 1) / (j->vmax * 8);
	for (i = 0; i < j->count; i++) {
		c = &j->comp[i];
		c->bw = j->mw * c->h;
		c->bh = j->mh * c->v;
		c->aw = (j->width * c->h + j->hmax * 8 - 1) / (j->hmax * 8);
		c->ah = (j->height * c->v + j->vmax * 8 - 1) / (j->vmax * 8);
		coefficients = (size_t)c->bw * c->bh * 64;
		if (coefficients > LI_MAX_PIXELS * 2U) {
			return (LI_ERR_TOO_LARGE);
		}
		c->coeff = calloc(coefficients, sizeof(*c->coeff));
		if (c->coeff == NULL) {
			return (LI_ERR_NOMEM);
		}
	}
	if (j->count == 3 && j->comp[0].id == 'R' &&
	    j->comp[1].id == 'G' && j->comp[2].id == 'B') {
		j->rgb = 1;
	}
	return (LI_OK);
}

static void
jpeg_ac_first(jpeg_decoder_t *j, jpeg_component_t *c, int32_t *block,
    int first, int last, int shift)
{
	int k, symbol, run, size;

	if (j->eob_run != 0) {
		j->eob_run--;
		return;
	}
	k = first;
	while (k <= last && j->error == LI_OK) {
		symbol = jpeg_symbol(j, &j->tables[4 + c->ac]);
		run = symbol >> 4;
		size = symbol & 15;
		if (size == 0) {
			if (!j->progressive && run != 0 && run != 15) {
				j->error = LI_ERR_CORRUPT;
				return;
			}
			if (run != 15) {
				j->eob_run = (1U << run) +
				    jpeg_bits(j, run) - 1;
				return;
			}
			k += 16;
			if (k > last + 1) {
				j->error = LI_ERR_CORRUPT;
			}
			continue;
		}
		k += run;
		if (size > 10 || k > last) {
			j->error = LI_ERR_CORRUPT;
			return;
		}
		block[jpeg_zigzag[k++]] = jpeg_extend(j, size) * (1 << shift);
	}
}

static void
jpeg_refine(jpeg_decoder_t *j, int32_t *value, int bit)
{
	int32_t magnitude;

	magnitude = *value < 0 ? -*value : *value;
	if (jpeg_bits(j, 1) != 0 && (magnitude & bit) == 0) {
		*value += *value < 0 ? -bit : bit;
	}
}

static void
jpeg_ac_refine(jpeg_decoder_t *j, jpeg_component_t *c, int32_t *block,
    int first, int last, int shift)
{
	int32_t *value;
	int k, symbol, run, size, added, bit;

	k = first;
	bit = 1 << shift;
	if (j->eob_run == 0) {
		while (k <= last && j->error == LI_OK) {
			symbol = jpeg_symbol(j, &j->tables[4 + c->ac]);
			run = symbol >> 4;
			size = symbol & 15;
			added = 0;
			if (size != 0) {
				if (size != 1) {
					j->error = LI_ERR_CORRUPT;
					return;
				}
				added = jpeg_bits(j, 1) ? bit : -bit;
			} else if (run != 15) {
				j->eob_run = (1U << run) + jpeg_bits(j, run);
				break;
			} else {
				run = 16;
			}
			while (k <= last && j->error == LI_OK) {
				value = &block[jpeg_zigzag[k]];
				if (*value != 0) {
					jpeg_refine(j, value, bit);
				} else if (run == 0) {
					break;
				} else {
					run--;
					if (run == 0 && added == 0) {
						k++;
						break;
					}
				}
				k++;
			}
			if (run != 0 || (added != 0 && k > last)) {
				j->error = LI_ERR_CORRUPT;
				return;
			}
			if (added != 0) {
				block[jpeg_zigzag[k++]] = added;
			}
		}
	}
	if (j->eob_run != 0) {
		while (k <= last && j->error == LI_OK) {
			value = &block[jpeg_zigzag[k++]];
			if (*value != 0) {
				jpeg_refine(j, value, bit);
			}
		}
		j->eob_run--;
	}
}

static void
jpeg_block(jpeg_decoder_t *j, jpeg_component_t *c, int32_t *block,
    int first, int last, int high, int low)
{
	int size;

	if (first == 0) {
		if (high != 0) {
			block[0] += (int32_t)jpeg_bits(j, 1) * (1 << low);
		} else {
			size = jpeg_symbol(j, &j->tables[c->dc]);
			if (size > 11) {
				j->error = LI_ERR_CORRUPT;
				return;
			}
			c->predictor += jpeg_extend(j, size);
			if (c->predictor < -32768 || c->predictor > 32767) {
				j->error = LI_ERR_CORRUPT;
				return;
			}
			block[0] = c->predictor * (1 << low);
		}
		if (last == 0) {
			return;
		}
		first = 1;
	}
	if (high != 0) {
		jpeg_ac_refine(j, c, block, first, last, low);
	} else {
		jpeg_ac_first(j, c, block, first, last, low);
	}
}

static int
jpeg_scan(jpeg_decoder_t *j, const uint8_t *p, size_t length)
{
	jpeg_component_t *selected[JPEG_COMPONENTS], *c;
	int32_t *block;
	uint32_t cols, rows, x, y, bx, by, mcus, nx, ny, index;
	int count, i, k, first, last, high, low, restart;

	if (length < 4 || j->count == 0) {
		return (LI_ERR_CORRUPT);
	}
	count = p[0];
	if (count < 1 || count > j->count || length != 4U + 2U * count) {
		return (LI_ERR_CORRUPT);
	}
	first = p[1 + count * 2];
	last = p[2 + count * 2];
	high = p[3 + count * 2] >> 4;
	low = p[3 + count * 2] & 15;
	if (first > last || last > 63 || low > 13 ||
	    (high != 0 && high != low + 1) ||
	    (!j->progressive && (first != 0 || last != 63 || high || low)) ||
	    (j->progressive && ((first == 0 && last != 0) ||
	    (first != 0 && count != 1)))) {
		return (LI_ERR_CORRUPT);
	}
	for (i = 0; i < count; i++) {
		selected[i] = NULL;
		for (k = 0; k < j->count; k++) {
			if (p[1 + 2 * i] == j->comp[k].id) {
				selected[i] = &j->comp[k];
			}
		}
		c = selected[i];
		if (c == NULL || (p[2 + 2 * i] >> 4) > 3 ||
		    (p[2 + 2 * i] & 15) > 3) {
			return (LI_ERR_CORRUPT);
		}
		for (k = 0; k < i; k++) {
			if (selected[k] == c) {
				return (LI_ERR_CORRUPT);
			}
		}
		c->dc = p[2 + 2 * i] >> 4;
		c->ac = p[2 + 2 * i] & 15;
		for (k = first; k <= last; k++) {
			if ((high == 0 && c->approx[k] != -1) ||
			    (high != 0 && c->approx[k] != high)) {
				return (LI_ERR_CORRUPT);
			}
			c->approx[k] = low;
		}
	}
	cols = count == 1 ? selected[0]->aw : j->mw;
	rows = count == 1 ? selected[0]->ah : j->mh;
	j->bit_count = 0;
	j->eob_run = mcus = 0;
	restart = 0;
	for (i = 0; i < j->count; i++) {
		j->comp[i].predictor = 0;
	}
	for (y = 0; y < rows; y++) {
		for (x = 0; x < cols; x++) {
			if (j->restart != 0 && mcus != 0 &&
			    mcus % j->restart == 0) {
				j->bit_count = 0;
				if (j->eob_run != 0 ||
				    jpeg_marker(j) != 0xd0 + restart) {
					return (LI_ERR_CORRUPT);
				}
				restart = (restart + 1) & 7;
				for (i = 0; i < j->count; i++) {
					j->comp[i].predictor = 0;
				}
			}
			for (i = 0; i < count; i++) {
				c = selected[i];
				nx = count == 1 ? 1U : c->h;
				ny = count == 1 ? 1U : c->v;
				index = count == 1 ? y * c->bw + x :
				    y * c->v * c->bw + x * c->h;
				for (by = 0; by < ny; by++) {
					block = c->coeff +
					    64 * (index + by * c->bw);
					for (bx = 0; bx < nx; bx++) {
						jpeg_block(j, c, block, first,
						    last, high, low);
						block += 64;
						if (j->error != LI_OK) {
							return (j->error);
						}
					}
				}
			}
			mcus++;
		}
	}
	j->bit_count = 0;
	j->scanned = 1;
	return (j->eob_run == 0 ? LI_OK : LI_ERR_CORRUPT);
}

static uint8_t
jpeg_clamp(int64_t value)
{
	return (value < 0 ? 0 : value > 255 ? 255 : (uint8_t)value);
}

static int
jpeg_idct(jpeg_decoder_t *j, jpeg_component_t *c)
{
	int64_t temp[64], dequant[64], sum;
	const int32_t *block;
	const uint16_t *quant;
	uint8_t *dest;
	uint32_t bx, by, pitch;
	int x, y, u, v, ac, dc;

	pitch = c->bw * 8;
	c->pixels = malloc((size_t)pitch * c->bh * 8);
	if (c->pixels == NULL) {
		return (LI_ERR_NOMEM);
	}
	quant = j->quant[c->quant];
	for (by = 0; by < c->bh; by++) {
		for (bx = 0; bx < c->bw; bx++) {
			block = c->coeff + 64 * (by * c->bw + bx);
			dest = c->pixels + by * 8 * pitch + bx * 8;
			ac = 0;
			for (u = 0; u < 64; u++) {
				dequant[u] = (int64_t)block[u] * quant[u];
				if (dequant[u] < -JPEG_COEFF_LIMIT ||
				    dequant[u] > JPEG_COEFF_LIMIT) {
					return (LI_ERR_CORRUPT);
				}
				if (u != 0 && block[u] != 0) {
					ac = 1;
				}
			}
			if (!ac) {
				dc = jpeg_clamp(((dequant[0] + 4) >> 3) + 128);
				for (y = 0; y < 8; y++) {
					memset(dest + y * pitch, dc, 8);
				}
				continue;
			}
			for (v = 0; v < 8; v++) {
				for (x = 0; x < 8; x++) {
					sum = 0;
					for (u = 0; u < 8; u++) {
						sum += dequant[v * 8 + u] *
						    jpeg_basis[x][u];
					}
					temp[v * 8 + x] = sum;
				}
			}
			for (y = 0; y < 8; y++) {
				for (x = 0; x < 8; x++) {
					sum = 0;
					for (v = 0; v < 8; v++) {
						sum += temp[v * 8 + x] *
						    jpeg_basis[y][v];
					}
					dest[y * pitch + x] =
					    jpeg_clamp(((sum +
					    (1LL << 25)) >> 26) + 128);
				}
			}
		}
	}
	return (LI_OK);
}

static int
jpeg_pixels(jpeg_decoder_t *j, li_image_t **out)
{
	li_image_t *image;
	jpeg_component_t *c;
	uint32_t x, y;
	int values[3], i, ret, r, g, b, cb, cr;

	if (!j->scanned) {
		return (LI_ERR_CORRUPT);
	}
	for (i = 0; i < j->count; i++) {
		c = &j->comp[i];
		if (c->approx[0] < 0 || !(j->qmask & (1 << c->quant))) {
			return (LI_ERR_CORRUPT);
		}
		ret = jpeg_idct(j, c);
		if (ret != LI_OK) {
			return (ret);
		}
	}
	image = calloc(1, sizeof(*image));
	if (image == NULL) {
		return (LI_ERR_NOMEM);
	}
	image->width = j->width;
	image->height = j->height;
	image->pitch = j->width * sizeof(uint32_t);
	image->format = LI_FORMAT_JPEG;
	image->pixels = malloc((size_t)image->pitch * image->height);
	if (image->pixels == NULL) {
		free(image);
		return (LI_ERR_NOMEM);
	}
	for (y = 0; y < j->height; y++) {
		for (x = 0; x < j->width; x++) {
			for (i = 0; i < j->count; i++) {
				c = &j->comp[i];
				values[i] = c->pixels[(y * c->v / j->vmax) *
				    c->bw * 8 + x * c->h / j->hmax];
			}
			if (j->count == 1) {
				r = g = b = values[0];
			} else if (j->rgb) {
				r = values[0];
				g = values[1];
				b = values[2];
			} else {
				cb = values[1] - 128;
				cr = values[2] - 128;
				r = values[0] + ((91881 * cr + 32768) >> 16);
				g = values[0] -
				    ((22554 * cb + 46802 * cr + 32768) >> 16);
				b = values[0] + ((116130 * cb + 32768) >> 16);
			}
			image->pixels[y * j->width + x] = 0xff000000U |
			    (uint32_t)jpeg_clamp(r) << 16 |
			    (uint32_t)jpeg_clamp(g) << 8 | jpeg_clamp(b);
		}
	}
	*out = image;
	return (LI_OK);
}

static void
jpeg_destroy(jpeg_decoder_t *j)
{
	int i;

	for (i = 0; i < JPEG_COMPONENTS; i++) {
		free(j->comp[i].coeff);
		free(j->comp[i].pixels);
	}
	free(j);
}

int
li_jpeg_load(const void *data, size_t length, li_image_t **out)
{
	jpeg_decoder_t *j;
	const uint8_t *segment;
	size_t size;
	int marker, ret;

	if (data == NULL || out == NULL) {
		return (LI_ERR_INVAL);
	}
	*out = NULL;
	if (length < 4 || memcmp(data, "\xff\xd8", 2) != 0) {
		return (LI_ERR_FORMAT);
	}
	if (length > LI_MAX_FILE_BYTES) {
		return (LI_ERR_TOO_LARGE);
	}
	j = calloc(1, sizeof(*j));
	if (j == NULL) {
		return (LI_ERR_NOMEM);
	}
	j->data = data;
	j->length = length;
	j->pos = 2;
	ret = LI_ERR_CORRUPT;
	while (j->pos < length) {
		marker = jpeg_marker(j);
		if (marker < 0) {
			break;
		}
		if (marker == 0xd9) {
			ret = jpeg_pixels(j, out);
			break;
		}
		if (length - j->pos < 2) {
			break;
		}
		size = jpeg_u16(j->data + j->pos);
		if (size < 2 || size > length - j->pos) {
			break;
		}
		segment = j->data + j->pos + 2;
		j->pos += size;
		size -= 2;
		switch (marker) {
		case 0xc0:
		case 0xc1:
		case 0xc2:
			ret = jpeg_frame(j, segment, size, marker);
			break;
		case 0xc4:
			ret = jpeg_tables(j, segment, size);
			break;
		case 0xdb:
			ret = jpeg_quant(j, segment, size);
			break;
		case 0xdd:
			ret = size == 2 ? LI_OK : LI_ERR_CORRUPT;
			if (ret == LI_OK) {
				j->restart = jpeg_u16(segment);
			}
			break;
		case 0xda:
			ret = jpeg_scan(j, segment, size);
			break;
		case 0xee:
			if (size >= 12 && memcmp(segment, "Adobe", 5) == 0) {
				j->rgb = segment[11] == 0;
			}
			ret = LI_OK;
			break;
		default:
			ret = (marker >= 0xe0 && marker <= 0xef) ||
			    marker == 0xfe ?
			    LI_OK : LI_ERR_UNSUPPORTED;
			break;
		}
		if (ret != LI_OK) {
			break;
		}
		ret = LI_ERR_CORRUPT;
	}
	jpeg_destroy(j);
	return (ret);
}
