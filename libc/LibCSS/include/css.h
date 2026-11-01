/* !DEFINES!

$define %type css_sheet as parsed stylesheet
$define %type css_computed as resolved property set for one node
$define %type css_node_iface as host-provided DOM access callbacks
$define %func css_parse as function with args const char *, css_sheet **
$define %func css_parse_ex as function with args const char *, int32_t, int32_t, css_sheet **
$define %func css_free as procedure with args css_sheet *
$define %func css_compute as function with args const css_sheet *, const css_node_iface *, const void *, css_computed *
$define %func css_apply_declarations as function with args css_computed *, const char *, int32_t, int32_t

*/

/* !SPACE!

%export css_sheet_t, css_computed_t, css_node_iface_t
$space %export CSS_PROP_COLOR, CSS_PROP_FONT_SIZE, CSS_PROP_BOLD
$space %export CSS_PROP_UNDERLINE, CSS_PROP_STRIKE, CSS_PROP_DISPLAY_NONE
$space %export CSS_PROP_WIDTH, CSS_PROP_HEIGHT, CSS_PROP_PADDING
$space %export CSS_PROP_BORDER, CSS_PROP_BORDER_COLOR, CSS_BOX_PROPS
$space %export CSS_NOINHERIT_PROPS
$space %export CSS_PROP_MIN_WIDTH, CSS_PROP_WHITE_SPACE
$space %export CSS_PROP_VERTICAL_ALIGN, CSS_PROP_BORDER_SPACING
$space %export CSS_PROP_BORDER_COLLAPSE, CSS_PROP_TEXT_ALIGN
$space %export css_parse, css_parse_ex, css_free, css_compute
$space %export css_apply_declarations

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

#ifndef _CSS_H
#define _CSS_H

#include <stddef.h>
#include <stdint.h>

#define CSS_VERSION_MAJOR	0
#define CSS_VERSION_MINOR	1
#define CSS_PROP_COLOR		0x00000001u
#define CSS_PROP_FONT_SIZE	0x00000002u
#define CSS_PROP_BOLD		0x00000004u
#define CSS_PROP_UNDERLINE	0x00000008u
#define CSS_PROP_STRIKE		0x00000010u
#define CSS_PROP_DISPLAY_NONE	0x00000020u
#define CSS_PROP_BGCOLOR	0x00000040u
#define CSS_PROP_ALIGN_CENTER	0x00000080u
#define CSS_PROP_TEXT_ALIGN	CSS_PROP_ALIGN_CENTER
#define CSS_PROP_MARGIN_TOP	0x00000100u
#define CSS_PROP_MARGIN_BOTTOM	0x00000200u
#define CSS_PROP_WIDTH		0x00000400u
#define CSS_PROP_HEIGHT		0x00000800u
#define CSS_PROP_PADDING	0x00001000u
#define CSS_PROP_BORDER		0x00002000u
#define CSS_PROP_BORDER_COLOR	0x00004000u
#define CSS_PROP_MAX_WIDTH 0x00008000u
#define CSS_PROP_MARGIN_LEFT 0x00010000u
#define CSS_PROP_MARGIN_RIGHT 0x00020000u
#define CSS_PROP_DISPLAY 0x00040000u
#define CSS_PROP_BOX_SIZING 0x00080000u
#define CSS_PROP_LINE_HEIGHT 0x00100000u
#define CSS_PROP_MIN_WIDTH	0x00200000u
#define CSS_PROP_WHITE_SPACE	0x00400000u
#define CSS_PROP_VERTICAL_ALIGN	0x00800000u
#define CSS_PROP_BORDER_SPACING	0x01000000u
#define CSS_PROP_BORDER_COLLAPSE	0x02000000u

#define CSS_ALIGN_LEFT		0
#define CSS_ALIGN_CENTER		1
#define CSS_ALIGN_RIGHT		2
#define CSS_VALIGN_MIDDLE	0
#define CSS_VALIGN_TOP		1
#define CSS_VALIGN_BOTTOM	2

#define CSS_BOX_PROPS                                                          \
	(CSS_PROP_WIDTH | CSS_PROP_HEIGHT | CSS_PROP_PADDING |                 \
	 CSS_PROP_BORDER | CSS_PROP_BORDER_COLOR | CSS_PROP_MAX_WIDTH |        \
	 CSS_PROP_MARGIN_LEFT | CSS_PROP_MARGIN_RIGHT | CSS_PROP_DISPLAY |     \
	 CSS_PROP_BOX_SIZING | CSS_PROP_MIN_WIDTH | CSS_PROP_VERTICAL_ALIGN)
#define CSS_NOINHERIT_PROPS                                                    \
	(CSS_BOX_PROPS | CSS_PROP_BGCOLOR | CSS_PROP_MARGIN_TOP |              \
	 CSS_PROP_MARGIN_BOTTOM | CSS_PROP_DISPLAY_NONE)

typedef struct css_computed {
	uint32_t	set;
	uint32_t	color;
	uint32_t	bgcolor;
	uint32_t	border_color;
	int32_t		font_px;
	int32_t line_px, line_scale;
	/* Length resolution metrics; scale uses thousandths of font size. */
	int32_t viewport_w, viewport_h, root_font_px;
	int32_t		margin_top;
	int32_t		margin_bottom;
	int32_t		width;
	int32_t max_width, margin_left, margin_right;
	int32_t min_width, border_spacing_x, border_spacing_y;
	int32_t		height;
	int32_t		pad_top;
	int32_t		pad_right;
	int32_t		pad_bottom;
	int32_t		pad_left;
	int32_t		border_width;
	int		width_pct;
	int max_width_pct, display, border_box;
	int min_width_pct, nowrap, vertical_align, border_collapse;
	int		height_pct;
	int		text_align;
	int		bold;
	int		underline;
	int		strike;
	int		display_none;
} css_computed_t;

typedef struct css_node_iface {
	const char	*(*tag)(const void *node);
	const char	*(*get_attr)(const void *node, const char *key);
	const void	*(*parent)(const void *node);
	const void	*(*prev)(const void *node);
} css_node_iface_t;

typedef struct css_sheet css_sheet_t;
int	css_parse(const char *text, css_sheet_t **out);
int	css_parse_ex(const char *text, int32_t viewport_w, int32_t viewport_h,
	    css_sheet_t **out);
void	css_free(css_sheet_t *sheet);
int	css_compute(const css_sheet_t *sheet, const css_node_iface_t *iface,
	    const void *node, css_computed_t *out);
/* Cache computations for one immutable DOM/layout pass. */
int
css_compute_cached(css_sheet_t *sheet, const css_node_iface_t *iface,
		   const void *node, css_computed_t *out);
void
css_clear_cache(css_sheet_t *sheet);
int	css_apply_declarations(css_computed_t *out, const char *decl_text,
	    int32_t base_px, int32_t root_px);
/* Match any selector in a parsed sheet; shared by DOM query APIs. */
int
css_matches(const css_sheet_t *sheet, const css_node_iface_t *iface,
	    const void *node);

#endif
