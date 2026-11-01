/* !DEFINES!

$define %func css_compute as function with args const css_sheet *, const css_node_iface *, const void *, css_computed *
$define %func css_apply_declarations as function with args css_computed *, const char *, int32_t, int32_t

*/

/* !SPACE!

$space %internal css_compound_match, css_chain_match, css_chain_step
$space %internal css_selector_match, css_rule_candidates
$space %internal css_candidate_t, css_value_color, css_value_font_px
$space %internal css_class_tokens_match, css_attr_match
$space %internal css_value_px_cap, css_value_len, css_box_values
$space %internal css_box_expand, css_func_color, css_background_color
$space %internal css_apply_border, css_apply_prop, css_apply_prop_text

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

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "css_int.h"

static double
css_num(const char **pp)
{
	const char	*p = *pp;
	double		v = 0.0;
	int		neg = 0, digits = 0;

	while (*p == ' ' || *p == '\t') {
		p++;
	}
	if (*p == '-') {
		neg = 1;
		p++;
	} else if (*p == '+') {
		p++;
	}
	while (isdigit((unsigned char)*p)) {
		v = v * 10.0 + (*p - '0');
		digits++;
		p++;
	}
	if (*p == '.') {
		double	frac = 0.1;

		p++;
		while (isdigit((unsigned char)*p)) {
			v += (*p - '0') * frac;
			frac *= 0.1;
			digits++;
			p++;
		}
	}
	if (digits == 0) {
		return (0.0);
	}
	*pp = p;
	return (neg ? -v : v);
}

typedef struct css_color_name {
	const char	*name;
	uint32_t	rgb;
} css_color_name_t;

static const css_color_name_t css_colors[] = {
	{ "black",	0x000000 },
	{ "white",	0xffffff },
	{ "red",	0xff0000 },
	{ "green",	0x008000 },
	{ "lime",	0x00ff00 },
	{ "blue",	0x0000ff },
	{ "yellow",	0xffff00 },
	{ "magenta",	0xff00ff },
	{ "fuchsia",	0xff00ff },
	{ "cyan",	0x00ffff },
	{ "aqua",	0x00ffff },
	{ "silver",	0xc0c0c0 },
	{ "gray",	0x808080 },
	{ "grey",	0x808080 },
	{ "maroon",	0x800000 },
	{ "olive",	0x808000 },
	{ "purple",	0x800080 },
	{ "teal",	0x008080 },
	{ "navy",	0x000080 },
	{ "orange",	0xffa500 },
	{ "pink",	0xffc0cb },
	{ "brown",	0xa52a2a },
	{ NULL,		0 }
};

static const char *
css_ci_str(const char *hay, const char *needle)
{
	size_t	nl = strlen(needle);

	for (; *hay != '\0'; hay++) {
		if (strncasecmp(hay, needle, nl) == 0) {
			return (hay);
		}
	}
	return (NULL);
}

int
css_color_parse(const char *str, uint32_t *out_rgba)
{
	const char	*p;
	int		i, v, n;
	uint32_t	wide, comp[3];

	p = str;
	while (*p == ' ' || *p == '\t') {
		p++;
	}
	if (strncasecmp(p, "none", 4) == 0 || *p == '\0') {
		return (-1);
	}

	/*
	 * Transparent is a real value, not a parse failure: "background:
	 * transparent" on a rule that beats an earlier "background: #ddd" has
	 * to clear it.  Alpha 0 is how that travels; every painter here treats
	 * alpha 0 as "do not fill".
	 */
	if (strcasecmp(p, "transparent") == 0) {
		*out_rgba = 0;
		return (0);
	}

	if (*p == '#') {
		p++;
		n = 0;
		while (isxdigit((unsigned char)p[n]) && n < 6) {
			n++;
		}
		if (n != 6 && n != 3) {
			return (-1);
		}
		wide = 0;
		for (i = 0; i < n; i++) {
			v = p[i];
			if (v >= '0' && v <= '9') {
				v -= '0';
			} else if (v >= 'a' && v <= 'f') {
				v -= 'a' - 10;
			} else {
				v -= 'A' - 10;
			}
			wide = (wide << 4) | (uint32_t)(unsigned)v;
		}
		if (n == 3) {
			uint32_t	r = (wide >> 8) & 0xf;
			uint32_t	g = (wide >> 4) & 0xf;
			uint32_t	b = wide & 0xf;

			wide = ((r * 0x11) << 16) | ((g * 0x11) << 8) |
			    (b * 0x11);
		}
		*out_rgba = 0xff000000u | wide;
		return (0);
	}

	if (strncasecmp(p, "rgb(", 4) == 0 || strncasecmp(p, "rgba(", 5) == 0) {
		const char	*q;
		uint32_t	alpha;

		q = strchr(p, '(');
		q++;
		for (i = 0; i < 3; i++) {
			double	val;

			val = css_num(&q);
			while (*q == ' ') {
				q++;
			}
			if (*q == '%') {
				val *= 2.55;
				q++;
			}
			if (val < 0.0) {
				val = 0.0;
			}
			if (val > 255.0) {
				val = 255.0;
			}
			comp[i] = (uint32_t)val;
			while (*q == ' ') {
				q++;
			}
			if (*q == ',' || *q == '/') {
				q++;
			}
		}

		/*
		 * Alpha is read but not blended: there is no compositing here,
		 * so it collapses to draw/do-not-draw.  Half is the threshold
		 * because rgba(0,0,0,.87) is body text and rgba(0,0,0,.04) is a
		 * hairline nobody misses.
		 */
		alpha = 0xff000000u;
		while (*q == ' ') {
			q++;
		}
		if (isdigit((unsigned char)*q) != 0 || *q == '.') {
			if (css_num(&q) < 0.5) {
				alpha = 0;
			}
		}
		*out_rgba = alpha | (comp[0] << 16) | (comp[1] << 8) | comp[2];
		return (0);
	}

	for (i = 0; css_colors[i].name != NULL; i++) {
		if (strcasecmp(p, css_colors[i].name) == 0) {
			*out_rgba = 0xff000000u | css_colors[i].rgb;
			return (0);
		}
	}
	return (-1);
}

static int
css_font_keyword(const char *str, int32_t *out)
{
	static const struct { const char *name; int32_t px; } kw[] = {
		{ "xx-small",	9 }, { "x-small", 10 }, { "small", 13 },
		{ "medium",	CSS_BASE_EM_PX }, { "large", 18 },
		{ "x-large",	24 }, { "xx-large", 32 },
	};
	int	i;

	for (i = 0; i < 7; i++) {
		if (strcasecmp(str, kw[i].name) == 0) {
			*out = kw[i].px;
			return (0);
		}
	}
	return (-1);
}


