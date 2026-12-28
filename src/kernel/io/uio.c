/* !DEFINES!

$define %type uio_t as a synchronous cursor over borrowed I/O buffers
$define %func uio_kernel as procedure with args uio_t *, void *, u64
$define %func uio_user as function with args uio_t *,
	const struct api_io_vector *, u32
$define %func uio_move as function with args uio_t *, void *, u64, int
$define %func uio_copy_to as function with args uio_t *, const void *, u64
$define %func uio_copy_from as function with args uio_t *, void *, u64

*/

/* !SPACE!

$space %internal uio_move
$space %export uio_kernel, uio_user, uio_copy_to, uio_copy_from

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

#include <kernel/api/errno.h>
#include <kernel/io/io.h>
#include <kernel/io/uio.h>
#include <kernel/useraddr.h>
#include <mm/vm/pmap.h>

void
uio_kernel(uio_t *uio, void *base, u64 length)
{
	*uio = (uio_t){ .base = base, .resid = length };
}

int
uio_user(uio_t *uio, const struct api_io_vector *vectors, u32 count)
{
	u64	total, length;
	u32	i;

	total = 0;
	for (i = 0; i < count; i++) {
		length = vectors[i].length;
		if (length > 0x7fffffffU - total) {
			return (-API_ERR_TOO_BIG);
		}
		if (length && !is_user_address((void *)vectors[i].buffer,
		    length)) {
			return (-API_ERR_BAD_ADDR);
		}
		total += length;
	}
	*uio = (uio_t){ .vector = vectors,
	    .resid = total, .nvec = count };
	return (0);
}

static int
uio_move(uio_t *uio, void *buffer, u64 length, int to)
{
	u8	*data, *addr;
	u64	amount, room;
	int	error;

	if (length > uio->resid) {
		return (-API_ERR_BAD_VALUE);
	}
	data = buffer;
	if (uio->vector == NULL) {
		if (length == 0) {
			return (0);
		}
		addr = (u8 *)uio->base + uio->skip;
		if (to) {
			memcpy(addr, data, length);
		} else {
			memcpy(data, addr, length);
		}
		uio->skip += length;
		uio->resid -= length;
		return (0);
	}
	error = io_request_check(uio->request);
	if (error != 0) {
		return (error);
	}
	while (length != 0) {
		while (uio->nvec && uio->skip == uio->vector->length) {
			uio->skip = 0;
			uio->vector++;
			uio->nvec--;
		}
		if (!uio->nvec) {
			return (-API_ERR_BAD_VALUE);
		}
		addr = (u8 *)uio->vector->buffer + uio->skip;
		amount = uio->vector->length - uio->skip;
		if (amount > length) {
			amount = length;
		}
		room = PAGE_SIZE - ((u64)addr & (PAGE_SIZE - 1));
		if (amount > room) {
			amount = room;
		}
		error = to ? copyout(data, addr, amount) :
		    copyin(addr, data, amount);
		if (error != 0) {
			return (-API_ERR_BAD_ADDR);
		}
		uio->skip += amount;
		uio->resid -= amount;
		data += amount;
		length -= amount;
	}
	return (0);
}

int
uio_copy_to(uio_t *uio, const void *source, u64 length)
{
	return (uio_move(uio, (void *)source, length, 1));
}

int
uio_copy_from(uio_t *uio, void *destination, u64 length)
{
	return (uio_move(uio, destination, length, 0));
}
