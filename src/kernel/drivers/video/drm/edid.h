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

$define %type drm_mode_t as one display timing
$define %type u8 as 8 bit unsigned
$define %type u32 as 32 bit unsigned

$define %func drm_edid_parse as function with args const u8 *, u32, drm_mode_t *, u32, u32 *

*/

/* !SPACE!

$space %export drm_edid_parse

*/

#ifndef DRM_EDID_H
#define DRM_EDID_H

#include <drm/drm.h>
#include <mlibc/mlibc.h>

#define	DRM_EDID_BLOCK_SIZE	128
#define	DRM_EDID_MAX_BLOCKS	8
#define	DRM_EDID_MAX_PIXELS	8192

/*
 * Parse an EDID blob (base block plus CEA-861 extension blocks) into display
 * modes.  Each accepted block must carry a valid checksum.  The first
 * detailed timing of the base block is flagged DRM_MODE_F_PREFERRED, which is
 * how a monitor states its native mode.
 *
 * Returns the number of modes stored, or 0 when the blob is not usable.
 */
u32	drm_edid_parse(const u8 *edid, u32 size, drm_mode_t *modes,
	    u32 max_modes, u32 *preferred);

#endif
