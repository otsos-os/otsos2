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

$define %func ich_engine_stop as function with args ich_softc_t *sc, u32
	base
$define %func ich_engine_init as function with args ich_softc_t *sc, u32
	base
$define %func ich_engine_reset as function with args ich_softc_t *sc, u32
	base
$define %func ich_engine_reset_registers as function with args
	ich_softc_t *sc, u32 base
$define %func ich_stream_lookup as function with args const pc_miniport_t
	*mp, mp_stream_t *handle
$define %func ich_probe_format as function with args const pc_miniport_t *mp,
	const ks_format_t *fmt
$define %func ich_create_stream as function with args const pc_miniport_t
	*mp, const ks_format_t *fmt, u32 flags, mp_stream_t **handle
$define %func ich_destroy_stream as function with args const pc_miniport_t
	*mp, mp_stream_t *handle
$define %func ich_set_state as function with args const pc_miniport_t *mp,
	mp_stream_t *handle, ks_state_t state
$define %func ich_position as function with args const pc_miniport_t *mp,
	mp_stream_t *handle, ks_position_t *pos
$define %func ich_get_buffer as function with args const pc_miniport_t *mp,
	mp_stream_t *handle, u8 **virt, u64 *length
$define %func ich_map_buffer as function with args const pc_miniport_t *mp,
	mp_stream_t *handle, dma_seg_t *segments, u32 maxsegments,
	u32 *nsegments
$define %func ich_mixer_get as function with args const pc_miniport_t *,
	pc_mixer_control_t *
$define %func ich_mixer_set as function with args const pc_miniport_t *,
	const pc_mixer_control_t *
$define %func ich_miniport as function with args void

*/

/* !SPACE!

$space %internal ich_stream_lookup
$space %internal ich_probe_format
$space %internal ich_create_stream
$space %internal ich_destroy_stream
$space %internal ich_set_state
$space %internal ich_position
$space %internal ich_get_buffer
$space %internal ich_map_buffer
$space %internal ich_engine_reset_registers
$space %export ich_engine_stop
$space %export ich_engine_init
$space %export ich_engine_reset
$space %internal ich_mixer_get
$space %internal ich_mixer_set
$space %export ich_miniport

*/

#include <kernel/drivers/audio/ac97/intel-ich/ich.h>

_Static_assert(sizeof(ich_bd_t) == 8, "ICH descriptor ABI size");

