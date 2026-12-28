/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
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

/* !DEFINES!

$define %type hda_softc_t as per-controller device state (soft context)
$define %type hda_port_t as a codec and its port on a shared controller
$define %type hda_stream_t as one hardware DMA stream the controller owns
$define %type device_t as pointer to newbus device
$define %type pc_miniport_t as hardware ops the port-class drives
$define %type ks_format_t as canonical sample format descriptor
$define %type ks_state_t as run state of a streaming pin
$define %type ks_position_t as play/capture cursor position pair
$define %type dma_seg_t as one scatter/gather segment

$define %func hda_pci_probe as function with args
	pci_device_t *, const pci_match_t *
$define %func hda_map_bar as function with args hda_softc_t *
$define %func hda_attach_codec as function with args hda_softc_t *, u8
$define %func hda_setup_intr as procedure with args hda_softc_t *
$define %func hda_intr as function with args void *
$define %func hda_poll as procedure with args void *
$define %func hda_reg_read8 as function with args hda_softc_t *, u32
$define %func hda_reg_read16 as function with args hda_softc_t *, u32
$define %func hda_reg_read32 as function with args hda_softc_t *, u32
$define %func hda_reg_write8 as procedure with args hda_softc_t *, u32, u8
$define %func hda_reg_write16 as procedure with args hda_softc_t *, u32, u16
$define %func hda_reg_write32 as procedure with args hda_softc_t *, u32, u32
$define %func hda_stream_controller as function with args
	const pc_miniport_t *, const hda_stream_t *
$define %func hda_miniport as function with args void
$define %func hda_miniport_probe_format as function with args
	const pc_miniport_t *, const ks_format_t *
$define %func hda_miniport_create_stream as function with args
	const pc_miniport_t *, const ks_format_t *, u32, mp_stream_t **
$define %func hda_miniport_destroy_stream as function with args
	const pc_miniport_t *, mp_stream_t *
$define %func hda_miniport_set_state as function with args
	const pc_miniport_t *, mp_stream_t *, ks_state_t
$define %func hda_miniport_position as function with args
	const pc_miniport_t *, mp_stream_t *, ks_position_t *
$define %func hda_miniport_get_buffer as function with args
	const pc_miniport_t *, mp_stream_t *, u8 **, u64 *
$define %func hda_miniport_map_buffer as function with args
	const pc_miniport_t *, mp_stream_t *, dma_seg_t *, u32, u32 *
$define %func hda_miniport_set_volume as function with args
	const pc_miniport_t *, mp_stream_t *, u32
$define %func hda_miniport_get_volume as function with args
	const pc_miniport_t *, mp_stream_t *
$define %func hda_amp_step_for_volume as function with args
	const hda_stream_t *, u32
$define %func hda_stream_setup as function with args hda_softc_t *, hda_stream_t *
$define %func hda_stream_free as procedure with args hda_stream_t *
$define %func hda_reset_stream as function with args hda_softc_t *, u32
$define %func hda_run_stream as function with args
	hda_softc_t *, hda_stream_t *, int
$define %func hda_codec_route_render as procedure with args
	hda_stream_t *, u32, const ks_format_t *
$define %func hda_codec_format_from_ks as function with args const ks_format_t *
$define %func hda_lookup_quirks as function with args u32
$define %func hda_stream_tag as function with args
	hda_softc_t *, const hda_stream_t *
*/

/* !SPACE!

$space %internal hda_stream_setup, hda_stream_free
$space %internal hda_reset_stream, hda_run_stream, hda_map_bar
$space %internal hda_stream_controller, hda_pci_probe, hda_attach_codec
$space %internal hda_setup_intr, hda_intr, hda_poll
$space %internal hda_miniport_probe_format, hda_miniport_create_stream
$space %internal hda_miniport_destroy_stream, hda_miniport_set_state
$space %internal hda_miniport_position, hda_codec_route_render
$space %internal hda_miniport_get_buffer, hda_miniport_map_buffer
$space %internal hda_miniport_set_volume, hda_miniport_get_volume
$space %internal hda_amp_step_for_volume
$space %internal hda_codec_format_from_ks, hda_lookup_quirks, hda_stream_tag
$space %export hda_miniport
$space %export hda_reg_read8, hda_reg_write8, hda_reg_read16, hda_reg_write16
$space %export hda_reg_read32, hda_reg_write32

*/

