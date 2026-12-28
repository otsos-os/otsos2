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

$define %type pc_mixer_control_t as hardware control id, Q15 gains and mute
$define %type pc_miniport_t as hardware ops the port-class drives
$define %type pc_stream_handle_t as opaque miniport stream instance
$define %type ks_format_t as canonical sample format descriptor
$define %type dma_seg_t as one scatter/gather segment

$const PC_FAILURE_* as port-class request failure codes
$const PC_STREAM_* as miniport stream creation flags
$const PC_CAP_* as device amplifier/capability flags
$const PC_VOLUME_* as volume scale anchors (Q15 linear)

$define %func pc_miniport_probe_format as function with args const pc_miniport_t *, const ks_format_t *
$define %func pc_miniport_create_stream as function with args const pc_miniport_t *, const ks_format_t *, uint, pc_stream_handle_t **
$define %func pc_miniport_destroy_stream as procedure with args const pc_miniport_t *, pc_stream_handle_t *
$define %func pc_miniport_set_volume as function with args const pc_miniport_t *, pc_stream_handle_t *, uint
$define %func pc_miniport_volume as function with args const pc_miniport_t *, pc_stream_handle_t *, uint
*/

/* !SPACE!

$space %export pc_miniport_probe_format, pc_miniport_create_stream
$space %export pc_miniport_destroy_stream, pc_miniport_set_state
$space %export pc_miniport_position, pc_miniport_map_buffer

*/

#ifndef KERNEL_AUDIO_PORTCLS_PCMINIPORT_H
#define KERNEL_AUDIO_PORTCLS_PCMINIPORT_H

#include <mlibc/mlibc.h>
#include <kernel/mm/dma/dma.h>
#include <kernel/audio/ks/kstypes.h>

typedef struct pc_miniport pc_miniport_t;
struct mp_stream;
typedef struct mp_stream mp_stream_t;

/* Hardware mixer gains are Q15 linear; MIC_BOOST uses boolean L/R. */
#define PC_MIXER_MASTER		1U
#define PC_MIXER_PCM		2U
#define PC_MIXER_LINE		3U
#define PC_MIXER_MIC		4U
#define PC_MIXER_RECORD		5U
#define PC_MIXER_MIC_BOOST	6U
#define PC_MIXER_HEADPHONE	7U
#define PC_MIXER_MUTE		1U

typedef struct pc_mixer_control {
	u32 id;
	u32 left;
	u32 right;
	u32 flags;
} pc_mixer_control_t;

#define	PC_FAILURE_INVALID_FORMAT	(-1)
#define	PC_FAILURE_INVALID_STATE	(-2)
#define	PC_FAILURE_NO_RESOURCE		(-3)
#define	PC_FAILURE_NOT_SUPPORTED	(-4)

#define	PC_STREAM_RENDER	0x00000001
#define	PC_STREAM_CAPTURE	0x00000002
#define	PC_CAP_HW_AMP		0x00000001
#define	PC_CAP_SOFTVOL		0x00000002
#define	PC_CAP_POSITION_ABSOLUTE	0x00000004
#define	PC_VOLUME_ZERO		0x00000000U
#define	PC_VOLUME_UNITY		0x00008000U
#define	PC_VOLUME_MAX		0x00028000U

struct pc_miniport {
	int	(*probe_format)(const pc_miniport_t *mp,
		    const ks_format_t *fmt);

	int	(*create_stream)(const pc_miniport_t *mp,
		    const ks_format_t *fmt, u32 flags,
		    mp_stream_t **handle);
	int	(*destroy_stream)(const pc_miniport_t *mp,
		    mp_stream_t *stream);
	int	(*set_state)(const pc_miniport_t *mp, mp_stream_t *stream,
		    ks_state_t state);
	int	(*position)(const pc_miniport_t *mp, mp_stream_t *stream,
		    ks_position_t *pos);

	int	(*map_buffer)(const pc_miniport_t *mp, mp_stream_t *stream,
		    dma_seg_t *segs, u32 maxsegs, u32 *nsegs);

	int	(*get_buffer)(const pc_miniport_t *mp, mp_stream_t *stream,
		    u8 **virt, u64 *len);

	int	(*set_volume)(const pc_miniport_t *mp, mp_stream_t *stream,
		    u32 volume);
	u32	(*get_volume)(const pc_miniport_t *mp, mp_stream_t *stream);
	int	(*mixer_get)(const pc_miniport_t *mp,
		    pc_mixer_control_t *control);
	int	(*mixer_set)(const pc_miniport_t *mp,
		    const pc_mixer_control_t *control);

	u32	capabilities;
	/* Margin between software accesses and the live DMA cursor. */
	u32	buffer_guard_bytes;
	void	*device_ctx;
};


int
pc_miniport_probe_format(const pc_miniport_t *mp, const ks_format_t *fmt);

int
pc_miniport_create_stream(const pc_miniport_t *mp, const ks_format_t *fmt,
    u32 flags, mp_stream_t **handle);

int
pc_miniport_destroy_stream(const pc_miniport_t *mp, mp_stream_t *stream);

int
pc_miniport_set_state(const pc_miniport_t *mp, mp_stream_t *stream,
    ks_state_t state);

int
pc_miniport_position(const pc_miniport_t *mp, mp_stream_t *stream,
    ks_position_t *pos);

int
pc_miniport_set_volume(const pc_miniport_t *mp, mp_stream_t *stream,
    u32 volume);

u32
pc_miniport_get_volume(const pc_miniport_t *mp, mp_stream_t *stream);
#endif
