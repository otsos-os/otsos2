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
$define %type audio_info_t as endpoint format and state descriptor
$define %type audio_buffer_info_t as ring capacity and available/free bytes
$define %type uint32_t as 32 bit unsigned
$define %type uint64_t as 64 bit unsigned
$define %type size_t as object size
$define %type ssize_t as signed object size

$define %func audioWrite as function with args audio_t, const void *, size_t
$define %func audioRead as function with args audio_t, void *, size_t
$define %func audioBytesFree as function with args audio_t
$define %func audioBytesAvailable as function with args audio_t
$define %func audioPacedWait as function with args uint32_t

*/

/* !SPACE!

$space %export audioWrite, audioRead
$space %export audioBytesFree, audioBytesAvailable
$space %internal audioPacedWait

*/

#include <libaudio.h>
#include <native.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include "private.h"

int
audioPacedWait(uint32_t ms)
{
	struct kevent	ch;
	struct kevent	ev;
	int		kq;
	int		ret;

	kq = eventKqueue();
	if (kq < 0) {
		return (-1);
	}
	memset(&ch, 0, sizeof(ch));
	ch.ident = 1;
	ch.filter = EVFILT_TIMER;
	ch.flags = EV_ADD | EV_ENABLE | EV_ONESHOT;
	if (ms == 0) {
		ms = 1;
	}
	/* EVFILT_TIMER uses milliseconds unless NOTE_* selects another unit. */
	ch.data = (int64_t)ms;
	ret = eventWait(kq, &ch, 1, &ev, 1, (int64_t)ms + 1);
	eventClose(kq);
	return (ret < 0 ? -1 : 0);
}

int
audioWrite(audio_t h, const void *buf, size_t count)
{
	audio_buffer_info_t buffer;
	const uint8_t	*src;
	size_t		done, amount;
	ssize_t		n;

	if (h < 0 || (buf == NULL && count != 0)) {
		errno = EINVAL;
		return (-1);
	}
	if (count > INT_MAX) {
		errno = EOVERFLOW;
		return (-1);
	}
	src = (const uint8_t *)buf;
	done = 0;
	while (done < count) {
		if (audioGetBufferInfo(h, &buffer) != 0) {
			return (-1);
		}
		amount = count - done;
		if (buffer.free < amount) {
			amount = (size_t)buffer.free;
		}
		if (amount == 0) {
			if (audioPacedWait(0) != 0) {
				return (-1);
			}
			continue;
		}
		/* Copy only samples that can enter the hardware ring now. */
		n = entityWrite(h, src + done, amount);
		if (n > 0) {
			done += (size_t)n;
			continue;
		}
		if (n == 0) {
			if (audioPacedWait(0) != 0) {
				return (-1);
			}
			continue;
		}
		return (-1);
	}
	return ((int)done);
}

int
audioRead(audio_t h, void *buf, size_t count)
{
	audio_info_t info;
	audio_buffer_info_t buffer;
	uint8_t	*dst;
	size_t	done, amount;
	ssize_t	n;
	uint32_t width;

	if (h < 0 || (buf == NULL && count != 0)) {
		errno = EINVAL;
		return (-1);
	}
	if (count > INT_MAX) {
		errno = EOVERFLOW;
		return (-1);
	}
	if (count == 0) {
		return (0);
	}
	if (audioGetInfo(h, &info) != 0) {
		return (-1);
	}
	width = audioContainerBytes(info.container);
	if (width == 0 || count % width != 0) {
		errno = EINVAL;
		return (-1);
	}
	dst = (uint8_t *)buf;
	done = 0;
	while (done < count) {
		if (audioGetBufferInfo(h, &buffer) != 0) {
			return (-1);
		}
		amount = count - done;
		if (buffer.available < amount) {
			amount = (size_t)buffer.available;
		}
		amount -= amount % width;
		if (amount == 0) {
			if (audioPacedWait(0) != 0) {
				return (-1);
			}
			continue;
		}
		n = entityRead(h, dst + done, amount);
		if (n > 0) {
			done += (size_t)n;
			continue;
		}
		if (n == 0) {
			if (audioPacedWait(0) != 0) {
				return (-1);
			}
			continue;
		}
		return (-1);
	}
	return ((int)done);
}


int
audioBytesFree(audio_t h)
{
	audio_buffer_info_t buffer;

	if (audioGetBufferInfo(h, &buffer) != 0) {
		return (0);
	}
	return (buffer.free > 0x7fffffffU ? 0x7fffffff : (int)buffer.free);
}

int
audioBytesAvailable(audio_t h)
{
	audio_buffer_info_t buffer;

	if (audioGetBufferInfo(h, &buffer) != 0) {
		return (0);
	}
	return (buffer.available > 0x7fffffffU ? 0x7fffffff :
	    (int)buffer.available);
}
