/* !DEFINES!

$define %type ttf_outline as expanded glyph outline in 26.6
$define %type ttf_segment as one quadratic bezier segment in 26.6
$define %type ttf_glyph as rendered glyph bitmap
$define %type ttf_xcross as horizontal scanline intersection
$define %type uint16_t as 16 bit unsigned
$define %type uint32_t as 32 bit unsigned
$define %type int32_t as 32 bit signed
$define %type int64_t as 64 bit signed
$define %type size_t as unsigned word

$define %func ttf_isqrt as function with args int64_t
$define %func ttf_quad_x_at as function with args const ttf_segment *, int64_t
$define %func ttf_collect_crossing as procedure with args const ttf_segment *, int64_t, ttf_xcross_t *, int *
$define %func ttf_outline_to_bitmap as function with args const ttf_outline *, int32_t, int32_t, int32_t, int32_t, uint32_t, ttf_glyph **

*/

/* !SPACE!

$space %internal ttf_isqrt, ttf_quad_x_at, ttf_collect_crossing
$space %export ttf_outline_to_bitmap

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

#include <stdlib.h>
#include <string.h>

#include "libttf_int.h"

/*
 * Anti-aliased scanline scan converter.
 *
 * For each destination pixel row we supersample vertically with AA_SHIFT
 * sub-rows.  On every sub-row we intersect every segment with the horizontal
 * line y = sample_y, sort the crossings by x, and fill the spans between
 * successive crossings (this is exact non-zero-wind for a single contour,
 * and for multi-contour glyphs the union of fills is equivalent to non-zero
 * winding).  Each filled sub-x increments a coverage accumulator for its
 * destination column; the final alpha is coverage/total_samples scaled to
 * 0..255.
 */

#define AA_SHIFT	2
#define AA_SUB		(1 << AA_SHIFT)
#define AA_SAMPLES	(AA_SUB * AA_SUB)

typedef struct ttf_xcross {
	int64_t	x;
	int	dir;	/* +1 if the edge crosses downward, -1 upward */
} ttf_xcross_t;

/* Integer square root of a non-negative 64-bit value. */
int64_t
ttf_isqrt(int64_t v)
{
	int64_t	r, s, bit;

	if (v <= 0) {
		return (0);
	}
	r = 0;
	s = 0;
	for (bit = (int64_t)1 << 62; bit != 0; bit >>= 2) {
		int64_t	t;

		t = s + bit;
		s >>= 1;
		if (v >= t) {
			v -= t;
			s += bit;
		}
		r = s;
	}
	return (r);
}

static int64_t
ttf_quad_x_at(const ttf_segment_t *s, int64_t t)
{
	int64_t	a, b, c;

	a = s->p0.x - 2 * s->p1.x + s->p2.x;
	b = 2 * (s->p1.x - s->p0.x);
	c = s->p0.x;
	return ((a * t * t) / 65536 + (b * t) / 256 + c);
}

/*
 * Emit the crossing x(s) for a segment at line y into the span list.  A
 * quadratic contributes up to two crossing x values; a linear segment one;
 * a horizontal segment none.  Each crossing also carries a winding
 * direction so the filler can use the non-zero rule that TrueType
 * requires: an edge running downward (p0.y < p2.y) enters the glyph,
 * an upward edge leaves it.
 */
