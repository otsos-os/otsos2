/* !DEFINES!

$define %type nsfsr_read_fn as callback reading 512-byte sectors
$define %type nsfsr_volume_t as a boot reader and its immutable checkpoint
$define %type nsfsr_entry_t as the identity and size of a boot file
$define %func nsfsr_mount as function with args nsfsr_volume_t *, nsfsr_read_fn,
	void *, u64, u64
$define %func nsfsr_lookup as function with args nsfsr_volume_t *, const char *,
	nsfsr_entry_t *
$define %func nsfsr_read as function with args nsfsr_volume_t *,
	const nsfsr_entry_t *, void *, u32, u32 *

*/

/* !SPACE!

$space %export nsfsr_read_fn, nsfsr_volume_t, nsfsr_entry_t
$space %export nsfsr_mount, nsfsr_lookup, nsfsr_read

*/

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

#ifndef BOOTLOADER_NSFSREAD_H
#define BOOTLOADER_NSFSREAD_H

#include <boot/bootloader/lib/types.h>

#define NSFSR_UNIT		4096U
#define NSFSR_TYPE_FILE		1U

typedef int	(*nsfsr_read_fn)(void *, u64, u32, void *);

typedef struct {
	u64	inode;
	u64	size;
	u8	type;
} nsfsr_entry_t;

typedef struct {
	nsfsr_read_fn	read;
	void		*ctx;
	u64		base_lba, blocks, first, generation, root, cached;
	u32		root_crc, cached_crc;
	u8		uuid[16];
	u8		page[NSFSR_UNIT];
} nsfsr_volume_t;

int	nsfsr_mount(nsfsr_volume_t *, nsfsr_read_fn, void *, u64, u64);
int	nsfsr_lookup(nsfsr_volume_t *, const char *, nsfsr_entry_t *);
int	nsfsr_read(nsfsr_volume_t *, const nsfsr_entry_t *, void *, u32, u32 *);

#endif
