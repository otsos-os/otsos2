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

/* !DEFINES!

$define %type drm_driver_t as struct with DRM driver vtable

$define %func drm_virtio_gpu_driver_get as function with args void
$define %func drm_virtio_gpu_pci_register as function with args void
$define %func drm_virtio_gpu_is_ready as function with args void
$define %func drm_virtio_gpu_display_init as function with args void
$define %func drm_virtio_gpu_display_shutdown as procedure with args void

*/

/* !SPACE!

$space %export drm_virtio_gpu_driver_get
$space %export drm_virtio_gpu_pci_register
$space %export drm_virtio_gpu_is_ready
$space %export drm_virtio_gpu_display_init
$space %export drm_virtio_gpu_display_shutdown

*/

#ifndef DRM_VIRTIO_GPU_H
#define DRM_VIRTIO_GPU_H

#include <drm/drm.h>

const drm_driver_t *
drm_virtio_gpu_driver_get(void);
int
drm_virtio_gpu_pci_register(void);
int
drm_virtio_gpu_is_ready(void);
int
drm_virtio_gpu_display_init(void);
void
drm_virtio_gpu_display_shutdown(void);

#endif
