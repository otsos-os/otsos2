/* !DEFINES!

$define %type rapi_canvas_t as clipped pixel surface
$define %type rapi_ui_t as caller owned widget tree

$define %func rapi_pixel_pack as function with args const rapi_format_t *format,
	u32 color
$define %func rapi_pixel_read as function with args const rapi_surface_t
	*surface, u32 x, u32 y
$define %func rapi_pixel_write as procedure with args rapi_surface_t *surface,
	u32 x, u32 y, u32 color
$define %func rapi_color_blend as function with args u32 destination, u32
	source, u8 opacity
$define %func rapi_position as function with args s64 position
$define %func rapi_box_inset as function with args rapi_box_t box, u32 padding
$define %func rapi_font_validate as function with args const rapi_font_t *font,
	u32 scale
$define %func rapi_text_line as function with args const char *text, u32 length,
	u32 limit, u32 flags, u32 *consumed, u32 *columns
$define %func rapi_ui_validate as function with args const rapi_ui_t *ui
$define %func rapi_node_descends as function with args const rapi_ui_t *ui, u32
	node, u32 ancestor
$define %func rapi_node_active as function with args const rapi_ui_t *ui, u32
	node

*/

/* !SPACE!

$space %internal rapi_pixel_pack
$space %internal rapi_pixel_read
$space %internal rapi_pixel_write
$space %internal rapi_color_blend
$space %internal rapi_position
$space %internal rapi_box_inset
$space %internal rapi_font_validate
$space %internal rapi_text_line
$space %internal rapi_ui_validate
$space %internal rapi_node_descends
$space %internal rapi_node_active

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
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef DRM_RAPI_INTERNAL_H
#define DRM_RAPI_INTERNAL_H

#include <drm/rapi/rapi.h>

u32
rapi_pixel_pack(const rapi_format_t *format, u32 color);
u32
rapi_pixel_read(const rapi_surface_t *surface, u32 x, u32 y);
void
rapi_pixel_write(rapi_surface_t *surface, u32 x, u32 y, u32 color);
u32
rapi_color_blend(u32 destination, u32 source, u8 opacity);
s32
rapi_position(s64 position);
rapi_box_t
rapi_box_inset(rapi_box_t box, u32 padding);
int
rapi_font_validate(const rapi_font_t *font, u32 scale);
u32
rapi_text_line(const char *text, u32 length, u32 limit, u32 flags,
	u32 *consumed, u32 *columns);
int
rapi_ui_validate(const rapi_ui_t *ui);
int
rapi_node_descends(const rapi_ui_t *ui, u32 node, u32 ancestor);
int
rapi_node_active(const rapi_ui_t *ui, u32 node);

#endif