#include <kernel/drivers/audio/intel-hda/hda.h>
#include <kernel/audio/hdaudio/hdacodec.h>
#include <kernel/audio/portcls/pcport.h>
#include <kernel/audio/api/api_audio.h>
#include <kernel/audio/sysaudio/sysaudio.h>
#include <kernel/panic.h>
#include <mm/vm/pmap.h>
#include <mlibc/stdio.h>

u32
hda_reg_read32(hda_softc_t *sc, u32 off)
{
	if (sc == NULL || sc->mmio == NULL) {
		return (0);
	}
	return (hda_bus_reg_read32(&sc->bus, off));
}

u8
hda_reg_read8(hda_softc_t *sc, u32 off)
{
	if (sc == NULL || sc->mmio == NULL) {
		return (0);
	}
	return (hda_bus_reg_read8(&sc->bus, off));
}

u16
hda_reg_read16(hda_softc_t *sc, u32 off)
{
	if (sc == NULL || sc->mmio == NULL) {
		return (0);
	}
	return (hda_bus_reg_read16(&sc->bus, off));
}

void
hda_reg_write32(hda_softc_t *sc, u32 off, u32 val)
{
	if (sc != NULL && sc->mmio != NULL) {
		hda_bus_reg_write32(&sc->bus, off, val);
	}
}

void
hda_reg_write16(hda_softc_t *sc, u32 off, u16 val)
{
	if (sc != NULL && sc->mmio != NULL) {
		hda_bus_reg_write16(&sc->bus, off, val);
	}
}

void
hda_reg_write8(hda_softc_t *sc, u32 off, u8 val)
{
	if (sc != NULL && sc->mmio != NULL) {
		hda_bus_reg_write8(&sc->bus, off, val);
	}
}

static u32	hda_codec_format_from_ks(const ks_format_t *fmt);

static const hda_quirk_t hda_quirk_table[] = {
	{ 0x1af4, 0x0022, HDA_QUIRK_NONE },		/* QEMU intel-hda */
	{ 0x8384, 0xffff, HDA_QUIRK_STREAM_TAG_SDO },	/* VB SigmaTel */
};

static u32
hda_lookup_quirks(u32 codec_vendor)
{
	u32	i;

	for (i = 0; i < sizeof(hda_quirk_table) / sizeof(hda_quirk_table[0]);
	    i++) {
		const hda_quirk_t	*q;

		q = &hda_quirk_table[i];
		if ((q->codec_vendor == 0xffff ||
		    q->codec_vendor == (u16)(codec_vendor >> 16)) &&
		    (q->codec_device == 0xffff ||
		    q->codec_device == (u16)codec_vendor)) {
			return (q->flags);
		}
	}
	return (HDA_QUIRK_NONE);
}

static u32
hda_stream_tag(hda_softc_t *sc, const hda_stream_t *stream)
{
	u32 tag;

	tag = stream->desc;
	if (stream->direction == 0) {
		tag -= HDAC_GCAP_ISS(sc->bus.gcap);
		if (stream->owner->quirks & HDA_QUIRK_STREAM_TAG_SDO) {
			return (tag);
		}
	}
	return (tag + 1);
}

static hda_softc_t *
hda_stream_controller(const pc_miniport_t *mp, const hda_stream_t *stream)
{
	hda_softc_t *sc;
	hda_port_t *owner;

	owner = mp->device_ctx;
	if (owner == NULL || owner->controller == NULL) {
		return (NULL);
	}
	sc = owner->controller;
	if (stream < sc->streams || stream >= sc->streams +
	    HDA_MAX_STREAM_INSTANCES || stream->owner != owner) {
		return (NULL);
	}
	return (sc);
}

static int
hda_reset_stream(hda_softc_t *sc, u32 base)
{
	u32 reg;
	u8 mask;

	reg = base + HDAC_SD_CTL;
	mask = HDAC_SDCTL_RUN | HDAC_SDCTL_SRST;
	if (hda_bus_control8(&sc->bus, reg, 0, mask) != 0 ||
	    hda_bus_control8(&sc->bus, reg, HDAC_SDCTL_SRST, mask) != 0 ||
	    hda_bus_control8(&sc->bus, reg, 0, mask) != 0) {
		return (-1);
	}
	hda_reg_write8(sc, base + HDAC_SD_STS, HDAC_SDSTS_MASK);
	return (0);
}