static void
ttf_collect_crossing(const ttf_segment_t *s, int64_t y, ttf_xcross_t *out,
    int *out_count)
{
	int64_t	x;
	int	dir;

	if (s->p0.y == s->p1.y && s->p1.y == s->p2.y) {
		return;		/* horizontal */
	}
	dir = (s->p2.y > s->p0.y) ? 1 : -1;
	if (s->has_ctrl) {
		int64_t	a, b, c, bb, cc, disc, sq, den, num, t;

		a = s->p0.y - 2 * s->p1.y + s->p2.y;
		b = 2 * (s->p1.y - s->p0.y);
		c = s->p0.y - y;

		if (a == 0) {
			/* degenerate to linear */
			if (b == 0) {
				return;
			}
			num = -c * 256;
			den = b;
			if (den < 0) {
				num = -num;
				den = -den;
			}
			if (num < 0 || num > 256 * den) {
				return;
			}
			t = num / den;
			x = ttf_quad_x_at(s, t);
			out[*out_count].x = x;
			out[*out_count].dir = dir;
			(*out_count)++;
			return;
		}

		/*
		 * Solve a*t^2 + B*t + C = 0 with t in 1/256 units and
		 * B = 256*b, C = 65536*c.  All three coefficients must be
		 * scaled consistently: mixing the raw b and c from the
		 * 26.6 parameterisation with a produced a discriminant
		 * that was off by a factor of 65536^2, so the accepted
		 * roots clustered near t = 0 instead of the true crossing
		 * parameters and contours were filled incorrectly.
		 *
		 * Coordinates stay well under 2^16 in 26.6 here, so
		 * B^2 and 4*A*C are at most about 2^42 and the whole
		 * computation fits in int64 without losing precision.
		 */
		bb = 256 * b;
		cc = 65536 * c;
		disc = bb * bb - 4 * a * cc;
		if (disc < 0) {
			return;
		}
		sq = ttf_isqrt(disc);
		den = 2 * a;

		/*
		 * Normalise so den > 0, adjusting the whole quadratic at
		 * once.  Negating den alone (or negating it inside only one
		 * of the two root blocks) corrupts the roots: the second
		 * block would see an already-flipped den and negate its
		 * numerator a second time, rejecting a valid crossing.
		 * Dropping one crossing per quadratic unbalances the
		 * winding and the counter of an 'o' fills in or vanishes.
		 */
		if (den < 0) {
			bb = -bb;
			den = -den;
		}

		/* root 1: (-B - sq) / den */
		num = -bb - sq;
		if (num >= 0 && num <= 256 * den) {
			t = num / den;
			x = ttf_quad_x_at(s, t);
			out[*out_count].x = x;
			out[*out_count].dir = (2 * a * t + b * 256) > 0 ?
			    1 : -1;
			(*out_count)++;
		}

		/* root 2: (-B + sq) / den */
		num = -bb + sq;
		if (num >= 0 && num <= 256 * den) {
			t = num / den;
			x = ttf_quad_x_at(s, t);
			/*
			 * Drop a root that lands on the previous crossing: a
			 * tangent (double root) or a shared endpoint would
			 * otherwise inject a zero-width span with an
			 * opposite direction, cancelling real coverage.
			 */
			if (*out_count == 0 || out[*out_count - 1].x != x) {
				out[*out_count].x = x;
				out[*out_count].dir =
				    (2 * a * t + b * 256) > 0 ? 1 : -1;
				(*out_count)++;
			}
		}
		return;
	}

	/* linear segment: one crossing */
	if (s->p2.y == s->p0.y) {
		return;
	}
	x = s->p0.x + ((s->p2.x - s->p0.x) * (y - s->p0.y)) /
	    (s->p2.y - s->p0.y);
	out[*out_count].x = x;
	out[*out_count].dir = dir;
	(*out_count)++;
}