static int
css_value_font_px(const char *str, int32_t base_px, int32_t root_px,
    int32_t *out)
{
	const char	*p = str;
	double		px;

	if (css_font_keyword(str, out) == 0) {
		return (0);
	}
	if (strcasecmp(p, "larger") == 0) {
		*out = base_px + base_px / 5;
		goto clamp;
	}
	if (strcasecmp(p, "smaller") == 0) {
		*out = base_px - base_px / 5;
		goto clamp;
	}

	px = css_num(&p);
	if (px <= 0.0) {
		return (-1);
	}
	while (*p == ' ') {
		p++;
	}
	if (strcasecmp(p, "pt") == 0) {
		px = px * 96.0 / 72.0;
	} else if (strcasecmp(p, "pc") == 0) {
		px = px * 16.0;
	} else if (strcasecmp(p, "in") == 0) {
		px = px * 96.0;
	} else if (strcasecmp(p, "cm") == 0) {
		px = px * 96.0 / 2.54;
	} else if (strcasecmp(p, "mm") == 0) {
		px = px * 96.0 / 25.4;
	} else if (strcmp(p, "%") == 0) {
		px = (double)base_px * px / 100.0;
	} else if (strcasecmp(p, "em") == 0) {
		px = px * (double)base_px;
	} else if (strcasecmp(p, "rem") == 0) {
		px = px * (double)root_px;
	} else if (strcasecmp(p, "px") != 0) {
		return (-1);
	}
	*out = px > CSS_FONT_MAX_PX ? CSS_FONT_MAX_PX : (int32_t)(px + 0.5);
clamp:
	if (*out < CSS_FONT_MIN_PX) {
		*out = CSS_FONT_MIN_PX;
	}
	if (*out > CSS_FONT_MAX_PX) {
		*out = CSS_FONT_MAX_PX;
	}
	return (0);
}

/*
 * Absolute length in device pixels, clamped to `cap`.
 *
 * The cap is per-property, not global: a margin over a few hundred pixels is
 * almost certainly a unit this parser misread, while a width of 1200px on a
 * wide window is ordinary.  Sharing one cap made every box the same width.
 *
 * Percentages and viewport units are rejected here; css_value_len() resolves
 * them because it knows the containing width.
 */
static int
css_value_px_cap(const char *str, int32_t cap, int32_t *out,
		 const css_computed_t *cc)
{
	const char	*p = str;
	double		px;

	px = css_num(&p);
	/*
	 * css_num() leaves p where it found it when there are no digits, and
	 * that is the only way to tell "0px" from a keyword.  Without this test
	 * every non-numeric token parsed as a valid zero, so in
	 * "border: 2px solid #ccc" both "solid" and "#ccc" came back as 0px and
	 * overwrote the width - the border vanished and the colour was never
	 * even offered to the colour parser.
	 */
	if (p == str) {
		return (-1);
	}
	while (*p == ' ') {
		p++;
	}
	if (strcasecmp(p, "pt") == 0) {
		px = px * 96.0 / 72.0;
	} else if (strcasecmp(p, "em") == 0) {
		px *= (cc->set & CSS_PROP_FONT_SIZE) ? cc->font_px
						     : CSS_BASE_EM_PX;
	} else if (strcasecmp(p, "rem") == 0) {
		px *= cc->root_font_px > 0 ? cc->root_font_px : CSS_BASE_EM_PX;
	} else if (strcasecmp(p, "vw") == 0) {
		px *= cc->viewport_w / 100.0;
	} else if (strcasecmp(p, "vh") == 0) {
		px *= cc->viewport_h / 100.0;
	} else if (strcasecmp(p, "vmin") == 0) {
		px *= (cc->viewport_w < cc->viewport_h ? cc->viewport_w
						       : cc->viewport_h) /
		      100.0;
	} else if (strcasecmp(p, "vmax") == 0) {
		px *= (cc->viewport_w > cc->viewport_h ? cc->viewport_w
						       : cc->viewport_h) /
		      100.0;
	} else if (*p == '%' || (*p != '\0' && strcasecmp(p, "px") != 0)) {
		return (-1);
	}
	/* No property routed here accepts a negative length. */
	if (px < 0.0) {
		px = 0.0;
	}
	if (px > (double)cap) {
		px = (double)cap;
	}
	*out = (int32_t)(px + 0.5);
	return (0);
}

static int
css_value_px(const char *str, int32_t *out, const css_computed_t *cc)
{
	return (css_value_px_cap(str, CSS_MARGIN_MAX_PX, out, cc));
}

/*
 * Length that may be a percentage.  On success *out holds pixels and *pct is
 * 0, or *out holds the percentage and *pct is 1 - the caller resolves it
 * against whatever box it is actually placing.
 */
static int
css_value_len(const char *str, int32_t cap, int32_t *out, int *pct,
	      const css_computed_t *cc)
{
	const char	*p = str;
	double		v;

	*pct = 0;
	while (*p == ' ' || *p == '\t') {
		p++;
	}
	if (strcasecmp(p, "auto") == 0 || strcasecmp(p, "inherit") == 0 ||
	    strcasecmp(p, "initial") == 0) {
		return (-1);	/* leave the property unset, use the default */
	}

	{
		const char	*num = p;

		v = css_num(&p);
		if (p == num) {
			return (-1);	/* no digits: not a length at all */
		}
	}
	while (*p == ' ') {
		p++;
	}
	if (strcmp(p, "%") == 0) {
		if (v < 0.0 || v > 100.0) {
			return (-1);
		}
		*out = (int32_t)(v + 0.5);
		*pct = 1;
		return (0);
	}
	return (css_value_px_cap(str, cap, out, cc));
}

/*
 * Splits one space-separated run into at most `max` length tokens.  Shared by
 * the margin/padding 1-4 value shorthands, which differ only in where the
 * results land.  Returns how many parsed.
 */
static int
css_box_values(const char *value, int32_t cap, int32_t *vals, int max,
	       const css_computed_t *cc, int allow_auto)
{
	char		tok[40];
	const char	*t = value;
	int		n = 0;

	while (n < max && *t != '\0') {
		const char	*e = t;
		size_t		len;

		while (*e != '\0' && *e != ' ' && *e != '\t') {
			e++;
		}
		len = (size_t)(e - t);
		if (len >= sizeof(tok))
			return (0);
		if (len != 0 && len < sizeof(tok)) {
			memcpy(tok, t, len);
			tok[len] = '\0';
			if (allow_auto && strcasecmp(tok, "auto") == 0)
				vals[n++] = -1;
			else if (css_value_px_cap(tok, cap, &vals[n], cc) == 0)
				n++;
			else
				return (0);
		}
		while (*e == ' ' || *e == '\t') {
			e++;
		}
		t = e;
	}
	return (*t == '\0' ? n : 0);
}

/* CSS 1-4 value expansion: all / vert horz / top horz bottom / t r b l. */
static void
css_box_expand(const int32_t *v, int n, int32_t *top, int32_t *right,
    int32_t *bottom, int32_t *left)
{
	*top = v[0];
	*right = v[0];
	*bottom = v[0];
	*left = v[0];
	if (n >= 2) {
		*right = v[1];
		*left = v[1];
	}
	if (n >= 3) {
		*bottom = v[2];
	}
	if (n >= 4) {
		*left = v[3];
	}
}