static int
hda_run_stream(hda_softc_t *sc, hda_stream_t *stream, int run)
{
	u32 base;
	u8 ctl;

	if (sc->failed) {
		return (run ? PC_FAILURE_NO_RESOURCE : 0);
	}
	base = HDAC_SD_BASE + stream->desc * HDAC_SD_STRIDE;
	ctl = run ? HDAC_SDCTL_RUN : 0;
	if (run && sc->intr_cookie != NULL) {
		ctl |= HDAC_SDCTL_IOCE;
	}
	if (hda_bus_control8(&sc->bus, base + HDAC_SD_CTL, ctl,
	    HDAC_SDCTL_RUN | HDAC_SDCTL_SRST) != 0) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	return (0);
}

static int
hda_stream_setup(hda_softc_t *sc, hda_stream_t *stream)
{
	u64 phys;
	u32 base, i, tag;
	u16 fmt;

	if (sc->failed) {
		return (-1);
	}
	base = HDAC_SD_BASE + stream->desc * HDAC_SD_STRIDE;
	if (hda_reset_stream(sc, base) != 0) {
		return (-1);
	}
	fmt = (u16)hda_codec_format_from_ks(&stream->format);
	hda_reg_write16(sc, base + HDAC_SD_FMT, fmt);
	if (hda_reg_read16(sc, base + HDAC_SD_FMT) != fmt) {
		return (-1);
	}
	hda_reg_write32(sc, base + HDAC_SD_CBL, stream->total_bytes);
	hda_reg_write16(sc, base + HDAC_SD_LVI, stream->nfrags - 1);

	phys = stream->buf_mem.phys;
	for (i = 0; i < stream->nfrags; i++) {
		stream->bdl[i].address = phys;
		stream->bdl[i].length = stream->frag_bytes;
		stream->bdl[i].ioc = HDAC_BDL_IOC;
		phys += stream->frag_bytes;
	}
	__atomic_thread_fence(__ATOMIC_RELEASE);
	phys = stream->bdl_mem.phys;
	hda_reg_write32(sc, base + HDAC_SD_BDPL_BASE, (u32)phys);
	hda_reg_write32(sc, base + HDAC_SD_BDPU_BASE, (u32)(phys >> 32));
	/* Dedicated input and output descriptors have a fixed direction. */
	tag = hda_stream_tag(sc, stream) << HDAC_SDCTL_STRM_SHIFT;
	hda_reg_write8(sc, base + HDAC_SD_CTL + 2, (u8)(tag >> 16));
	return (0);
}

static void
hda_stream_free(hda_stream_t *stream)
{
	dma_mem_free(&stream->bdl_mem);
	dma_mem_free(&stream->buf_mem);
	memset(stream, 0, sizeof(*stream));
}

static int
hda_miniport_probe_format(const pc_miniport_t *mp, const ks_format_t *fmt)
{
	(void)mp;
	if (fmt == NULL) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	if (!ks_format_validate(fmt)) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	switch (fmt->container) {
	case KS_DATARANGE_PCM_S8:
	case KS_DATARANGE_PCM_U8:
	case KS_DATARANGE_PCM_S16LE:
	case KS_DATARANGE_PCM_S24LE:
	case KS_DATARANGE_PCM_S32LE:
		return (0);
	default:
		return (PC_FAILURE_INVALID_FORMAT);
	}
}

static int
hda_miniport_create_stream(const pc_miniport_t *mp,
    const ks_format_t *fmt, u32 flags, mp_stream_t **handle)
{
	hda_softc_t	*sc;
	hda_stream_t	*stream;
	hda_port_t	*owner;
	u32		i, first, count, framesz;

	if (mp == NULL || fmt == NULL || handle == NULL) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	owner = mp->device_ctx;
	if (owner == NULL || owner->controller == NULL) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	sc = owner->controller;
	if (sc->failed) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	if (hda_miniport_probe_format(mp, fmt) != 0) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	framesz = ks_format_bytes_per_frame(fmt);
	if (framesz == 0) {
		return (PC_FAILURE_INVALID_FORMAT);
	}

	first = 0;
	count = HDAC_GCAP_ISS(sc->bus.gcap);
	if ((flags & PC_STREAM_CAPTURE) == 0) {
		first = count;
		count = HDAC_GCAP_OSS(sc->bus.gcap);
	}
	for (i = first; i < first + count; i++) {
		if (sc->streams[i].buf_mem.virt == NULL) {
			break;
		}
	}
	if (i == first + count) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	stream = &sc->streams[i];
	memset(stream, 0, sizeof(*stream));
	stream->owner = owner;
	stream->desc = i;
	stream->direction = (flags & PC_STREAM_CAPTURE) != 0;
	stream->format = *fmt;
	stream->volume = PC_VOLUME_UNITY;

	stream->frag_bytes = HDA_DEFAULT_BUFFER_BYTES / HDA_BDL_ENTRIES;
	stream->frag_bytes -= stream->frag_bytes % framesz;
	stream->nfrags = HDA_BDL_ENTRIES;
	stream->total_bytes = stream->frag_bytes * stream->nfrags;
	if (dma_mem_alloc(sc->tag, stream->total_bytes, 0,
	    &stream->buf_mem) != 0) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	if (dma_mem_alloc(sc->tag,
	    HDA_BDL_ENTRIES * HDAC_BDL_ENTRY_SIZE, 0,
	    &stream->bdl_mem) != 0) {
		dma_mem_free(&stream->buf_mem);
		return (PC_FAILURE_NO_RESOURCE);
	}
	stream->bdl = (hda_bdl_entry_t *)stream->bdl_mem.virt;
	if (hda_stream_setup(sc, stream) != 0) {
		/* Setup can fail only before publishing this buffer list. */
		hda_stream_free(stream);
		return (PC_FAILURE_NO_RESOURCE);
	}
	*handle = (mp_stream_t *)stream;
	return (0);
}

