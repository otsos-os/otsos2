/* !DEFINES!

$define %type ttf_font as parsed TrueType font
$define %type ttf_table as parsed sfnt table directory entry
$define %type ttf_outline as expanded glyph outline in 26.6
$define %type ttf_glyph as rendered glyph bitmap
$define %type uint16_t as 16 bit unsigned
$define %type uint32_t as 32 bit unsigned
$define %type int32_t as 32 bit signed
$define %type int64_t as 64 bit signed
$define %type size_t as unsigned word

$define %func ttf_u16 as function with args const uint8_t *
$define %func ttf_s16 as function with args const uint8_t *
$define %func ttf_u32 as function with args const uint8_t *
$define %func ttf_table_find as function with args const ttf_font *, uint32_t
$define %func ttf_parse_head as procedure with args ttf_font *
$define %func ttf_parse_hhea as procedure with args ttf_font *
$define %func ttf_parse_maxp as procedure with args ttf_font *
$define %func ttf_parse_os2 as procedure with args ttf_font *
$define %func ttf_parse_tables as function with args ttf_font *
$define %func ttf_read_file as function with args const char *, uint8_t **, size_t *
$define %func ttf_load_owned as function with args uint8_t *, size_t,
	ttf_font **
$define %func ttfLoadFile as function with args const char *, ttf_font **
$define %func ttfLoadMemory as function with args const void *, size_t,
	ttf_font **
$define %func ttfFree as procedure with args ttf_font *
$define %func ttf_glyph_simple_metrics as function with args ttf_font *,
	ttf_glyph_id
$define %func ttf_hmtx as function with args ttf_font *, ttf_glyph_id,
	uint32_t *, int32_t *
$define %func ttf_glyph_offset as function with args const ttf_font *, ttf_glyph_id
$define %func ttf_glyph_bbox as function with args font, glyph ID,
	declared bounding box
$define %func ttf_scale_outline as function with args ttf_outline *, float

*/

/* !SPACE!

$space %internal ttf_parse_head, ttf_parse_hhea, ttf_parse_maxp, ttf_parse_os2
$space %internal ttf_parse_tables, ttf_read_file, ttf_load_owned
$space %export ttfLoadFile, ttfLoadMemory, ttfFree
$space %export ttfGlyphIndex, ttfNominalGlyphCount, ttfUnitsPerEm
$space %export ttfGlyphMetrics, ttfGlyphPixelMetrics, ttfGlyphKerning
$space %export ttfFontMetrics, ttfScaleForSize, ttfRenderGlyph, ttfGlyphFree
$space %export ttfGlyphWidth, ttfGlyphHeight, ttfGlyphAdvance
$space %export ttfGlyphPixels, ttfGlyphPitch
$space %export ttfGlyphLeft, ttfGlyphTop, ttfStrError
$space %export ttf_u16, ttf_s16, ttf_u32, ttf_table_find, ttf_glyph_offset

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
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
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

#include <native.h>
#include <stdlib.h>
#include <string.h>

#include "libttf_int.h"

/* Tag constants (byte-packed big-endian). */
#define TAG_CMAP	TTF_TAG('c', 'm', 'a', 'p')
#define TAG_GLYF	TTF_TAG('g', 'l', 'y', 'f')
#define TAG_LOCA	TTF_TAG('l', 'o', 'c', 'a')
#define TAG_HMTX	TTF_TAG('h', 'm', 't', 'x')
#define TAG_HHEA	TTF_TAG('h', 'h', 'e', 'a')
#define TAG_HEAD	TTF_TAG('h', 'e', 'a', 'd')
#define TAG_MAXP	TTF_TAG('m', 'a', 'x', 'p')
#define TAG_OS2		TTF_TAG('O', 'S', '/', '2')
#define TAG_KERN	TTF_TAG('k', 'e', 'r', 'n')

