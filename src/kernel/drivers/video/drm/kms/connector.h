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

#ifndef DRM_KMS_CONNECTOR_H
#define DRM_KMS_CONNECTOR_H

#include <drm/drm.h>
#include <drm/kms/property.h>

drm_id_t
drm_connector_create(void);
drm_connector_t *
drm_connector_get(drm_id_t id);
drm_connector_t *
drm_connector_get_by_index(u32 index);
drm_connector_t *
drm_connector_get_primary(void);
u32
drm_connector_count(void);
int
drm_connector_set_connected(drm_connector_t *conn, int connected);

/* Mode list of the primary connector. */
void
drm_connector_clear_modes(drm_connector_t *conn);
int
drm_connector_add_mode(drm_connector_t *conn, const drm_mode_t *mode);
u32
drm_connector_mode_count(const drm_connector_t *conn);
const drm_mode_t *
drm_connector_mode(const drm_connector_t *conn, u32 index);
void
drm_connector_set_preferred(drm_connector_t *conn, u32 index);
const drm_mode_t *
drm_connector_preferred(const drm_connector_t *conn);
int
drm_connector_find_mode(const drm_connector_t *conn, u32 width, u32 height);
void
drm_connector_set_current_mode(drm_connector_t *conn, u32 width, u32 height);

/* Internal: register the static primary connector. */
drm_id_t
drm_connector_init_primary(void);
void
drm_connector_reset_all(void);

#endif
