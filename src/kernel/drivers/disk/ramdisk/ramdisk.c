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

$define %type u32 as 32 bit unsigned
$define %type u8 as 8 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type disk_t as struct with one registered block device and its geometry
$define %type bio_t as struct with one block request, its status and callback
$define %type ramdisk_priv_t as sparse page store and logical disk geometry

$define %func ramdisk_buffer_zero as function with args const u8 *, u32
$define %func ramdisk_chunk_get as function with args ramdisk_priv_t *, u32, int
$define %func ramdisk_block_ptr as function with args ramdisk_priv_t *, u32, int
$define %func ramdisk_transfer as function with args disk_t *, bio_t *, u32 *
$define %func ramdisk_capacity_blocks as function with args u32, u32 *, u64 *
$define %func ramdisk_submit as function with args disk_t *, bio_t *
$define %func ramdisk_init as function with args void *, u32

$const RAMDISK_CHUNK_BYTES as logical span indexed by one sparse chunk
$const RAMDISK_MIN_RESERVE_BYTES as minimum memory kept outside the ramdisk
$const RAMDISK_RESERVE_DIVISOR as fraction of RAM reserved for the kernel
$const RAMDISK_MAX_IO_SECTORS as ceiling on sectors in one ramdisk request

*/

/* !SPACE!

$space %internal ramdisk_buffer_zero, ramdisk_chunk_get, ramdisk_block_ptr
$space %internal ramdisk_transfer, ramdisk_capacity_blocks, ramdisk_submit
$space %export ramdisk_init

*/

#include "ramdisk.h"
#include "../disk.h"
#include <kernel/api/errno.h>
#include <kernel/drivers/disk/bio.h>
#include <kernel/drivers/newbus/newbus.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>
#include <mm/vm/vm_page.h>

#define	BLOCK_SHIFT		12
#define	BLOCK_SIZE		(1U << BLOCK_SHIFT)
#define	SECTORS_PER_BLOCK	(BLOCK_SIZE / 512U)
#define	RAMDISK_CHUNK_BYTES	(20ULL * 1024ULL * 1024ULL)
#define	RAMDISK_BLOCKS_PER_CHUNK	(RAMDISK_CHUNK_BYTES / BLOCK_SIZE)
#define	RAMDISK_MIN_RESERVE_BYTES (64ULL * 1024ULL * 1024ULL)
#define	RAMDISK_RESERVE_DIVISOR	16ULL

#define	RAMDISK_MAX_IO_SECTORS	2048

typedef struct {
	u8		*pool;
	u8		***chunks;
	u64		logical_bytes;
	u64		reserve_bytes;
	u32		pool_blocks;
	u32		extra_blocks;
	u32		chunk_count;
	u32		max_blocks;
	u32		committed_blocks;
	u32		touched_blocks;
} ramdisk_priv_t;

static disk_t		ram_disk;
static device_t	ramdisk_dev;

static int
ramdisk_buffer_zero(const u8 *buffer, u32 size)
{
	u32	i;

	for (i = 0; i < size; i++) {
		if (buffer[i] != 0) {
			return (0);
		}
	}
	return (1);
}

static u8 **
ramdisk_chunk_get(ramdisk_priv_t *priv, u32 index, int create)
{
	u8	**chunk, **fresh;

	if (priv == NULL || index >= priv->chunk_count) {
		return (NULL);
	}
	chunk = __atomic_load_n(&priv->chunks[index], __ATOMIC_ACQUIRE);
	if (chunk != NULL || create == 0) {
		return (chunk);
	}
	fresh = kmem_calloc(RAMDISK_BLOCKS_PER_CHUNK, sizeof(u8 *));
	if (fresh == NULL) {
		return (NULL);
	}
	if (!__atomic_compare_exchange_n(&priv->chunks[index], &chunk, fresh,
	    0, __ATOMIC_RELEASE, __ATOMIC_ACQUIRE)) {
		kmem_free(fresh);
		return (chunk);
	}
	return (fresh);
}

