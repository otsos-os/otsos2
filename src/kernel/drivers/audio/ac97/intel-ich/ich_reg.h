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

$const ICH_* as Intel ICH bus-master registers
$const ICH_BDL_COUNT as descriptors in a bounded cyclic DMA list
$const ICH_PERIOD_BYTES as bytes in one descriptor
$const ICH_BUFFER_BYTES as bytes in one complete DMA ring

*/

/* !SPACE!

$space %export ICH_* register definitions and stream geometry

*/

#ifndef KERNEL_DRIVERS_AUDIO_ICH_REG_H
#define KERNEL_DRIVERS_AUDIO_ICH_REG_H

#define ICH_NAM_SIZE		0x100
#define ICH_NABM_SIZE		0x40
#define ICH_PCM_IN		0x00
#define ICH_PCM_OUT		0x10
#define ICH_MIC_IN		0x20
#define ICH_BDBAR		0x00
#define ICH_CIV			0x04
#define ICH_LVI			0x05
#define ICH_SR			0x06
#define ICH_PICB		0x08
#define ICH_CR			0x0b
#define ICH_GLOB_CNT		0x2c
#define ICH_GLOB_STA		0x30
#define ICH_CAS			0x34
#define ICH_CR_RUN		0x01
#define ICH_CR_RESET		0x02
#define ICH_CR_LVBIE		0x04
#define ICH_CR_FEIE		0x08
#define ICH_CR_IOCE		0x10
#define ICH_SR_DCH		0x01
#define ICH_SR_CELV		0x02
#define ICH_SR_LVBCI		0x04
#define ICH_SR_BCIS		0x08
#define ICH_SR_FIFOE		0x10
#define ICH_SR_ACK		0x1c
#define ICH_GC_COLD		0x00000002U
#define ICH_GC_WARM		0x00000004U
#define ICH_GC_SHUTOFF		0x00000008U
#define ICH_GC_CHANNELS		0x00300000U
#define ICH_GC_PCM20		0x00400000U
#define ICH_GS_READY		0x00000100U
#define ICH_GS_READ_ERROR	0x00008000U
#define ICH_BD_IOC		0x8000
#define ICH_BD_BUP		0x4000
#define ICH_BDL_COUNT		32U
#define ICH_PERIOD_BYTES	2048U
#define ICH_BUFFER_BYTES	(ICH_BDL_COUNT * ICH_PERIOD_BYTES)

#endif
