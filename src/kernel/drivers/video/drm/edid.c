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

/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type drm_mode_t as one display timing

$define %func edid_block_valid as function with args const u8 *block, int base
$define %func edid_add as procedure with args drm_mode_t *modes, u32 *count, u32
	max_modes, u32 width, u32 height, u32 refresh, u32 flags
$define %func edid_established as procedure with args drm_mode_t *modes, u32
	*count, u32 max_modes, const u8 *block
$define %func edid_standard as procedure with args drm_mode_t *modes, u32
	*count, u32 max_modes, const u8 *block, int revision
$define %func edid_detailed_one as function with args const u8 *d, u32 *width,
	u32 *height, u32 *refresh
$define %func edid_detailed as procedure with args drm_mode_t *modes, u32
	*count, u32 max_modes, const u8 *block, u32 offset, u32 limit
$define %func edid_vic_mode as function with args u32 vic, u32 *width, u32
	*height, u32 *refresh
$define %func edid_cea as procedure with args drm_mode_t *modes, u32 *count, u32
	max_modes, const u8 *block, u32 offset, u32 limit
$define %func drm_edid_parse as function with args const u8 *edid, u32 size,
	drm_mode_t *modes, u32 max_modes, u32 *preferred

*/

/* !SPACE!

$space %internal edid_block_valid
$space %internal edid_add
$space %internal edid_established
$space %internal edid_standard
$space %internal edid_detailed_one
$space %internal edid_detailed
$space %internal edid_vic_mode
$space %internal edid_cea
$space %export drm_edid_parse

*/

#include <drm/edid.h>
#include <mlibc/mlibc.h>

#define	EDID_OFFSET_ESTABLISHED	0x23
#define	EDID_OFFSET_STANDARD	0x26
#define	EDID_OFFSET_DETAILED	0x36
#define	EDID_OFFSET_EXT_COUNT	0x7e
#define	EDID_OFFSET_CHECKSUM	0x7f

#define	EDID_EXT_CEA		0x02

#define	EDID_CEA_TAG_VIDEO	0x02

typedef struct {
	u16	width;
	u16	height;
	u8	refresh;
	u8	byte;
	u8	bit;
} edid_established_t;

static const edid_established_t g_established[] = {
	/* Established timings I, byte 0x23. */
	{720, 400, 70, 0, 0x80},
	{720, 400, 88, 0, 0x40},
	{640, 480, 60, 0, 0x20},
	{640, 480, 67, 0, 0x10},
	{640, 480, 72, 0, 0x08},
	{640, 480, 75, 0, 0x04},
	{800, 600, 56, 0, 0x02},
	{800, 600, 60, 0, 0x01},
	/* Established timings II, byte 0x24. */
	{800, 600, 72, 1, 0x80},
	{800, 600, 75, 1, 0x40},
	{832, 624, 75, 1, 0x20},
	{1024, 768, 87, 1, 0x10},
	{1024, 768, 60, 1, 0x08},
	{1024, 768, 70, 1, 0x04},
	{1024, 768, 75, 1, 0x02},
	{1280, 1024, 75, 1, 0x01},
};

static int
edid_block_valid(const u8 *block, int base)
{
	u32	sum, i;

	if (base && (block[0] != 0x00 || block[1] != 0xff || block[2] != 0xff ||
			    block[3] != 0xff || block[4] != 0xff ||
			    block[5] != 0xff || block[6] != 0xff ||
			    block[7] != 0x00)) {
		return (0);
	}
	sum = 0;
	for (i = 0; i < DRM_EDID_BLOCK_SIZE; i++) {
		sum += block[i];
	}
	return ((sum & 0xff) == 0);
}

static void
edid_add(drm_mode_t *modes, u32 *count, u32 max_modes, u32 width, u32 height,
	u32 refresh, u32 flags)
{
	drm_mode_t	*mode;
	u32		i;

	if (width == 0 || height == 0 || *count >= max_modes ||
		width > DRM_EDID_MAX_PIXELS || height > DRM_EDID_MAX_PIXELS) {
		return;
	}
	for (i = 0; i < *count; i++) {
		if (modes[i].width == width && modes[i].height == height) {
			return;
		}
	}
	mode = &modes[*count];
	memset(mode, 0, sizeof(*mode));
	mode->width = width;
	mode->height = height;
	mode->refresh = refresh;
	mode->flags = flags | DRM_MODE_F_EDID;
	(*count)++;
}

static void
edid_established(drm_mode_t *modes, u32 *count, u32 max_modes, const u8 *block)
{
	u32	i;

	for (i = 0; i < sizeof(g_established) / sizeof(g_established[0]); i++) {
		if ((block[EDID_OFFSET_ESTABLISHED + g_established[i].byte] &
			    g_established[i].bit) == 0) {
			continue;
		}
		edid_add(modes, count, max_modes, g_established[i].width,
			g_established[i].height, g_established[i].refresh, 0);
	}
}