int
ttf_outline_to_bitmap(const ttf_outline_t *outline, int32_t width,
    int32_t height, int32_t left, int32_t top, uint32_t flags,
    ttf_glyph_t **out)
{
	ttf_glyph_t	*g;
	ttf_xcross_t	*cross;
	uint8_t		*cov;
	uint32_t	*row;
	int32_t		x, y, sy, cap;
	int64_t		xa;
	size_t		i;
	int		n;

	if (!out || !outline || width <= 0 || height <= 0) {
		return (TTF_ERR_INVAL);
	}
	*out = NULL;

	cap = (int)(outline->seg_count * 4 + 16);
	cross = (ttf_xcross_t *)malloc((size_t)cap * sizeof(*cross));
	cov = (uint8_t *)calloc((size_t)width * height, 1);
	if (!cross || !cov) {
		free(cross);
		free(cov);
		return (TTF_ERR_NOMEM);
	}

	g = (ttf_glyph_t *)calloc(1, sizeof(*g));
	if (!g) {
		free(cross);
		free(cov);
		return (TTF_ERR_NOMEM);
	}
	g->bitmap = (uint32_t *)calloc((size_t)width * height,
	    sizeof(uint32_t));
	if (!g->bitmap) {
		free(g);
		free(cross);
		free(cov);
		return (TTF_ERR_NOMEM);
	}
	g->width = width;
	g->height = height;
	g->pitch = width * 4;
	g->left = left;
	g->top = top;

	if (outline->seg_count == 0) {
		free(cross);
		free(cov);
		*out = g;
		return (TTF_OK);
	}

	/*
	 * Rasterize top-down (screen order): bitmap row 0 corresponds to
	 * the top of the outline (the glyph apex in TrueType's Y-up space),
	 * row H-1 to the bottom.  Row r covers the half-open y interval
	 * [top - 1 - r, top - r) in pixels, so the sub-row centres sampled
	 * for row r are offset from the row's top edge by (2*sy + 1) / (2 *
	 * AA_SUB) pixels.  This matches the placement convention in LibG
	 * where glyphs hang below the baseline.
	 */
	for (y = 0; y < height; y++) {
		for (sy = 0; sy < AA_SUB; sy++) {
			int64_t	sample_y;
			int32_t	k;

			/* sub-row centre, descending from the row's top edge */
			sample_y = (int64_t)(top - y) * 64 -
			    ((int64_t)sy * 2 + 1) * 64 / (2 * AA_SUB);

			n = 0;
			for (i = 0; i < outline->seg_count; i++) {
				const ttf_segment_t	*s;

				s = &outline->segs[i];
				/* only segments whose y-range includes this
				 * sub-row center */
				{
					int64_t	lo, hi;

					if (s->p0.y < s->p2.y) {
						lo = s->p0.y;
						hi = s->p2.y;
					} else {
						lo = s->p2.y;
						hi = s->p0.y;
					}
					if (sample_y < lo || sample_y >= hi) {
						continue;
					}
				}
				ttf_collect_crossing(s, sample_y, cross, &n);
				if (n > cap - 2) {
					break;
				}
			}
			if (n < 2) {
				continue;
			}
			/* insertion-sort by x (n is small, typically < 16) */
			{
				int32_t	a;

				for (a = 1; a < n; a++) {
					ttf_xcross_t	tmp;
					int32_t		b;

					tmp = cross[a];
					b = a - 1;
					while (b >= 0 && cross[b].x > tmp.x) {
						cross[b + 1] = cross[b];
						b--;
					}
					cross[b + 1] = tmp;
				}
			}

			/*
			 * Fill with the non-zero winding rule, which is what
			 * TrueType outlines require.  Sorting by x and then
			 * pairing crossings two at a time (even-odd) is only
			 * equivalent for a single simple contour; as soon as
			 * two contours overlap (the crossbar of an 'H'
			 * crossing its stems, the bowl of an 'e' meeting its
			 * spine) even-odd cancels the overlap and carves a
			 * wedge out of the glyph.  Here we sweep in x order
			 * keeping a running winding number and fill wherever
			 * it is non-zero.
			 *
			 * Coverage is accumulated exactly: each sub-row
			 * contributes up to AA_SUB units per pixel, weighted
			 * by the fraction of that pixel the span covers.
			 */
			{
				int	wind;
				int32_t	cx;

				wind = 0;
				xa = 0;
				for (k = 0; k < n; k++) {
					int64_t	xn;

					xn = cross[k].x;
					if (wind != 0) {
						/* span [xa, xn) is inside */
						for (cx = 0; cx < width;
						    cx++) {
							int64_t	pl, pr, s2, e2, ov;

							pl = (int64_t)(left + cx)
							    * 64;
							pr = pl + 64;
							s2 = xa > pl ? xa : pl;
							e2 = xn < pr ? xn : pr;
							if (e2 <= s2) {
								continue;
							}
							ov = (e2 - s2) *
							    AA_SUB / 64;
							if (ov > AA_SUB) {
								ov = AA_SUB;
							}
							cov[y * width + cx] =
							    (uint8_t)
							    (cov[y * width + cx] +
							    ov);
						}
					}
					wind += cross[k].dir;
					xa = xn;
				}
			}
		}
	}

	/* pack coverage -> ARGB */
	for (y = 0; y < height; y++) {
		row = g->bitmap + (size_t)y * width;
		for (x = 0; x < width; x++) {
			uint8_t	a;
			uint32_t	alpha;

			a = cov[y * width + x];
			if (flags & TTF_RENDER_MONO) {
				a = a >= (AA_SAMPLES / 2) ? 255 : 0;
			} else {
				alpha = ((uint32_t)a * 255) / AA_SAMPLES;
				a = (uint8_t)alpha;
			}
			row[x] = ((uint32_t)a << 24) | 0x00FFFFFFu;
		}
	}

	free(cross);
	free(cov);
	*out = g;
	return (TTF_OK);
}
