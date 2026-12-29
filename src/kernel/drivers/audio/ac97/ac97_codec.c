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

$define %type ac97_mixer_register_t as codec mixer register descriptor
$define %func ac97_now_us as function with args void
$define %func ac97_delay as function with args u32 us
$define %func ac97_codec_init as function with args ac97_codec_t *sc
$define %func ac97_codec_select_input as function with args ac97_codec_t *,
	u16
$define %func ac97_codec_rate as function with args ac97_codec_t *sc, u32
	flow, u32 rate, u32 peer_rate
$define %func ac97_mixer_register as function with args ac97_codec_t *sc, u32
	id, ac97_mixer_register_t *reg
$define %func ac97_mixer_level as function with args const
	ac97_mixer_register_t *reg, u32 step
$define %func ac97_mixer_step as function with args const
	ac97_mixer_register_t *reg, u32 level
$define %func ac97_mixer_get as function with args ac97_codec_t *sc,
	pc_mixer_control_t *control
$define %func ac97_mixer_set as function with args ac97_codec_t *sc,
	const pc_mixer_control_t *control

*/

/* !SPACE!

$space %export ac97_now_us, ac97_delay
$space %internal ac97_mixer_register
$space %internal ac97_mixer_level
$space %internal ac97_mixer_step
$space %export ac97_codec_select_input
$space %export ac97_codec_init
$space %export ac97_codec_rate
$space %export ac97_mixer_get
$space %export ac97_mixer_set

*/

#include <kernel/drivers/audio/ac97/ac97.h>
#include <kernel/drivers/timer.h>
#include <kernel/time.h>
#include <mlibc/stdio.h>

u64
ac97_now_us(void)
{
	struct timeval tv;

	microuptime(&tv);
	return (tv.tv_sec * USEC_PER_SEC + (u64)tv.tv_usec);
}

int
ac97_delay(u32 us)
{
	u64 start, interval;
	u32 i, hz;

	interval = (u64)us + 1;
	hz = timer_get_frequency();
	if (time_uptime_is_tick() && hz != 0) {
		interval += USEC_PER_SEC / hz;
	}
	start = ac97_now_us();
	for (i = 0; i < AC97_POLL_LIMIT; i++) {
		if (ac97_now_us() - start >= interval) {
			return (0);
		}
		__asm__ volatile("pause" ::: "memory");
	}
	return (-1);
}

