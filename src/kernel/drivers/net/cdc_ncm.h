/* !DEFINES!

$define %type ncm_params_t as USB CDC NCM 1.0 table 6-3 parameters
$define %type ncm_t as negotiated transfer format and RX validation bitmap
$define %func ncm_configure as function with args ncm_t *, const ncm_params_t *,
    u32
$define %func ncm_encode as function with args ncm_t *, usbnet_t *, u32
$define %func ncm_decode as function with args ncm_t *, usbnet_t *,
    const u8 *, u32

*/

/* !SPACE!

$space %export ncm_configure, ncm_encode, ncm_decode

*/

/*
 * BSD 2-Clause License
 *
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef KERNEL_DRIVERS_NET_CDC_NCM_H
#define KERNEL_DRIVERS_NET_CDC_NCM_H

#include <kernel/drivers/net/usbnet.h>

#define	NCM_BUFFER_SIZE	65536U

typedef struct {
	u16	length, formats;
	u32	in_max;
	u16	in_divisor, in_remainder, in_alignment, reserved;
	u32	out_max;
	u16	out_divisor, out_remainder, out_alignment, out_datagrams;
} __attribute__((packed)) ncm_params_t;

typedef struct {
	ncm_params_t	params;
	u32		rx_max, tx_max;
	u16		sequence;
	u8		wide;
	u8		used[NCM_BUFFER_SIZE / 8];
} ncm_t;

int	ncm_configure(ncm_t *ncm, const ncm_params_t *params, u32 capacity);
u32	ncm_encode(ncm_t *ncm, usbnet_t *net, u32 count);
int	ncm_decode(ncm_t *ncm, usbnet_t *net, const u8 *buf, u32 length);

#endif
