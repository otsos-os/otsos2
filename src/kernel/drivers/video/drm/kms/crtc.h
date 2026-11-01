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
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef DRM_KMS_CRTC_H
#define DRM_KMS_CRTC_H

#include <drm/drm.h>
#include <drm/kms/property.h>

drm_id_t
drm_crtc_create(void);
drm_crtc_t *
drm_crtc_get(drm_id_t id);
drm_crtc_t *
drm_crtc_get_by_index(u32 index);
drm_crtc_t *
drm_crtc_get_primary(void);
u32
drm_crtc_count(void);

int
drm_crtc_set_mode(drm_crtc_t *crtc, u32 w, u32 h);
int
drm_crtc_set_active(drm_crtc_t *crtc, int active);

/* Display geometry as configured by the active driver. */
u32
drm_crtc_get_width(void);
u32
drm_crtc_get_height(void);
u32
drm_crtc_get_pitch(void);
u8
drm_crtc_get_bpp(void);
u64
drm_crtc_get_hw_address(void);

/* Called by the driver during init to publish the active mode geometry
 * before the KMS topology is created. */
void
drm_crtc_set_mode_geometry(u32 w, u32 h, u32 pitch, u8 bpp, u64 hw_addr);
/*
 * Mirror a mode the driver already programmed into the primary CRTC's
 * mode properties.  drm_crtc_set_mode() deliberately refuses to change the
 * mode (atomic commits must not bypass the driver), so the core uses this
 * after a successful drm_driver_t.set_mode().
 */
void
drm_crtc_sync_mode_geometry(u32 w, u32 h);

/* Internal: register the static primary CRTC. */
drm_id_t
drm_crtc_init_primary(void);
void
drm_crtc_reset_all(void);

#endif