uint16_t
ttf_u16(const uint8_t *p)
{
	return ((uint16_t)((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

int16_t
ttf_s16(const uint8_t *p)
{
	return ((int16_t)ttf_u16(p));
}

uint32_t
ttf_u32(const uint8_t *p)
{
	return ((uint32_t)ttf_u16(p) << 16) | (uint32_t)ttf_u16(p + 2);
}

const ttf_table_t *
ttf_table_find(const ttf_font_t *font, uint32_t tag)
{
	ttf_table_t	key;
	int32_t		lo, hi, mid;

	if (!font || font->num_tables == 0) {
		return (NULL);
	}
	key.tag = tag;
	lo = 0;
	hi = (int32_t)font->num_tables - 1;
	while (lo <= hi) {
		mid = lo + (hi - lo) / 2;
		if (font->tables[mid].tag == tag) {
			return (&font->tables[mid]);
		}
		if (font->tables[mid].tag < tag) {
			lo = mid + 1;
		} else {
			hi = mid - 1;
		}
	}
	return (NULL);
}

/* ---- per-table parsing ------------------------------------------------- */

static void
ttf_parse_head(ttf_font_t *font)
{
	const ttf_table_t	*t;
	const uint8_t		*p;

	t = ttf_table_find(font, TAG_HEAD);
	if (!t || t->length < 54) {
		return;
	}
	p = font->data + t->offset;
	font->units_per_em = ttf_u16(p + 18);
	font->index_to_loc_format = ttf_s16(p + 50);
}

static void
ttf_parse_hhea(ttf_font_t *font)
{
	const ttf_table_t	*t;
	const uint8_t		*p;

	t = ttf_table_find(font, TAG_HHEA);
	if (!t || t->length < 36) {
		return;
	}
	p = font->data + t->offset;
	font->ascender = ttf_s16(p + 4);
	font->descender = ttf_s16(p + 6);
	font->line_gap = ttf_s16(p + 8);
	font->num_hmetrics = ttf_u16(p + 34);
}

static void
ttf_parse_maxp(ttf_font_t *font)
{
	const ttf_table_t	*t;
	const uint8_t		*p;

	t = ttf_table_find(font, TAG_MAXP);
	if (!t || t->length < 6) {
		return;
	}
	p = font->data + t->offset;
	font->num_glyphs = ttf_u16(p + 4);
}

static void
ttf_parse_os2(ttf_font_t *font)
{
	const ttf_table_t	*t;
	const uint8_t		*p;

	t = ttf_table_find(font, TAG_OS2);
	if (!t || t->length < 68) {
		return;
	}
	p = font->data + t->offset;
	font->win_ascent = ttf_s16(p + 74);
	font->win_descent = ttf_s16(p + 76);
	font->typo_ascender = ttf_s16(p + 68);
	font->typo_descender = ttf_s16(p + 70);
	font->typo_line_gap = ttf_s16(p + 72);
}

/* ---- table directory ---------------------------------------------------- */

static int
ttf_parse_tables(ttf_font_t *font)
{
	const uint8_t	*p;
	uint32_t	sfnt_version, i;

	if (font->size < 12) {
		return (TTF_ERR_FORMAT);
	}
	sfnt_version = ttf_u32(font->data);
	/* 0x00010000 TrueType, 'true', 'OTTO' (CFF) both acceptable; we only
	 * support glyf outlines, so reject anything that is not TT outlines. */
	if (sfnt_version != 0x00010000u && sfnt_version != TTF_TAG('t', 'r', 'u', 'e')) {
		return (TTF_ERR_UNSUPPORTED);
	}

	font->num_tables = ttf_u16(font->data + 4);
	if (font->num_tables == 0 || 12 + (uint32_t)font->num_tables * 16 >
	    font->size) {
		return (TTF_ERR_FORMAT);
	}

	font->tables = (ttf_table_t *)calloc(font->num_tables,
	    sizeof(ttf_table_t));
	if (!font->tables) {
		return (TTF_ERR_NOMEM);
	}

	for (i = 0; i < font->num_tables; i++) {
		p = font->data + 12 + i * 16;
		font->tables[i].tag = ttf_u32(p);
		font->tables[i].offset = ttf_u32(p + 8);
		font->tables[i].length = ttf_u32(p + 12);
		if ((uint64_t)font->tables[i].offset +
		    (uint64_t)font->tables[i].length > font->size) {
			free(font->tables);
			font->tables = NULL;
			return (TTF_ERR_FORMAT);
		}
	}

	/* Sort for binary search; *not* qsort with libc (we avoid -fno-builtin
	 * quibbles by inlining an insertion sort over at most ~32 tables). */
	for (i = 1; i < font->num_tables; i++) {
		ttf_table_t	tmp;
		int32_t		j;

		tmp = font->tables[i];
		j = (int32_t)i - 1;
		while (j >= 0 && font->tables[j].tag > tmp.tag) {
			font->tables[j + 1] = font->tables[j];
			j--;
		}
		font->tables[j + 1] = tmp;
	}

	font->off_cmap = 0;
	font->off_glyf = 0;
	font->off_loca = 0;
	font->off_hmtx = 0;
	font->off_kern = 0;
	{
		const ttf_table_t	*cmap;
		const ttf_table_t	*glyf;
		const ttf_table_t	*loca;
		const ttf_table_t	*hmtx;
		const ttf_table_t	*kern;

		cmap = ttf_table_find(font, TAG_CMAP);
		glyf = ttf_table_find(font, TAG_GLYF);
		loca = ttf_table_find(font, TAG_LOCA);
		hmtx = ttf_table_find(font, TAG_HMTX);
		kern = ttf_table_find(font, TAG_KERN);
		if (!cmap || !glyf || !loca || !hmtx) {
			free(font->tables);
			font->tables = NULL;
			return (TTF_ERR_FORMAT);
		}
		font->off_cmap = cmap->offset;
		font->off_glyf = glyf->offset;
		font->off_loca = loca->offset;
		font->off_hmtx = hmtx->offset;
		font->off_kern = kern ? kern->offset : 0;
	}

	ttf_parse_head(font);
	ttf_parse_hhea(font);
	ttf_parse_maxp(font);
	ttf_parse_os2(font);

	if (font->units_per_em == 0 || font->num_glyphs == 0) {
		free(font->tables);
		font->tables = NULL;
		return (TTF_ERR_FORMAT);
	}
	/* hhea number_of_glyphs is authoritative when present. */
	font->number_of_glyphs = font->num_glyphs;
	return (TTF_OK);
}

/* ---- loading ------------------------------------------------------------ */

static int
ttf_read_file(const char *path, uint8_t **out_data, size_t *out_len)
{
	uint8_t	*buf;
	int32_t	size;
	size_t	got;
	int	fd;
	int	rd;

	if (!path || !out_data || !out_len) {
		return (TTF_ERR_INVAL);
	}
	*out_data = NULL;
	*out_len = 0;

	fd = dataOpen(path, API_OPEN_READ);
	if (fd < 0) {
		return (TTF_ERR_IO);
	}
	size = dataSeek(fd, 0, API_SEEK_END);
	if (size <= 0) {
		dataClose(fd);
		return (TTF_ERR_IO);
	}
	if (dataSeek(fd, 0, API_SEEK_SET) != 0) {
		dataClose(fd);
		return (TTF_ERR_IO);
	}

	buf = (uint8_t *)malloc((size_t)size);
	if (!buf) {
		dataClose(fd);
		return (TTF_ERR_NOMEM);
	}
	got = 0;
	while (got < (size_t)size) {
		rd = dataRead(fd, buf + got, (size_t)size - got);
		if (rd <= 0) {
			break;
		}
		got += (size_t)rd;
	}
	dataClose(fd);
	if (got != (size_t)size) {
		free(buf);
		return (TTF_ERR_IO);
	}
	*out_data = buf;
	*out_len = got;
	return (TTF_OK);
}

/* Takes ownership even when allocation or parsing fails. */
static int
ttf_load_owned(uint8_t *data, size_t len, ttf_font_t **out)
{
	ttf_font_t	*font;
	int		ret;

	if (!out || !data || len < 12) {
		free(data);
		if (out) {
			*out = NULL;
		}
		return (TTF_ERR_INVAL);
	}
	*out = NULL;
	font = (ttf_font_t *)calloc(1, sizeof(*font));
	if (!font) {
		free(data);
		return (TTF_ERR_NOMEM);
	}
	font->data = data;
	font->size = len;
	ret = ttf_parse_tables(font);
	if (ret != TTF_OK) {
		ttfFree(font);
		return (ret);
	}
	*out = font;
	return (TTF_OK);
}

int
ttfLoadFile(const char *path, ttf_font_t **out)
{
	uint8_t		*data;
	size_t		len;
	int		ret;

	if (!out) {
		return (TTF_ERR_INVAL);
	}
	*out = NULL;
	ret = ttf_read_file(path, &data, &len);
	if (ret != TTF_OK) {
		return (ret);
	}
	return (ttf_load_owned(data, len, out));
}

int
ttfLoadMemory(const void *data, size_t len, ttf_font_t **out)
{
	uint8_t		*copy;

	if (!out || !data || len < 12) {
		if (out) {
			*out = NULL;
		}
		return (TTF_ERR_INVAL);
	}
	*out = NULL;

	copy = (uint8_t *)malloc(len);
	if (!copy) {
		return (TTF_ERR_NOMEM);
	}
	memcpy(copy, data, len);
	return (ttf_load_owned(copy, len, out));
}

void
ttfFree(ttf_font_t *font)
{
	if (!font) {
		return;
	}
	free(font->tables);
	free(font->data);
	free(font);
}

/* ---- metrics ------------------------------------------------------------ */

void
ttf_hmtx_entry(const ttf_font_t *font, ttf_glyph_id gid, uint32_t *advance,
    int32_t *lsb)
{
	const uint8_t	*p;
	uint32_t	idx;

	if (advance) {
		*advance = 0;
	}
	if (lsb) {
		*lsb = 0;
	}
	if (!font || gid >= font->number_of_glyphs) {
		return;
	}

	/*
	 * hmtx has num_hmetrics (advance,lsb) pairs; glyphs past that reuse the
	 * last advance and carry an lsb-only array.
	 */
	idx = gid;
	if (idx < font->num_hmetrics) {
		p = font->data + font->off_hmtx + idx * 4;
		if (advance) {
			*advance = ttf_u16(p);
		}
		if (lsb) {
			*lsb = ttf_s16(p + 2);
		}
		return;
	}
	p = font->data + font->off_hmtx +
	    (uint32_t)font->num_hmetrics * 4;
	if (advance) {
		*advance = ttf_u16(p - 4);
	}
	p += (uint32_t)((idx - font->num_hmetrics) * 2);
	if (lsb) {
		*lsb = ttf_s16(p);
	}
}

uint32_t
ttf_glyph_offset(const ttf_font_t *font, ttf_glyph_id gid)
{
	const uint8_t	*p;
	uint32_t	off, off2;

	if (!font || gid >= font->number_of_glyphs) {
		return (0);
	}
	p = font->data + font->off_loca;
	if (font->index_to_loc_format == 0) {
		/* short format: uint16 * 2 */
		off = (uint32_t)ttf_u16(p + gid * 2) * 2u;
		off2 = (uint32_t)ttf_u16(p + (gid + 1) * 2) * 2u;
	} else {
		off = ttf_u32(p + gid * 4);
		off2 = ttf_u32(p + (gid + 1) * 4);
	}
	if (off == off2) {
		return (0);	/* empty glyph */
	}
	if (off2 > off && font->off_glyf + off2 <= font->size) {
		return (font->off_glyf + off);
	}
	return (font->off_glyf + off);
}

uint32_t
ttfUnitsPerEm(const ttf_font_t *font)
{
	return (font ? font->units_per_em : 0);
}

uint32_t
ttfNominalGlyphCount(const ttf_font_t *font)
{
	return (font ? font->number_of_glyphs : 0);
}

ttf_glyph_id
ttfGlyphIndex(const ttf_font_t *font, ttf_codepoint cp)
{
	if (!font) {
		return (TTF_GLYPH_MISSING);
	}
	return (ttf_cmap_lookup(font, cp));
}

float
ttfScaleForSize(const ttf_font_t *font, float size_px)
{
	if (!font || font->units_per_em == 0) {
		return (0.0f);
	}
	return (size_px / (float)font->units_per_em);
}

int
ttfGlyphMetrics(const ttf_font_t *font, ttf_glyph_id gid,
    ttf_metrics_h_t *out)
{
	ttf_metrics_h_t	box;
	uint32_t	adv;
	int32_t		lsb;
	int		ret;

	if (!font || !out || gid >= font->number_of_glyphs) {
		return (TTF_ERR_INVAL);
	}
	memset(out, 0, sizeof(*out));
	ttf_hmtx_entry(font, gid, &adv, &lsb);
	out->advance_width = adv;
	out->lsb = lsb;

	/* Read declared glyf bounds separately to preserve hmtx advances. */
	memset(&box, 0, sizeof(box));
	ret = ttf_glyph_bbox(font, gid, &box);
	out->min_x = box.min_x;
	out->min_y = box.min_y;
	out->max_x = box.max_x;
	out->max_y = box.max_y;
	return (ret);
}

int
ttfGlyphPixelMetrics(const ttf_font_t *font, ttf_glyph_id gid,
    float size_px, int32_t *out_advance, int32_t *out_lsb, int32_t *out_top)
{
	ttf_metrics_h_t	m;
	float		s;

	if (!font || gid >= font->number_of_glyphs) {
		return (TTF_ERR_INVAL);
	}
	if (ttfGlyphMetrics(font, gid, &m) != TTF_OK) {
		return (TTF_ERR_FORMAT);
	}
	s = ttfScaleForSize(font, size_px);
	if (out_advance) {
		*out_advance = (int32_t)((float)m.advance_width * s + 0.5f);
	}
	if (out_lsb) {
		*out_lsb = (int32_t)((float)m.lsb * s + 0.5f);
	}
	if (out_top) {
		/* top = ascender - max_y, in pixels */
		*out_top = (int32_t)((float)(font->ascender - m.max_y) * s + 0.5f);
	}
	return (TTF_OK);
}

int
ttfFontMetrics(const ttf_font_t *font, float size_px, ttf_font_metrics_t *out)
{
	float	s;
	int32_t	asc, desc, gap;

	if (!font || !out) {
		return (TTF_ERR_INVAL);
	}
	s = ttfScaleForSize(font, size_px);
	/* Prefer OS/2 typo metrics when present, else hhea. */
	if (font->typo_ascender != 0 || font->typo_descender != 0) {
		asc = font->typo_ascender;
		desc = -font->typo_descender;
		gap = font->typo_line_gap;
	} else {
		asc = font->ascender;
		desc = -font->descender;
		gap = font->line_gap;
	}
	out->ascent = (int32_t)((float)asc * s + 0.5f);
	out->descent = (int32_t)((float)desc * s + 0.5f);
	out->line_gap = (int32_t)((float)gap * s + 0.5f);
	out->line_height = out->ascent + out->descent + out->line_gap;
	if (out->line_height <= 0) {
		out->line_height = 1;
	}
	return (TTF_OK);
}

int32_t
ttfGlyphKerning(const ttf_font_t *font, ttf_glyph_id left, ttf_glyph_id right)
{
	const ttf_table_t *table;
	const uint8_t *p, *sub, *pairs;
	size_t pos;
	uint32_t key, pair, lo, hi, mid;
	uint16_t nsub, i, len, coverage, count;

	if (!font || !font->off_kern) {
		return (0);
	}
	table = ttf_table_find(font, TTF_TAG('k', 'e', 'r', 'n'));
	if (table == NULL || table->length < 4 || left > 0xFFFFu ||
	    right > 0xFFFFu)
		return (0);
	p = font->data + table->offset;
	/* We support the original 'kern' format 0 only; Apple's version 1 (and
	 * 'GPOS') are deferred. */
	if (ttf_u16(p) != 0) {
		return (0);
	}
	nsub = ttf_u16(p + 2);
	key = (left << 16) | right;
	pos = 4;
	for (i = 0; i < nsub; i++) {
		if (table->length - pos < 6)
			return (0);
		sub = p + pos;
		len = ttf_u16(sub + 2);
		coverage = ttf_u16(sub + 4);
		if (len < 6 || len > table->length - pos)
			return (0);
		if ((coverage >> 8) == 0 && (coverage & 0x0001) != 0) {
			if (len < 14)
				return (0);
			count = ttf_u16(sub + 6);
			if (count > (len - 14) / 6)
				return (0);
			/* Format 0 pairs are sorted by (left, right) glyph ID. */
			pairs = sub + 14;
			lo = 0;
			hi = count;
			while (lo < hi) {
				mid = lo + (hi - lo) / 2;
				pair = ttf_u32(pairs + mid * 6);
				if (pair < key)
					lo = mid + 1;
				else if (pair > key)
					hi = mid;
				else
					return ((int32_t)ttf_s16(pairs + mid * 6 + 4));
			}
		}
		pos += len;
	}
	return (0);
}

/* ---- rendering ---------------------------------------------------------- */

/*
 * Floor division for the 26.6 -> pixel conversion.  C truncates toward
 * zero, so the plain `/ 64` maps a negative coordinate up instead of
 * down and loses the pixel that contains the outline's lowest point.
 */
static int64_t
ttf_floor_div(int64_t v, int64_t d)
{
	int64_t	q;

	q = v / d;
	if ((v % d != 0) && ((v < 0) != (d < 0))) {
		q--;
	}
	return (q);
}

/*
 * Scale an outline (26.6 font units) into destination pixel space, where
 * one pixel equals 64 fixed-point units.  The scan converter then works in
 * a coordinate system in which 1px == 64, so it needs no further scaling.
 * Returns 0 on success.
 */
static int
ttf_scale_outline(ttf_outline_t *ol, float scale)
{
	size_t	i;
	int64_t	minx, miny, maxx, maxy;

	if (!ol) {
		return (TTF_ERR_INVAL);
	}
	ol->min_x = ol->min_y = 0x7FFFFFFFFFFFFFFFLL;
	ol->max_x = ol->max_y = (-0x7FFFFFFFFFFFFFFFLL - 1LL);
	for (i = 0; i < ol->seg_count; i++) {
		ttf_segment_t	*s = &ol->segs[i];

		s->p0.x = (int64_t)((double)s->p0.x * scale + 0.5);
		s->p0.y = (int64_t)((double)s->p0.y * scale + 0.5);
		s->p1.x = (int64_t)((double)s->p1.x * scale + 0.5);
		s->p1.y = (int64_t)((double)s->p1.y * scale + 0.5);
		s->p2.x = (int64_t)((double)s->p2.x * scale + 0.5);
		s->p2.y = (int64_t)((double)s->p2.y * scale + 0.5);

		minx = s->p0.x < s->p2.x ? s->p0.x : s->p2.x;
		maxx = s->p0.x > s->p2.x ? s->p0.x : s->p2.x;
		miny = s->p0.y < s->p2.y ? s->p0.y : s->p2.y;
		maxy = s->p0.y > s->p2.y ? s->p0.y : s->p2.y;
		if (s->has_ctrl) {
			if (s->p1.x < minx) minx = s->p1.x;
			if (s->p1.x > maxx) maxx = s->p1.x;
			if (s->p1.y < miny) miny = s->p1.y;
			if (s->p1.y > maxy) maxy = s->p1.y;
		}
		if (minx < ol->min_x) ol->min_x = minx;
		if (maxx > ol->max_x) ol->max_x = maxx;
		if (miny < ol->min_y) ol->min_y = miny;
		if (maxy > ol->max_y) ol->max_y = maxy;
	}
	if (ol->seg_count == 0) {
		ol->min_x = ol->min_y = ol->max_x = ol->max_y = 0;
	}
	return (TTF_OK);
}

int
ttfRenderGlyph(const ttf_font_t *font, ttf_glyph_id gid, float scale,
    ttf_glyph_t **out)
{
	ttf_outline_t	*ol;
	ttf_glyph_t	*g;
	int64_t		w, h;
	int32_t		left, top, bot, width, height;
	int		ret;

	if (!out) {
		return (TTF_ERR_INVAL);
	}
	*out = NULL;
	if (!font || gid >= font->number_of_glyphs || scale <= 0.0f) {
		return (TTF_ERR_INVAL);
	}

	ol = NULL;
	ret = ttf_load_glyf(font, gid, &ol);
	if (ret != TTF_OK) {
		return (ret);
	}

	/* Empty glyph (space, etc.): produce a 0-area bitmap but keep advance. */
	if (!ol || ol->seg_count == 0) {
		uint32_t	adv;
		int32_t		lsb;

		if (ol) {
			ttf_outline_free(ol);
		}
		g = (ttf_glyph_t *)calloc(1, sizeof(*g));
		if (!g) {
			return (TTF_ERR_NOMEM);
		}
		ttf_hmtx_entry(font, gid, &adv, &lsb);
		g->advance = (int32_t)((float)adv * scale + 0.5f);
		g->bitmap = NULL;
		g->width = 0;
		g->height = 0;
		g->left = (int32_t)((float)lsb * scale + 0.5f);
		g->top = 0;
		*out = g;
		return (TTF_OK);
	}

	ttf_scale_outline(ol, scale);

	/*
	 * In pixel space now: 1 pixel == 64 fixed units.
	 *
	 * The scan converter treats the bitmap as the half-open box
	 * [left, left + width) x [top - height, top): column c covers
	 * x = left + c and row r covers y = top - 1 - r.  The origin is
	 * therefore the pixel floor of the outline on both axes, and the
	 * extents must span max - min exactly.
	 *
	 * The floor must be a true floor: C division truncates toward
	 * zero, so a glyph whose outline dips below the baseline (min_y
	 * negative, as almost every descender does) previously rounded
	 * bot up to 0, dropping the bottom pixel row of the outline and
	 * skewing the vertical coverage.
	 */
	left = (int32_t)ttf_floor_div(ol->min_x, 64);
	bot = (int32_t)ttf_floor_div(ol->min_y, 64);
	top = (int32_t)ttf_floor_div(ol->max_y - 1, 64) + 1;
	w = (ol->max_x - 64 * (int64_t)left + 63) / 64;
	h = (int64_t)top - bot;
	if (w <= 0) {
		w = 1;
	}
	if (h <= 0) {
		h = 1;
	}
	if (w > 512) {
		w = 512;
	}
	if (h > 1024) {
		h = 1024;
	}
	width = (int32_t)w;
	height = (int32_t)h;

	ret = ttf_outline_to_bitmap(ol, width, height, left, top, 0, &g);
	{
		uint32_t	adv;

		/*
		 * g->left/g->top were set by ttf_outline_to_bitmap to the
		 * rasterized bitmap origin relative to the pen, and the scan
		 * converter's column mapping is anchored to the already-scaled
		 * ol->min_x.  Do NOT overwrite left with the hmtx left side
		 * bearing: lsb and the scaled outline min_x already carry the
		 * same bearing, so substituting the scaled lsb reintroduces the
		 * unit conversion and shifts every glyph right by the scaled
		 * bearing (1px at 16px for most letters).
		 */
		ttf_hmtx_entry(font, gid, &adv, NULL);
		g->advance = (int32_t)((float)adv * scale + 0.5f);
	}
	ttf_outline_free(ol);
	if (ret != TTF_OK) {
		ttfGlyphFree(g);
		return (ret);
	}
	*out = g;
	return (TTF_OK);
}

void
ttfGlyphFree(ttf_glyph_t *glyph)
{
	if (!glyph) {
		return;
	}
	free(glyph->bitmap);
	free(glyph);
}

int32_t
ttfGlyphWidth(const ttf_glyph_t *glyph)
{
	return (glyph ? glyph->width : 0);
}

int32_t
ttfGlyphHeight(const ttf_glyph_t *glyph)
{
	return (glyph ? glyph->height : 0);
}

int32_t
ttfGlyphAdvance(const ttf_glyph_t *glyph)
{
	return (glyph ? glyph->advance : 0);
}

const uint32_t *
ttfGlyphPixels(const ttf_glyph_t *glyph)
{
	return (glyph ? glyph->bitmap : NULL);
}

int32_t
ttfGlyphPitch(const ttf_glyph_t *glyph)
{
	return (glyph ? glyph->pitch : 0);
}

int32_t
ttfGlyphLeft(const ttf_glyph_t *glyph)
{
	return (glyph ? glyph->left : 0);
}

int32_t
ttfGlyphTop(const ttf_glyph_t *glyph)
{
	return (glyph ? glyph->top : 0);
}

const char *
ttfStrError(int err)
{
	switch (err) {
	case TTF_OK:
		return ("ok");
	case TTF_ERR_INVAL:
		return ("invalid argument");
	case TTF_ERR_NOMEM:
		return ("out of memory");
	case TTF_ERR_IO:
		return ("i/o error");
	case TTF_ERR_FORMAT:
		return ("malformed font");
	case TTF_ERR_UNSUPPORTED:
		return ("unsupported font format");
	case TTF_ERR_NOTFOUND:
		return ("not found");
	default:
		return ("unknown error");
	}
}