static void
edid_standard(drm_mode_t *modes, u32 *count, u32 max_modes, const u8 *block,
	int revision)
{
	const u8	*entry;
	u32	i, width, height, refresh, aspect;

	for (i = 0; i < 8; i++) {
		entry = &block[EDID_OFFSET_STANDARD + i * 2];
		if (entry[0] == 0x01 && entry[1] == 0x01) {
			continue;
		}
		if (entry[0] == 0x00 && entry[1] == 0x00) {
			continue;
		}
		width = ((u32)entry[0] + 31) * 8;
		refresh = (u32)(entry[1] & 0x3f) + 60;
		if (revision < 3) {
			height = width;
		} else {
			aspect = (u32)(entry[1] >> 6) & 0x03;
			switch (aspect) {
			case 0:		/* 16:10 */
				height = width * 10 / 16;
				break;
			case 1:		/* 4:3 */
				height = width * 3 / 4;
				break;
			case 2:		/* 5:4 */
				height = width * 4 / 5;
				break;
			default:	/* 16:9 */
				height = width * 9 / 16;
				break;
			}
		}
		edid_add(modes, count, max_modes, width, height, refresh, 0);
	}
}

/*
 * Decode one 18-byte detailed timing descriptor.  Returns 0 when the
 * descriptor is a monitor descriptor (zero pixel clock) or carries no usable
 * active area.
 */
static int
edid_detailed_one(const u8 *d, u32 *width, u32 *height, u32 *refresh)
{
	u32	pixclk, hactive, hblank, vactive, vblank, htotal, vtotal, hz;

	pixclk = (u32)d[0] | ((u32)d[1] << 8);
	if (pixclk == 0) {
		return (0);
	}
	hactive = (u32)d[2] | (((u32)d[4] & 0xf0) << 4);
	hblank = (u32)d[3] | (((u32)d[4] & 0x0f) << 8);
	vactive = (u32)d[5] | (((u32)d[7] & 0xf0) << 4);
	vblank = (u32)d[6] | (((u32)d[7] & 0x0f) << 8);
	if (hactive == 0 || vactive == 0) {
		return (0);
	}
	htotal = hactive + hblank;
	vtotal = vactive + vblank;
	hz = 0;
	if (htotal != 0 && vtotal != 0) {
		hz = (pixclk * 10000U + (htotal * vtotal) / 2) /
		     (htotal * vtotal);
	}
	*width = hactive;
	*height = vactive;
	*refresh = hz;
	return (1);
}

static void
edid_detailed(drm_mode_t *modes, u32 *count, u32 max_modes, const u8 *block,
	u32 offset, u32 limit)
{
	u32	i, width, height, refresh, flags;

	for (i = 0; i < 4; i++) {
		const u8	*d;

		if (offset + i * 18 + 18 > limit) {
			break;
		}
		d = &block[offset + i * 18];
		if (!edid_detailed_one(d, &width, &height, &refresh)) {
			continue;
		}
		flags = 0;
		if (i == 0 && offset == EDID_OFFSET_DETAILED) {
			flags |= DRM_MODE_F_PREFERRED;
		}
		edid_add(modes, count, max_modes, width, height, refresh,
			flags);
	}
}

