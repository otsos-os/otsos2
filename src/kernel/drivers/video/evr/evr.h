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

/* !DEFINES!

$define %type evr_surface_t as bounded raw pixel memory and physical geometry
$define %type evr_damage_t as raw damaged pixel region
$define %type evr_backend_t as prepared allocation free emergency callbacks
$define %type evr_lease_t as nonwaiting display writer and backend snapshot

$define %func evr_is_ready as function with args void
$define %func evr_is_active as function with args void
$define %func evr_get_width as function with args void
$define %func evr_get_height as function with args void
$define %func evr_surface_info as function with args evr_surface_t *surface
$define %func evr_surface_validate as function with args const
	evr_surface_t *surface
$define %func evr_acquire as function with args evr_lease_t *lease, u32 flags
$define %func evr_present as function with args evr_lease_t *lease,
	const evr_damage_t *damage
$define %func evr_release as procedure with args evr_lease_t *lease
$define %func evr_handoff as procedure with args void
$define %func evr_boot_is_visible as function with args void
$define %func evr_boot_visibility_lost as procedure with args void
$define %func evr_emergency_register as function with args const
	evr_backend_t *backend
$define %func evr_emergency_unregister as procedure with args const
	evr_backend_t *backend

*/

/* !SPACE!

$space %export evr_is_ready
$space %export evr_is_active
$space %export evr_get_width
$space %export evr_get_height
$space %export evr_surface_info
$space %export evr_surface_validate
$space %export evr_acquire
$space %export evr_present
$space %export evr_release
$space %export evr_handoff
$space %export evr_boot_is_visible
$space %export evr_boot_visibility_lost
$space %export evr_emergency_register
$space %export evr_emergency_unregister

*/


#ifndef KERNEL_DRIVERS_VIDEO_EVR_EVR_H
#define KERNEL_DRIVERS_VIDEO_EVR_EVR_H

#include <mlibc/mlibc.h>

#define EVR_OK 0
#define EVR_ERR_INVAL -1
#define EVR_ERR_NODEV -2
#define EVR_ERR_BUSY -3
#define EVR_ERR_STALE -4
#define EVR_ERR_NOT_VISIBLE -5
#define EVR_ERR_PRESENT -6
#define EVR_ACQUIRE_EMERGENCY 0x01U

typedef struct evr_surface {
	volatile u8 *pixels;
	u64 size, physical;
	u32 width, height, pitch;
	u32 red_mask, green_mask, blue_mask;
	u8 bpp;
} evr_surface_t;

typedef struct evr_damage {
	u32 x, y, width, height;
} evr_damage_t;

/*
 * The backend and its cookie have permanent lifetime. Registration occurs
 * after ordinary preparation of every mapping, resource and descriptor.
 * Acquire establishes visible scanout. Present publishes pixel damage.
 * Both callbacks must be allocation/lock/IRQ independent and bounded; a
 * failure returns EVR_ERR_PRESENT instead of claiming the output is visible.
 */
typedef struct evr_backend {
	int (*acquire)(void *cookie, evr_surface_t *surface);
	int (*present)(void *cookie, const evr_surface_t *surface,
		const evr_damage_t *damage);
	void *cookie;
} evr_backend_t;

typedef struct evr_lease {
	evr_surface_t surface;
	const evr_backend_t *backend;
	u32 token, emergency, visible;
} evr_lease_t;

int
evr_is_ready(void);
int
evr_is_active(void);
int
evr_get_width(void);
int
evr_get_height(void);
int
evr_surface_info(evr_surface_t *surface);
int
evr_surface_validate(const evr_surface_t *surface);
int
evr_acquire(evr_lease_t *lease, u32 flags);
int
evr_present(evr_lease_t *lease, const evr_damage_t *damage);
void
evr_release(evr_lease_t *lease);
void
evr_handoff(void);
int
evr_boot_is_visible(void);
void
evr_boot_visibility_lost(void);
int
evr_emergency_register(const evr_backend_t *backend);
void
evr_emergency_unregister(const evr_backend_t *backend);

/*
 * Boot memory and geometry remain valid after handoff. Normal acquire is a
 * nonwaiting single-writer lease. Emergency acquire permanently revokes that
 * lease and never waits for a writer. The caller must first quiesce other
 * CPUs and must never resume ordinary display operations after takeover.
 * The firmware surface is used only while its scanout visibility is known.
 */

#endif
