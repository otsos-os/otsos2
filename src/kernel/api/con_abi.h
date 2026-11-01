/* !DEFINES!

$define %type api_con_mode as terminal byte processing flags and control bytes
$define %type api_con_size as terminal window geometry without rendering state
$define %type api_con_create as console session creation and returned handles
$define %type api_con_info as console identity, queue state and session metadata
$define %type api_con_set_mode as terminal settings with an apply action
$define %type api_con_flush as terminal input and output queue selection
$define %type api_con_foreground as terminal foreground process group
$define %type api_con_attach as terminal attachment request for a process
$define %type api_con_state as terminal peer and queue state
$define %type api_con_lock as POSIX slave-opening lock state


*/

/* !SPACE!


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

#ifndef KERNEL_API_CON_ABI_H
#define KERNEL_API_CON_ABI_H

#include <stdint.h>

/* Console controls are entity I/O operations, never syscall numbers. */
#define CON_CTL_CREATE 0x1000U
#define CON_CTL_GET_INFO 0x1001U
#define CON_CTL_GET_MODE 0x1002U
#define CON_CTL_SET_MODE 0x1003U
#define CON_CTL_GET_SIZE 0x1004U
#define CON_CTL_SET_SIZE 0x1005U
#define CON_CTL_FLUSH 0x1006U
#define CON_CTL_DRAIN 0x1007U
#define CON_CTL_GET_FOREGROUND 0x1008U
#define CON_CTL_SET_FOREGROUND 0x1009U
#define CON_CTL_ATTACH 0x100aU
#define CON_CTL_DETACH 0x100bU
#define CON_CTL_HANGUP 0x100cU
#define CON_CTL_GET_STATE 0x100dU
#define CON_CTL_GET_LOCK 0x100eU
#define CON_CTL_SET_LOCK 0x100fU

#define CON_FACTORY_PATH "/Entity/Interface/Con/Factory"
#define CON_LOG_PATH "/Entity/Interface/Con/Log"
#define CON_NCCS 32U
#define CON_MODE_NOW 0U
#define CON_MODE_DRAIN 1U
#define CON_MODE_FLUSH 2U
#define CON_FLUSH_INPUT 0x00000001U
#define CON_FLUSH_OUTPUT 0x00000002U
#define CON_STATE_HOST_OPEN 0x00000001U
#define CON_STATE_INPUT_OPEN 0x00000002U
#define CON_STATE_OUTPUT_OPEN 0x00000004U
#define CON_STATE_HUNGUP 0x00000008U
#define CON_STATE_SLAVE_LOCKED 0x00000010U

#define CON_CC_VINTR 0
#define CON_CC_VQUIT 1
#define CON_CC_VERASE 2
#define CON_CC_VKILL 3
#define CON_CC_VEOF 4
#define CON_CC_VTIME 5
#define CON_CC_VMIN 6
#define CON_CC_VSTART 8
#define CON_CC_VSTOP 9
#define CON_CC_VSUSP 10
#define CON_CC_VEOL 11
#define CON_CC_VREPRINT 12
#define CON_CC_VDISCARD 13
#define CON_CC_VWERASE 14
#define CON_CC_VLNEXT 15
#define CON_CC_VEOL2 16

#define CON_IFLAG_IGNBRK 0000001U
#define CON_IFLAG_BRKINT 0000002U
#define CON_IFLAG_IGNPAR 0000004U
#define CON_IFLAG_PARMRK 0000010U
#define CON_IFLAG_INPCK 0000020U
#define CON_IFLAG_ISTRIP 0000040U
#define CON_IFLAG_INLCR 0000100U
#define CON_IFLAG_IGNCR 0000200U
#define CON_IFLAG_ICRNL 0000400U
#define CON_IFLAG_IXON 0001000U
#define CON_IFLAG_IXANY 0004000U
#define CON_IFLAG_IXOFF 0010000U
#define CON_IFLAG_IMAXBEL 0020000U
#define CON_IFLAG_IUTF8 0040000U
#define CON_OFLAG_OPOST 0000001U
#define CON_OFLAG_OLCUC 0000002U
#define CON_OFLAG_ONLCR 0000004U
#define CON_OFLAG_OCRNL 0000010U
#define CON_OFLAG_ONOCR 0000020U
#define CON_OFLAG_ONLRET 0000040U
#define CON_CFLAG_CBAUD 0010017U
#define CON_CFLAG_CSIZE 0000060U
#define CON_CFLAG_CS5 0000000U
#define CON_CFLAG_CS6 0000020U
#define CON_CFLAG_CS7 0000040U
#define CON_CFLAG_CS8 0000060U
#define CON_CFLAG_CSTOPB 0000100U
#define CON_CFLAG_CREAD 0000200U
#define CON_CFLAG_PARENB 0000400U
#define CON_CFLAG_PARODD 0001000U
#define CON_CFLAG_HUPCL 0002000U
#define CON_CFLAG_CLOCAL 0004000U
#define CON_LFLAG_ISIG 0000001U
#define CON_LFLAG_ICANON 0000002U
#define CON_LFLAG_ECHO 0000010U
#define CON_LFLAG_ECHOE 0000020U
#define CON_LFLAG_ECHOK 0000040U
#define CON_LFLAG_ECHONL 0000100U
#define CON_LFLAG_NOFLSH 0000200U
#define CON_LFLAG_TOSTOP 0000400U
#define CON_LFLAG_ECHOCTL 0001000U
#define CON_LFLAG_ECHOPRT 0002000U
#define CON_LFLAG_ECHOKE 0004000U
#define CON_LFLAG_FLUSHO 0010000U
#define CON_LFLAG_PENDIN 0040000U
#define CON_LFLAG_IEXTEN 0100000U

struct api_con_mode {
	uint32_t iflag, oflag, cflag, lflag;
	uint8_t cc[CON_NCCS];
	uint32_t ispeed, ospeed;
};

struct api_con_size {
	uint16_t rows, cols, xpixel, ypixel;
};

struct api_con_create {
	uint32_t size, flags;
	struct api_con_size initial_size;
	int32_t host, input, output, control;
	uint64_t session_id;
};

struct api_con_info {
	uint32_t size, flags;
	uint64_t session_id;
	struct api_con_size window;
	uint32_t input_bytes, output_bytes;
	uint32_t foreground_pgrp, session;
	uint32_t state, reserved;
};

struct api_con_set_mode {
	struct api_con_mode mode;
	uint32_t action, reserved;
};

struct api_con_flush {
	uint32_t queues, reserved;
};

struct api_con_foreground {
	uint32_t pgid, reserved;
};

struct api_con_attach {
	uint32_t pid, flags;
};

struct api_con_state {
	uint32_t state, flags;
	uint32_t input_bytes, output_bytes;
};

struct api_con_lock {
	uint32_t locked, reserved;
};

_Static_assert(sizeof(struct api_con_mode) == 56, "console mode ABI");
_Static_assert(sizeof(struct api_con_size) == 8, "console size ABI");
_Static_assert(sizeof(struct api_con_create) == 40, "console creation ABI");
_Static_assert(sizeof(struct api_con_info) == 48, "console information ABI");
_Static_assert(sizeof(struct api_con_set_mode) == 64, "console apply ABI");

#endif