static u8 *
ramdisk_block_ptr(ramdisk_priv_t *priv, u32 bi, int create)
{
	u8	**chunk;
	u8	*block, *fresh;
	u64	phys;
	u32	extra_index, chunk_index, slot;

	if (priv == NULL) {
		return (NULL);
	}
	if (bi < priv->pool_blocks) {
		return (priv->pool + (bi << BLOCK_SHIFT));
	}
	if (bi >= priv->max_blocks || priv->chunks == NULL) {
		return (NULL);
	}
	extra_index = bi - priv->pool_blocks;
	if (extra_index >= priv->extra_blocks) {
		return (NULL);
	}
	chunk_index = extra_index / RAMDISK_BLOCKS_PER_CHUNK;
	slot = extra_index % RAMDISK_BLOCKS_PER_CHUNK;
	chunk = ramdisk_chunk_get(priv, chunk_index, create);
	if (chunk == NULL) {
		return (NULL);
	}
	block = __atomic_load_n(&chunk[slot], __ATOMIC_ACQUIRE);
	if (block != NULL || create == 0) {
		return (block);
	}
	phys = vm_page_alloc_phys(VM_ALLOC_WIRED | VM_ALLOC_ZERO);
	if (phys == 0) {
		return (NULL);
	}
	fresh = (u8 *)(phys + DMAP_BASE);
	if (!__atomic_compare_exchange_n(&chunk[slot], &block, fresh, 0,
	    __ATOMIC_RELEASE, __ATOMIC_ACQUIRE)) {
		(void)vm_page_free_phys(phys);
		return (block);
	}
	__atomic_fetch_add(&priv->committed_blocks, 1, __ATOMIC_RELAXED);
	return (fresh);
}

static int
ramdisk_transfer(disk_t *self, bio_t *bio, u32 *resid)
{
	ramdisk_priv_t	*priv;
	u8		*block, *buf;
	u64		lba;
	u32		i, bi, off, writing, create;

	*resid = bio->nsectors;
	priv = self->private_data;
	if (priv == NULL || priv->pool == NULL) {
		return (BIO_STATUS_NODEV);
	}
	buf = (u8 *)bio->buf;
	writing = (bio->cmd == BIO_WRITE) ? 1 : 0;

	for (i = 0; i < bio->nsectors; i++) {
		lba = bio->lba + (u64)i;
		bi = (u32)(lba / SECTORS_PER_BLOCK);

		if (bi >= priv->max_blocks) {
			if (writing != 0) {
				drivers_log("[RAMDISK] write at lba=%llu past "
				    "logical capacity (%u blocks)\n", lba,
				    priv->max_blocks);
			}
			*resid = bio->nsectors - i;
			return (BIO_STATUS_INVAL);
		}

		off = (u32)(lba % SECTORS_PER_BLOCK) * self->sector_size;
		create = writing != 0 &&
		    !ramdisk_buffer_zero(buf, self->sector_size);
		block = ramdisk_block_ptr(priv, bi, create);

		if (block == NULL && writing == 0) {
			memset(buf, 0, self->sector_size);
		} else if (block == NULL && create == 0) {
			/* A zero write to a sparse block needs no backing page. */
		} else if (block == NULL) {
			drivers_log("[RAMDISK] cannot commit backing page at "
			    "lba=%llu (block %u, free=%llu bytes)\n", lba, bi,
			    (u64)kmem_free_bytes());
			*resid = bio->nsectors - i;
			return (BIO_STATUS_NOMEM);
		} else if (writing != 0) {
			memcpy(block + off, buf, self->sector_size);
		} else {
			memcpy(buf, block + off, self->sector_size);
		}
		if (writing != 0 && bi >= priv->touched_blocks) {
			__atomic_store_n(&priv->touched_blocks, bi + 1,
			    __ATOMIC_RELAXED);
		}
		buf += self->sector_size;
	}
	*resid = 0;
	return (BIO_STATUS_OK);
}

static u32
ramdisk_capacity_blocks(u32 pool_blocks, u32 *extra_blocks,
    u64 *reserve_bytes)
{
	u64	free_bytes, total_bytes, reserve, extra, blocks;

	free_bytes = kmem_free_bytes();
	total_bytes = kmem_total_bytes();
	reserve = total_bytes / RAMDISK_RESERVE_DIVISOR;
	if (reserve < RAMDISK_MIN_RESERVE_BYTES) {
		reserve = RAMDISK_MIN_RESERVE_BYTES;
	}
	if (reserve >= free_bytes) {
		reserve = free_bytes / 4;
	}
	extra = free_bytes - reserve;
	extra -= extra % RAMDISK_CHUNK_BYTES;
	blocks = (u64)pool_blocks + extra / BLOCK_SIZE;
	if (blocks > 0xFFFFFFFFULL) {
		blocks = 0xFFFFFFFFULL;
		extra = (blocks - pool_blocks) * BLOCK_SIZE;
	}
	*extra_blocks = (u32)(extra / BLOCK_SIZE);
	*reserve_bytes = reserve;
	return ((u32)blocks);
}

static int
ramdisk_submit(disk_t *self, bio_t *bio)
{
	u32	resid;
	int	status;

	if (self == NULL || bio == NULL) {
		return (BIO_STATUS_INVAL);
	}

	switch (bio->cmd) {
	case BIO_READ:
	case BIO_WRITE:
		status = ramdisk_transfer(self, bio, &resid);
		bio_done(bio, status, resid);
		return (0);
	case BIO_FLUSH:
		bio_done(bio, BIO_STATUS_OK, 0);
		return (0);
	default:
		return (BIO_STATUS_UNSUPP);
	}
}