/*
 * Pulls a colour out of a functional value, e.g. the first stop of
 * linear-gradient(to bottom, #f8f8f8, #e0e0e0).
 *
 * A gradient cannot be drawn here, but its first stop is a far better button
 * face than falling back to the page background, which is what ignoring the
 * whole declaration produces.
 */
static int
css_func_color(const char *value, uint32_t *out)
{
	char		tok[64];
	const char	*p, *t;
	int		depth;

	p = strchr(value, '(');
	if (p == NULL) {
		return (-1);
	}
	p++;
	depth = 1;

	while (*p != '\0' && depth > 0) {
		while (*p == ' ' || *p == '\t' || *p == ',') {
			p++;
		}
		t = p;
		while (*p != '\0' && *p != ',' && *p != ' ' && *p != '\t') {
			if (*p == '(') {
				depth++;
			} else if (*p == ')') {
				depth--;
				if (depth == 0) {
					break;
				}
			}
			p++;
		}
		if ((size_t)(p - t) != 0 && (size_t)(p - t) < sizeof(tok)) {
			memcpy(tok, t, (size_t)(p - t));
			tok[p - t] = '\0';
			if (css_color_parse(tok, out) == 0) {
				return (0);
			}
		}
		if (*p == ')') {
			break;
		}
	}
	return (-1);
}

/*
 * The "background" shorthand.  Only the colour component is extracted; images,
 * positions and repeat modes have no representation downstream.
 *
 * The colour is looked for token by token rather than by handing the whole
 * value to css_color_parse, because "url(x.png) no-repeat #fff" has the colour
 * last and "#fff url(x.png)" has it first.
 */
static int
css_background_color(const char *value, uint32_t *out)
{
	char		tok[80];
	const char	*p = value;

	if (css_color_parse(value, out) == 0) {
		return (0);
	}

	while (*p != '\0') {
		const char	*t;
		int		depth = 0;
		size_t		len;

		while (*p == ' ' || *p == '\t' || *p == ',') {
			p++;
		}
		t = p;
		/* A function is one token: rgb(1, 2, 3) must not split. */
		while (*p != '\0' && (depth > 0 || (*p != ' ' && *p != '\t'))) {
			if (*p == '(') {
				depth++;
			} else if (*p == ')') {
				depth--;
			}
			p++;
		}
		len = (size_t)(p - t);
		if (len == 0) {
			continue;
		}
		if (len < sizeof(tok)) {
			memcpy(tok, t, len);
			tok[len] = '\0';
			if (strncasecmp(tok, "url(", 4) == 0) {
				continue;
			}
			if (css_color_parse(tok, out) == 0) {
				return (0);
			}
			if (css_func_color(tok, out) == 0) {
				return (0);
			}
		}
	}
	return (-1);
}

/* "1px solid #ccc" in any order; each component is optional. */
static void
css_apply_border(css_computed_t *out, const char *value)
{
	char		tok[64];
	const char	*p = value;
	uint32_t	color;
	int32_t		px;
	int		got_width, none;

	got_width = 0;
	none = 0;

	while (*p != '\0') {
		const char	*t;
		int		depth = 0;
		size_t		len;

		while (*p == ' ' || *p == '\t') {
			p++;
		}
		t = p;
		while (*p != '\0' && (depth > 0 || (*p != ' ' && *p != '\t'))) {
			if (*p == '(') {
				depth++;
			} else if (*p == ')') {
				depth--;
			}
			p++;
		}
		len = (size_t)(p - t);
		if (len == 0 || len >= sizeof(tok)) {
			continue;
		}
		memcpy(tok, t, len);
		tok[len] = '\0';

		if (strcasecmp(tok, "none") == 0 ||
		    strcasecmp(tok, "hidden") == 0) {
			none = 1;
			continue;
		}
		if (strcasecmp(tok, "solid") == 0 ||
		    strcasecmp(tok, "dotted") == 0 ||
		    strcasecmp(tok, "dashed") == 0 ||
		    strcasecmp(tok, "double") == 0 ||
		    strcasecmp(tok, "groove") == 0 ||
		    strcasecmp(tok, "ridge") == 0 ||
		    strcasecmp(tok, "inset") == 0 ||
		    strcasecmp(tok, "outset") == 0) {
			/*
			 * Style is recognised but discarded: every border is
			 * painted solid.  Recognising it matters anyway, or
			 * "solid" would fall through to the colour parser.
			 */
			if (got_width == 0) {
				out->set |= CSS_PROP_BORDER;
				out->border_width = 1;
				got_width = 1;
			}
			continue;
		}
		if (strcasecmp(tok, "thin") == 0) {
			px = 1;
		} else if (strcasecmp(tok, "medium") == 0) {
			px = 2;
		} else if (strcasecmp(tok, "thick") == 0) {
			px = 3;
		} else if (css_value_px_cap(tok, CSS_BORDER_MAX_PX, &px, out) !=
			   0) {
			if (css_color_parse(tok, &color) == 0) {
				out->set |= CSS_PROP_BORDER_COLOR;
				out->border_color = color;
			}
			continue;
		}
		out->set |= CSS_PROP_BORDER;
		out->border_width = px;
		got_width = 1;
	}

	if (none != 0) {
		out->set |= CSS_PROP_BORDER;
		out->border_width = 0;
	}
}

/*
 * Applies one property.  Split out of the declaration loop so css_apply_rule()
 * can feed pre-split pairs straight in; concatenating them back into one string
 * meant a rule with many declarations lost its tail to the buffer size.
 */
static int
css_line_height(css_computed_t *out, const char *value)
{
	const char *end;
	double scale;
	int32_t px;

	if (strcasecmp(value, "normal") == 0) {
		out->line_px = out->line_scale = 0;
	} else {
		end = value;
		scale = css_num(&end);
		if (end == value || scale < 0)
			return (-1);
		if (*end == '\0') {
			if (scale > 100)
				return (-1);
			out->line_scale = (int32_t)(scale * 1000 + 0.5);
			out->line_px = 0;
		} else if (strcmp(end, "%") == 0) {
			if (scale > 10000)
				return (-1);
			out->line_px =
			    (int32_t)(scale *
					  ((out->set & CSS_PROP_FONT_SIZE)
					       ? out->font_px
					       : CSS_BASE_EM_PX) /
					  100 +
				      0.5);
			out->line_scale = 0;
		} else {
			if (css_value_px_cap(value, CSS_SIZE_MAX_PX, &px,
					     out) != 0) {
				return (-1);
			}
			out->line_px = px;
			out->line_scale = 0;
		}
	}
	out->set |= CSS_PROP_LINE_HEIGHT;
	return (0);
}

