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

#include <drm/drm.h>
#include <drm/object.h>
#include <drm/kms/connector.h>
#include <drm/kms/crtc.h>
#include <mlibc/mlibc.h>

static drm_connector_t g_connectors[DRM_KMS_MAX_CONNECTORS];
static u32 g_connector_count;

static u32
connector_alloc_index(void)
{
	u32	i;

	for (i = 0; i < DRM_KMS_MAX_CONNECTORS; i++) {
		if (g_connectors[i].id == DRM_ID_NONE) {
			return (i);
		}
	}
	return (DRM_KMS_MAX_CONNECTORS);
}

static void
connector_sync_from_props(drm_connector_t *conn)
{
	conn->connected = (int)conn->props[DRM_PROP_CONNECTOR_CONNECTED];
	conn->crtc = NULL;
	if (conn->props[DRM_PROP_CONNECTOR_CRTC_ID] != DRM_ID_NONE) {
		conn->crtc = drm_crtc_get(
		    (drm_id_t)conn->props[DRM_PROP_CONNECTOR_CRTC_ID]);
	}
}

drm_id_t
drm_connector_create(void)
{
	drm_connector_t	*c;
	u32		idx;
	drm_id_t	id;

	idx = connector_alloc_index();
	if (idx >= DRM_KMS_MAX_CONNECTORS) {
		return (DRM_ID_NONE);
	}
	c = &g_connectors[idx];
	memset(c, 0, sizeof(*c));
	c->index = idx;
	c->props[DRM_PROP_CONNECTOR_CONNECTED] = 1;
	c->props[DRM_PROP_CONNECTOR_CRTC_ID] = DRM_ID_NONE;
	id = drm_object_register(DRM_OBJECT_CONNECTOR, c, idx);
	if (id == DRM_ID_NONE) {
		memset(c, 0, sizeof(*c));
		return (DRM_ID_NONE);
	}
	c->id = id;
	connector_sync_from_props(c);
	if (idx + 1 > g_connector_count) {
		g_connector_count = idx + 1;
	}
	return (id);
}

drm_connector_t *
drm_connector_get(drm_id_t id)
{
	return ((drm_connector_t *)drm_object_get(id, DRM_OBJECT_CONNECTOR));
}

drm_connector_t *
drm_connector_get_by_index(u32 index)
{
	if (index >= DRM_KMS_MAX_CONNECTORS) {
		return (NULL);
	}
	return (&g_connectors[index]);
}

u32
drm_connector_count(void)
{
	return (g_connector_count);
}

drm_connector_t *
drm_connector_get_primary(void)
{
	return (&g_connectors[0]);
}

int
drm_connector_set_connected(drm_connector_t *conn, int connected)
{
	if (!conn) {
		return (DRM_ERR_INVAL);
	}
	conn->props[DRM_PROP_CONNECTOR_CONNECTED] = connected ? 1 : 0;
	connector_sync_from_props(conn);
	return (DRM_OK);
}

drm_id_t
drm_connector_init_primary(void)
{
	drm_id_t	id;

	memset(&g_connectors[0], 0, sizeof(g_connectors[0]));
	g_connectors[0].index = 0;
	g_connectors[0].connected = 1;
	g_connectors[0].props[DRM_PROP_CONNECTOR_CONNECTED] = 1;
	g_connectors[0].props[DRM_PROP_CONNECTOR_CRTC_ID] = DRM_ID_NONE;
	id = drm_object_register(DRM_OBJECT_CONNECTOR, &g_connectors[0], 0);
	g_connectors[0].id = id;
	connector_sync_from_props(&g_connectors[0]);
	if (1 > g_connector_count) {
		g_connector_count = 1;
	}
	return (id);
}

void
drm_connector_reset_all(void)
{
	memset(g_connectors, 0, sizeof(g_connectors));
	g_connector_count = 0;
}

/*
 * Mode list.  Modes are stored in the order the driver reported them, which
 * is the order an EDID source states its own preference; duplicates (same
 * width/height/refresh) are dropped so a driver may append a standard list
 * without worrying about overlap with the monitor's timings.
 */
void
drm_connector_clear_modes(drm_connector_t *conn)
{
	if (!conn) {
		return;
	}
	conn->mode_count = 0;
	conn->preferred_mode = DRM_KMS_MAX_MODES;
	memset(conn->modes, 0, sizeof(conn->modes));
}

int
drm_connector_find_mode(const drm_connector_t *conn, u32 width, u32 height)
{
	u32	i;

	if (!conn) {
		return (-1);
	}
	for (i = 0; i < conn->mode_count; i++) {
		if (conn->modes[i].width == width &&
		    conn->modes[i].height == height) {
			return ((int)i);
		}
	}
	return (-1);
}

int
drm_connector_add_mode(drm_connector_t *conn, const drm_mode_t *mode)
{
	if (!conn || !mode || mode->width == 0 || mode->height == 0) {
		return (DRM_ERR_INVAL);
	}
	if (drm_connector_find_mode(conn, mode->width, mode->height) >= 0) {
		return (DRM_OK);
	}
	if (conn->mode_count >= DRM_KMS_MAX_MODES) {
		return (DRM_ERR_NOMEM);
	}
	conn->modes[conn->mode_count] = *mode;
	conn->mode_count++;
	return (DRM_OK);
}

u32
drm_connector_mode_count(const drm_connector_t *conn)
{
	return (conn ? conn->mode_count : 0);
}

const drm_mode_t *
drm_connector_mode(const drm_connector_t *conn, u32 index)
{
	if (!conn || index >= conn->mode_count) {
		return (NULL);
	}
	return (&conn->modes[index]);
}

void
drm_connector_set_preferred(drm_connector_t *conn, u32 index)
{
	u32	i;

	if (!conn || index >= conn->mode_count) {
		return;
	}
	conn->preferred_mode = index;
	for (i = 0; i < conn->mode_count; i++) {
		conn->modes[i].flags &= ~DRM_MODE_F_PREFERRED;
	}
	conn->modes[index].flags |= DRM_MODE_F_PREFERRED;
}

const drm_mode_t *
drm_connector_preferred(const drm_connector_t *conn)
{
	if (!conn || conn->preferred_mode >= conn->mode_count) {
		return (NULL);
	}
	return (&conn->modes[conn->preferred_mode]);
}

void
drm_connector_set_current_mode(drm_connector_t *conn, u32 width, u32 height)
{
	u32	i;

	if (!conn) {
		return;
	}
	for (i = 0; i < conn->mode_count; i++) {
		conn->modes[i].flags &= ~DRM_MODE_F_CURRENT;
		if (conn->modes[i].width == width &&
		    conn->modes[i].height == height) {
			conn->modes[i].flags |= DRM_MODE_F_CURRENT;
		}
	}
}
