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
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type virtio_gpu_ctrl_hdr_t as packed struct with command header
$define %type virtio_gpu_resp_display_info_t as packed struct with display info
$define %type virtio_gpu_resource_create_2d_t as packed struct with create 2D
$define %type virtio_gpu_resource_unref_t as packed struct with unref
$define %type virtio_gpu_set_scanout_t as packed struct with set scanout
$define %type virtio_gpu_resource_flush_t as packed struct with flush
$define %type virtio_gpu_transfer_to_host_2d_t as packed struct with transfer
$define %type virtio_gpu_resource_attach_backing_t as packed struct with attach
	backing
$define %type virtio_gpu_mem_entry_t as packed struct with memory entry
$define %type virtio_gpu_resource_detach_backing_t as packed struct with detach
	backing
$define %type virtio_hw_t as struct with resolved transport state
$define %type virtio_vq_t as struct with virtqueue runtime state
$define %type virtio_gpu_cursor_t as packed cursor queue command

$define %func init_hdr as procedure with args virtio_gpu_ctrl_hdr_t *hdr, u32
	type
$define %func check_response as function with args virtio_gpu_ctrl_hdr_t *resp,
	u32 expected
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
$define %func virtio_gpu_cmd_cursor as function with args virtio_vq_t *vq, int
	update, u32 resource_id, u32 x, u32 y
$define %func virtio_gpu_cmd_attach_backing as function with args virtio_hw_t
	*hw, virtio_vq_t *vq, u32 resource_id, virtio_gpu_mem_entry_t *entries,
	u32 nr_entries
$define %func virtio_gpu_cmd_detach_backing as function with args virtio_hw_t
	*hw, virtio_vq_t *vq, u32 resource_id

*/

/* !SPACE!

$space %internal init_hdr
$space %internal check_response
$space %export virtio_gpu_cmd_get_display_info
$space %export virtio_gpu_cmd_get_edid
$space %export virtio_gpu_cmd_resource_create_2d
$space %export virtio_gpu_cmd_resource_unref
$space %export virtio_gpu_cmd_set_scanout
$space %export virtio_gpu_cmd_resource_flush
$space %export virtio_gpu_cmd_transfer_to_host_2d
$space %export virtio_gpu_cmd_cursor
$space %export virtio_gpu_cmd_attach_backing
$space %export virtio_gpu_cmd_detach_backing

*/

#include <kernel/drivers/video/card/virtio-gpu/virtio_gpu_cmds.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

static void
init_hdr(virtio_gpu_ctrl_hdr_t *hdr, u32 type)
{
	memset(hdr, 0, sizeof(*hdr));
	hdr->type = type;
}

static int
check_response(virtio_gpu_ctrl_hdr_t *resp, u32 expected)
{
	if (resp->type == expected) {
		return (0);
	}
	drivers_log("[VIRTIO_GPU] response type 0x%x "
		    "(expected 0x%x)\n",
		resp->type, expected);
	return (-1);
}

int
virtio_gpu_cmd_get_display_info(virtio_hw_t *hw, virtio_vq_t *vq,
	virtio_gpu_resp_display_info_t *info)
{
	virtio_gpu_ctrl_hdr_t	req;
	int			rc;

	init_hdr(&req, VIRTIO_GPU_CMD_GET_DISPLAY_INFO);
	memset(info, 0, sizeof(*info));
	rc = virtio_vq_send_recv(vq, &req, sizeof(req), info, sizeof(*info));
	if (rc != 0) {
		return (-1);
	}
	return (check_response(&info->hdr, VIRTIO_GPU_RESP_OK_DISPLAY_INFO));
}

int
virtio_gpu_cmd_get_edid(virtio_hw_t *hw, virtio_vq_t *vq, u32 scanout,
	virtio_gpu_resp_edid_t *edid)
{
	virtio_gpu_get_edid_t	req;
	int			rc;

	if (!edid) {
		return (-1);
	}
	init_hdr(&req.hdr, VIRTIO_GPU_CMD_GET_EDID);
	req.scanout = scanout;
	req.padding = 0;
	memset(edid, 0, sizeof(*edid));
	rc = virtio_vq_send_recv(vq, &req, sizeof(req), edid, sizeof(*edid));
	if (rc != 0) {
		return (-1);
	}
	if (check_response(&edid->hdr, VIRTIO_GPU_RESP_OK_EDID) != 0) {
		return (-1);
	}
	if (edid->size > VIRTIO_GPU_MAX_EDID) {
		edid->size = VIRTIO_GPU_MAX_EDID;
	}
	return (0);
}

