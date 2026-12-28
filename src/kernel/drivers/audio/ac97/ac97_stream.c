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

$define %func ac97_engine_stop as function with args ac97_softc_t *sc, u32
	base
$define %func ac97_engine_init as function with args ac97_softc_t *sc, u32
	base
$define %func ac97_engine_reset as function with args ac97_softc_t *sc, u32
	base
$define %func ac97_engine_reset_registers as function with args
	ac97_softc_t *sc, u32 base
$define %func ac97_stream_lookup as function with args const pc_miniport_t
	*mp, mp_stream_t *handle
$define %func ac97_probe_format as function with args const pc_miniport_t *mp,
	const ks_format_t *fmt
$define %func ac97_create_stream as function with args const pc_miniport_t
	*mp, const ks_format_t *fmt, u32 flags, mp_stream_t **handle
$define %func ac97_destroy_stream as function with args const pc_miniport_t
	*mp, mp_stream_t *handle
$define %func ac97_set_state as function with args const pc_miniport_t *mp,
	mp_stream_t *handle, ks_state_t state
$define %func ac97_position as function with args const pc_miniport_t *mp,
	mp_stream_t *handle, ks_position_t *pos
$define %func ac97_get_buffer as function with args const pc_miniport_t *mp,
	mp_stream_t *handle, u8 **virt, u64 *length
$define %func ac97_map_buffer as function with args const pc_miniport_t *mp,
	mp_stream_t *handle, dma_seg_t *segments, u32 maxsegments,
	u32 *nsegments
$define %func ac97_miniport as function with args void

*/

/* !SPACE!

$space %internal ac97_stream_lookup
$space %internal ac97_probe_format
$space %internal ac97_create_stream
$space %internal ac97_destroy_stream
$space %internal ac97_set_state
$space %internal ac97_position
$space %internal ac97_get_buffer
$space %internal ac97_map_buffer
$space %internal ac97_engine_reset_registers
$space %export ac97_engine_stop
$space %export ac97_engine_init
$space %export ac97_engine_reset
$space %export ac97_miniport

*/

#include <kernel/drivers/audio/ac97/ac97.h>

_Static_assert(sizeof(ac97_bd_t) == 8, "ICH descriptor ABI size");

