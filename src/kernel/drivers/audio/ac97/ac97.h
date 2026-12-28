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

$define %type ac97_window_t as one resource-backed I/O or MMIO register window
$define %type ac97_bd_t as eight-byte Intel ICH bus-master descriptor
$define %type ac97_stream_t as DMA buffers, engine state and byte cursor
$define %type ac97_endpoint_t as directional miniport and streaming pin
$define %type ac97_softc_t as PCI controller, codec and duplex engines
$define %func ac97_read8 as function with args ac97_window_t *w, u32 off
$define %func ac97_read16 as function with args ac97_window_t *w, u32 off
$define %func ac97_read32 as function with args ac97_window_t *w, u32 off
$define %func ac97_write8 as procedure with args ac97_window_t *w, u32 off, u8
	value
$define %func ac97_write16 as procedure with args ac97_window_t *w, u32 off,
	u16 value
$define %func ac97_write32 as procedure with args ac97_window_t *w, u32 off,
	u32 value
$define %func ac97_now_us as function with args void
$define %func ac97_delay as function with args u32 us
$define %func ac97_codec_read as function with args ac97_softc_t *sc, u16 reg,
	u16 *value
$define %func ac97_codec_write as function with args ac97_softc_t *sc, u16
	reg, u16 value
$define %func ac97_codec_init as function with args ac97_softc_t *sc
$define %func ac97_codec_rate as function with args ac97_softc_t *sc, u32
	base, u32 rate
$define %func ac97_mixer_get as function with args const pc_miniport_t *mp,
	pc_mixer_control_t *control
$define %func ac97_mixer_set as function with args const pc_miniport_t *mp,
	const pc_mixer_control_t *control
$define %func ac97_engine_stop as function with args ac97_softc_t *sc, u32
	base
$define %func ac97_engine_init as function with args ac97_softc_t *sc, u32
	base
$define %func ac97_engine_reset as function with args ac97_softc_t *sc, u32
	base
$define %func ac97_fence as procedure with args ac97_softc_t *sc
$define %func ac97_miniport as function with args void

*/

/* !SPACE!

$space %export ac97_read8
$space %export ac97_read16
$space %export ac97_read32
$space %export ac97_write8
$space %export ac97_write16
$space %export ac97_write32
$space %export ac97_now_us
$space %export ac97_delay
$space %export ac97_fence
$space %export ac97_engine_stop
$space %export ac97_engine_init
$space %export ac97_engine_reset
$space %export ac97_miniport
$space %export ac97_codec_read
$space %export ac97_codec_write
$space %export ac97_codec_init
$space %export ac97_codec_rate
$space %export ac97_mixer_get
$space %export ac97_mixer_set

*/

#ifndef KERNEL_DRIVERS_AUDIO_AC97_H
#define KERNEL_DRIVERS_AUDIO_AC97_H

#include <kernel/drivers/audio/ac97/ac97_reg.h>
#include <kernel/audio/portcls/pcport.h>
#include <kernel/pci/pci.h>

typedef struct ac97_window {
	resource_t *res;
	volatile u8 *mmio;
	u32 size;
	int rid;
	int type;
} ac97_window_t;

typedef struct ac97_bd {
	u32 address;
	u16 samples;
	u16 flags;
} ac97_bd_t;

struct ac97_softc;
struct ac97_endpoint;

typedef struct ac97_stream {
	dma_mem_t buffer;
	dma_mem_t bdl;
	struct ac97_endpoint *owner;
	u64 completed;
	u64 position;
	u64 fifo_errors;
	u32 base;
	u32 rate;
	ks_state_t state;
	u8 prepared;
	u8 last_civ;
} ac97_stream_t;

typedef struct ac97_endpoint {
	struct ac97_softc *sc;
	pc_port_t *port;
	ks_device_t *ksdev;
	ks_pin_t pin;
	u32 flow;
	u16 source;
} ac97_endpoint_t;

#define AC97_ENDPOINTS 3

typedef struct ac97_softc {
	device_t dev;
	pci_device_t *pci;
	dma_tag_t tag;
	ac97_window_t nam;
	ac97_window_t nabm;
	resource_t *irq;
	void *intr_cookie;
	void *poll_cookie;
	ac97_stream_t streams[2];
	ac97_endpoint_t endpoints[AC97_ENDPOINTS];
	u32 codec_id;
	u32 failed;
	u32 stopping;
	u16 saved_command;
	u16 codec_caps;
	u16 extended;
	u16 master_mask;
} ac97_softc_t;

u8 ac97_read8(ac97_window_t *w, u32 off);
u16 ac97_read16(ac97_window_t *w, u32 off);
u32 ac97_read32(ac97_window_t *w, u32 off);
void ac97_write8(ac97_window_t *w, u32 off, u8 value);
void ac97_write16(ac97_window_t *w, u32 off, u16 value);
void ac97_write32(ac97_window_t *w, u32 off, u32 value);
u64 ac97_now_us(void);
int ac97_delay(u32 us);
int ac97_codec_read(ac97_softc_t *sc, u16 reg, u16 *value);
int ac97_codec_write(ac97_softc_t *sc, u16 reg, u16 value);
int ac97_codec_init(ac97_softc_t *sc);
int ac97_codec_rate(ac97_softc_t *sc, u32 base, u32 rate);
int ac97_mixer_get(const pc_miniport_t *mp, pc_mixer_control_t *control);
int ac97_mixer_set(const pc_miniport_t *mp,
    const pc_mixer_control_t *control);
int ac97_engine_stop(ac97_softc_t *sc, u32 base);
/* Attach only, after pci_dma_quiesce() and before enabling bus mastering. */
int ac97_engine_init(ac97_softc_t *sc, u32 base);
int ac97_engine_reset(ac97_softc_t *sc, u32 base);
void ac97_fence(ac97_softc_t *sc);
const pc_miniport_t *ac97_miniport(void);

#endif