/* Resolve the supported font components; the renderer owns font families. */
static void
css_font_shorthand(css_computed_t *out, const char *value, int32_t base_px,
		   int32_t root_px)
{
	css_computed_t font;
	const char *p, *start;
	char token[64];
	size_t length;
	int32_t px;
	int found;

	font = *out;
	font.bold = 0;
	font.set |= CSS_PROP_BOLD;
	font.line_px = font.line_scale = 0;
	font.set |= CSS_PROP_LINE_HEIGHT;
	p = value;
	found = 0;
	while (*p != '\0') {
		while (isspace((unsigned char)*p))
			p++;
		start = p;
		while (*p && !isspace((unsigned char)*p) && *p != '/')
			p++;
		length = (size_t)(p - start);
		if (!length || length >= sizeof(token))
			return;
		memcpy(token, start, length);
		token[length] = '\0';
		if (css_value_font_px(token, base_px, root_px, &px) == 0) {
			font.font_px = px;
			font.set |= CSS_PROP_FONT_SIZE;
			found = 1;
			break;
		}
		if (strcasecmp(token, "bold") == 0 ||
		    (strlen(token) == 3 && token[0] >= '6' && token[0] <= '9' &&
		     token[1] == '0' && token[2] == '0'))
			font.bold = 1;
		else if (strcasecmp(token, "normal") != 0 &&
			 strcasecmp(token, "italic") != 0 &&
			 strcasecmp(token, "oblique") != 0 &&
			 strcasecmp(token, "small-caps") != 0 &&
			 !(strlen(token) == 3 && token[0] >= '1' &&
			   token[0] <= '5' && token[1] == '0' &&
			   token[2] == '0'))
			return;
	}
	if (!found)
		return;
	while (isspace((unsigned char)*p))
		p++;
	if (*p == '/') {
		p++;
		while (isspace((unsigned char)*p))
			p++;
		start = p;
		while (*p && !isspace((unsigned char)*p))
			p++;
		length = (size_t)(p - start);
		if (!length || length >= sizeof(token))
			return;
		memcpy(token, start, length);
		token[length] = '\0';
		if (css_line_height(&font, token) != 0)
			return;
		while (isspace((unsigned char)*p))
			p++;
	}
	if (*p != '\0')
		*out = font;
}

