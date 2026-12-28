/* !DEFINES!

$define %type uio_t as a synchronous cursor over borrowed I/O buffers
$define %func uio_kernel as procedure with args uio_t *, void *, u64
$define %func uio_user as function with args uio_t *,
	const struct api_io_vector *, u32
$define %func uio_copy_to as function with args uio_t *, const void *, u64
$define %func uio_copy_from as function with args uio_t *, void *, u64

*/

/* !SPACE!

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

#ifndef KERNEL_IO_UIO_H
#define KERNEL_IO_UIO_H

#include <kernel/api/io_abi.h>
#include <mlibc/mlibc.h>

struct io_request;

/*
 * A copy of the cursor is an independent checkpoint. Descriptors are
 * immutable kernel storage. User addresses belong to the calling process
 * and may fault, so no spin lock may be held across a user transfer.
 */
typedef struct uio {
	const struct api_io_vector *vector;
	struct io_request	*request;
	void			*base;
	u64			resid, skip;
	u32			nvec;
} uio_t;

void	uio_kernel(uio_t *, void *, u64);
int	uio_user(uio_t *, const struct api_io_vector *, u32);
int	uio_copy_to(uio_t *, const void *, u64);
int	uio_copy_from(uio_t *, void *, u64);

#endif
