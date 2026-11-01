/* !DEFINES!

$define %type api_con_create as console endpoints returned through entity I/O
$define %type api_con_mode as console byte processing flags and control bytes
$define %type api_con_size as console geometry independent of rendering

$define %func conCreate as function with args const struct api_con_size *size,
	struct api_con_create *result
$define %func conGetInfo as function with args int handle, struct api_con_info
	*info
$define %func conGetMode as function with args int handle, struct api_con_mode
	*mode
$define %func conSetMode as function with args int handle, const struct
	api_con_mode *mode, uint32_t action
$define %func conEnterRaw as function with args int handle, struct api_con_mode
	*saved
$define %func conRestoreMode as function with args int handle, const struct
	api_con_mode *saved
$define %func conGetSize as function with args int handle, struct api_con_size
	*size
$define %func conSetSize as function with args int handle, const struct
	api_con_size *size
$define %func conFlush as function with args int handle, uint32_t queues
$define %func conDrain as function with args int handle
$define %func conGetForeground as function with args int handle, uint32_t *pgid
$define %func conSetForeground as function with args int handle, uint32_t pgid
$define %func conAttach as function with args int handle, uint32_t pid, uint32_t
	flags
$define %func conDetach as function with args int handle
$define %func conHangup as function with args int handle
$define %func conGetState as function with args int handle, struct api_con_state
	*state
$define %func conGetLock as function with args int handle, uint32_t *locked
$define %func conSetLock as function with args int handle, uint32_t locked

*/

/* !SPACE!

$space %export conCreate
$space %export conGetInfo
$space %export conGetMode
$space %export conSetMode
$space %export conEnterRaw
$space %export conRestoreMode
$space %export conGetSize
$space %export conSetSize
$space %export conFlush
$space %export conDrain
$space %export conGetForeground
$space %export conSetForeground
$space %export conAttach
$space %export conDetach
$space %export conHangup
$space %export conGetState
$space %export conGetLock
$space %export conSetLock

*/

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
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <errno.h>
#include <native.h>
#include <string.h>

int
conCreate(const struct api_con_size *size, struct api_con_create *result)
{
	struct api_con_size initial_size;
	int factory, status, saved_errno;

	if (result == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(&initial_size, 0, sizeof(initial_size));
	if (size != NULL) {
		initial_size = *size;
	}
	memset(result, 0, sizeof(*result));
	result->size = sizeof(*result);
	result->host = result->input = result->output = result->control = -1;
	result->initial_size = initial_size;
	factory = entityOpen(CON_FACTORY_PATH, ENTITY_ACCESS_DEFAULT);
	if (factory < 0) {
		return (-1);
	}
	status = entityIoctl(factory, CON_CTL_CREATE, result);
	saved_errno = errno;
	(void)entityClose(factory);
	errno = saved_errno;
	return (status);
}

int
conGetInfo(int handle, struct api_con_info *info)
{
	if (info == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(info, 0, sizeof(*info));
	info->size = sizeof(*info);
	return (entityIoctl(handle, CON_CTL_GET_INFO, info));
}

int
conGetMode(int handle, struct api_con_mode *mode)
{
	return (entityIoctl(handle, CON_CTL_GET_MODE, mode));
}

int
conSetMode(int handle, const struct api_con_mode *mode, uint32_t action)
{
	struct api_con_set_mode request;

	if (mode == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(&request, 0, sizeof(request));
	request.mode = *mode;
	request.action = action;
	return (entityIoctl(handle, CON_CTL_SET_MODE, &request));
}

int
conEnterRaw(int handle, struct api_con_mode *saved)
{
	struct api_con_mode mode;

	if (conGetMode(handle, &mode) < 0) {
		return (-1);
	}
	if (saved != NULL) {
		*saved = mode;
	}
	mode.iflag &= ~(CON_IFLAG_BRKINT | CON_IFLAG_ICRNL | CON_IFLAG_INPCK |
			CON_IFLAG_ISTRIP | CON_IFLAG_IXON);
	mode.oflag &= ~CON_OFLAG_OPOST;
	mode.cflag = (mode.cflag & ~CON_CFLAG_CSIZE) | CON_CFLAG_CS8;
	mode.lflag &= ~(CON_LFLAG_ECHO | CON_LFLAG_ECHOE | CON_LFLAG_ECHOK |
			CON_LFLAG_ECHONL | CON_LFLAG_ECHOCTL |
			CON_LFLAG_ECHOPRT | CON_LFLAG_ECHOKE |
			CON_LFLAG_ICANON | CON_LFLAG_IEXTEN | CON_LFLAG_ISIG);
	mode.cc[CON_CC_VMIN] = 1;
	mode.cc[CON_CC_VTIME] = 0;
	return (conSetMode(handle, &mode, CON_MODE_NOW));
}

int
conRestoreMode(int handle, const struct api_con_mode *saved)
{
	return (conSetMode(handle, saved, CON_MODE_NOW));
}

int
conGetSize(int handle, struct api_con_size *size)
{
	return (entityIoctl(handle, CON_CTL_GET_SIZE, size));
}

int
conSetSize(int handle, const struct api_con_size *size)
{
	struct api_con_size request;

	if (size == NULL) {
		errno = EINVAL;
		return (-1);
	}
	request = *size;
	return (entityIoctl(handle, CON_CTL_SET_SIZE, &request));
}

int
conFlush(int handle, uint32_t queues)
{
	struct api_con_flush request;

	memset(&request, 0, sizeof(request));
	request.queues = queues;
	return (entityIoctl(handle, CON_CTL_FLUSH, &request));
}

int
conDrain(int handle)
{
	return (entityIoctl(handle, CON_CTL_DRAIN, NULL));
}

int
conGetForeground(int handle, uint32_t *pgid)
{
	struct api_con_foreground request;
	int status;

	if (pgid == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(&request, 0, sizeof(request));
	status = entityIoctl(handle, CON_CTL_GET_FOREGROUND, &request);
	if (status == 0) {
		*pgid = request.pgid;
	}
	return (status);
}

int
conSetForeground(int handle, uint32_t pgid)
{
	struct api_con_foreground request;

	memset(&request, 0, sizeof(request));
	request.pgid = pgid;
	return (entityIoctl(handle, CON_CTL_SET_FOREGROUND, &request));
}

int
conAttach(int handle, uint32_t pid, uint32_t flags)
{
	struct api_con_attach request;

	request.pid = pid;
	request.flags = flags;
	return (entityIoctl(handle, CON_CTL_ATTACH, &request));
}

int
conDetach(int handle)
{
	return (entityIoctl(handle, CON_CTL_DETACH, NULL));
}

int
conHangup(int handle)
{
	return (entityIoctl(handle, CON_CTL_HANGUP, NULL));
}

int
conGetState(int handle, struct api_con_state *state)
{
	return (entityIoctl(handle, CON_CTL_GET_STATE, state));
}

int
conGetLock(int handle, uint32_t *locked)
{
	struct api_con_lock request;
	int status;

	if (locked == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(&request, 0, sizeof(request));
	status = entityIoctl(handle, CON_CTL_GET_LOCK, &request);
	if (status == 0) {
		*locked = request.locked;
	}
	return (status);
}

int
conSetLock(int handle, uint32_t locked)
{
	struct api_con_lock request;

	memset(&request, 0, sizeof(request));
	request.locked = locked;
	return (entityIoctl(handle, CON_CTL_SET_LOCK, &request));
}