static void
css_apply_prop(css_computed_t *out, const char *prop, const char *value,
    int32_t base_px, int32_t root_px)
{
	uint32_t	color;
	int32_t		v[4], px;
	int		n, pct;

	if (strcasecmp(prop, "font") == 0) {
		css_font_shorthand(out, value, base_px, root_px);
		return;
	}
	if (strcasecmp(prop, "line-height") == 0) {
		(void)css_line_height(out, value);
		return;
	}
	if (strcasecmp(prop, "color") == 0) {
		if (css_color_parse(value, &color) == 0) {
			out->set |= CSS_PROP_COLOR;
			out->color = color;
		}
		return;
	}
	if (strcasecmp(prop, "background-color") == 0 ||
	    strcasecmp(prop, "background") == 0) {
		if (css_background_color(value, &color) == 0) {
			out->set |= CSS_PROP_BGCOLOR;
			out->bgcolor = color;
		} else if (strcasecmp(value, "none") == 0) {
			out->set |= CSS_PROP_BGCOLOR;
			out->bgcolor = 0;
		}
		return;
	}
	if (strcasecmp(prop, "text-align") == 0) {
		if (strcasecmp(value, "center") == 0)
			out->text_align = CSS_ALIGN_CENTER;
		else if (strcasecmp(value, "right") == 0 ||
		    strcasecmp(value, "end") == 0)
			out->text_align = CSS_ALIGN_RIGHT;
		else if (strcasecmp(value, "left") == 0 ||
		    strcasecmp(value, "start") == 0)
			out->text_align = CSS_ALIGN_LEFT;
		else
			return;
		out->set |= CSS_PROP_TEXT_ALIGN;
		return;
	}
	if (strcasecmp(prop, "white-space") == 0) {
		if (strcasecmp(value, "normal") != 0 &&
		    strcasecmp(value, "nowrap") != 0)
			return;
		out->nowrap = strcasecmp(value, "nowrap") == 0;
		out->set |= CSS_PROP_WHITE_SPACE;
		return;
	}
	if (strcasecmp(prop, "vertical-align") == 0) {
		if (strcasecmp(value, "top") == 0)
			out->vertical_align = CSS_VALIGN_TOP;
		else if (strcasecmp(value, "bottom") == 0)
			out->vertical_align = CSS_VALIGN_BOTTOM;
		else if (strcasecmp(value, "middle") == 0 ||
		    strcasecmp(value, "baseline") == 0)
			out->vertical_align = CSS_VALIGN_MIDDLE;
		else
			return;
		out->set |= CSS_PROP_VERTICAL_ALIGN;
		return;
	}
	if (strcasecmp(prop, "min-width") == 0) {
		if (css_value_len(value, CSS_SIZE_MAX_PX, &px, &pct,
		    out) == 0 && px >= 0) {
			out->min_width = px;
			out->min_width_pct = pct;
			out->set |= CSS_PROP_MIN_WIDTH;
		}
		return;
	}
	if (strcasecmp(prop, "border-collapse") == 0) {
		if (strcasecmp(value, "collapse") != 0 &&
		    strcasecmp(value, "separate") != 0)
			return;
		out->border_collapse = strcasecmp(value, "collapse") == 0;
		out->set |= CSS_PROP_BORDER_COLLAPSE;
		return;
	}
	if (strcasecmp(prop, "border-spacing") == 0) {
		n = css_box_values(value, CSS_MARGIN_MAX_PX, v, 2, out, 0);
		if (n < 1 || v[0] < 0 || (n == 2 && v[1] < 0))
			return;
		out->border_spacing_x = v[0];
		out->border_spacing_y = n == 1 ? v[0] : v[1];
		out->set |= CSS_PROP_BORDER_SPACING;
		return;
	}
	if (strcasecmp(prop, "margin-top") == 0) {
		if (css_value_px(value, &px, out) == 0) {
			out->set |= CSS_PROP_MARGIN_TOP;
			out->margin_top = px;
		}
		return;
	}
	if (strcasecmp(prop, "margin-bottom") == 0) {
		if (css_value_px(value, &px, out) == 0) {
			out->set |= CSS_PROP_MARGIN_BOTTOM;
			out->margin_bottom = px;
		}
		return;
	}
	if (strcasecmp(prop, "margin-left") == 0 ||
	    strcasecmp(prop, "margin-right") == 0) {
		if (strcasecmp(value, "auto") == 0)
			px = -1;
		else if (css_value_px(value, &px, out) != 0)
			return;
		if (strcasecmp(prop, "margin-left") == 0) {
			out->set |= CSS_PROP_MARGIN_LEFT;
			out->margin_left = px;
		} else {
			out->set |= CSS_PROP_MARGIN_RIGHT;
			out->margin_right = px;
		}
		return;
	}
	if (strcasecmp(prop, "margin") == 0) {
		n = css_box_values(value, CSS_MARGIN_MAX_PX, v, 4, out, 1);
		if (n >= 1) {
			int32_t	t, r, b, l;

			css_box_expand(v, n, &t, &r, &b, &l);
			out->set |=
			    CSS_PROP_MARGIN_TOP | CSS_PROP_MARGIN_BOTTOM |
			    CSS_PROP_MARGIN_LEFT | CSS_PROP_MARGIN_RIGHT;
			out->margin_top = t < 0 ? 0 : t;
			out->margin_bottom = b < 0 ? 0 : b;
			out->margin_left = l;
			out->margin_right = r;
		}
		return;
	}
	if (strcasecmp(prop, "padding") == 0) {
		n = css_box_values(value, CSS_PAD_MAX_PX, v, 4, out, 0);
		if (n >= 1) {
			out->set |= CSS_PROP_PADDING;
			css_box_expand(v, n, &out->pad_top, &out->pad_right,
			    &out->pad_bottom, &out->pad_left);
		}
		return;
	}
	if (strncasecmp(prop, "padding-", 8) == 0) {
		if (css_value_px_cap(value, CSS_PAD_MAX_PX, &px, out) != 0) {
			return;
		}
		out->set |= CSS_PROP_PADDING;
		if (strcasecmp(prop + 8, "top") == 0) {
			out->pad_top = px;
		} else if (strcasecmp(prop + 8, "right") == 0) {
			out->pad_right = px;
		} else if (strcasecmp(prop + 8, "bottom") == 0) {
			out->pad_bottom = px;
		} else if (strcasecmp(prop + 8, "left") == 0) {
			out->pad_left = px;
		}
		return;
	}
	if (strcasecmp(prop, "width") == 0) {
		if (css_value_len(value, CSS_SIZE_MAX_PX, &px, &pct, out) ==
		    0) {
			out->set |= CSS_PROP_WIDTH;
			out->width = px;
			out->width_pct = pct;
		}
		return;
	}
	if (strcasecmp(prop, "max-width") == 0) {
		if (css_value_len(value, CSS_SIZE_MAX_PX, &px, &pct, out) ==
		    0) {
			out->set |= CSS_PROP_MAX_WIDTH;
			out->max_width = px;
			out->max_width_pct = pct;
		}
		return;
	}
	if (strcasecmp(prop, "box-sizing") == 0) {
		out->set |= CSS_PROP_BOX_SIZING;
		out->border_box = strcasecmp(value, "border-box") == 0;
		return;
	}
	if (strcasecmp(prop, "height") == 0) {
		if (css_value_len(value, CSS_SIZE_MAX_PX, &px, &pct, out) ==
		    0) {
			out->set |= CSS_PROP_HEIGHT;
			out->height = px;
			out->height_pct = pct;
		}
		return;
	}
	if (strcasecmp(prop, "border") == 0) {
		css_apply_border(out, value);
		return;
	}
	if (strcasecmp(prop, "border-width") == 0) {
		n = css_box_values(value, CSS_BORDER_MAX_PX, v, 4, out, 0);
		if (n >= 1) {
			out->set |= CSS_PROP_BORDER;
			out->border_width = v[0];
		}
		return;
	}
	if (strcasecmp(prop, "border-color") == 0) {
		if (css_color_parse(value, &color) == 0) {
			out->set |= CSS_PROP_BORDER_COLOR;
			out->border_color = color;
		}
		return;
	}
	if (strcasecmp(prop, "border-style") == 0) {
		/*
		 * Only the disappearing case is honoured.  A border already
		 * declared with a width stays; "border-style: none" removes it,
		 * which is how reset sheets strip the default control frame.
		 */
		if (strcasecmp(value, "none") == 0 ||
		    strcasecmp(value, "hidden") == 0) {
			out->set |= CSS_PROP_BORDER;
			out->border_width = 0;
		} else if ((out->set & CSS_PROP_BORDER) == 0) {
			out->set |= CSS_PROP_BORDER;
			out->border_width = 1;
		}
		return;
	}
	if (strncasecmp(prop, "border-", 7) == 0) {
		const char	*sub = prop + 7;

		/*
		 * Per-side borders collapse onto the one width this engine
		 * keeps.  Wrong for a table cell with only a bottom rule, but
		 * closer than dropping the declaration: the common author
		 * intent is a visible frame.
		 */
		if (strncasecmp(sub, "top", 3) == 0 ||
		    strncasecmp(sub, "right", 5) == 0 ||
		    strncasecmp(sub, "bottom", 6) == 0 ||
		    strncasecmp(sub, "left", 4) == 0) {
			const char	*dash = strchr(sub, '-');

			if (dash == NULL) {
				css_apply_border(out, value);
			} else if (strcasecmp(dash + 1, "color") == 0) {
				if (css_color_parse(value, &color) == 0) {
					out->set |= CSS_PROP_BORDER_COLOR;
					out->border_color = color;
				}
			} else if (strcasecmp(dash + 1, "width") == 0) {
				if (css_value_px_cap(value, CSS_BORDER_MAX_PX,
						     &px, out) == 0) {
					out->set |= CSS_PROP_BORDER;
					out->border_width = px;
				}
			}
		}
		return;
	}
	if (strcasecmp(prop, "font-size") == 0) {
		if (css_value_font_px(value, base_px, root_px,
		    &out->font_px) == 0) {
			out->set |= CSS_PROP_FONT_SIZE;
		}
		return;
	}
	if (strcasecmp(prop, "font-weight") == 0) {
		if (strcasecmp(value, "bold") == 0 ||
		    strcasecmp(value, "bolder") == 0 ||
		    (value[0] >= '6' && isdigit((unsigned char)value[0]))) {
			out->set |= CSS_PROP_BOLD;
			out->bold = 1;
		} else if (strcasecmp(value, "normal") == 0 ||
		    strcasecmp(value, "lighter") == 0) {
			out->set |= CSS_PROP_BOLD;
			out->bold = 0;
		}
		return;
	}
	if (strcasecmp(prop, "text-decoration") == 0 ||
	    strcasecmp(prop, "text-decoration-line") == 0) {
		if (css_ci_str(value, "underline") != NULL) {
			out->set |= CSS_PROP_UNDERLINE;
			out->underline = 1;
		}
		if (css_ci_str(value, "line-through") != NULL) {
			out->set |= CSS_PROP_STRIKE;
			out->strike = 1;
		}
		if (css_ci_str(value, "none") != NULL) {
			out->set |= CSS_PROP_UNDERLINE | CSS_PROP_STRIKE;
			out->underline = 0;
			out->strike = 0;
		}
		return;
	}
	if (strcasecmp(prop, "display") == 0) {
		out->set |= CSS_PROP_DISPLAY_NONE | CSS_PROP_DISPLAY;
		out->display_none = (strcasecmp(value, "none") == 0);
		out->display = strcasecmp(value, "inline") == 0		? 2
			       : strcasecmp(value, "inline-block") == 0 ? 3
									: 1;
		return;
	}
	if (strcasecmp(prop, "visibility") == 0) {
		/*
		 * visibility:hidden keeps the box in flow, which this layout
		 * cannot express, so it is folded onto display:none.  The
		 * difference is whitespace; the alternative is drawing menus
		 * that are meant to be invisible.
		 */
		out->set |= CSS_PROP_DISPLAY_NONE;
		out->display_none = (strcasecmp(value, "hidden") == 0);
		return;
	}
}

