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

$const AC97_* as AC-link codec registers
$const AC97_POLL_LIMIT as upper bound when the clock or device stops

*/

/* !SPACE!

$space %export AC97_* register definitions

*/

#ifndef KERNEL_DRIVERS_AUDIO_AC97_REG_H
#define KERNEL_DRIVERS_AUDIO_AC97_REG_H

#define AC97_CODEC_RESET	0x00
#define AC97_MASTER		0x02
#define AC97_HEADPHONE		0x04
#define AC97_MONO		0x06
#define AC97_MIC		0x0e
#define AC97_LINE		0x10
#define AC97_CD			0x12
#define AC97_VIDEO		0x14
#define AC97_AUX		0x16
#define AC97_PCM		0x18
#define AC97_REC_SELECT		0x1a
#define AC97_REC_GAIN		0x1c
#define AC97_GENERAL		0x20
#define AC97_POWER		0x26
#define AC97_EXT_ID		0x28
#define AC97_EXT_STATUS		0x2a
#define AC97_DAC_RATE		0x2c
#define AC97_ADC_RATE		0x32
#define AC97_VENDOR1		0x7c
#define AC97_VENDOR2		0x7e
#define AC97_EXT_VRA		0x0001
#define AC97_MUTE		0x8000
#define AC97_MIC_BOOST		0x0040
#define AC97_CAP_HEADPHONE	0x0010
#define AC97_SOURCE_MIC		0
#define AC97_SOURCE_LINE	4
#define AC97_SOURCE_MIX		5
#define AC97_POLL_LIMIT		4000000U

#endif