int
virtio_gpu_cmd_resource_create_2d(virtio_hw_t *hw, virtio_vq_t *vq,
	u32 resource_id, u32 format, u32 width, u32 height)
{
	virtio_gpu_resource_create_2d_t	req;
	virtio_gpu_ctrl_hdr_t		resp;
	int				rc;

	init_hdr(&req.hdr, VIRTIO_GPU_CMD_RESOURCE_CREATE_2D);
	req.resource_id = resource_id;
	req.format = format;
	req.width = width;
	req.height = height;

	memset(&resp, 0, sizeof(resp));
	rc = virtio_vq_send_recv(vq, &req, sizeof(req), &resp, sizeof(resp));
	if (rc != 0) {
		return (-1);
	}
	return (check_response(&resp, VIRTIO_GPU_RESP_OK_NODATA));
}

int
virtio_gpu_cmd_resource_unref(virtio_hw_t *hw, virtio_vq_t *vq, u32 resource_id)
{
	virtio_gpu_resource_unref_t	req;
	virtio_gpu_ctrl_hdr_t		resp;
	int				rc;

	init_hdr(&req.hdr, VIRTIO_GPU_CMD_RESOURCE_UNREF);
	req.resource_id = resource_id;
	req.padding = 0;

	memset(&resp, 0, sizeof(resp));
	rc = virtio_vq_send_recv(vq, &req, sizeof(req), &resp, sizeof(resp));
	if (rc != 0) {
		return (-1);
	}
	return (check_response(&resp, VIRTIO_GPU_RESP_OK_NODATA));
}

int
virtio_gpu_cmd_set_scanout(virtio_hw_t *hw, virtio_vq_t *vq, u32 scanout_id,
	u32 resource_id, u32 x, u32 y, u32 width, u32 height)
{
	virtio_gpu_set_scanout_t	req;
	virtio_gpu_ctrl_hdr_t		resp;
	int				rc;

	init_hdr(&req.hdr, VIRTIO_GPU_CMD_SET_SCANOUT);
	req.r.x = x;
	req.r.y = y;
	req.r.width = width;
	req.r.height = height;
	req.scanout_id = scanout_id;
	req.resource_id = resource_id;

	memset(&resp, 0, sizeof(resp));
	rc = virtio_vq_send_recv(vq, &req, sizeof(req), &resp, sizeof(resp));
	if (rc != 0) {
		return (-1);
	}
	return (check_response(&resp, VIRTIO_GPU_RESP_OK_NODATA));
}

int
virtio_gpu_cmd_resource_flush(virtio_hw_t *hw, virtio_vq_t *vq, u32 resource_id,
	u32 x, u32 y, u32 width, u32 height)
{
	virtio_gpu_resource_flush_t	req;
	virtio_gpu_ctrl_hdr_t		resp;
	int				rc;

	init_hdr(&req.hdr, VIRTIO_GPU_CMD_RESOURCE_FLUSH);
	req.r.x = x;
	req.r.y = y;
	req.r.width = width;
	req.r.height = height;
	req.resource_id = resource_id;
	req.padding = 0;

	memset(&resp, 0, sizeof(resp));
	rc = virtio_vq_send_recv(vq, &req, sizeof(req), &resp, sizeof(resp));
	if (rc != 0) {
		return (-1);
	}
	return (check_response(&resp, VIRTIO_GPU_RESP_OK_NODATA));
}

int
virtio_gpu_cmd_transfer_to_host_2d(virtio_hw_t *hw, virtio_vq_t *vq,
	u32 resource_id, u32 x, u32 y, u32 width, u32 height, u64 offset)
{
	virtio_gpu_transfer_to_host_2d_t	req;
	virtio_gpu_ctrl_hdr_t			resp;
	static u64				fence_id;
	int					rc;

	init_hdr(&req.hdr, VIRTIO_GPU_CMD_TRANSFER_TO_HOST_2D);
	req.hdr.flags = VIRTIO_GPU_FLAG_FENCE;
	req.hdr.fence_id = ++fence_id;
	req.r.x = x;
	req.r.y = y;
	req.r.width = width;
	req.r.height = height;
	req.offset = offset;
	req.resource_id = resource_id;
	req.padding = 0;

	memset(&resp, 0, sizeof(resp));
	rc = virtio_vq_send_recv(vq, &req, sizeof(req), &resp, sizeof(resp));
	if (rc != 0) {
		return (-1);
	}
	if (!(resp.flags & VIRTIO_GPU_FLAG_FENCE) ||
		resp.fence_id != req.hdr.fence_id) {
		return (-1);
	}
	return (check_response(&resp, VIRTIO_GPU_RESP_OK_NODATA));
}