/*
 * Trims and strips a value in place, then applies it.
 *
 * !important is removed rather than honoured: this cascade has no importance
 * tier.  Leaving it attached made "1px solid red !important" fail colour
 * parsing and drop the whole border.
 *
 * Both ends are trimmed.  A rule's value keeps the space after its colon, so
 * every strcasecmp() against a keyword in this file used to fail for values
 * that came from a stylesheet while succeeding for the same text in a style=
 * attribute: "font-size: small" and "font-size: larger" were dropped without
 * a word, and "font-size: 14px" worked because the number parser skips space
 * of its own accord.
 */
static void
css_apply_prop_text(css_computed_t *out, const char *prop, char *value,
		    int32_t base_px, int32_t root_px, int font_only)
{
	css_computed_t font;
	char	*bang;
	size_t	n;

	if (strcasecmp(prop, "font") != 0 &&
	    (strcasecmp(prop, "font-size") == 0) != font_only)
		return;
	bang = strchr(value, '!');
	if (bang != NULL) {
		*bang = '\0';
	}
	while (*value == ' ' || *value == '\t' || *value == '\r' ||
	    *value == '\n') {
		value++;
	}
	n = strlen(value);
	while (n > 0 && (value[n - 1] == ' ' || value[n - 1] == '\t' ||
	    value[n - 1] == '\r' || value[n - 1] == '\n')) {
		n--;
	}
	value[n] = '\0';
	if (n == 0) {
		return;
	}
	if (strcasecmp(prop, "font") == 0) {
		font = *out;
		css_font_shorthand(&font, value, base_px, root_px);
		if (font_only) {
			out->font_px = font.font_px;
			out->set |= font.set & CSS_PROP_FONT_SIZE;
		} else {
			out->bold = font.bold;
			out->line_px = font.line_px;
			out->line_scale = font.line_scale;
			out->set |=
			    font.set & (CSS_PROP_BOLD | CSS_PROP_LINE_HEIGHT);
		}
	} else
		css_apply_prop(out, prop, value, base_px, root_px);
}

static int
css_value_important(const char *value)
{
	const char *bang;

	bang = strrchr(value, '!');
	if (bang == NULL)
		return (0);
	bang++;
	while (isspace((unsigned char)*bang))
		bang++;
	if (strncasecmp(bang, "important", 9) != 0)
		return (0);
	bang += 9;
	while (isspace((unsigned char)*bang))
		bang++;
	return (*bang == '\0');
}

static int
css_declarations_tier(css_computed_t *out, const char *text, int32_t base_px,
		      int32_t root_px, int important, int font_only)
{
	const char *p, *end, *colon, *q;
	char prop[64], value[192];
	size_t plen, vlen;
	int quote, parens;

	if (out == NULL || text == NULL)
		return (-1);
	p = text;
	while (*p != '\0') {
		while (isspace((unsigned char)*p) || *p == ';')
			p++;
		if (*p == '\0')
			break;
		quote = 0;
		parens = 0;
		end = p;
		while (*end != '\0') {
			if (quote != 0) {
				if (*end == '\\' && end[1] != '\0')
					end++;
				else if (*end == quote)
					quote = 0;
			} else if (*end == '\'' || *end == '"')
				quote = *end;
			else if (*end == '(')
				parens++;
			else if (*end == ')' && parens > 0)
				parens--;
			else if (*end == ';' && parens == 0)
				break;
			end++;
		}
		colon = memchr(p, ':', (size_t)(end - p));
		if (colon != NULL) {
			plen = (size_t)(colon - p);
			while (plen && isspace((unsigned char)p[plen - 1]))
				plen--;
			q = colon + 1;
			while (q < end && isspace((unsigned char)*q))
				q++;
			vlen = (size_t)(end - q);
			if (plen && plen < sizeof(prop) && vlen &&
			    vlen < sizeof(value)) {
				memcpy(prop, p, plen);
				prop[plen] = '\0';
				memcpy(value, q, vlen);
				value[vlen] = '\0';
				if (css_value_important(value) == important) {
					css_apply_prop_text(out, prop, value,
							    base_px, root_px,
							    font_only);
				}
			}
		}
		p = *end ? end + 1 : end;
	}
	return (0);
}

int
css_apply_declarations(css_computed_t *out, const char *text, int32_t base_px,
		       int32_t root_px)
{
	int phase, tier;

	if (out == NULL)
		return (-1);
	if (out->viewport_w <= 0)
		out->viewport_w = CSS_DEFAULT_VIEWPORT_W;
	if (out->viewport_h <= 0)
		out->viewport_h = CSS_DEFAULT_VIEWPORT_H;
	out->root_font_px = root_px;
	for (phase = 1; phase >= 0; phase--) {
		for (tier = 0; tier < 2; tier++) {
			if (css_declarations_tier(out, text, base_px, root_px,
						  tier, phase) != 0)
				return (-1);
		}
	}
	return (0);
}

static int
css_class_tokens_match(const css_compound_t *cp, const char *elem_classes)
{
	int	k;
	const char	*c;

	for (k = 0; k < cp->ncls; k++) {
		const char	*e = elem_classes;
		size_t		nl = strlen(cp->cls[k]);
		int	found = 0;

		while (*e != '\0') {
			while (*e == ' ' || *e == '\t' || *e == '\n' ||
			    *e == '\r') {
				e++;
			}
			c = e;
			while (*e != '\0' && *e != ' ' && *e != '\t' &&
			    *e != '\n' && *e != '\r') {
				e++;
			}
			if ((size_t)(e - c) == nl &&
			    strncmp(c, cp->cls[k], nl) == 0) {
				found = 1;
				break;
			}
		}
		if (found == 0) {
			return (0);
		}
	}
	return (1);
}

/* One [attr op value] test against the node's actual attribute value. */
static int
css_attr_match(const css_attr_sel_t *as, const char *have)
{
	size_t	hl, vl;

	if (have == NULL) {
		return (0);
	}
	if (as->op == CSS_ATTR_PRESENT) {
		return (1);
	}
	if (as->value == NULL) {
		return (0);
	}

	hl = strlen(have);
	vl = strlen(as->value);
	/*
	 * An empty operand matches nothing for the substring operators.  CSS
	 * says so explicitly, and without the guard [class*=""] would match
	 * every element on the page.
	 */
	if (vl == 0) {
		return (as->op == CSS_ATTR_EQ && hl == 0);
	}

	switch (as->op) {
	case CSS_ATTR_EQ:
		return (strcmp(have, as->value) == 0);
	case CSS_ATTR_INCLUDES: {
		const char	*e = have;

		while (*e != '\0') {
			const char	*t;

			while (*e == ' ' || *e == '\t' || *e == '\n' ||
			    *e == '\r' || *e == '\f') {
				e++;
			}
			t = e;
			while (*e != '\0' && *e != ' ' && *e != '\t' &&
			    *e != '\n' && *e != '\r' && *e != '\f') {
				e++;
			}
			if ((size_t)(e - t) == vl &&
			    strncmp(t, as->value, vl) == 0) {
				return (1);
			}
		}
		return (0);
	}
	case CSS_ATTR_DASH:
		if (strncmp(have, as->value, vl) != 0) {
			return (0);
		}
		return (have[vl] == '\0' || have[vl] == '-');
	case CSS_ATTR_PREFIX:
		return (hl >= vl && strncmp(have, as->value, vl) == 0);
	case CSS_ATTR_SUFFIX:
		return (hl >= vl && strcmp(have + (hl - vl), as->value) == 0);
	case CSS_ATTR_SUBSTR:
		return (strstr(have, as->value) != NULL);
	case CSS_ATTR_PRESENT:
	default:
		return (1);
	}
}

