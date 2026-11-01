/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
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

#ifndef DRM_DRM_H
#define DRM_DRM_H

#include <mlibc/mlibc.h>

#define DRM_KMS_MAX_PLANES 8
#define DRM_KMS_MAX_CRTCS 4
#define DRM_KMS_MAX_CONNECTORS 4
#define DRM_KMS_MAX_PROPS 32
#define DRM_KMS_MAX_FRAMEBUFFERS 64
#define DRM_KMS_MAX_MODES 32

typedef u32 drm_id_t;	  /* global object id (0 == invalid) */
typedef u32 drm_handle_t; /* process-local GEM handle (0 == invalid) */

#define DRM_ID_NONE 0

/* Driver represents the firmware/boot linear framebuffer. */
#define DRM_DRIVER_F_BOOT_FB 0x00000001U
/* Driver can program a new display mode at runtime (set_mode is present). */
#define DRM_DRIVER_F_MODESET 0x00000002U

/* drm_mode_t.flags */
#define DRM_MODE_F_CURRENT 0x00000001U
#define DRM_MODE_F_PREFERRED 0x00000002U
#define DRM_MODE_F_EDID 0x00000004U

/*
 * One display mode.  The DRM core owns no mode list of its own: a driver
 * reports what it can drive through drm_driver_t.get_modes and the primary
 * connector caches the result.  width/height are active pixels, refresh is
 * whole Hz (0 when the source does not state one).
 */
typedef struct drm_mode {
	u32 width;
	u32 height;
	u32 refresh;
	u32 flags;
} drm_mode_t;

typedef enum {
	DRM_OBJECT_FRAMEBUFFER = 1,
	DRM_OBJECT_PLANE,
	DRM_OBJECT_CRTC,
	DRM_OBJECT_CONNECTOR,
} drm_object_type_t;

typedef enum {
	DRM_OK = 0,
	DRM_ERR_INVAL = -1,
	DRM_ERR_NOMEM = -2,
	DRM_ERR_NOENT = -3,
	DRM_ERR_BUSY = -4,
	DRM_ERR_PERM = -5,
	DRM_ERR_NODEV = -6,
	DRM_ERR_RANGE = -7,
} drm_result_t;

typedef struct drm_kms_state drm_kms_state_t;
typedef struct drm_driver drm_driver_t;
typedef struct drm_gem_buffer drm_gem_buffer_t;
typedef struct drm_framebuffer drm_framebuffer_t;
typedef struct drm_plane drm_plane_t;
typedef struct drm_crtc drm_crtc_t;
typedef struct drm_connector drm_connector_t;

struct drm_kms_state {
	u32 flags;
	u32 plane_count;
	u32 crtc_count;
	u32 connector_count;
	u64 plane_props[DRM_KMS_MAX_PLANES][DRM_KMS_MAX_PROPS];
	u64 crtc_props[DRM_KMS_MAX_CRTCS][DRM_KMS_MAX_PROPS];
	u64 connector_props[DRM_KMS_MAX_CONNECTORS][DRM_KMS_MAX_PROPS];
};

struct drm_gem_buffer {
	u8 *data;
	u64 size;
	u32 refcount;
	u32 handle_open;
	u32 handle;
	u64 entity;
};

struct drm_framebuffer {
	drm_id_t id;
	u32 index;
	u32 width;
	u32 height;
	u32 pitch;
	u32 refcount;
	u8 bpp;
	drm_gem_buffer_t *gem;
};

struct drm_plane {
	drm_id_t id;
	u32 index;
	u32 type;	  /* 0=primary, 1=cursor, 2=overlay */
	drm_id_t crtc_id; /* bound CRTC, or DRM_ID_NONE */
	drm_id_t fb_id;	  /* bound FB, or DRM_ID_NONE */
	drm_crtc_t *crtc;
	drm_framebuffer_t *fb;
	u64 props[DRM_KMS_MAX_PROPS];
};

struct drm_crtc {
	drm_id_t id;
	u32 index;
	int active;
	u32 mode_w;
	u32 mode_h;
	drm_plane_t *primary;
	drm_connector_t *connector;
	u64 props[DRM_KMS_MAX_PROPS];
};

struct drm_connector {
	drm_id_t id;
	u32 index;
	int connected;
	drm_crtc_t *crtc;
	u32 mode_count;
	u32 preferred_mode; /* index into modes, DRM_KMS_MAX_MODES == none */
	drm_mode_t modes[DRM_KMS_MAX_MODES];
	u64 props[DRM_KMS_MAX_PROPS];
};

struct drm_driver {
	const char *name;
	int priority;
	u32 flags;
	int (*probe)(const void *boot_info);
	int (*init)(const void *boot_info);
	int (*atomic_commit)(const drm_kms_state_t *state);
	/*
   * Report the modes this driver can drive on the primary connector.  An
   * EDID-capable driver fills the list from the monitor (and flags the
   * preferred timing); a driver without EDID reports the modes it can
   * allocate itself.  Return DRM_ERR_NODEV when the driver has no mode
   * concept: the core then falls back to the current CRTC geometry.
   */
	int (*get_modes)(drm_mode_t *modes, u32 max_modes, u32 *count);
	/*
   * Program width x height.  The size must be one the driver reported from
   * get_modes; the driver updates the CRTC geometry itself through
   * drm_crtc_set_mode_geometry().
   */
	int (*set_mode)(u32 width, u32 height);
	int (*is_visible)(void);
	void (*shutdown)(void);
};

/* Lifecycle. */
int
drm_init(const drm_driver_t *driver, const void *boot_info);
int
drm_reinit(const drm_driver_t *new_driver, const void *boot_info);
int
drm_is_ready(void);
int
drm_display_is_visible(void);
const char *
drm_get_driver_name(void);

/* Display modes. */
void
drm_modes_reset(void);
int
drm_modes_probe(void);
int
drm_mode_get_list(drm_mode_t *modes, u32 max_modes, u32 *count);
int
drm_mode_set(u32 width, u32 height);
u32
drm_mode_generation(void);
const drm_mode_t *
drm_mode_current(void);
const drm_mode_t *
drm_mode_preferred(void);
int
drm_mode_capable(void);
void
drm_config_init(void);
int
drm_config_update(u32 flags);

/* Driver registry. Display backends register themselves from newbus attach. */
int
drm_register_driver(const drm_driver_t *driver);
/* Optional provider used by UI/syscalls when they need the current boot FB. */
int
drm_register_boot_info_provider(const void *(*provider)(void));
const drm_driver_t *
drm_driver_get_fbdev(void);
const drm_driver_t *
drm_driver_select(const void *boot_info, const char *preferred);
const drm_driver_t *
drm_driver_get_selected(void);
const char *
drm_driver_get_selected_name(void);
u32
drm_driver_count(void);
const drm_driver_t *
drm_driver_get_by_index(u32 index);
u32
drm_driver_available_count(void);
const drm_driver_t *
drm_driver_available_get(u32 index);
int
drm_driver_get_selected_index(void);
int
drm_driver_switch_by_id(int id);

#endif
