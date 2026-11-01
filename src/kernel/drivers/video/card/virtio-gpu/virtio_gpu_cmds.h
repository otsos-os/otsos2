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

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type virtio_gpu_ctrl_hdr_t as packed struct with command header
$define %type virtio_gpu_rect_t as packed struct with rectangle
$define %type virtio_gpu_resp_display_info_t as packed struct with display info
	response
$define %type virtio_gpu_resource_create_2d_t as packed struct with create 2D
	command
$define %type virtio_gpu_resource_unref_t as packed struct with unref command
$define %type virtio_gpu_set_scanout_t as packed struct with set scanout command
$define %type virtio_gpu_resource_flush_t as packed struct with flush command
$define %type virtio_gpu_transfer_to_host_2d_t as packed struct with transfer
	command
$define %type virtio_gpu_resource_attach_backing_t as packed struct with attach
	backing command
$define %type virtio_gpu_mem_entry_t as packed struct with memory entry
$define %type virtio_gpu_resource_detach_backing_t as packed struct with detach
	backing command
$define %type virtio_hw_t as struct with resolved transport state
$define %type virtio_vq_t as struct with virtqueue runtime state
$define %type virtio_gpu_cursor_t as packed cursor queue command

$define %func virtio_gpu_cmd_get_display_info as function with args virtio_hw_t
	*hw, virtio_vq_t *vq, virtio_gpu_resp_display_info_t *info
$define %func virtio_gpu_cmd_get_edid as function with args virtio_hw_t *hw,
	virtio_vq_t *vq, u32 scanout, virtio_gpu_resp_edid_t *edid
$define %func virtio_gpu_cmd_resource_create_2d as function with args
	virtio_hw_t *hw, virtio_vq_t *vq, u32 resource_id, u32 format, u32
	width, u32 height
$define %func virtio_gpu_cmd_resource_unref as function with args virtio_hw_t
	*hw, virtio_vq_t *vq, u32 resource_id
$define %func virtio_gpu_cmd_set_scanout as function with args virtio_hw_t *hw,
	virtio_vq_t *vq, u32 scanout_id, u32 resource_id, u32 x, u32 y, u32
	width, u32 height
$define %func virtio_gpu_cmd_resource_flush as function with args virtio_hw_t
	*hw, virtio_vq_t *vq, u32 resource_id, u32 x, u32 y, u32 width, u32
	height
$define %func virtio_gpu_cmd_transfer_to_host_2d as function with args
	virtio_hw_t *hw, virtio_vq_t *vq, u32 resource_id, u32 x, u32 y, u32
	width, u32 height, u64 offset
$define %func virtio_gpu_cmd_attach_backing as function with args virtio_hw_t
	*hw, virtio_vq_t *vq, u32 resource_id, virtio_gpu_mem_entry_t *entries,
	u32 nr_entries
$define %func virtio_gpu_cmd_detach_backing as function with args virtio_hw_t
	*hw, virtio_vq_t *vq, u32 resource_id
$define %func virtio_gpu_cmd_cursor as function with args virtio_vq_t *vq, int
	update, u32 resource_id, u32 x, u32 y

*/

/* !SPACE!

$space %export virtio_gpu_cmd_get_display_info
$space %export virtio_gpu_cmd_get_edid
$space %export virtio_gpu_cmd_resource_create_2d
$space %export virtio_gpu_cmd_resource_unref
$space %export virtio_gpu_cmd_set_scanout
$space %export virtio_gpu_cmd_resource_flush
$space %export virtio_gpu_cmd_transfer_to_host_2d
$space %export virtio_gpu_cmd_attach_backing
$space %export virtio_gpu_cmd_detach_backing
$space %export virtio_gpu_cmd_cursor

*/

#ifndef VIRTIO_GPU_CMDS_H
#define VIRTIO_GPU_CMDS_H

#include <mlibc/mlibc.h>

#define	VIRTIO_GPU_CMD_GET_DISPLAY_INFO		0x0100
#define	VIRTIO_GPU_CMD_RESOURCE_CREATE_2D	0x0101
#define	VIRTIO_GPU_CMD_RESOURCE_UNREF		0x0102
#define	VIRTIO_GPU_CMD_SET_SCANOUT		0x0103
#define	VIRTIO_GPU_CMD_RESOURCE_FLUSH		0x0104
#define	VIRTIO_GPU_CMD_TRANSFER_TO_HOST_2D	0x0105
#define	VIRTIO_GPU_CMD_RESOURCE_ATTACH_BACKING	0x0106
#define	VIRTIO_GPU_CMD_RESOURCE_DETACH_BACKING	0x107
#define	VIRTIO_GPU_CMD_GET_EDID			0x010a

#define	VIRTIO_GPU_CMD_UPDATE_CURSOR		0x0300
#define	VIRTIO_GPU_CMD_MOVE_CURSOR		0x0301

#define	VIRTIO_GPU_RESP_OK_NODATA		0x1100
#define	VIRTIO_GPU_RESP_OK_DISPLAY_INFO		0x1101
#define	VIRTIO_GPU_RESP_OK_EDID			0x1104

