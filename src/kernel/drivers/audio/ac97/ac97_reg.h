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

$const AC97_* as Intel ICH bus-master and primary AC-link codec registers
$const AC97_BDL_COUNT as descriptors in a bounded cyclic DMA list
$const AC97_PERIOD_BYTES as bytes in one descriptor
$const AC97_BUFFER_BYTES as bytes in one complete DMA ring
$const AC97_POLL_LIMIT as upper bound when the clock or device stops

*/

/* !SPACE!

$space %export AC97_* register definitions and stream geometry

*/

#ifndef KERNEL_DRIVERS_AUDIO_AC97_REG_H
#define KERNEL_DRIVERS_AUDIO_AC97_REG_H

/* Intel ICH native bus-master registers, not a generic PCI audio layout. */
#define AC97_NAM_SIZE		0x100
#define AC97_NABM_SIZE		0x40
#define AC97_PCM_IN		0x00
#define AC97_PCM_OUT		0x10
#define AC97_MIC_IN		0x20
#define AC97_BDBAR		0x00
#define AC97_CIV		0x04
#define AC97_LVI		0x05
#define AC97_SR			0x06
#define AC97_PICB		0x08
#define AC97_CR			0x0b
#define AC97_GLOB_CNT		0x2c
#define AC97_GLOB_STA		0x30
#define AC97_CAS		0x34
#define AC97_CR_RUN		0x01
#define AC97_CR_RESET		0x02
#define AC97_CR_LVBIE		0x04
#define AC97_CR_FEIE		0x08
#define AC97_CR_IOCE		0x10
#define AC97_SR_DCH		0x01
#define AC97_SR_CELV		0x02
#define AC97_SR_LVBCI		0x04
#define AC97_SR_BCIS		0x08
#define AC97_SR_FIFOE		0x10
#define AC97_SR_ACK		0x1c
#define AC97_GC_COLD		0x00000002U
#define AC97_GC_WARM		0x00000004U
#define AC97_GC_SHUTOFF		0x00000008U
#define AC97_GC_CHANNELS	0x00300000U
#define AC97_GC_PCM20		0x00400000U
#define AC97_GS_READY		0x00000100U
#define AC97_GS_READ_ERROR	0x00008000U
#define AC97_BD_IOC		0x8000
#define AC97_BD_BUP		0x4000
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
#define AC97_BDL_COUNT		32U
#define AC97_PERIOD_BYTES	2048U
#define AC97_BUFFER_BYTES	(AC97_BDL_COUNT * AC97_PERIOD_BYTES)
#define AC97_POLL_LIMIT		4000000U

#endif