static int
css_compound_match(const css_compound_t *cp, const css_node_iface_t *ifc,
    const void *node)
{
	const char	*v;
	int		k;

	if ((cp->state & CSS_STATE_LINK) != 0) {
		v = ifc->tag(node);
		if (v == NULL ||
		    (strcasecmp(v, "a") != 0 && strcasecmp(v, "area") != 0) ||
		    ifc->get_attr(node, "href") == NULL)
			return (0);
	}
	if ((cp->state & (CSS_STATE_ENABLED | CSS_STATE_DISABLED)) != 0) {
		v = ifc->tag(node);
		if (v == NULL || (strcasecmp(v, "input") != 0 &&
				  strcasecmp(v, "button") != 0 &&
				  strcasecmp(v, "select") != 0 &&
				  strcasecmp(v, "textarea") != 0 &&
				  strcasecmp(v, "option") != 0 &&
				  strcasecmp(v, "fieldset") != 0))
			return (0);
		if ((cp->state & CSS_STATE_DISABLED) &&
		    ifc->get_attr(node, "disabled") == NULL)
			return (0);
		if ((cp->state & CSS_STATE_ENABLED) &&
		    ifc->get_attr(node, "disabled") != NULL)
			return (0);
	}
	if ((cp->state & CSS_STATE_CHECKED) != 0) {
		v = ifc->tag(node);
		if (v != NULL && strcasecmp(v, "option") == 0) {
			if (ifc->get_attr(node, "selected") == NULL)
				return (0);
		} else {
			if (v == NULL || strcasecmp(v, "input") != 0 ||
			    ifc->get_attr(node, "checked") == NULL)
				return (0);
		}
	}
	if (cp->tag != NULL) {
		const char	*t = ifc->tag(node);

		if (t == NULL || strcasecmp(t, cp->tag) != 0) {
			return (0);
		}
	}
	if (cp->id != NULL) {
		v = ifc->get_attr(node, "id");
		if (v == NULL || strcmp(v, cp->id) != 0) {
			return (0);
		}
	}
	if (cp->ncls > 0) {
		v = ifc->get_attr(node, "class");
		if (v == NULL || css_class_tokens_match(cp, v) == 0) {
			return (0);
		}
	}
	for (k = 0; k < cp->nattrs; k++) {
		v = ifc->get_attr(node, cp->attrs[k].name);
		if (css_attr_match(&cp->attrs[k], v) == 0) {
			return (0);
		}
	}
	if (cp->first_child != 0) {
		/*
		 * prev() is the previous *element* sibling, so no text-node
		 * skipping is needed here; the host iface already does it.
		 */
		if (ifc->prev == NULL || ifc->prev(node) != NULL) {
			return (0);
		}
	}
	return (1);
}

/*
 * Matches parts[0..last] against `node` and its ancestors/siblings, walking
 * right to left.
 *
 * The combinator stored on parts[last] describes how it binds to parts[last-1],
 * which is why it is read here and not one index down.  Descendant and general
 * sibling are the branching cases: both try every candidate and recurse, so the
 * shared *steps counter is what stops a pathological selector from walking a
 * deep tree exponentially.
 */
static int
css_chain_step(const css_selector_t *sel, int last, const css_node_iface_t *ifc,
    const void *node, int *steps)
{
	const void	*a;

	if (*steps <= 0) {
		return (0);
	}
	(*steps)--;

	if (css_compound_match(&sel->parts[last], ifc, node) == 0) {
		return (0);
	}
	if (last == 0) {
		return (1);
	}

	switch (sel->parts[last].comb) {
	case CSS_COMB_CHILD:
		a = ifc->parent(node);
		if (a == NULL) {
			return (0);
		}
		return (css_chain_step(sel, last - 1, ifc, a, steps));
	case CSS_COMB_ADJ:
		if (ifc->prev == NULL) {
			return (0);
		}
		a = ifc->prev(node);
		if (a == NULL) {
			return (0);
		}
		return (css_chain_step(sel, last - 1, ifc, a, steps));
	case CSS_COMB_SIB:
		if (ifc->prev == NULL) {
			return (0);
		}
		for (a = ifc->prev(node); a != NULL; a = ifc->prev(a)) {
			if (css_chain_step(sel, last - 1, ifc, a, steps) != 0) {
				return (1);
			}
			if (*steps <= 0) {
				return (0);
			}
		}
		return (0);
	case CSS_COMB_DESC:
	default:
		for (a = ifc->parent(node); a != NULL; a = ifc->parent(a)) {
			if (css_chain_step(sel, last - 1, ifc, a, steps) != 0) {
				return (1);
			}
			if (*steps <= 0) {
				return (0);
			}
		}
		return (0);
	}
}

static int
css_selector_match(const css_selector_t *sel, const css_node_iface_t *ifc,
    const void *node, int *steps)
{
	return (css_chain_step(sel, sel->nparts - 1, ifc, node, steps) != 0);
}

int
css_matches(const css_sheet_t *sheet, const css_node_iface_t *iface,
	    const void *node)
{
	int i, j, steps;

	if (sheet == NULL || iface == NULL || node == NULL)
		return (0);
	for (i = 0; i < sheet->nrules; i++) {
		for (j = 0; j < sheet->rules[i].nsels; j++) {
			steps = CSS_MATCH_STEPS_MAX;
			if (css_selector_match(&sheet->rules[i].sels[j], iface,
					       node, &steps))
				return (1);
		}
	}
	return (0);
}

typedef struct css_candidate {
	int	spec_ids;
	int	spec_classes;
	int	spec_types;
	int	order;
	int	rule;
} css_candidate_t;

static int
css_candidate_cmp(const void *pa, const void *pb)
{
	const css_candidate_t	*a = pa;
	const css_candidate_t	*b = pb;

	if (a->spec_ids != b->spec_ids) {
		return (a->spec_ids - b->spec_ids);
	}
	if (a->spec_classes != b->spec_classes) {
		return (a->spec_classes - b->spec_classes);
	}
	if (a->spec_types != b->spec_types) {
		return (a->spec_types - b->spec_types);
	}
	return (a->order - b->order);
}