#define	VIRTIO_GPU_RESP_ERR_UNSPEC		0x1200
#define	VIRTIO_GPU_RESP_ERR_OUT_OF_MEMORY	0x1201
#define	VIRTIO_GPU_RESP_ERR_INVALID_SCANOUT_ID	0x1202
#define	VIRTIO_GPU_RESP_ERR_INVALID_RESOURCE_ID	0x1203
#define	VIRTIO_GPU_RESP_ERR_INVALID_CONTEXT_ID	0x1204
#define	VIRTIO_GPU_RESP_ERR_INVALID_PARAMETER	0x1205

#define	VIRTIO_GPU_FLAG_FENCE	1

#define	VIRTIO_GPU_FORMAT_B8G8R8A8_UNORM	1
#define	VIRTIO_GPU_FORMAT_B8G8R8X8_UNORM	2
#define	VIRTIO_GPU_FORMAT_A8R8G8B8_UNORM	3
#define	VIRTIO_GPU_FORMAT_X8R8G8B8_UNORM	4
#define	VIRTIO_GPU_FORMAT_R8G8B8A8_UNORM	67

#define	VIRTIO_GPU_MAX_SCANOUTS	16
#define	VIRTIO_GPU_MAX_EDID	1024

typedef struct {
	u32	type;
	u32	flags;
	u64	fence_id;
	u32	ctx_id;
	u8	ring_idx;
	u8	padding[3];
} __attribute__((packed)) virtio_gpu_ctrl_hdr_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t hdr;
	u32 scanout_id, x, y, position_padding;
	u32 resource_id, hot_x, hot_y, padding;
} __attribute__((packed)) virtio_gpu_cursor_t;

typedef struct {
	u32	x;
	u32	y;
	u32	width;
	u32	height;
} __attribute__((packed)) virtio_gpu_rect_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t	hdr;
	u32			scanout;
	u32			padding;
} __attribute__((packed)) virtio_gpu_get_edid_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t	hdr;
	struct {
		virtio_gpu_rect_t	r;
		u32			enabled;
		u32			flags;
	} pmodes[VIRTIO_GPU_MAX_SCANOUTS];
} __attribute__((packed)) virtio_gpu_resp_display_info_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t	hdr;
	u32			size;
	u32			padding;
	u8			edid[VIRTIO_GPU_MAX_EDID];
} __attribute__((packed)) virtio_gpu_resp_edid_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t	hdr;
	u32			resource_id;
	u32			format;
	u32			width;
	u32			height;
} __attribute__((packed)) virtio_gpu_resource_create_2d_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t	hdr;
	u32			resource_id;
	u32			padding;
} __attribute__((packed)) virtio_gpu_resource_unref_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t	hdr;
	virtio_gpu_rect_t	r;
	u32			scanout_id;
	u32			resource_id;
} __attribute__((packed)) virtio_gpu_set_scanout_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t	hdr;
	virtio_gpu_rect_t	r;
	u32			resource_id;
	u32			padding;
} __attribute__((packed)) virtio_gpu_resource_flush_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t	hdr;
	virtio_gpu_rect_t	r;
	u64			offset;
	u32			resource_id;
	u32			padding;
} __attribute__((packed)) virtio_gpu_transfer_to_host_2d_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t	hdr;
	u32			resource_id;
	u32			nr_entries;
} __attribute__((packed)) virtio_gpu_resource_attach_backing_t;

typedef struct {
	u64	addr;
	u32	length;
	u32	padding;
} __attribute__((packed)) virtio_gpu_mem_entry_t;

typedef struct {
	virtio_gpu_ctrl_hdr_t	hdr;
	u32			resource_id;
	u32			padding;
} __attribute__((packed)) virtio_gpu_resource_detach_backing_t;

#include <kernel/drivers/virtio/virtio_hw.h>
#include <kernel/drivers/virtio/virtio_queue.h>

int
virtio_gpu_cmd_get_display_info(virtio_hw_t *hw, virtio_vq_t *vq,
	virtio_gpu_resp_display_info_t *info);
int
virtio_gpu_cmd_get_edid(virtio_hw_t *hw, virtio_vq_t *vq, u32 scanout,
	virtio_gpu_resp_edid_t *edid);
int
virtio_gpu_cmd_resource_create_2d(virtio_hw_t *hw, virtio_vq_t *vq,
	u32 resource_id, u32 format, u32 width, u32 height);
int
virtio_gpu_cmd_resource_unref(virtio_hw_t *hw, virtio_vq_t *vq,
	u32 resource_id);
int
virtio_gpu_cmd_set_scanout(virtio_hw_t *hw, virtio_vq_t *vq, u32 scanout_id,
	u32 resource_id, u32 x, u32 y, u32 width, u32 height);
int
virtio_gpu_cmd_resource_flush(virtio_hw_t *hw, virtio_vq_t *vq, u32 resource_id,
	u32 x, u32 y, u32 width, u32 height);
int
virtio_gpu_cmd_transfer_to_host_2d(virtio_hw_t *hw, virtio_vq_t *vq,
	u32 resource_id, u32 x, u32 y, u32 width, u32 height, u64 offset);
int
virtio_gpu_cmd_attach_backing(virtio_hw_t *hw, virtio_vq_t *vq, u32 resource_id,
	virtio_gpu_mem_entry_t *entries, u32 nr_entries);
int
virtio_gpu_cmd_detach_backing(virtio_hw_t *hw, virtio_vq_t *vq,
	u32 resource_id);
int
virtio_gpu_cmd_cursor(virtio_vq_t *vq, int update, u32 resource_id, u32 x,
	u32 y);

#endif