int
ac97_codec_init(ac97_codec_t *sc)
{
	const char *stage;
	u64 start;
	u32 i;
	u16 high, low, power, value;

	if (sc == NULL || sc->read == NULL || sc->write == NULL) {
		return (-1);
	}
	power = 0;
	stage = "reset";
	if (sc->write(sc->ctx, AC97_CODEC_RESET, 0) != 0) {
		goto fail;
	}
	stage = "reset delay";
	if (ac97_delay(1000) != 0) {
		goto fail;
	}
	stage = "vendor identification";
	if (sc->read(sc->ctx, AC97_VENDOR1, &high) != 0 ||
	    sc->read(sc->ctx, AC97_VENDOR2, &low) != 0) {
		goto fail;
	}
	sc->codec_id = ((u32)high << 16) | low;
	if (sc->codec_id == 0 || sc->codec_id == 0xffffffffU) {
		goto fail;
	}
	stage = "capabilities";
	if (sc->read(sc->ctx, AC97_CODEC_RESET, &sc->codec_caps) != 0 ||
	    sc->read(sc->ctx, AC97_EXT_ID, &sc->extended) != 0 ||
	    sc->extended == 0xffff ||
	    sc->write(sc->ctx, AC97_POWER, 0) != 0) {
		goto fail;
	}
	stage = "analog power-up";
	start = ac97_now_us();
	for (i = 0; i < AC97_POLL_LIMIT; i++) {
		if (sc->read(sc->ctx, AC97_POWER, &power) != 0) {
			goto fail;
		}
		if ((power & 0x0f) == 0x0f) {
			break;
		}
		if (ac97_now_us() - start >= 500000) {
			goto fail;
		}
	}
	if (i == AC97_POLL_LIMIT) {
		goto fail;
	}
	/* Enable only ordinary variable-rate stereo, never DRA or S/PDIF. */
	stage = "variable-rate configuration";
	if (sc->write(sc->ctx, AC97_EXT_STATUS,
	    sc->extended & AC97_EXT_VRA) != 0 ||
	    sc->read(sc->ctx, AC97_EXT_STATUS, &value) != 0) {
		goto fail;
	}
	sc->extended &= value | (u16)~AC97_EXT_VRA;

	/* Detect the optional sixth attenuation bit while still muted. */
	stage = "master-volume probe";
	if (sc->write(sc->ctx, AC97_MASTER, AC97_MUTE | 0x2020) != 0 ||
	    sc->read(sc->ctx, AC97_MASTER, &value) != 0) {
		goto fail;
	}
	sc->master_mask = (value & 0x2020) == 0x2020 ? 63 : 31;
	/* Mute analog monitoring to avoid microphone feedback by default. */
	stage = "mixer initialization";
	if (sc->write(sc->ctx, AC97_MIC, AC97_MUTE | 8) != 0 ||
	    sc->write(sc->ctx, AC97_LINE, AC97_MUTE | 0x0808) != 0 ||
	    sc->write(sc->ctx, AC97_CD, AC97_MUTE | 0x0808) != 0 ||
	    sc->write(sc->ctx, AC97_VIDEO, AC97_MUTE | 0x0808) != 0 ||
	    sc->write(sc->ctx, AC97_AUX, AC97_MUTE | 0x0808) != 0 ||
	    sc->write(sc->ctx, AC97_MONO, AC97_MUTE) != 0 ||
	    sc->write(sc->ctx, AC97_REC_SELECT, 0x0404) != 0 ||
	    sc->write(sc->ctx, AC97_REC_GAIN, 0) != 0 ||
	    sc->write(sc->ctx, AC97_GENERAL, 0) != 0 ||
	    sc->write(sc->ctx, AC97_PCM, 0x0808) != 0 ||
	    sc->write(sc->ctx, AC97_MASTER, 0) != 0) {
		goto fail;
	}
	if ((sc->codec_caps & AC97_CAP_HEADPHONE) != 0 &&
	    sc->write(sc->ctx, AC97_HEADPHONE, 0) != 0) {
		goto fail;
	}
	return (0);
fail:
	drivers_log("[AC97] %s codec %s failed: id=0x%08x "
	    "caps=0x%04x ext=0x%04x power=0x%04x\n",
	    sc->name, stage, sc->codec_id,
	    sc->codec_caps, sc->extended, power);
	return (-1);
}

int
ac97_codec_select_input(ac97_codec_t *sc, u16 source)
{
	if (source > 7) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	return (sc->write(sc->ctx, AC97_REC_SELECT, source | (source << 8)));
}

int
ac97_codec_rate(ac97_codec_t *sc, u32 flow, u32 rate, u32 peer_rate)
{
	u16 reg, actual;

	if (rate < 8000 || rate > 48000) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	if ((sc->extended & AC97_EXT_VRA) == 0) {
		return (rate == 48000 ? 0 : PC_FAILURE_INVALID_FORMAT);
	}
	reg = flow == KS_DATAFLOW_OUT ? AC97_DAC_RATE : AC97_ADC_RATE;
	if (sc->write(sc->ctx, reg, (u16)rate) != 0 ||
	    sc->read(sc->ctx, reg, &actual) != 0 || actual != rate) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	/* Reject a coupled rate change that would retune an established peer. */
	if (peer_rate != 0) {
		reg = flow == KS_DATAFLOW_OUT ? AC97_ADC_RATE : AC97_DAC_RATE;
		if (sc->read(sc->ctx, reg, &actual) != 0 ||
		    actual != peer_rate) {
			(void)sc->write(sc->ctx, reg, (u16)peer_rate);
			return (PC_FAILURE_INVALID_FORMAT);
		}
	}
	return (0);
}

typedef struct ac97_mixer_register {
	u32 id;
	u16 reg;
	u8 mask;
	u8 zero;
	u8 gain;
	u8 mono;
} ac97_mixer_register_t;

static const ac97_mixer_register_t ac97_mixer_registers[] = {
	{ PC_MIXER_MASTER, AC97_MASTER, 31, 0, 0, 0 },
	{ PC_MIXER_PCM, AC97_PCM, 31, 8, 0, 0 },
	{ PC_MIXER_LINE, AC97_LINE, 31, 8, 0, 0 },
	{ PC_MIXER_MIC, AC97_MIC, 31, 8, 0, 1 },
	{ PC_MIXER_RECORD, AC97_REC_GAIN, 15, 0, 1, 0 },
	{ PC_MIXER_HEADPHONE, AC97_HEADPHONE, 31, 0, 0, 0 },
};

