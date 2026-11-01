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

#ifndef KERNEL_API_INPUT_ABI_H
#define KERNEL_API_INPUT_ABI_H

#include <mlibc/mlibc.h>

#define	API_INPUT_TYPE_NONE		0
#define	API_INPUT_TYPE_KEYBOARD		1
#define	API_INPUT_TYPE_MOUSE		2

#define	API_INPUT_DEVICE_KEYBOARD0	1
#define	API_INPUT_DEVICE_MOUSE0		2

/* Absolute mouse coordinates use the inclusive range [0, 65535]. */
#define	API_INPUT_MOUSE_ABSOLUTE		0x00000010
#define	API_INPUT_ABSOLUTE_MAX		65535

#define	API_INPUT_FLAG_DROPPED		0x80000000

struct api_input_event {
	u64	timestamp;
	u64	seq;
	u32	type;
	u32	device;
	u32	flags;
	u32	lost;
	s32	x;
	s32	y;
	s32	dx;
	s32	dy;
	s32	dz;
	u32	buttons;
	u32	key;
	u32	raw;
	u32	mods;
	u32	ch;
};

#endif