static int
hda_miniport_destroy_stream(const pc_miniport_t *mp, mp_stream_t *handle)
{
	hda_softc_t	*sc;
	hda_stream_t	*stream;

	if (mp == NULL || handle == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	stream = (hda_stream_t *)handle;
	sc = hda_stream_controller(mp, stream);
	if (sc == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	/* A failed STOP can leave this descriptor fetching the BDL. */
	if (hda_run_stream(sc, stream, 0) != 0) {
		sc->failed = 1;
		sc->bus.codec_mask = 0;
		(void)hda_bus_stop(&sc->bus);
		if (pci_dma_quiesce(sc->pci) != 0) {
			panic("HDA: cannot fence DMA after stream stop");
		}
		drivers_log("[HDA] %s disabled after stream stop failed\n",
		    device_get_nameunit(sc->dev));
	}
	hda_stream_free(stream);
	return (0);
}

static u32
hda_codec_format_from_ks(const ks_format_t *fmt)
{
	u32	val;

	if (fmt == NULL) {
		return (0);
	}
	val = HDAC_FMT_TYPE_PCM;
	switch (fmt->valid_bits) {
	case 8:
		val |= HDAC_FMT_BITS_8;
		break;
	case 20:
		val |= HDAC_FMT_BITS_20;
		break;
	case 24:
		val |= HDAC_FMT_BITS_24;
		break;
	case 32:
		val |= HDAC_FMT_BITS_32;
		break;
	case 16:
	default:
		val |= HDAC_FMT_BITS_16;
		break;
	}
	if (fmt->rate == 44100) {
		val |= HDAC_FMT_BASE_44K;
	}
	val |= ((fmt->channels - 1) & 0xF) << HDAC_FMT_CHAN_SHIFT;
	return (val);
}


static void
hda_codec_route_render(hda_stream_t *stream, u32 stream_id,
    const ks_format_t *fmt)
{
	hda_codec_graph_t	*codec;
	hda_widget_t		*pin;
	hda_widget_t		*conv;
	u32			i;
	u32			j;
	u32			conv_idx;
	u32			resp;
	u32			conv_fmt;

	codec = stream->owner->codec;
	if (codec == NULL) {
		return;
	}
	for (i = 0; i < codec->pin_count; i++) {
		pin = hda_codec_widget(codec, codec->pin_ids[i]);
		if (pin == NULL || pin->type != HDA_WIDGET_PIN_COMPLEX ||
		    codec->pin_flows[i] != KS_DATAFLOW_OUT) {
			continue;
		}


		conv = NULL;
		conv_idx = 0;
		for (j = 0; j < pin->conn_count; j++) {
			hda_widget_t	*cand;

			cand = hda_codec_widget(codec, pin->conn_list[j]);
			if (cand == NULL) {
				continue;
			}
			if (cand->type == HDA_WIDGET_AUDIO_OUTPUT ||
			    cand->type == HDA_WIDGET_UNKNOWN) {
				conv = cand;
				conv_idx = j;
				break;
			}
		}
		if (conv == NULL) {
			continue;
		}

		if (pin->conn_count > 1) {
			(void)hda_codec_verb(codec->bus, codec->addr,
			    pin->nid,
			    (HDAC_VERB_SET_CONNSEL << 8) | conv_idx,
			    &resp);
		}


		(void)hda_codec_verb(codec->bus, codec->addr, conv->nid,
		    (HDAC_VERB_SET_STREAM << 8) |
		    (((stream_id & 0xF) << 4) | 0),
		    &resp);

		conv_fmt = hda_codec_format_from_ks(fmt);
		(void)hda_codec_verb(codec->bus, codec->addr, conv->nid,
		    (HDAC_VERB_SET_STREAM_FORMAT << 8) | conv_fmt,
		    &resp);
		drivers_log("[HDA] converter format stream %u conv=%u "
		    "payload=0x%04x\n", stream_id, conv->nid, conv_fmt);

		stream->amp_nid = conv->nid;
		stream->amp_num_steps = conv->amp_out.num_steps;
		stream->amp_step_size = conv->amp_out.step_size;
		stream->amp_offset = conv->amp_out.offset;
		stream->amp_mute_cap = conv->amp_out.mute_cap;

		(void)hda_codec_verb(codec->bus, codec->addr,
		    conv->nid,
		    (HDAC_VERB_SET_AMP_GAIN_MUTE << 8) |
		    HDAC_AMP_SET_OUTPUT | HDAC_AMP_SET_LEFT |
		    HDAC_AMP_SET_RIGHT |
		    ((conv->amp_out.num_steps & 0x7F) << 8),
		    &resp);

		(void)hda_codec_verb(codec->bus, codec->addr, pin->nid,
		    (HDAC_VERB_SET_PIN_WIDGET_CTRL << 8) |
		    HDAC_PIN_CTRL_OUT_EN, &resp);

		if (pin->eapd) {
			(void)hda_codec_verb(codec->bus, codec->addr,
			    pin->nid,
			    (HDAC_VERB_SET_EAPD_BTLENABLE << 8) |
			    HDAC_EAPD_BTL_ENABLE, &resp);
		}

		drivers_log("[HDA] routed render stream %u pin=%u conv=%u\n",
		    stream_id, pin->nid, conv->nid);
		return;
	}
}

static int
hda_miniport_set_state(const pc_miniport_t *mp, mp_stream_t *handle,
    ks_state_t state)
{
	hda_softc_t	*sc;
	hda_stream_t	*stream;
	int		error;

	if (mp == NULL || handle == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	stream = (hda_stream_t *)handle;
	sc = hda_stream_controller(mp, stream);
	if (sc == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	if (state == KS_STATE_RUN) {
		if (stream->state == KS_STATE_RUN) {
			return (0);
		}
		if (stream->state != KS_STATE_PAUSE &&
		    hda_stream_setup(sc, stream) != 0) {
			return (PC_FAILURE_NO_RESOURCE);
		}
		if (stream->direction == 0) {
			hda_codec_route_render(stream,
			    hda_stream_tag(sc, stream), &stream->format);
		}
		error = hda_run_stream(sc, stream, 1);
	} else if (state == KS_STATE_STOP ||
	    state == KS_STATE_PAUSE) {
		error = hda_run_stream(sc, stream, 0);
	} else {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	if (error == 0) {
		stream->state = state;
	}
	return (error);
}

static int
hda_miniport_position(const pc_miniport_t *mp, mp_stream_t *handle,
    ks_position_t *pos)
{
	hda_softc_t	*sc;
	hda_stream_t	*stream;
	u32		base;
	u32		lpib;

	if (mp == NULL || handle == NULL || pos == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	stream = (hda_stream_t *)handle;
	sc = hda_stream_controller(mp, stream);
	if (sc == NULL || sc->failed) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	base = HDAC_SD_BASE + stream->desc * HDAC_SD_STRIDE;
	lpib = hda_reg_read32(sc, base + HDAC_SD_LPIB);
	if (lpib == 0xFFFFFFFFU) {
		return (PC_FAILURE_NO_RESOURCE);
	}

	pos->play_offset = lpib % stream->total_bytes;
	pos->write_offset = lpib % stream->total_bytes;
	return (0);
}

static int
hda_miniport_get_buffer(const pc_miniport_t *mp, mp_stream_t *handle,
    u8 **virt, u64 *len)
{
	hda_stream_t	*stream;

	if (mp == NULL || handle == NULL || virt == NULL || len == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	stream = (hda_stream_t *)handle;
	if (hda_stream_controller(mp, stream) == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	*virt = (u8 *)stream->buf_mem.virt;
	*len = (u64)stream->total_bytes;
	return (0);
}

static int
hda_miniport_map_buffer(const pc_miniport_t *mp, mp_stream_t *handle,
    dma_seg_t *segs, u32 maxsegs, u32 *nsegs)
{
	hda_stream_t	*stream;

	if (mp == NULL || handle == NULL || segs == NULL ||
	    nsegs == NULL || maxsegs == 0) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	stream = (hda_stream_t *)handle;
	if (hda_stream_controller(mp, stream) == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	segs[0].phys = stream->buf_mem.phys;
	segs[0].len = stream->total_bytes;
	*nsegs = 1;
	return (0);
}

static u32
hda_amp_step_for_volume(const hda_stream_t *stream, u32 volume)
{
	u32	n;
	u32	step;

	if (stream->amp_num_steps == 0) {
		return (0);
	}
	n = stream->amp_num_steps;
	if (n > 0x7F) {
		n = 0x7F;
	}
	if (volume == 0) {
		step = 0;
	} else {
		u32	idx;

		idx = (u32)(((u64)volume * (u64)(n - stream->amp_offset))
		    / 0x8000U);
		step = stream->amp_offset + idx;
		if (step > n) {
			step = n;
		}
	}
	return (step);
}

static int
hda_miniport_set_volume(const pc_miniport_t *mp, mp_stream_t *handle,
    u32 volume)
{
	hda_codec_graph_t *codec;
	hda_stream_t	*stream;
	u32		step;
	u32		payload;
	u32		resp;

	if (mp == NULL || handle == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	stream = (hda_stream_t *)handle;
	if (hda_stream_controller(mp, stream) == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	if (volume > PC_VOLUME_MAX) {
		volume = PC_VOLUME_MAX;
	}
	stream->volume = volume;

	codec = stream->owner->codec;
	if (stream->amp_nid == 0 || stream->amp_num_steps == 0 ||
	    codec == NULL) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}

	step = hda_amp_step_for_volume(stream, volume);
	payload = HDAC_AMP_SET_OUTPUT | HDAC_AMP_SET_LEFT |
	    HDAC_AMP_SET_RIGHT | ((step & 0x7F) << 8);
	if (volume == 0 && stream->amp_mute_cap) {
		payload |= HDA_AMP_SET_MUTE;
	}
	if (hda_codec_verb(codec->bus, codec->addr, stream->amp_nid,
	    (HDAC_VERB_SET_AMP_GAIN_MUTE << 8) | payload, &resp) != 0) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	return (0);
}

static u32
hda_miniport_get_volume(const pc_miniport_t *mp, mp_stream_t *handle)
{
	hda_stream_t	*stream;

	if (mp == NULL || handle == NULL) {
		return (PC_VOLUME_UNITY);
	}
	stream = (hda_stream_t *)handle;
	if (hda_stream_controller(mp, stream) == NULL) {
		return (PC_VOLUME_UNITY);
	}
	return (stream->volume);
}

const pc_miniport_t *
hda_miniport(void)
{
	static const pc_miniport_t	miniport = {
		.probe_format = hda_miniport_probe_format,
		.create_stream = hda_miniport_create_stream,
		.destroy_stream = hda_miniport_destroy_stream,
		.set_state = hda_miniport_set_state,
		.position = hda_miniport_position,
		.map_buffer = hda_miniport_map_buffer,
		.get_buffer = hda_miniport_get_buffer,
		.set_volume = hda_miniport_set_volume,
		.get_volume = hda_miniport_get_volume,
		.capabilities = PC_CAP_HW_AMP | PC_CAP_SOFTVOL,
		.device_ctx = NULL,
	};
	return (&miniport);
}

static int
hda_map_bar(hda_softc_t *sc)
{
	resource_t *bar;
	u64 length;
	int rid;

	rid = 0;
	bar = bus_get_resource(sc->dev, SYS_RES_MEMORY, rid);
	length = HDAC_SD_BASE + HDAC_SD_STRIDE * HDAC_MAX_STREAMS;
	if (bar == NULL || bar->start == 0 || bar->count < length) {
		drivers_log("[HDA] missing or short BAR0\n");
		return (-1);
	}
	sc->mem_res = bus_alloc_resource(sc->dev, SYS_RES_MEMORY, &rid,
	    0, 0, RF_ACTIVE);
	if (sc->mem_res == NULL) {
		return (-1);
	}
	sc->mmio = pmap_map_mmio(sc->mem_res->start, length);
	return (sc->mmio != NULL ? 0 : -1);
}


static void
hda_poll(void *arg)
{
	hda_softc_t *sc;
	u32 i;

	sc = arg;
	if (sc == NULL || sc->failed) {
		return;
	}
	for (i = 0; i < sc->codec_count; i++) {
		pc_port_process(sc->ports[i].port);
	}
}

static int
hda_intr(void *arg)
{
	hda_softc_t *sc;
	u32 intsts, streams, i, base;

	sc = (hda_softc_t *)arg;
	if (sc == NULL || sc->failed) {
		return (-1);
	}
	intsts = hda_reg_read32(sc, HDAC_INTSTS);
	if (intsts == 0xFFFFFFFFU || (intsts & HDAC_INTSTS_GIS) == 0) {
		return (-1);
	}
	streams = HDAC_GCAP_ISS(sc->bus.gcap) + HDAC_GCAP_OSS(sc->bus.gcap);
	intsts &= (1U << streams) - 1;
	for (i = 0; i < streams; i++) {
		if ((intsts & (1u << i)) == 0) {
			continue;
		}
		base = HDAC_SD_BASE + i * HDAC_SD_STRIDE;
		hda_reg_write8(sc, base + HDAC_SD_STS, HDAC_SDSTS_MASK);
	}
	return (intsts != 0 ? 0 : -1);
}

static void
hda_setup_intr(hda_softc_t *sc)
{
	u32 streams;
	int rid;

	rid = 0;
	sc->irq_res = bus_alloc_resource_any(sc->dev, SYS_RES_IRQ, &rid,
	    RF_ACTIVE | RF_SHAREABLE);
	if (sc->irq_res == NULL) {
		return;
	}
	if (bus_setup_intr(sc->dev, sc->irq_res, hda_intr, sc,
	    &sc->intr_cookie) != 0) {
		bus_release_resource(sc->dev, SYS_RES_IRQ, rid, sc->irq_res);
		sc->irq_res = NULL;
		return;
	}
	streams = HDAC_GCAP_ISS(sc->bus.gcap) + HDAC_GCAP_OSS(sc->bus.gcap);
	hda_reg_write32(sc, HDAC_INTCTL,
	    HDAC_INTCTL_GIE | ((1U << streams) - 1));
}

static int
hda_attach_codec(hda_softc_t *sc, u8 addr)
{
	pc_miniport_t miniport;
	hda_codec_graph_t *codec;
	hda_port_t *owner;
	ks_device_t *ksdev;

	if (hda_codec_discover(&sc->bus, addr, &codec) != 0) {
		return (-1);
	}
	if (hda_codec_publish(codec, &ksdev) != 0) {
		hda_codec_release(codec);
		return (-1);
	}
	owner = &sc->ports[sc->codec_count];
	owner->controller = sc;
	owner->codec = codec;
	owner->quirks = hda_lookup_quirks(codec->vendor_id);
	miniport = *hda_miniport();
	miniport.device_ctx = owner;
	owner->port = pc_port_create(&miniport, device_get_nameunit(sc->dev));
	if (owner->port == NULL || ksdev->pin_count == 0 ||
	    sysaudio_publish_device(ksdev, owner->port) != 0) {
		pc_port_destroy(owner->port);
		ks_device_destroy(ksdev);
		hda_codec_release(codec);
		memset(owner, 0, sizeof(*owner));
		return (-1);
	}
	sc->codec_count++;
	drivers_log("[HDA] %s codec %u vendor=0x%08x widgets=%u pins=%u\n",
	    device_get_nameunit(sc->dev), addr, codec->vendor_id,
	    codec->widget_count, ksdev->pin_count);
	return (0);
}

static int
hda_pci_probe(pci_device_t *pdev, const pci_match_t *match)
{
	hda_softc_t *sc;
	device_t dev;
	dma_tag_t tag;
	u64 highaddr;
	int power;
	u16 saved, command;
	u8 addr;

	(void)match;
	if (pdev == NULL || pdev->nb_device == NULL) {
		return (1);
	}
	dev = pdev->nb_device;

	if (device_get_softc(dev) != NULL) {
		return (0);
	}

	power = pci_get_power_state(pdev);
	if (power != PCI_POWER_D0) {
		drivers_log("[HDA] %s unavailable (PCI power state %d)\n",
		    device_get_nameunit(dev), power);
		return (1);
	}
	tag = bus_get_dma_tag(dev);
	saved = pci_read_command(pdev);
	if (tag == NULL || saved == 0xFFFF) {
		return (1);
	}
	sc = kmem_calloc(1, sizeof(*sc));
	if (sc == NULL) {
		return (1);
	}
	sc->dev = dev;
	sc->pci = pdev;
	sc->unit = (u32)device_get_unit(dev);

	drivers_log("[HDA] %s %02x:%02x.%u %04x:%04x command=0x%04x\n",
	    device_get_nameunit(dev), pdev->bus, pdev->slot, pdev->function,
	    pdev->vendor_id, pdev->device_id, saved);
	if (hda_map_bar(sc) != 0) {
		goto fail;
	}
	pci_enable_memory_space(pdev);
	command = pci_read_command(pdev);
	if (command == 0xFFFF || (command & PCI_COMMAND_MEMORY) == 0 ||
	    hda_bus_init(&sc->bus, sc->mmio, sc->mem_res->count) != 0) {
		goto fail;
	}
	highaddr = (sc->bus.gcap & HDAC_GCAP_64OK) ?
	    DMA_HIGHADDR_ANY : 0xFFFFFFFFULL;
	if (dma_tag_create(tag, 128, DMA_BOUNDARY_NONE, 0, highaddr,
	    0x40000, HDA_BDL_ENTRIES, DMA_SEGSZ_MAX, 0, "hda",
	    &sc->tag) != 0 ||
	    dma_mem_alloc(sc->tag, sc->bus.corb_entries * sizeof(u32),
	    0, &sc->corb_mem) != 0 ||
	    dma_mem_alloc(sc->tag, sc->bus.rirb_entries * sizeof(u64),
	    0, &sc->rirb_mem) != 0) {
		goto fail;
	}
	sc->bus.corb = sc->corb_mem.virt;
	sc->bus.corb_phys = sc->corb_mem.phys;
	sc->bus.rirb = sc->rirb_mem.virt;
	sc->bus.rirb_phys = sc->rirb_mem.phys;

	pci_enable_bus_mastering(pdev);
	command = pci_read_command(pdev);
	if (command == 0xFFFF || (command & PCI_COMMAND_BUS_MASTER) == 0) {
		goto fail;
	}
	if (hda_bus_start(&sc->bus) != 0 ||
	    bus_setup_poll(dev, NB_POLL_TIMER, hda_poll, sc,
	    &sc->poll_cookie) != 0) {
		goto stop;
	}
	for (addr = 0; addr < HDA_BUS_MAX_CODECS; addr++) {
		if ((sc->bus.codec_mask & (1U << addr)) != 0 &&
		    hda_attach_codec(sc, addr) != 0) {
			drivers_log("[HDA] %s codec %u unavailable\n",
			    device_get_nameunit(dev), addr);
		}
	}
	if (sc->codec_count == 0) {
		(void)bus_teardown_poll(dev, sc->poll_cookie);
		goto stop;
	}
	hda_setup_intr(sc);
	device_set_softc(dev, sc);
	drivers_log("[HDA] controller initialized unit %u\n", sc->unit);
	return (0);

stop:
	if (hda_bus_stop(&sc->bus) != 0) {
		if (pci_dma_quiesce(pdev) != 0) {
			panic("HDA: cannot fence DMA after failed attach");
		}
		saved &= ~PCI_COMMAND_BUS_MASTER;
	}
fail:
	if (sc->mmio != NULL && pci_read_command(pdev) != 0xFFFF) {
		pci_write_command(pdev, saved);
	}
	dma_mem_free(&sc->rirb_mem);
	dma_mem_free(&sc->corb_mem);
	dma_tag_destroy(sc->tag);
	if (sc->mem_res != NULL) {
		bus_release_resource(dev, SYS_RES_MEMORY, 0, sc->mem_res);
	}
	kmem_free(sc);
	return (1);
}

static pci_match_t hda_matches[] = {
	{ PCI_ANY_ID, PCI_ANY_ID, HDA_PCI_CLASS, HDA_PCI_SUBCLASS,
	    HDA_PCI_PROGIF },
	{ PCI_ANY_ID, PCI_ANY_ID, HDA_PCI_CLASS, HDA_PCI_SUBCLASS,
	    HDA_PCI_PROGIF_EXT },
};

static pci_driver_t hda_pci_driver = {
	.name = "hda",
	.matches = hda_matches,
	.match_count = sizeof(hda_matches) / sizeof(hda_matches[0]),
	.probe = hda_pci_probe,
	.remove = NULL,
};

static devclass_t hda_devclass = {
	.name = "hda",
	.maxunit = 4,
};

PCI_DRIVER_MODULE(hda, hda_pci_driver, hda_devclass,
    NEWBUS_PASS_AUDIO, NEWBUS_ORDER_MIDDLE);