static int
ac97_mixer_register(ac97_codec_t *sc, u32 id, ac97_mixer_register_t *reg)
{
	u32 i;

	for (i = 0; i < sizeof(ac97_mixer_registers) /
	    sizeof(ac97_mixer_registers[0]); i++) {
		if (ac97_mixer_registers[i].id == id) {
			*reg = ac97_mixer_registers[i];
			if (id == PC_MIXER_MASTER) {
				reg->mask = (u8)sc->master_mask;
			}
			if (id == PC_MIXER_HEADPHONE &&
			    (sc->codec_caps & AC97_CAP_HEADPHONE) == 0) {
				break;
			}
			return (0);
		}
	}
	return (PC_FAILURE_NOT_SUPPORTED);
}

static u32
ac97_mixer_level(const ac97_mixer_register_t *reg, u32 step)
{
	u64 level;
	s32 db_steps;

	level = PC_VOLUME_UNITY;
	db_steps = reg->gain ? (s32)step : (s32)reg->zero - (s32)step;
	while (db_steps > 0) {
		level = (level * 38945 + 16384) >> 15;
		db_steps--;
	}
	while (db_steps < 0) {
		level = (level * 27571 + 16384) >> 15;
		db_steps++;
	}
	return ((u32)level);
}

static u16
ac97_mixer_step(const ac97_mixer_register_t *reg, u32 level)
{
	u32 best_error, error, actual, step;
	u16 best;

	best = 0;
	best_error = 0xffffffffU;
	for (step = 0; step <= reg->mask; step++) {
		actual = ac97_mixer_level(reg, step);
		error = actual > level ? actual - level : level - actual;
		if (error < best_error) {
			best_error = error;
			best = (u16)step;
		}
	}
	return (best);
}

int
ac97_mixer_get(ac97_codec_t *sc, pc_mixer_control_t *control)
{
	ac97_mixer_register_t reg;
	u16 value;

	if (sc == NULL || control == NULL) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	if (control->id == PC_MIXER_MIC_BOOST) {
		if (sc->read(sc->ctx, AC97_MIC, &value) != 0) {
			return (PC_FAILURE_NO_RESOURCE);
		}
		control->left = (value & AC97_MIC_BOOST) != 0;
		control->right = control->left;
		control->flags = 0;
		return (0);
	}
	if (ac97_mixer_register(sc, control->id, &reg) != 0) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	if (sc->read(sc->ctx, reg.reg, &value) != 0) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	control->right = ac97_mixer_level(&reg, value & reg.mask);
	control->left = reg.mono ? control->right :
	    ac97_mixer_level(&reg, (value >> 8) & reg.mask);
	control->flags = (value & AC97_MUTE) ? PC_MIXER_MUTE : 0;
	return (0);
}

int
ac97_mixer_set(ac97_codec_t *sc, const pc_mixer_control_t *control)
{
	ac97_mixer_register_t reg;
	u16 value, left, right;

	if (sc == NULL || control == NULL) {
		return (PC_FAILURE_NO_RESOURCE);
	}
	if (control->id == PC_MIXER_MIC_BOOST) {
		if (control->left > 1 || control->right != control->left ||
		    control->flags != 0 ||
		    sc->read(sc->ctx, AC97_MIC, &value) != 0) {
			return (PC_FAILURE_INVALID_FORMAT);
		}
		value &= ~AC97_MIC_BOOST;
		if (control->left) {
			value |= AC97_MIC_BOOST;
		}
		return (sc->write(sc->ctx, AC97_MIC, value));
	}
	if (ac97_mixer_register(sc, control->id, &reg) != 0) {
		return (PC_FAILURE_NOT_SUPPORTED);
	}
	if ((control->flags & ~PC_MIXER_MUTE) != 0 ||
	    control->left > PC_VOLUME_MAX || control->right > PC_VOLUME_MAX ||
	    (reg.mono && control->left != control->right)) {
		return (PC_FAILURE_INVALID_FORMAT);
	}
	left = ac97_mixer_step(&reg, control->left);
	right = ac97_mixer_step(&reg, control->right);
	value = right | (reg.mono ? 0 : left << 8);
	if ((control->flags & PC_MIXER_MUTE) != 0 ||
	    (control->left == 0 && control->right == 0)) {
		value |= AC97_MUTE;
	}
	if (reg.reg == AC97_MIC) {
		if (sc->read(sc->ctx, AC97_MIC, &left) != 0) {
			return (PC_FAILURE_NO_RESOURCE);
		}
		value |= left & AC97_MIC_BOOST;
	}
	return (sc->write(sc->ctx, reg.reg, value));
}
