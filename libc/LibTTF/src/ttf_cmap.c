/* !DEFINES!

$define %type ttf_font as parsed TrueType font
$define %type ttf_glyph_id as glyph index
$define %type ttf_codepoint as Unicode scalar value
$define %type uint16_t as 16 bit unsigned
$define %type uint32_t as 32 bit unsigned
$define %type int32_t as 32 bit signed

$define %func ttf_cmap_format4 as function with args const uint8_t *, ttf_codepoint
$define %func ttf_cmap_format12 as function with args const uint8_t *, ttf_codepoint
$define %func ttf_cmap_lookup as function with args const ttf_font *, ttf_codepoint

*/

/* !SPACE!

$space %internal ttf_cmap_format4, ttf_cmap_format12
$space %export ttf_cmap_lookup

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

#include <stddef.h>
#include <stdint.h>

#include "libttf_int.h"

#define CMAP_FMT4	4
#define CMAP_FMT12	12

/*
 * Format 4 (BMP) segment mapping.  Returns the glyph id or TTF_GLYPH_MISSING.
 * The segment array layout is: endCode[segCount], reservedPad, startCode,
 * idDelta, idRangeOffset.  Lookup follows the OpenType spec exactly,
 * including the glyph-index-array indirection through idRangeOffset.
 */
static ttf_glyph_id
ttf_cmap_format4(const uint8_t *sub, ttf_codepoint cp)
{
	const uint8_t	*end_codes;
	const uint8_t	*start_codes;
	const uint8_t	*id_delta;
	const uint8_t	*id_range;
	uint32_t	seg_count;
	uint32_t	i;
	uint16_t	endc, startc;
	int16_t		delta;
	uint16_t	range_offset;
	uint16_t	gid;

	if (cp >= 0x10000u) {
		return (TTF_GLYPH_MISSING);
	}
	seg_count = ttf_u16(sub + 6) / 2u;
	if (seg_count == 0) {
		return (TTF_GLYPH_MISSING);
	}
	end_codes = sub + 14;
	start_codes = end_codes + 2u * seg_count + 2u;
	id_delta = start_codes + 2u * seg_count;
	id_range = id_delta + 2u * seg_count;

	for (i = 0; i < seg_count; i++) {
		endc = ttf_u16(end_codes + 2u * i);
		if (cp > endc) {
			continue;
		}
		startc = ttf_u16(start_codes + 2u * i);
		if (cp < startc) {
			return (TTF_GLYPH_MISSING);
		}
		delta = ttf_s16(id_delta + 2u * i);
		range_offset = ttf_u16(id_range + 2u * i);
		if (range_offset == 0) {
			gid = (uint16_t)((uint32_t)cp + (int32_t)delta);
		} else {
			/* glyph index array is word-relative to idRangeOffset word. */
			const uint8_t	*word = id_range + 2u * i;
			uint16_t	off = (uint16_t)(range_offset / 2u +
			    (cp - startc));

			gid = ttf_u16(word + (uint32_t)off * 2u);
			if (gid != 0) {
				gid = (uint16_t)(gid + (int32_t)delta);
			}
		}
		if (gid == 0) {
			return (TTF_GLYPH_MISSING);
		}
		return ((ttf_glyph_id)gid);
	}
	return (TTF_GLYPH_MISSING);
}

/*
 * Format 12 (segmented coverage for full Unicode).  Groups of
 * (startCharCode, endCharCode, startGlyphID) with 32-bit fields.
 */
static ttf_glyph_id
ttf_cmap_format12(const uint8_t *sub, ttf_codepoint cp)
{
	uint32_t	n_groups;
	uint32_t	i;

	n_groups = ttf_u32(sub + 12);
	for (i = 0; i < n_groups; i++) {
		const uint8_t	*g = sub + 16 + i * 12;
		uint32_t	startc, endc, startgid;

		startc = ttf_u32(g);
		endc = ttf_u32(g + 4);
		startgid = ttf_u32(g + 8);
		if (cp < startc) {
			return (TTF_GLYPH_MISSING);
		}
		if (cp <= endc) {
			return ((ttf_glyph_id)(startgid + (cp - startc)));
		}
	}
	return (TTF_GLYPH_MISSING);
}

ttf_glyph_id
ttf_cmap_lookup(const ttf_font_t *font, ttf_codepoint cp)
{
	const uint8_t	*base;
	uint16_t	num_sub;
	uint16_t	i;
	ttf_glyph_id	best;

	if (!font || !font->off_cmap) {
		return (TTF_GLYPH_MISSING);
	}
	base = font->data + font->off_cmap;

	/* Prefer format 12 (Unicode full repertoire), then fall back to
	 * format 4 (BMP).  Both subtables are walked; the most specific hit
	 * wins, with format 12 preferred over format 4 as documented. */
	best = TTF_GLYPH_MISSING;
	num_sub = ttf_u16(base + 2);
	{
		ttf_glyph_id	fallback4;

		fallback4 = TTF_GLYPH_MISSING;
		for (i = 0; i < num_sub; i++) {
			const uint8_t	*ent = base + 4 + i * 8;
			uint32_t	off;
			uint16_t	format;

			off = ttf_u32(ent + 4);
			if (off + 2 > font->size) {
				continue;
			}
			format = ttf_u16(base + off);
			if (format == CMAP_FMT12) {
				ttf_glyph_id	g;

				g = ttf_cmap_format12(base + off, cp);
				if (g != TTF_GLYPH_MISSING) {
					return (g);
				}
			} else if (format == CMAP_FMT4) {
				ttf_glyph_id	g;

				g = ttf_cmap_format4(base + off, cp);
				if (g != TTF_GLYPH_MISSING) {
					fallback4 = g;
				}
			}
		}
		best = fallback4;
	}
	return (best);
}