int
ich_engine_stop(ich_softc_t *sc, u32 base)
{
	u64 start;
	u32 i;
	u16 status;

	if (sc->failed) {
		return (0);
	}
	ich_write8(&sc->nabm, base + ICH_CR, 0);
	start = ac97_now_us();
	for (i = 0; i < AC97_POLL_LIMIT; i++) {
		status = ich_read16(&sc->nabm, base + ICH_SR);
		if (status == 0xffff) {
			break;
		}
		if ((status & ICH_SR_DCH) != 0) {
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
	    ich_read8(&sc->nabm, base + ICH_CR), status,
	    (unsigned long long)(ac97_now_us() - start));
	return (-1);
}

/* Caller has excluded DMA through a PCI fence or acknowledged DCH. */
static int
ich_engine_reset_registers(ich_softc_t *sc, u32 base)
{
	u64 start;
	u32 i;
	u8 control;

	/* ICH requires RPBM clear before RR is asserted. */
	ich_write8(&sc->nabm, base + ICH_CR, 0);
	control = ich_read8(&sc->nabm, base + ICH_CR);
	if (control == 0xff || (control & ICH_CR_RUN) != 0) {
		drivers_log("[AC97] %s engine 0x%02x cannot enter reset: "
		    "CR=0x%02x\n", device_get_nameunit(sc->dev), base,
		    control);
		return (-1);
	}
	ich_write8(&sc->nabm, base + ICH_CR, ICH_CR_RESET);
	start = ac97_now_us();
	for (i = 0; i < AC97_POLL_LIMIT; i++) {
		control = ich_read8(&sc->nabm, base + ICH_CR);
		if ((control & (ICH_CR_RESET | ICH_CR_RUN)) == 0) {
			ich_write16(&sc->nabm, base + ICH_SR, ICH_SR_ACK);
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
ich_engine_init(ich_softc_t *sc, u32 base)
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
	return (ich_engine_reset_registers(sc, base));
}

int
ich_engine_reset(ich_softc_t *sc, u32 base)
{
	if (ich_engine_stop(sc, base) != 0) {
		return (-1);
	}
	return (ich_engine_reset_registers(sc, base));
}

static ich_stream_t *
ich_stream_lookup(const pc_miniport_t *mp, mp_stream_t *handle)
{
	ich_endpoint_t *ep;
	ich_stream_t *stream;

	if (mp == NULL || mp->device_ctx == NULL || handle == NULL) {
		return (NULL);
	}
	ep = mp->device_ctx;
	stream = (ich_stream_t *)handle;
	if ((stream != &ep->sc->streams[0] &&
	    stream != &ep->sc->streams[1]) || stream->owner != ep) {
		return (NULL);
	}
	return (stream);
}

static int
ich_probe_format(const pc_miniport_t *mp, const ks_format_t *fmt)
{
	ich_endpoint_t *ep;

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
	if ((ep->sc->codec.extended & AC97_EXT_VRA) == 0 &&
	    fmt->rate != 48000) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	return (0);
}

static int
ich_create_stream(const pc_miniport_t *mp, const ks_format_t *fmt,
    u32 flags, mp_stream_t **handle)
{
	ich_endpoint_t *ep;
	ich_softc_t *sc;
	ich_stream_t *stream, *peer;
	ich_bd_t *bd;
	u32 i, base;

	if (handle == NULL || ich_probe_format(mp, fmt) != 0) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	*handle = NULL;
	ep = mp->device_ctx;
	sc = ep->sc;
	if (flags != (ep->flow == KS_DATAFLOW_OUT ? PC_STREAM_RENDER :
	    PC_STREAM_CAPTURE)) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	base = ep->flow == KS_DATAFLOW_OUT ? ICH_PCM_OUT : ICH_PCM_IN;
	stream = &sc->streams[ep->flow == KS_DATAFLOW_OUT ? 1 : 0];
	if (stream->owner != NULL) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	if (ich_engine_reset(sc, base) != 0) {
		ich_fence(sc);
		return (PC_FAILURE_NO_RESOURCE);
	}
	peer = &sc->streams[ep->flow == KS_DATAFLOW_OUT ? 0 : 1];
	if (ac97_codec_rate(&sc->codec, ep->flow, fmt->rate,
	    peer->owner != NULL ? peer->rate : 0) != 0 ||
	    (ep->flow == KS_DATAFLOW_IN &&
	    ac97_codec_select_input(&sc->codec, ep->source) != 0)) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	if (dma_mem_alloc(sc->tag, ICH_BUFFER_BYTES, 0,
	    &stream->buffer) != 0 ||
	    dma_mem_alloc(sc->tag, ICH_BDL_COUNT * sizeof(*bd), 0,
	    &stream->bdl) != 0) {
		dma_mem_free(&stream->bdl);
		dma_mem_free(&stream->buffer);
		return (PC_FAILURE_NO_RESOURCE);
	}
	memset(stream->buffer.virt, 0, ICH_BUFFER_BYTES);
	bd = stream->bdl.virt;
	for (i = 0; i < ICH_BDL_COUNT; i++) {
		bd[i].address = (u32)(stream->buffer.phys +
		    i * ICH_PERIOD_BYTES);
		bd[i].samples = ICH_PERIOD_BYTES / sizeof(s16);
		/* BUP clear: use silence when the list is exhausted. */
		bd[i].flags = ICH_BD_IOC;
	}
	stream->base = base;
	stream->rate = fmt->rate;
	stream->state = KS_STATE_STOP;
	stream->owner = ep;
	*handle = (mp_stream_t *)stream;
	return (0);
}

static int
ich_destroy_stream(const pc_miniport_t *mp, mp_stream_t *handle)
{
	ich_stream_t *stream;
	ich_softc_t *sc;

	stream = ich_stream_lookup(mp, handle);
	if (stream == NULL) {
		return (PC_FAILURE_INVALID_STATE);
	}
	sc = stream->owner->sc;
	if (ich_engine_stop(sc, stream->base) != 0) {
		ich_fence(sc);
	}
	if (!sc->failed) {
		ich_write32(&sc->nabm, stream->base + ICH_BDBAR, 0);
	}
	dma_mem_free(&stream->bdl);
	dma_mem_free(&stream->buffer);
	memset(stream, 0, sizeof(*stream));
	return (0);
}

static int
ich_set_state(const pc_miniport_t *mp, mp_stream_t *handle,
    ks_state_t state)
{
	ich_stream_t *stream;
	ich_softc_t *sc;
	u8 control;

	stream = ich_stream_lookup(mp, handle);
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
			if (ich_engine_reset(sc, stream->base) != 0) {
				ich_fence(sc);
				return (PC_FAILURE_NO_RESOURCE);
			}
			stream->completed = 0;
			stream->position = 0;
			stream->last_civ = 0;
			stream->prepared = 1;
			__atomic_thread_fence(__ATOMIC_RELEASE);
			ich_write32(&sc->nabm, stream->base + ICH_BDBAR,
			    (u32)stream->bdl.phys);
			ich_write8(&sc->nabm, stream->base + ICH_LVI,
			    ICH_BDL_COUNT - 1);
		}
		control = ICH_CR_RUN;
		if (sc->intr_cookie != NULL) {
			control |= ICH_CR_IOCE | ICH_CR_FEIE | ICH_CR_LVBIE;
		}
		ich_write8(&sc->nabm, stream->base + ICH_CR, control);
		if (ich_read8(&sc->nabm, stream->base + ICH_CR) !=
		    control) {
			ich_fence(sc);
			return (PC_FAILURE_NO_RESOURCE);
		}
	} else if (ich_engine_stop(sc, stream->base) != 0) {
		ich_fence(sc);
	}
	stream->state = state;
	return (0);
}

static int
ich_position(const pc_miniport_t *mp, mp_stream_t *handle,
    ks_position_t *pos)
{
	ich_stream_t *stream;
	ich_softc_t *sc;
	u64 current;
	u32 i;
	u16 remaining, status;
	u8 civ, after;

	stream = ich_stream_lookup(mp, handle);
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
			civ = ich_read8(&sc->nabm, stream->base + ICH_CIV);
			remaining = ich_read16(&sc->nabm,
			    stream->base + ICH_PICB);
			after = ich_read8(&sc->nabm, stream->base + ICH_CIV);
			if (civ == after && civ < ICH_BDL_COUNT &&
			    remaining <= ICH_PERIOD_BYTES / 2) {
				break;
			}
		}
		if (i == 16) {
			return (PC_FAILURE_NO_RESOURCE);
		}
		/* Zero PICB is also the gap before fetching a new descriptor. */
		status = ich_read16(&sc->nabm, stream->base + ICH_SR);
		if (status == 0xffff) {
			return (PC_FAILURE_NO_RESOURCE);
		}
		if (remaining == 0 && (status &
		    (ICH_SR_DCH | ICH_SR_CELV)) !=
		    (ICH_SR_DCH | ICH_SR_CELV)) {
			pos->play_offset = stream->position & ~3ULL;
			pos->write_offset = pos->play_offset;
			return (0);
		}
		stream->completed += ((civ - stream->last_civ) & 31U) *
		    ICH_PERIOD_BYTES;
		stream->last_civ = civ;
		current = stream->completed + ICH_PERIOD_BYTES -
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
ich_get_buffer(const pc_miniport_t *mp, mp_stream_t *handle,
    u8 **virt, u64 *length)
{
	ich_stream_t *stream;

	stream = ich_stream_lookup(mp, handle);
	if (stream == NULL || virt == NULL || length == NULL) {
		return (PC_FAILURE_INVALID_STATE);
	}
	*virt = stream->buffer.virt;
	*length = ICH_BUFFER_BYTES;
	return (0);
}

static int
ich_map_buffer(const pc_miniport_t *mp, mp_stream_t *handle,
    dma_seg_t *segments, u32 maxsegments, u32 *nsegments)
{
	ich_stream_t *stream;

	stream = ich_stream_lookup(mp, handle);
	if (stream == NULL || segments == NULL || maxsegments == 0 ||
	    nsegments == NULL) {
		return (PC_FAILURE_INVALID_STATE);
	}
	segments[0].phys = stream->buffer.phys;
	segments[0].len = ICH_BUFFER_BYTES;
	*nsegments = 1;
	return (0);
}

static int
ich_mixer_get(const pc_miniport_t *mp, pc_mixer_control_t *control)
{
	ich_endpoint_t *ep;

	ep = mp->device_ctx;
	if (ep == NULL || ep->sc->failed || ep->sc->stopping) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	return (ac97_mixer_get(&ep->sc->codec, control));
}

static int
ich_mixer_set(const pc_miniport_t *mp, const pc_mixer_control_t *control)
{
	ich_endpoint_t *ep;

	ep = mp->device_ctx;
	if (ep == NULL || ep->sc->failed || ep->sc->stopping) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	return (ac97_mixer_set(&ep->sc->codec, control));
}

const pc_miniport_t *
ich_miniport(void)
{
	static const pc_miniport_t miniport = {
		.probe_format = ich_probe_format,
		.create_stream = ich_create_stream,
		.destroy_stream = ich_destroy_stream,
		.set_state = ich_set_state,
		.position = ich_position,
		.map_buffer = ich_map_buffer,
		.get_buffer = ich_get_buffer,
		.mixer_get = ich_mixer_get,
		.mixer_set = ich_mixer_set,
		.capabilities = PC_CAP_SOFTVOL | PC_CAP_POSITION_ABSOLUTE,
		.buffer_guard_bytes = ICH_PERIOD_BYTES,
	};

	return (&miniport);
}
