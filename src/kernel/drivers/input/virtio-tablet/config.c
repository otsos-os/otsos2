/* !DEFINES!

$define %func vt_query as function with args struct vt_state *st, u8 select, u8
	subsel, void *data, u32 capacity
$define %func vt_bit as function with args const u8 *bitmap, u16 code
$define %func vt_config_read as function with args struct vt_state *st

*/

/* !SPACE!

$space %internal vt_query
$space %export vt_bit
$space %export vt_config_read

*/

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

#include "tablet.h"
#include <mlibc/stdio.h>

static int
vt_query(struct vt_state *st, u8 select, u8 subsel, void *data, u32 capacity)
{
	u32 attempt;
	u8 selectors[2], size, before, after;

	selectors[0] = select;
	selectors[1] = subsel;
	for (attempt = 0; attempt < VT_CONFIG_RETRIES; attempt++) {
		if (virtio_hw_write_device_config(&st->hw, 0, selectors,
			    sizeof(selectors)) != 0) {
			return (-1);
		}
		before = virtio_hw_get_config_generation(&st->hw);
		if (virtio_hw_read_device_config(&st->hw, 2, &size, 1) != 0 ||
			size > VT_BITMAP_SIZE || size > capacity) {
			return (-1);
		}
		memset(data, 0, capacity);
		if (size != 0 && virtio_hw_read_device_config(&st->hw,
					 VT_CONFIG_DATA, data, size) != 0) {
			return (-1);
		}
		after = virtio_hw_get_config_generation(&st->hw);
		if (before == after) {
			return (size);
		}
	}
	return (-1);
}

int
vt_bit(const u8 *bitmap, u16 code)
{
	return (code < VT_BITMAP_SIZE * 8 &&
		(bitmap[code / 8] & (1u << (code % 8))) != 0);
}

int
vt_config_read(struct vt_state *st)
{
	struct vt_config *config;
	u32 type, axis;
	int length;
	u8 value;

	config = &st->config;
	memset(config, 0, sizeof(*config));
	if (vt_query(st, VT_CFG_NAME, 0, config->name, 128) < 0 ||
		vt_query(st, VT_CFG_SERIAL, 0, config->serial, 128) < 0 ||
		vt_query(st, VT_CFG_PROPERTIES, 0, config->properties,
			sizeof(config->properties)) < 0) {
		return (-1);
	}
	length = vt_query(st, VT_CFG_IDS, 0, &config->ids, sizeof(config->ids));
	if (length != 0 && length != sizeof(config->ids)) {
		return (-1);
	}
	for (type = 0; type < VT_EVENT_TYPES; type++) {
		if (vt_query(st, VT_CFG_EVENTS, (u8)type, config->events[type],
			    VT_BITMAP_SIZE) < 0) {
			return (-1);
		}
	}
	/* Capability matching excludes virtio keyboards, mice and multitouch. */
	if (!vt_bit(config->events[VT_EV_ABS], VT_ABS_X) ||
		!vt_bit(config->events[VT_EV_ABS], VT_ABS_Y)) {
		return (-1);
	}
	for (axis = 0; axis < 2; axis++) {
		length = vt_query(st, VT_CFG_ABSINFO, (u8)axis,
			&config->axes[axis], sizeof(config->axes[axis]));
		if (length != sizeof(config->axes[axis]) ||
			config->axes[axis].max <= config->axes[axis].min) {
			return (-1);
		}
	}
	value = VT_CFG_UNSET;
	if (virtio_hw_write_device_config(&st->hw, 0, &value, 1) != 0) {
		return (-1);
	}
	/* Selector writes themselves generate configuration notifications. */
	(void)virtio_hw_read_isr(&st->hw);
	st->generation = virtio_hw_get_config_generation(&st->hw);
	st->config_pending = 0;
	memcpy(st->info.axes, config->axes, sizeof(st->info.axes));
	st->info.ids = config->ids;
	memcpy(st->info.name, config->name, sizeof(st->info.name));
	memcpy(st->info.serial, config->serial, sizeof(st->info.serial));
	return (0);
}
