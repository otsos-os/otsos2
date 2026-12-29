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

$define %type ac97_codec_t as codec capabilities and register transport
$define %func ac97_now_us as function with args void
$define %func ac97_delay as function with args u32 us
$define %func ac97_codec_init as function with args ac97_codec_t *
$define %func ac97_codec_select_input as function with args ac97_codec_t *,
	u16
$define %func ac97_codec_rate as function with args ac97_codec_t *, u32,
	u32, u32
$define %func ac97_mixer_get as function with args ac97_codec_t *,
	pc_mixer_control_t *
$define %func ac97_mixer_set as function with args ac97_codec_t *,
	const pc_mixer_control_t *

*/

/* !SPACE!

$space %export ac97_codec_t, ac97_now_us, ac97_delay
$space %export ac97_codec_select_input
$space %export ac97_codec_init, ac97_codec_rate, ac97_mixer_get, ac97_mixer_set

*/

#ifndef KERNEL_DRIVERS_AUDIO_AC97_H
#define KERNEL_DRIVERS_AUDIO_AC97_H

#include <kernel/audio/portcls/pcminiport.h>
#include <kernel/drivers/audio/ac97/ac97_reg.h>

typedef struct ac97_codec {
	void *ctx;
	const char *name;
	int (*read)(void *, u16, u16 *);
	int (*write)(void *, u16, u16);
	u32 codec_id;
	u16 codec_caps;
	u16 extended;
	u16 master_mask;
} ac97_codec_t;

u64 ac97_now_us(void);
int ac97_delay(u32 us);
int ac97_codec_init(ac97_codec_t *codec);
int ac97_codec_select_input(ac97_codec_t *codec, u16 source);
int ac97_codec_rate(ac97_codec_t *codec, u32 flow, u32 rate, u32 peer_rate);
int ac97_mixer_get(ac97_codec_t *codec, pc_mixer_control_t *control);
int ac97_mixer_set(ac97_codec_t *codec, const pc_mixer_control_t *control);

#endif