static int
css_rule_candidates(const css_sheet_t *sheet, const css_node_iface_t *ifc,
    const void *node, css_candidate_t *cands, int max_cands)
{
	int	i, j, n = 0;

	for (i = 0; i < sheet->nrules; i++) {
		const css_rule_t	*rule = &sheet->rules[i];
		css_selector_t		*best = NULL;
		int			steps = CSS_MATCH_STEPS_MAX;

		for (j = 0; j < rule->nsels; j++) {
			css_selector_t	*s = &rule->sels[j];

			steps = CSS_MATCH_STEPS_MAX;
			if (css_selector_match(s, ifc, node, &steps) == 0) {
				continue;
			}
			if (best == NULL ||
			    s->spec_ids > best->spec_ids ||
			    (s->spec_ids == best->spec_ids &&
			    (s->spec_classes > best->spec_classes ||
			    (s->spec_classes == best->spec_classes &&
			    s->spec_types > best->spec_types)))) {
				best = s;
			}
		}
		if (best != NULL && n < max_cands) {
			cands[n].spec_ids = best->spec_ids;
			cands[n].spec_classes = best->spec_classes;
			cands[n].spec_types = best->spec_types;
			cands[n].order = rule->order;
			cands[n].rule = i;
			n++;
		}
	}
	return (n);
}

static void
css_apply_rule(const css_rule_t *rule, css_computed_t *cc, int32_t base_px,
	       int32_t root_px, int important, int font_only)
{
	char	value[192];
	int	i;

	for (i = 0; i < rule->ndecls; i++) {
		/*
		 * Values arrive already split, but still go through the
		 * !important strip and trailing-space trim in
		 * css_apply_declarations, so reuse it one pair at a time
		 * instead of duplicating that cleanup here.
		 */
		size_t	n = strlen(rule->decls[i].value);

		if (css_value_important(rule->decls[i].value) != important ||
		    n >= sizeof(value)) {
			continue;	/* data: URI or similar; nothing to gain */
		}
		memcpy(value, rule->decls[i].value, n + 1);
		css_apply_prop_text(cc, rule->decls[i].prop, value, base_px,
				    root_px, font_only);
	}
}

static css_cache_entry_t *
css_cache_find(css_cache_entry_t *cache, const css_node_iface_t *iface,
	       const void *node)
{
	size_t slot, i;

	if (cache == NULL)
		return (NULL);
	slot = (((uintptr_t)node >> 4) ^ ((uintptr_t)iface >> 4)) &
	       (CSS_CACHE_SLOTS - 1);
	for (i = 0; i < CSS_CACHE_SLOTS; i++) {
		if (cache[slot].node == NULL ||
		    (cache[slot].node == node && cache[slot].iface == iface))
			return (&cache[slot]);
		slot = (slot + 1) & (CSS_CACHE_SLOTS - 1);
	}
	return (NULL);
}

static void
css_inherit(css_computed_t *out, const css_computed_t *cur)
{
	memset(out, 0, sizeof(*out));
	out->set = cur->set & ~CSS_NOINHERIT_PROPS;
	out->color = cur->color;
	out->font_px = cur->font_px;
	out->line_px = cur->line_px;
	out->line_scale = cur->line_scale;
	out->bold = cur->bold;
	out->underline = cur->underline;
	out->strike = cur->strike;
	out->text_align = cur->text_align;
	out->nowrap = cur->nowrap;
	out->border_spacing_x = cur->border_spacing_x;
	out->border_spacing_y = cur->border_spacing_y;
	out->border_collapse = cur->border_collapse;
}

static int
css_compute_pass(const css_sheet_t *sheet, const css_node_iface_t *iface,
		 const void *node, css_computed_t *out,
		 css_cache_entry_t *cache)
{
	const void *chain[CSS_MAX_DEPTH], *ancestor;
	const char *inline_style;
	css_candidate_t *cands;
	css_cache_entry_t *entry;
	css_computed_t cur, inherited;
	int32_t base_px, root_px;
	int depth, i, k, count, tier, phase;

	if (sheet == NULL || iface == NULL || node == NULL || out == NULL)
		return (-1);
	entry = css_cache_find(cache, iface, node);
	if (entry != NULL && entry->node != NULL) {
		*out = entry->computed;
		return (0);
	}
	cands = malloc((size_t)(sheet->nrules + 1) * sizeof(*cands));
	if (cands == NULL)
		return (-1);
	memset(&inherited, 0, sizeof(inherited));
	memset(&cur, 0, sizeof(cur));
	root_px = CSS_BASE_EM_PX;
	depth = 0;
	for (ancestor = node; ancestor && depth < CSS_MAX_DEPTH;
	     ancestor = iface->parent(ancestor)) {
		entry = css_cache_find(cache, iface, ancestor);
		if (entry != NULL && entry->node != NULL) {
			css_inherit(&inherited, &entry->computed);
			root_px = entry->computed.root_font_px;
			break;
		}
		chain[depth++] = ancestor;
	}
	for (i = depth - 1; i >= 0; i--) {
		cur = inherited;
		cur.viewport_w = sheet->viewport_w;
		cur.viewport_h = sheet->viewport_h;
		cur.root_font_px = root_px;
		base_px = (cur.set & CSS_PROP_FONT_SIZE) ? cur.font_px
							 : CSS_BASE_EM_PX;
		count = css_rule_candidates(sheet, iface, chain[i], cands,
					    sheet->nrules);
		qsort(cands, (size_t)count, sizeof(*cands), css_candidate_cmp);
		inline_style = iface->get_attr(chain[i], "style");
		/* Author normal < inline normal < author important < inline important. */
		for (phase = 1; phase >= 0; phase--) {
			for (tier = 0; tier < 2; tier++) {
				for (k = 0; k < count; k++) {
					css_apply_rule(
					    &sheet->rules[cands[k].rule], &cur,
					    base_px, root_px, tier, phase);
				}
				if (inline_style != NULL) {
					css_declarations_tier(
					    &cur, inline_style, base_px,
					    root_px, tier, phase);
				}
			}
			if (phase == 1 && i == depth - 1 && ancestor == NULL &&
			    (cur.set & CSS_PROP_FONT_SIZE)) {
				root_px = cur.font_px;
				cur.root_font_px = root_px;
			}
		}
		entry = css_cache_find(cache, iface, chain[i]);
		if (entry != NULL) {
			entry->node = chain[i];
			entry->iface = iface;
			entry->computed = cur;
		}
		css_inherit(&inherited, &cur);
	}
	*out = cur;
	free(cands);
	return (0);
}

int
css_compute(const css_sheet_t *sheet, const css_node_iface_t *iface,
	    const void *node, css_computed_t *out)
{
	return (css_compute_pass(sheet, iface, node, out, NULL));
}

int
css_compute_cached(css_sheet_t *sheet, const css_node_iface_t *iface,
		   const void *node, css_computed_t *out)
{
	if (sheet == NULL)
		return (-1);
	if (sheet->cache == NULL) {
		sheet->cache = calloc(CSS_CACHE_SLOTS, sizeof(*sheet->cache));
	}
	return (css_compute_pass(sheet, iface, node, out, sheet->cache));
}

void
css_clear_cache(css_sheet_t *sheet)
{
	if (sheet != NULL) {
		free(sheet->cache);
		sheet->cache = NULL;
	}
}
