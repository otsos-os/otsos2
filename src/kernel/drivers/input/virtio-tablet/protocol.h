/* !DEFINES!
$define %type vt_event as virtio-input wire event
$define %type vt_absinfo as device absolute axis range and resolution
$define %type vt_devids as device bus, vendor, product and version
*/
/* !SPACE!
$space %export vt_event, vt_absinfo, vt_devids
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

#ifndef VIRTIO_TABLET_PROTOCOL_H
#define VIRTIO_TABLET_PROTOCOL_H

#include <mlibc/mlibc.h>

#define VT_PCI_DEVICE	0x1052
#define VT_EVENTQ	0
#define VT_STATUSQ	1
#define VT_QUEUE_MAX	256
#define VT_BITMAP_SIZE	128
#define VT_EVENT_TYPES	32
#define VT_CONFIG_DATA	8
#define VT_CONFIG_RETRIES 8

#define VT_CFG_UNSET	0x00
#define VT_CFG_NAME	0x01
#define VT_CFG_SERIAL	0x02
#define VT_CFG_IDS	0x03
#define VT_CFG_PROPERTIES 0x10
#define VT_CFG_EVENTS	0x11
#define VT_CFG_ABSINFO	0x12

#define VT_EV_SYN	0
#define VT_EV_KEY	1
#define VT_EV_REL	2
#define VT_EV_ABS	3
#define VT_EV_MSC	4
#define VT_EV_LED	17
#define VT_EV_SND	18
#define VT_SYN_REPORT	0
#define VT_SYN_DROPPED	3
#define VT_ABS_X		0
#define VT_ABS_Y		1
#define VT_REL_HWHEEL	6
#define VT_REL_WHEEL	8
#define VT_REL_WHEEL_HI_RES 11
#define VT_BTN_LEFT	0x110
#define VT_BTN_RIGHT	0x111
#define VT_BTN_MIDDLE	0x112
#define VT_BTN_SIDE	0x113
#define VT_BTN_EXTRA	0x114
#define VT_BTN_FORWARD	0x115
#define VT_BTN_BACK	0x116
#define VT_BTN_TOUCH	0x14a
#define VT_BTN_GEAR_DOWN	0x150
#define VT_BTN_GEAR_UP	0x151

struct vt_event {
	u16 type, code;
	s32 value;
} __attribute__((packed));

struct vt_absinfo {
	s32 min, max;
	u32 fuzz, flat, resolution;
} __attribute__((packed));

struct vt_devids {
	u16 bustype, vendor, product, version;
} __attribute__((packed));

_Static_assert(sizeof(struct vt_event) == 8, "virtio-input event size");
_Static_assert(sizeof(struct vt_absinfo) == 20, "virtio-input axis size");

#endif