int
virtio_gpu_cmd_cursor(virtio_vq_t *vq, int update, u32 resource_id, u32 x,
	u32 y)
{
	virtio_gpu_cursor_t req;
	u16 head, used;

	/* Cursorq has one readable descriptor and no response descriptor. */
	if (!vq || !vq->hw) {
		return (-1);
	}
	if (vq->num_free != vq->size) {
		used = virtio_vq_poll(vq);
		if (used == (u16)-1) {
			return (-1);
		}
		virtio_vq_free_chain(vq, used);
	}
	memset(&req, 0, sizeof(req));
	req.hdr.type = update ? VIRTIO_GPU_CMD_UPDATE_CURSOR
			      : VIRTIO_GPU_CMD_MOVE_CURSOR;
	req.resource_id = resource_id;
	req.x = x;
	req.y = y;
	head = virtio_vq_alloc_chain(vq, 1);
	if (head == (u16)-1) {
		return (-1);
	}
	memcpy(vq->dma_cmd, &req, sizeof(req));
	virtio_vq_set_desc(vq, head, vq->dma_cmd_phys, sizeof(req), 0, 0);
	virtio_vq_kick(vq, head);
	virtio_hw_notify_queue(vq->hw, vq->queue_index);
	used = virtio_vq_poll(vq);
	if (used != head) {
		/* Retain DMA and descriptors until the device releases them. */
		return (-1);
	}
	virtio_vq_free_chain(vq, head);
	return (0);
}

int
virtio_gpu_cmd_attach_backing(virtio_hw_t *hw, virtio_vq_t *vq, u32 resource_id,
	virtio_gpu_mem_entry_t *entries, u32 nr_entries)
{
	u32					cmd_size;
	u8					*cmd_buf;
	virtio_gpu_resource_attach_backing_t	*cmd;
	virtio_gpu_mem_entry_t			*ents;
	virtio_gpu_ctrl_hdr_t			resp;
	int					rc;

	if (!entries || nr_entries == 0) {
		return (-1);
	}

	cmd_size = sizeof(virtio_gpu_resource_attach_backing_t) +
		   nr_entries * sizeof(virtio_gpu_mem_entry_t);
	cmd_buf = (u8 *)kmem_alloc(cmd_size);
	if (!cmd_buf) {
		return (-1);
	}

	cmd = (virtio_gpu_resource_attach_backing_t *)cmd_buf;
	init_hdr(&cmd->hdr, VIRTIO_GPU_CMD_RESOURCE_ATTACH_BACKING);
	cmd->resource_id = resource_id;
	cmd->nr_entries = nr_entries;

	ents = (virtio_gpu_mem_entry_t
			*)(cmd_buf +
			   sizeof(virtio_gpu_resource_attach_backing_t));
	memcpy(ents, entries, nr_entries * sizeof(virtio_gpu_mem_entry_t));

	memset(&resp, 0, sizeof(resp));
	rc = virtio_vq_send_recv(vq, cmd_buf, cmd_size, &resp, sizeof(resp));

	kmem_free(cmd_buf);
	if (rc != 0) {
		return (-1);
	}
	return (check_response(&resp, VIRTIO_GPU_RESP_OK_NODATA));
}

int
virtio_gpu_cmd_detach_backing(virtio_hw_t *hw, virtio_vq_t *vq, u32 resource_id)
{
	virtio_gpu_resource_detach_backing_t	req;
	virtio_gpu_ctrl_hdr_t			resp;
	int					rc;

	init_hdr(&req.hdr, VIRTIO_GPU_CMD_RESOURCE_DETACH_BACKING);
	req.resource_id = resource_id;
	req.padding = 0;

	memset(&resp, 0, sizeof(resp));
	rc = virtio_vq_send_recv(vq, &req, sizeof(req), &resp, sizeof(resp));
	if (rc != 0) {
		return (-1);
	}
	return (check_response(&resp, VIRTIO_GPU_RESP_OK_NODATA));
}
