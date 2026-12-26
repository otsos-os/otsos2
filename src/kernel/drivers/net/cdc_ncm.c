/* !DEFINES!

$define %func ncm_configure as function with args ncm_t *, const ncm_params_t *,
    u32
$define %func ncm_encode as function with args ncm_t *, usbnet_t *, u32
$define %func ncm_decode as function with args ncm_t *, usbnet_t *,
    const u8 *, u32
$define %func ncm_align as function with args u32, u32
$define %func ncm_payload as function with args const ncm_params_t *, u32
$define %func ncm_get as function with args const u8 *, u32
$define %func ncm_put as procedure with args u8 *, u32, u32
$define %func ncm_claim as function with args ncm_t *, u32, u32, u32
$define %func ncm_crc as function with args const u8 *, u32
$define %func ncm_walk as function with args ncm_t *, usbnet_t *,
    const u8 *, u32, u32, int

*/

/* !SPACE!

$space %export ncm_configure, ncm_encode, ncm_decode
$space %internal ncm_align, ncm_payload, ncm_get, ncm_put
$space %internal ncm_claim, ncm_crc, ncm_walk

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

#include <kernel/drivers/net/cdc_ncm.h>

#define	NCM_NTH16	0x484d434eU
#define	NCM_NTH32	0x686d636eU
#define	NCM_NDP16	0x304d434eU
#define	NCM_NDP32	0x306d636eU
#define	NCM_CRC		0x01000000U

_Static_assert(sizeof(ncm_params_t) == 28, "CDC NCM parameter size");

static u32
ncm_get(const u8 *p, u32 width)
{
	u32	value;

	value = p[0] | ((u32)p[1] << 8);
	if (width == 4) {
		value |= ((u32)p[2] << 16) | ((u32)p[3] << 24);
	}
	return (value);
}

static void
ncm_put(u8 *p, u32 width, u32 value)
{
	p[0] = value;
	p[1] = value >> 8;
	if (width == 4) {
		p[2] = value >> 16;
		p[3] = value >> 24;
	}
}

static u32
ncm_align(u32 offset, u32 alignment)
{
	return ((offset + alignment - 1) & ~(alignment - 1));
}

static u32
ncm_payload(const ncm_params_t *p, u32 offset)
{
	u32	mod;

	mod = (offset + ETHERNET_HEADER_LEN) % p->out_divisor;
	return (offset + (p->out_divisor + p->out_remainder - mod) %
	    p->out_divisor);
}

int
ncm_configure(ncm_t *ncm, const ncm_params_t *params, u32 capacity)
{
	u32	width, table, first;

	if (params->length != sizeof(*params) || !(params->formats & 1) ||
	    params->in_max < 2048 || params->out_max < 2048 ||
	    params->out_alignment < 4 || params->in_alignment < 4 ||
	    (params->out_alignment & (params->out_alignment - 1)) ||
	    (params->in_alignment & (params->in_alignment - 1)) ||
	    !params->out_divisor || !params->in_divisor ||
	    capacity < 2048 || capacity > NCM_BUFFER_SIZE) {
		return (-1);
	}
	ncm->params = *params;
	ncm->params.out_remainder %= params->out_divisor;
	ncm->params.in_remainder %= params->in_divisor;
	ncm->sequence = 0;
	ncm->wide = (params->formats & 2) && capacity > 65535 &&
	    (params->in_max > 65535 || params->out_max > 65535);
	if (!ncm->wide && capacity > 65535) {
		capacity = 65535;
	}
	ncm->rx_max = params->in_max < capacity ? params->in_max : capacity;
	ncm->tx_max = params->out_max < capacity ? params->out_max : capacity;
	width = ncm->wide ? 4 : 2;
	table = ncm_align(8 + 2 * width, params->out_alignment);
	first = ncm_payload(&ncm->params, table + 8 * width);
	return (first + ETHERNET_FRAME_MAX <= ncm->tx_max ? 0 : -1);
}


u32
ncm_encode(ncm_t *ncm, usbnet_t *net, u32 count)
{
	const ncm_params_t	*p;
	usbnet_frame_t		*frame;
	u8			*buf, *entry;
	u32			width, header, table, offset, end, i;

	p = &ncm->params;
	width = ncm->wide ? 4 : 2;
	header = 8 + 2 * width;
	table = ncm_align(header, p->out_alignment);
	if (p->out_datagrams && count > p->out_datagrams) {
		count = p->out_datagrams;
	}
	while (count) {
		end = table + (6 + 2 * count) * width;
		if (ncm_payload(p, end) + net->queue[net->tx_head].length <=
		    ncm->tx_max) {
			break;
		}
		count--;
	}
	if (!count) {
		return (0);
	}
	buf = net->tx;
	memset(buf, 0, end);
	entry = buf + table + 4 * width;
	for (i = 0; i < count; i++) {
		frame = &net->queue[(net->tx_head + i) % USBNET_DEPTH];
		offset = ncm_payload(p, end);
		if (offset + frame->length > ncm->tx_max) {
			break;
		}
		memset(buf + end, 0, offset - end);
		memcpy(buf + offset, frame->data, frame->length);
		ncm_put(entry, width, offset);
		ncm_put(entry + width, width, frame->length);
		entry += 2 * width;
		end = offset + frame->length;
	}
	ncm_put(buf, 4, ncm->wide ? NCM_NTH32 : NCM_NTH16);
	ncm_put(buf + 4, 2, header);
	ncm_put(buf + 6, 2, ncm->sequence++);
	ncm_put(buf + 8, width, end);
	ncm_put(buf + 8 + width, width, table);
	ncm_put(buf + table, 4, ncm->wide ? NCM_NDP32 : NCM_NDP16);
	ncm_put(buf + table + 4, 2, (6 + 2 * i) * width);
	net->tx_length = end;
	net->tx_zlp = end < p->out_max &&
	    !(end % net->bulk_out->max_packet_size);
	return (i);
}

static int
ncm_claim(ncm_t *ncm, u32 limit, u32 offset, u32 size)
{
	u32	i, bit;

	if (offset > limit || size > limit - offset) {
		return (-1);
	}
	for (i = offset; i < offset + size; i++) {
		bit = 1U << (i & 7);
		if (ncm->used[i >> 3] & bit) {
			return (-1);
		}
		ncm->used[i >> 3] |= bit;
	}
	return (0);
}

static u32
ncm_crc(const u8 *data, u32 length)
{
	u32	crc, i;

	crc = ~0U;
	while (length--) {
		crc ^= *data++;
		for (i = 0; i < 8; i++) {
			crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320U : 0);
		}
	}
	return (~crc);
}

/* Validate every range before publishing any frames. Marking NDP bytes
 * also catches cycles without imposing an arbitrary chain length. */