static int
edid_vic_mode(u32 vic, u32 *width, u32 *height, u32 *refresh)
{
	switch (vic) {
	case 1:
		*width = 640;
		*height = 480;
		*refresh = 60;
		return (1);
	case 2:
		*width = 720;
		*height = 480;
		*refresh = 60;
		return (1);
	case 3:
		*width = 720;
		*height = 480;
		*refresh = 60;
		return (1);
	case 4:
		*width = 1280;
		*height = 720;
		*refresh = 60;
		return (1);
	case 16:
		*width = 1920;
		*height = 1080;
		*refresh = 60;
		return (1);
	case 17:
		*width = 720;
		*height = 576;
		*refresh = 50;
		return (1);
	case 18:
		*width = 720;
		*height = 576;
		*refresh = 50;
		return (1);
	case 19:
		*width = 1280;
		*height = 720;
		*refresh = 50;
		return (1);
	case 31:
		*width = 1920;
		*height = 1080;
		*refresh = 50;
		return (1);
	case 32:
		*width = 1920;
		*height = 1080;
		*refresh = 24;
		return (1);
	case 33:
		*width = 1920;
		*height = 1080;
		*refresh = 25;
		return (1);
	case 34:
		*width = 1920;
		*height = 1080;
		*refresh = 30;
		return (1);
	case 60:
		*width = 1280;
		*height = 720;
		*refresh = 24;
		return (1);
	case 61:
		*width = 1280;
		*height = 720;
		*refresh = 25;
		return (1);
	case 62:
		*width = 1280;
		*height = 720;
		*refresh = 30;
		return (1);
	case 93:
		*width = 3840;
		*height = 2160;
		*refresh = 24;
		return (1);
	case 94:
		*width = 3840;
		*height = 2160;
		*refresh = 25;
		return (1);
	case 95:
		*width = 3840;
		*height = 2160;
		*refresh = 30;
		return (1);
	case 96:
		*width = 3840;
		*height = 2160;
		*refresh = 50;
		return (1);
	case 97:
		*width = 3840;
		*height = 2160;
		*refresh = 60;
		return (1);
	case 98:
		*width = 4096;
		*height = 2160;
		*refresh = 24;
		return (1);
	case 99:
		*width = 4096;
		*height = 2160;
		*refresh = 25;
		return (1);
	case 100:
		*width = 4096;
		*height = 2160;
		*refresh = 30;
		return (1);
	case 101:
		*width = 4096;
		*height = 2160;
		*refresh = 50;
		return (1);
	case 102:
		*width = 4096;
		*height = 2160;
		*refresh = 60;
		return (1);
	default:
		return (0);
	}
}

static void
edid_cea(drm_mode_t *modes, u32 *count, u32 max_modes, const u8 *block,
	u32 offset, u32 limit)
{
	const u8	*ext;
	u32		dtd_offset, pos, end, tag, len, i, vic;
	u32		width, height, refresh;

	ext = &block[offset];
	if (offset + DRM_EDID_BLOCK_SIZE > limit) {
		return;
	}
	dtd_offset = ext[2];
	pos = 4;
	while (pos < dtd_offset && pos < DRM_EDID_BLOCK_SIZE) {
		tag = ext[pos] >> 5;
		len = ext[pos] & 0x1f;
		pos++;
		if (pos + len > DRM_EDID_BLOCK_SIZE) {
			break;
		}
		if (tag == EDID_CEA_TAG_VIDEO) {
			for (i = 0; i < len; i++) {
				vic = (u32)(ext[pos + i] & 0x7f);
				if (!edid_vic_mode(vic, &width, &height,
					    &refresh)) {
					continue;
				}
				edid_add(modes, count, max_modes, width, height,
					refresh, 0);
			}
		}
		pos += len;
	}
	if (dtd_offset < 4 || dtd_offset >= DRM_EDID_BLOCK_SIZE) {
		return;
	}
	end = DRM_EDID_BLOCK_SIZE;
	while (dtd_offset + 18 <= end) {
		if (!edid_detailed_one(&ext[dtd_offset], &width, &height,
			    &refresh)) {
			break;
		}
		edid_add(modes, count, max_modes, width, height, refresh, 0);
		dtd_offset += 18;
	}
}

u32
drm_edid_parse(const u8 *edid, u32 size, drm_mode_t *modes, u32 max_modes,
	u32 *preferred)
{
	u32	count, blocks, i, revision;

	if (edid == NULL || modes == NULL || preferred == NULL ||
		size < DRM_EDID_BLOCK_SIZE) {
		return (0);
	}
	*preferred = 0;
	if (!edid_block_valid(edid, 1)) {
		return (0);
	}
	count = 0;
	revision = (u32)edid[0x13];
	edid_established(modes, &count, max_modes, edid);
	edid_standard(modes, &count, max_modes, edid,
		revision >= 3 ? 3 : revision);
	edid_detailed(modes, &count, max_modes, edid, EDID_OFFSET_DETAILED,
		DRM_EDID_BLOCK_SIZE);

	blocks = (u32)edid[EDID_OFFSET_EXT_COUNT];
	if (blocks > DRM_EDID_MAX_BLOCKS) {
		blocks = DRM_EDID_MAX_BLOCKS;
	}
	for (i = 1; i <= blocks; i++) {
		if ((i + 1) * DRM_EDID_BLOCK_SIZE > size) {
			break;
		}
		if (!edid_block_valid(&edid[i * DRM_EDID_BLOCK_SIZE], 0)) {
			continue;
		}
		if (edid[i * DRM_EDID_BLOCK_SIZE] != EDID_EXT_CEA) {
			continue;
		}
		edid_cea(modes, &count, max_modes, edid,
			i * DRM_EDID_BLOCK_SIZE, (i + 1) * DRM_EDID_BLOCK_SIZE);
	}
	for (i = 0; i < count; i++) {
		if ((modes[i].flags & DRM_MODE_F_PREFERRED) != 0) {
			*preferred = i;
			break;
		}
	}
	return (count);
}