static const disk_ops_t ramdisk_ops = {
	.submit		= ramdisk_submit,
	.timeout	= NULL,
};

int
ramdisk_init(void *pool, u32 pool_size)
{
	ramdisk_priv_t	*priv;
	u64		chunk_count, reserve_bytes;
	int		error;

	priv = kmem_alloc(sizeof(ramdisk_priv_t));
	if (priv == NULL) {
		drivers_log("[RAMDISK] Failed to allocate "
		    "private data\n");
		return (-API_ERR_NO_MEMORY);
	}
	memset(priv, 0, sizeof(*priv));
	priv->pool = (u8 *)pool;
	priv->pool_blocks = pool_size / BLOCK_SIZE;
	priv->max_blocks = ramdisk_capacity_blocks(priv->pool_blocks,
	    &priv->extra_blocks, &reserve_bytes);
	priv->reserve_bytes = reserve_bytes;
	priv->logical_bytes = (u64)priv->max_blocks * BLOCK_SIZE;
	chunk_count = ((u64)priv->extra_blocks + RAMDISK_BLOCKS_PER_CHUNK - 1) /
	    RAMDISK_BLOCKS_PER_CHUNK;
	if (chunk_count > 0xFFFFFFFFULL) {
		chunk_count = 0xFFFFFFFFULL;
	}
	priv->chunk_count = (u32)chunk_count;
	if (priv->pool != NULL) {
		memset(priv->pool, 0, pool_size);
	}
	if (priv->chunk_count != 0) {
		priv->chunks = kmem_calloc(priv->chunk_count, sizeof(u8 **));
		if (priv->chunks == NULL) {
			drivers_log("[RAMDISK] sparse chunk index allocation "
			    "failed\n");
			kmem_free(priv);
			return (-API_ERR_NO_MEMORY);
		}
	}

	memset(&ram_disk, 0, sizeof(ram_disk));
	strcpy(ram_disk.name, "ramdisk0");
	ram_disk.type = DISK_TYPE_RAM;
	ram_disk.sector_size = 512;
	ram_disk.total_sectors = (u64)priv->max_blocks *
	    SECTORS_PER_BLOCK;
	ram_disk.max_io_sectors = RAMDISK_MAX_IO_SECTORS;
	ram_disk.flags = DISK_F_NO_FLUSH;
	ram_disk.private_data = priv;
	ram_disk.ops = &ramdisk_ops;

	ram_disk.dev = ramdisk_dev;
	error = disk_register(&ram_disk);
	if (error < 0) {
		ram_disk.private_data = NULL;
		kmem_free(priv->chunks);
		kmem_free(priv);
		return (error);
	}

	drivers_log("[RAMDISK] Initialized sparse store: pool=%u MiB, "
	    "logical=%llu MiB, chunks=%u x %llu MiB, reserve=%llu MiB\n",
	    pool_size / (1024U * 1024U),
	    priv->logical_bytes / (1024ULL * 1024ULL), priv->chunk_count,
	    RAMDISK_CHUNK_BYTES / (1024ULL * 1024ULL),
	    priv->reserve_bytes / (1024ULL * 1024ULL));
	return (0);
}

static void
ramdisk_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "ramdisk", 0) == NULL) {
		device_add_child(parent, "ramdisk", 0);
	}
}

static int
ramdisk_probe(device_t dev)
{
	const newbus_bootinfo_t	*boot;

	(void)dev;
	boot = newbus_get_bootinfo();
	if (boot == NULL || boot->module_pool == NULL ||
	    boot->module_pool_size == 0) {
		return (-1);
	}
	return (80);
}

static int
ramdisk_attach(device_t dev)
{
	const newbus_bootinfo_t	*boot;

	ramdisk_dev = dev;
	boot = newbus_get_bootinfo();
	if (boot == NULL) {
		return (-1);
	}
	return (ramdisk_init(boot->module_pool, boot->module_pool_size));
}

static devclass_t ramdisk_devclass = {
	.name		= "disk",
	.maxunit	= 8,
};

static driver_t ramdisk_driver = {
	.name		= "ramdisk",
	.identify	= ramdisk_identify,
	.probe		= ramdisk_probe,
	.attach		= ramdisk_attach,
};

FIRMWARE_DRIVER_MODULE(ramdisk, ramdisk_driver, ramdisk_devclass,
    NEWBUS_PASS_STORAGE, NEWBUS_ORDER_FIRST);