static int
ncm_walk(ncm_t *ncm, usbnet_t *net, const u8 *buf, u32 limit, u32 table,
    int deliver)
{
	const u8	*ndp;
	u32		width, signature, size, i, offset, length, crc;

	width = ncm->wide ? 4 : 2;
	signature = ncm->wide ? NCM_NDP32 : NCM_NDP16;
	while (table) {
		if (table % ncm->params.in_alignment ||
		    table > limit || limit - table < 8 * width) {
			return (-1);
		}
		ndp = buf + table;
		crc = ncm_get(ndp, 4) ^ signature;
		size = ncm_get(ndp + 4, 2);
		if ((crc && crc != NCM_CRC) || size < 8 * width ||
		    size % (2 * width) || size > limit - table ||
		    (!deliver && ncm_claim(ncm, limit, table, size))) {
			return (-1);
		}
		for (i = 4 * width; i < size; i += 2 * width) {
			offset = ncm_get(ndp + i, width);
			length = ncm_get(ndp + i + width, width);
			if (!offset || !length) {
				break;
			}
			if (!deliver) {
				if (length < ETHERNET_HEADER_LEN +
				    (crc ? 4 : 0) ||
				    ncm_claim(ncm, limit, offset, length)) {
					return (-1);
				}
				continue;
			}
			if (crc) {
				length -= 4;
				if (ncm_crc(buf + offset, length) !=
				    ncm_get(buf + offset + length, 4)) {
					net->ndev.rx_dropped++;
					continue;
				}
			}
			usbnet_deliver(net, buf + offset, length);
		}
		if (i == size) {
			return (-1);
		}
		table = ncm_get(ndp + 4 + width, width);
	}
	return (0);
}

int
ncm_decode(ncm_t *ncm, usbnet_t *net, const u8 *buf, u32 length)
{
	u32	width, header, block, table;

	width = ncm->wide ? 4 : 2;
	header = 8 + 2 * width;
	if (length < header || length > ncm->rx_max ||
	    ncm_get(buf, 4) != (ncm->wide ? NCM_NTH32 : NCM_NTH16) ||
	    ncm_get(buf + 4, 2) != header) {
		return (-1);
	}
	block = ncm_get(buf + 8, width);
	table = ncm_get(buf + 8 + width, width);
	if (!block && length < ncm->rx_max) {
		block = length;
	}
	if (block < header || block > length || !table) {
		return (-1);
	}
	memset(ncm->used, 0, (block + 7) / 8);
	if (ncm_claim(ncm, block, 0, header) ||
	    ncm_walk(ncm, net, buf, block, table, 0)) {
		return (-1);
	}
	return (ncm_walk(ncm, net, buf, block, table, 1));
}