int
ac97_engine_stop(ac97_softc_t *sc, u32 base)
{
	u64 start;
	u32 i;
	u16 status;

	if (sc->failed) {
		return (0);
	}
	ac97_write8(&sc->nabm, base + AC97_CR, 0);
	start = ac97_now_us();
	for (i = 0; i < AC97_POLL_LIMIT; i++) {
		status = ac97_read16(&sc->nabm, base + AC97_SR);
		if (status == 0xffff) {
			break;
		}
		if ((status & AC97_SR_DCH) != 0) {
			return (0);
		}
		if (ac97_now_us() - start >= 10000) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	drivers_log("[AC97] %s engine 0x%02x stop timeout: "
	    "CR=0x%02x SR=0x%04x elapsed=%llu us\n",
	    device_get_nameunit(sc->dev), base,
	    ac97_read8(&sc->nabm, base + AC97_CR), status,
	    (unsigned long long)(ac97_now_us() - start));
	return (-1);
}

/* Caller has excluded DMA through a PCI fence or acknowledged DCH. */
static int
ac97_engine_reset_registers(ac97_softc_t *sc, u32 base)
{
	u64 start;
	u32 i;
	u8 control;

	/* ICH requires RPBM clear before RR is asserted. */
	ac97_write8(&sc->nabm, base + AC97_CR, 0);
	control = ac97_read8(&sc->nabm, base + AC97_CR);
	if (control == 0xff || (control & AC97_CR_RUN) != 0) {
		drivers_log("[AC97] %s engine 0x%02x cannot enter reset: "
		    "CR=0x%02x\n", device_get_nameunit(sc->dev), base,
		    control);
		return (-1);
	}
	ac97_write8(&sc->nabm, base + AC97_CR, AC97_CR_RESET);
	start = ac97_now_us();
	for (i = 0; i < AC97_POLL_LIMIT; i++) {
		control = ac97_read8(&sc->nabm, base + AC97_CR);
		if ((control & (AC97_CR_RESET | AC97_CR_RUN)) == 0) {
			ac97_write16(&sc->nabm, base + AC97_SR, AC97_SR_ACK);
			return (0);
		}
		if (ac97_now_us() - start >= 10000) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	drivers_log("[AC97] %s engine 0x%02x reset timeout: "
	    "CR=0x%02x elapsed=%llu us\n", device_get_nameunit(sc->dev),
	    base, control, (unsigned long long)(ac97_now_us() - start));
	return (-1);
}

int
ac97_engine_init(ac97_softc_t *sc, u32 base)
{
	u16 command;

	/*
	 * Attach fenced firmware DMA before taking ownership. Initial status
	 * is not a stop acknowledgment for one of our running streams; issue
	 * RR directly and establish the channel's reset state first.
	 */
	command = pci_read_command(sc->pci);
	if (sc->failed || command == 0xffff ||
	    (command & PCI_COMMAND_BUS_MASTER) != 0) {
		return (-1);
	}
	return (ac97_engine_reset_registers(sc, base));
}

int
ac97_engine_reset(ac97_softc_t *sc, u32 base)
{
	if (ac97_engine_stop(sc, base) != 0) {
		return (-1);
	}
	return (ac97_engine_reset_registers(sc, base));
}

static ac97_stream_t *
ac97_stream_lookup(const pc_miniport_t *mp, mp_stream_t *handle)
{
	ac97_endpoint_t *ep;
	ac97_stream_t *stream;

	if (mp == NULL || mp->device_ctx == NULL || handle == NULL) {
		return (NULL);
	}
	ep = mp->device_ctx;
	stream = (ac97_stream_t *)handle;
	if ((stream != &ep->sc->streams[0] &&
	    stream != &ep->sc->streams[1]) || stream->owner != ep) {
		return (NULL);
	}
	return (stream);
}

static int
ac97_probe_format(const pc_miniport_t *mp, const ks_format_t *fmt)
{
	ac97_endpoint_t *ep;

	if (mp == NULL || mp->device_ctx == NULL || fmt == NULL ||
	    !ks_format_validate(fmt) ||
	    fmt->container != KS_DATARANGE_PCM_S16LE ||
	    fmt->valid_bits != 16 || fmt->channels != 2 ||
	    (fmt->channel_mask != 0 && fmt->channel_mask != 3) ||
	    fmt->rate < 8000 || fmt->rate > 48000) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	ep = mp->device_ctx;
	if (ep->sc->failed || ep->sc->stopping) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	if ((ep->sc->extended & AC97_EXT_VRA) == 0 &&
	    fmt->rate != 48000) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	return (0);
}

static int
ac97_create_stream(const pc_miniport_t *mp, const ks_format_t *fmt,
    u32 flags, mp_stream_t **handle)
{
	ac97_endpoint_t *ep;
	ac97_softc_t *sc;
	ac97_stream_t *stream;
	ac97_bd_t *bd;
	u32 i, base;

	if (handle == NULL || ac97_probe_format(mp, fmt) != 0) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	*handle = NULL;
	ep = mp->device_ctx;
	sc = ep->sc;
	if (flags != (ep->flow == KS_DATAFLOW_OUT ? PC_STREAM_RENDER :
	    PC_STREAM_CAPTURE)) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	base = ep->flow == KS_DATAFLOW_OUT ? AC97_PCM_OUT : AC97_PCM_IN;
	stream = &sc->streams[ep->flow == KS_DATAFLOW_OUT ? 1 : 0];
	if (stream->owner != NULL) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	if (ac97_engine_reset(sc, base) != 0) {
		ac97_fence(sc);
		return (PC_FAILURE_NO_RESOURCE);
	}
	if (ac97_codec_rate(sc, base, fmt->rate) != 0 ||
	    (ep->flow == KS_DATAFLOW_IN &&
	    ac97_codec_write(sc, AC97_REC_SELECT,
	    ep->source | (ep->source << 8)) != 0)) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	if (dma_mem_alloc(sc->tag, AC97_BUFFER_BYTES, 0,
	    &stream->buffer) != 0 ||
	    dma_mem_alloc(sc->tag, AC97_BDL_COUNT * sizeof(*bd), 0,
	    &stream->bdl) != 0) {
		dma_mem_free(&stream->bdl);
		dma_mem_free(&stream->buffer);
		return (PC_FAILURE_NO_RESOURCE);
	}
	memset(stream->buffer.virt, 0, AC97_BUFFER_BYTES);
	bd = stream->bdl.virt;
	for (i = 0; i < AC97_BDL_COUNT; i++) {
		bd[i].address = (u32)(stream->buffer.phys +
		    i * AC97_PERIOD_BYTES);
		bd[i].samples = AC97_PERIOD_BYTES / sizeof(s16);
		/* BUP clear: use silence when the list is exhausted. */
		bd[i].flags = AC97_BD_IOC;
	}
	stream->base = base;
	stream->rate = fmt->rate;
	stream->state = KS_STATE_STOP;
	stream->owner = ep;
	*handle = (mp_stream_t *)stream;
	return (0);
}

static int
ac97_destroy_stream(const pc_miniport_t *mp, mp_stream_t *handle)
{
	ac97_stream_t *stream;
	ac97_softc_t *sc;

	stream = ac97_stream_lookup(mp, handle);
	if (stream == NULL) {
		return (PC_FAILURE_INVALID_STATE);
	}
	sc = stream->owner->sc;
	if (ac97_engine_stop(sc, stream->base) != 0) {
		ac97_fence(sc);
	}
	if (!sc->failed) {
		ac97_write32(&sc->nabm, stream->base + AC97_BDBAR, 0);
	}
	dma_mem_free(&stream->bdl);
	dma_mem_free(&stream->buffer);
	memset(stream, 0, sizeof(*stream));
	return (0);
}

static int
ac97_set_state(const pc_miniport_t *mp, mp_stream_t *handle,
    ks_state_t state)
{
	ac97_stream_t *stream;
	ac97_softc_t *sc;
	u8 control;

	stream = ac97_stream_lookup(mp, handle);
	if (stream == NULL || !ks_state_valid(state)) {
		return (PC_FAILURE_INVALID_STATE);
	}
	sc = stream->owner->sc;
	if (state == KS_STATE_RUN) {
		if (sc->failed || sc->stopping) {
			return (PC_FAILURE_NO_RESOURCE);
		}
		if (stream->state == KS_STATE_RUN) {
			return (0);
		}
		if (stream->state != KS_STATE_PAUSE || !stream->prepared) {
			if (ac97_engine_reset(sc, stream->base) != 0) {
				ac97_fence(sc);
				return (PC_FAILURE_NO_RESOURCE);
			}
			stream->completed = 0;
			stream->position = 0;
			stream->last_civ = 0;
			stream->prepared = 1;
			__atomic_thread_fence(__ATOMIC_RELEASE);
			ac97_write32(&sc->nabm, stream->base + AC97_BDBAR,
			    (u32)stream->bdl.phys);
			ac97_write8(&sc->nabm, stream->base + AC97_LVI,
			    AC97_BDL_COUNT - 1);
		}
		control = AC97_CR_RUN;
		if (sc->intr_cookie != NULL) {
			control |= AC97_CR_IOCE | AC97_CR_FEIE | AC97_CR_LVBIE;
		}
		ac97_write8(&sc->nabm, stream->base + AC97_CR, control);
		if (ac97_read8(&sc->nabm, stream->base + AC97_CR) !=
		    control) {
			ac97_fence(sc);
			return (PC_FAILURE_NO_RESOURCE);
		}
	} else if (ac97_engine_stop(sc, stream->base) != 0) {
		ac97_fence(sc);
	}
	stream->state = state;
	return (0);
}

static int
ac97_position(const pc_miniport_t *mp, mp_stream_t *handle,
    ks_position_t *pos)
{
	ac97_stream_t *stream;
	ac97_softc_t *sc;
	u64 current;
	u32 i;
	u16 remaining, status;
	u8 civ, after;

	stream = ac97_stream_lookup(mp, handle);
	if (stream == NULL || pos == NULL) {
		return (PC_FAILURE_INVALID_STATE);
	}
	sc = stream->owner->sc;
	if (sc->failed) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	if (stream->prepared && (stream->state == KS_STATE_RUN ||
	    stream->state == KS_STATE_PAUSE)) {
		/* CIV and PICB must describe the same descriptor. */
		for (i = 0; i < 16; i++) {
			civ = ac97_read8(&sc->nabm, stream->base + AC97_CIV);
			remaining = ac97_read16(&sc->nabm,
			    stream->base + AC97_PICB);
			after = ac97_read8(&sc->nabm, stream->base + AC97_CIV);
			if (civ == after && civ < AC97_BDL_COUNT &&
			    remaining <= AC97_PERIOD_BYTES / 2) {
				break;
			}
		}
		if (i == 16) {
			return (PC_FAILURE_NO_RESOURCE);
		}
		/* Zero PICB is also the gap before fetching a new descriptor. */
		status = ac97_read16(&sc->nabm, stream->base + AC97_SR);
		if (status == 0xffff) {
			return (PC_FAILURE_NO_RESOURCE);
		}
		if (remaining == 0 && (status &
		    (AC97_SR_DCH | AC97_SR_CELV)) !=
		    (AC97_SR_DCH | AC97_SR_CELV)) {
			pos->play_offset = stream->position & ~3ULL;
			pos->write_offset = pos->play_offset;
			return (0);
		}
		stream->completed += ((civ - stream->last_civ) & 31U) *
		    AC97_PERIOD_BYTES;
		stream->last_civ = civ;
		current = stream->completed + AC97_PERIOD_BYTES -
		    (u32)remaining * 2;
		if (current > stream->position) {
			stream->position = current;
		}
	}
	__atomic_thread_fence(__ATOMIC_ACQUIRE);
	pos->play_offset = stream->position & ~3ULL;
	pos->write_offset = pos->play_offset;
	return (0);
}

static int
ac97_get_buffer(const pc_miniport_t *mp, mp_stream_t *handle,
    u8 **virt, u64 *length)
{
	ac97_stream_t *stream;

	stream = ac97_stream_lookup(mp, handle);
	if (stream == NULL || virt == NULL || length == NULL) {
		return (PC_FAILURE_INVALID_STATE);
	}
	*virt = stream->buffer.virt;
	*length = AC97_BUFFER_BYTES;
	return (0);
}

static int
ac97_map_buffer(const pc_miniport_t *mp, mp_stream_t *handle,
    dma_seg_t *segments, u32 maxsegments, u32 *nsegments)
{
	ac97_stream_t *stream;

	stream = ac97_stream_lookup(mp, handle);
	if (stream == NULL || segments == NULL || maxsegments == 0 ||
	    nsegments == NULL) {
		return (PC_FAILURE_INVALID_STATE);
	}
	segments[0].phys = stream->buffer.phys;
	segments[0].len = AC97_BUFFER_BYTES;
	*nsegments = 1;
	return (0);
}

const pc_miniport_t *
ac97_miniport(void)
{
	static const pc_miniport_t miniport = {
		.probe_format = ac97_probe_format,
		.create_stream = ac97_create_stream,
		.destroy_stream = ac97_destroy_stream,
		.set_state = ac97_set_state,
		.position = ac97_position,
		.map_buffer = ac97_map_buffer,
		.get_buffer = ac97_get_buffer,
		.mixer_get = ac97_mixer_get,
		.mixer_set = ac97_mixer_set,
		.capabilities = PC_CAP_SOFTVOL | PC_CAP_POSITION_ABSOLUTE,
		.buffer_guard_bytes = AC97_PERIOD_BYTES,
	};

	return (&miniport);
}
