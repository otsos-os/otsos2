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

$define %type audio_t as userspace handle to one opened endpoint
$define %type audio_pcm_t as decoded PCM header for one WAV stream
$define %type audio_endpoint_t as one enumerable audio endpoint
$define %type audio_buffer_info_t as hardware ring capacity and queued bytes
$define %type size_t as native object size

$define %func wavplay_file as function with args const char *, const char *, uint
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal wavplay_file
$space %export main

*/

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libaudio.h>
#include "yabox.h"

static int
wavplay_file(const char *path, const char *epname, uint32_t vol_percent)
{
	audio_endpoint_t	eps[4];
	uint8_t		*data;
	uint8_t		*pcm;
	audio_pcm_t	pcm_hdr;
	audio_format_t	fmt;
	audio_buffer_info_t buffer;
	char			epbuf[AUDIO_NAME_MAX];
	size_t		prefill;
	audio_t		h;
	FILE		*fp;
	long		len;
	int		ep_count;
	int		sel;
	int		i;
	int		code;
	int		ret;
	uint32_t	volume;

	fp = fopen(path, "rb");
	if (fp == NULL) {
		code = errno;
		ybx_error("wavplay", path, code);
		return (1);
	}
	if (fseek(fp, 0, SEEK_END) != 0) {
		code = errno;
		ybx_error("wavplay", path, code);
		fclose(fp);
		return (1);
	}
	len = ftell(fp);
	if (len <= 0 || fseek(fp, 0, SEEK_SET) != 0) {
		ybx_error("wavplay", path, EINVAL);
		fclose(fp);
		return (1);
	}
	data = (uint8_t *)malloc((size_t)len);
	if (data == NULL) {
		ybx_error("wavplay", path, ENOMEM);
		fclose(fp);
		return (1);
	}
	if (fread(data, 1, (size_t)len, fp) != (size_t)len) {
		code = errno;
		ybx_error("wavplay", path, code);
		free(data);
		fclose(fp);
		return (1);
	}
	fclose(fp);

	if (audioWavParse(data, (uint32_t)len, &pcm_hdr) != 0) {
		ybx_error("wavplay", path, EINVAL);
		free(data);
		return (1);
	}

	if (epname == NULL || epname[0] == '\0') {
		ep_count = audioEnumerate(eps,
		    sizeof(eps) / sizeof(eps[0]));
		if (ep_count <= 0) {
			ybx_error("wavplay", "no audio endpoints", ENODEV);
			free(data);
			return (1);
		}
		sel = -1;
		for (i = 0; i < ep_count; i++) {
			if (eps[i].flow == AUDIO_FLOW_OUT) {
				sel = i;
				break;
			}
		}
		if (sel < 0) {
			sel = 0;
		}
		memcpy(epbuf, eps[sel].name, AUDIO_NAME_MAX);
		epbuf[AUDIO_NAME_MAX - 1] = '\0';
		epname = epbuf;
	}
	h = audioOpen(epname);
	if (h < 0) {
		code = errno;
		ybx_error("wavplay", epname, code);
		free(data);
		return (1);
	}

	fmt.container = pcm_hdr.container;
	fmt.valid_bits = pcm_hdr.valid_bits;
	fmt.channels = pcm_hdr.channels;
	fmt.rate = pcm_hdr.rate;
	fmt.channel_mask = (pcm_hdr.channels >= 2) ? 0x3 : 0x1;
	if (audioSetFormat(h, &fmt) != 0) {
		code = errno;
		ybx_error("wavplay", "audioSetFormat", code);
		audioClose(h);
		free(data);
		return (1);
	}

	volume = audioPercentToVolume(vol_percent);
	if (audioSetVolume(h, volume) != 0) {
		code = errno;
		ybx_error("wavplay", "audioSetVolume", code);
		audioClose(h);
		free(data);
		return (1);
	}

	pcm = data + pcm_hdr.data_offset;
	fprintf(stderr, "wavplay: %s %uHz %uc %ubit -> %s vol=%u%%\n", path,
	    fmt.rate, fmt.channels, fmt.valid_bits, epname, vol_percent);

	if (audioGetBufferInfo(h, &buffer) != 0) {
		code = errno;
		ybx_error("wavplay", "audioGetBufferInfo", code);
		audioClose(h);
		free(data);
		return (1);
	}
	prefill = (size_t)pcm_hdr.data_length;
	if (buffer.free < prefill) {
		prefill = (size_t)buffer.free;
	}
	if (audioWrite(h, pcm, prefill) < 0) {
		code = errno;
		ybx_error("wavplay", path, code);
		audioClose(h);
		free(data);
		return (1);
	}
	if (audioStart(h) != 0) {
		code = errno;
		ybx_error("wavplay", "audioStart", code);
		audioClose(h);
		free(data);
		return (1);
	}

	ret = audioWrite(h, pcm + prefill,
	    (size_t)pcm_hdr.data_length - prefill);
	code = ret < 0 ? errno : 0;

	if (audioStop(h) != 0 && ret >= 0) {
		ret = -1;
		code = errno;
	}
	audioClose(h);
	free(data);
	if (ret < 0) {
		ybx_error("wavplay", path, code);
		return (1);
	}
	return (0);
}

int
main(int argc, char **argv, char **envp)
{
	const char	*path;
	const char	*epname;
	uint32_t	vol_percent;
	int		argi;

	(void)envp;
	path = NULL;
	epname = NULL;
	vol_percent = 100;
	argi = 1;
	while (argi < argc) {
		const char	*arg;

		arg = argv[argi];
		if (arg[0] == '-' && arg[1] == 'v' && arg[2] == 'o' &&
		    arg[3] == 'l' && arg[4] == '\0') {
			unsigned long	v;
			const char	*s;
			int		digit;

			if (argi + 1 >= argc) {
				fprintf(stderr, "wavplay: -vol needs a value\n");
				return (1);
			}
			argi++;
			s = argv[argi];
			v = 0;
			digit = 0;
			while (*s >= '0' && *s <= '9') {
				if (v > 100) {
					break;
				}
				v = v * 10 + (unsigned long)(*s - '0');
				digit = 1;
				s++;
			}
			if (!digit || *s != '\0' || v == 0 || v > 100) {
				fprintf(stderr, "wavplay: bad volume (1-100)\n");
				return (1);
			}
			vol_percent = (uint32_t)v;
		} else if (path == NULL) {
			path = arg;
		} else if (epname == NULL) {
			epname = arg;
		} else {
			fprintf(stderr, "usage: wavplay [-vol 1-100] file.wav "
			    "[endpoint]\n");
			return (1);
		}
		argi++;
	}
	if (path == NULL) {
		fprintf(stderr, "usage: wavplay [-vol 1-100] file.wav "
		    "[endpoint]\n");
		return (1);
	}
	return (wavplay_file(path, epname, vol_percent));
}
