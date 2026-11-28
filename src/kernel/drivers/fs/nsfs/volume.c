/* !DEFINES!

$define %func nsfs_crc as function with args const void *, size_t
$define %func nsfs_block_read as function with args disk_t *, u64, void *
$define %func nsfs_block_write as function with args disk_t *, u64, const void *
$define %func map_pages as function with args u64
$define %func map_address as function with args u32, u32, u32
$define %func map_test as function with args const u8 *, u64
$define %func map_mark as procedure with args u8 *, u64, int
$define %func map_digest as function with args const u8 *, u32
$define %func map_write as function with args disk_t *, nsfs_bitmap_page *,
	const nsfs_super *, u32, const u8 *
$define %func map_load as function with args disk_t *, const nsfs_super *, u8 *
$define %func read_checkpoint as function with args disk_t *, u32, nsfs_super *
$define %func nsfs_probe_disk as function with args disk_t *
$define %func nsfs_mount_disk as function with args disk_t *, const u8 *,
	u64, int, nsfs_volume **
$define %func nsfs_unmount_disk as procedure with args nsfs_volume *
$define %func nsfs_format_disk as function with args disk_t *, u64
$define %func nsfs_blocks_add as function with args nsfs_blocks *, u64
$define %func nsfs_reserve as function with args nsfs_volume *, int, u64 *
$define %func nsfs_unreserve as procedure with args nsfs_volume *, u64
$define %func reclaim as procedure with args nsfs_volume *
$define %func nsfs_pin_view as procedure with args nsfs_volume *, nsfs_tx *
$define %func nsfs_unpin_view as procedure with args nsfs_tx *
$define %func nsfs_publish as function with args nsfs_volume *, nsfs_ref,
	nsfs_blocks *, nsfs_blocks *, s64

*/

/* !SPACE!

$space %internal map_pages, map_address, map_test, map_mark, map_digest
$space %internal map_write, map_load, read_checkpoint, reclaim
$space %export nsfs_crc, nsfs_block_read, nsfs_block_write, nsfs_probe_disk
$space %export nsfs_mount_disk, nsfs_unmount_disk, nsfs_format_disk
$space %export nsfs_blocks_add, nsfs_reserve, nsfs_unreserve
$space %export nsfs_pin_view, nsfs_unpin_view, nsfs_publish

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

#include <kernel/api/errno.h>
#include <kernel/crypto/rng/rng.h>
#include <kernel/drivers/disk/bio.h>
#include <kernel/time.h>
#include <mm/kmem.h>

#include "nsfs.h"

u32
nsfs_crc(const void *buf, size_t length)
{
	static const u32 nibble[16] = {
		0x00000000U, 0x105ec76fU, 0x20bd8edeU, 0x30e349b1U,
		0x417b1dbcU, 0x5125dad3U, 0x61c69362U, 0x7198540dU,
		0x82f63b78U, 0x92a8fc17U, 0xa24bb5a6U, 0xb21572c9U,
		0xc38d26c4U, 0xd3d3e1abU, 0xe330a81aU, 0xf36e6f75U
	};
	const u8 *bytes;
	u32 crc;

	bytes = buf;
	crc = ~0U;
	while (length-- != 0) {
		crc ^= *bytes++;
		crc = (crc >> 4) ^ nibble[crc & 15];
		crc = (crc >> 4) ^ nibble[crc & 15];
	}
	return (~crc);
}

int
nsfs_block_read(disk_t *disk, u64 block, void *out)
{
	u32 sectors;

	if (disk == NULL || disk->sector_size == 0 ||
	    NSFS_UNIT % disk->sector_size != 0) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	sectors = NSFS_UNIT / disk->sector_size;
	if (block >= disk->total_sectors / sectors) {
		return (-API_ERR_IO);
	}
	if (bio_read(disk, block * sectors, sectors, out) != BIO_STATUS_OK) {
		return (-API_ERR_IO);
	}
	return (0);
}

int
nsfs_block_write(disk_t *disk, u64 block, const void *data)
{
	u32 sectors;

	if (disk == NULL || disk->sector_size == 0 ||
	    NSFS_UNIT % disk->sector_size != 0) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	sectors = NSFS_UNIT / disk->sector_size;
	if (block >= disk->total_sectors / sectors) {
		return (-API_ERR_IO);
	}
	if (bio_write(disk, block * sectors, sectors, data) != BIO_STATUS_OK) {
		return (-API_ERR_IO);
	}
	return (0);
}

static u64
map_pages(u64 blocks)
{
	return (blocks / NSFS_MAP_BITS + (blocks % NSFS_MAP_BITS != 0));
}

static u64
map_address(u32 slot, u32 pages, u32 index)
{
	return (2ULL + (u64)slot * pages + index);
}

static int
map_test(const u8 *map, u64 block)
{
	return ((map[block / 8] >> (block % 8)) & 1);
}

static void
map_mark(u8 *map, u64 block, int used)
{
	u8 bit;

	bit = 1U << (block % 8);
	if (used) {
		map[block / 8] |= bit;
	} else {
		map[block / 8] &= (u8)~bit;
	}
}

static u32
map_digest(const u8 *bits, u32 index)
{
	u32 crc, shift;

	crc = nsfs_crc(bits, NSFS_MAP_BYTES);
	shift = index % 32;
	return ((crc << shift) | (crc >> ((32 - shift) % 32)));
}

static int
map_write(disk_t *disk, struct nsfs_bitmap_page *page,
    const struct nsfs_super *super, u32 index, const u8 *bits)
{
	page->generation = super->generation;
	page->index = index;
	page->crc = 0;
	memcpy(page->bits, bits, NSFS_MAP_BYTES);
	page->crc = nsfs_crc(page, sizeof(*page));
	return (nsfs_block_write(disk, map_address(super->slot,
	    super->map_pages, index), page));
}

static int
map_load(disk_t *disk, const struct nsfs_super *super, u8 *map)
{
	struct nsfs_bitmap_page *page;
	u64 first, bit, used;
	u32 i, crc, digest;
	int error;

	page = kmem_alloc(NSFS_UNIT);
	if (page == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	digest = 0;
	used = 0;
	error = -API_ERR_IO;
	for (i = 0; i < super->map_pages; i++) {
		if (nsfs_block_read(disk, map_address(super->slot,
		    super->map_pages, i), page) != 0) {
			goto out;
		}
		crc = page->crc;
		page->crc = 0;
		if (page->index != i || page->generation == 0 ||
		    page->generation > super->generation ||
		    nsfs_crc(page, sizeof(*page)) != crc) {
			goto out;
		}
		digest ^= map_digest(page->bits, i);
		memcpy(map + (size_t)i * NSFS_MAP_BYTES, page->bits,
		    NSFS_MAP_BYTES);
		for (crc = 0; crc < NSFS_MAP_BYTES; crc++) {
			used += __builtin_popcount((unsigned)page->bits[crc]);
		}
	}
	if (digest != super->map_digest || used != super->used ||
	    !map_test(map, super->root.block)) {
		goto out;
	}
	first = map_address(1, super->map_pages, super->map_pages);
	for (bit = 0; bit < first; bit++) {
		if (!map_test(map, bit)) {
			goto out;
		}
	}
	for (bit = super->blocks; bit < (u64)super->map_pages * NSFS_MAP_BITS;
	    bit++) {
		if (map_test(map, bit)) {
			goto out;
		}
	}
	error = 0;
out:
	kmem_free(page);
	return (error);
}

static int
read_checkpoint(disk_t *disk, u32 slot, struct nsfs_super *super)
{
	u64 first, capacity;
	u32 crc;
	int error;

	error = nsfs_block_read(disk, slot, super);
	if (error != 0) {
		return (error);
	}
	if (super->magic != NSFS_MAGIC) {
		return (-API_ERR_NOT_FOUND);
	}
	if (super->version != NSFS_VERSION || super->features != 0 ||
	    super->unit_size != NSFS_UNIT) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	crc = super->crc;
	super->crc = 0;
	capacity = disk->total_sectors / (NSFS_UNIT / disk->sector_size);
	first = map_address(1, super->map_pages, super->map_pages);
	if (nsfs_crc(super, sizeof(*super)) != crc ||
	    super->slot != slot || (super->generation & 1) != slot ||
	    super->generation == 0 || super->blocks < NSFS_MIN_UNITS ||
	    super->blocks > capacity || super->map_pages == 0 ||
	    super->map_pages != map_pages(super->blocks) ||
	    first >= super->blocks || super->root.block < first ||
	    super->root.block >= super->blocks || super->root.reserved != 0 ||
	    super->used <= first || super->used > super->blocks ||
	    super->next_inode <= NSFS_ROOT || super->inodes == 0 ||
	    super->inodes >= super->next_inode) {
		return (-API_ERR_IO);
	}
	super->crc = crc;
	return (0);
}

int
nsfs_probe_disk(disk_t *disk)
{
	struct nsfs_super *super;
	int error;

	super = kmem_alloc(sizeof(*super));
	if (super == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	error = read_checkpoint(disk, 0, super);
	if (error != 0) {
		error = read_checkpoint(disk, 1, super);
	}
	kmem_free(super);
	return (error);
}

int
nsfs_mount_disk(disk_t *disk, const u8 *uuid, u64 generation,
    int readonly, struct nsfs_volume **out)
{
	struct nsfs_record root;
	struct nsfs_key key;
	struct nsfs_super *slots, *selected, *older;
	struct nsfs_retired *prior;
	struct nsfs_volume *v;
	u8 *map;
	size_t bytes;
	u64 block;
	u32 i;
	int valid[2], index, attempt, error;

	*out = NULL;
	slots = kmem_alloc(2 * sizeof(*slots));
	v = kmem_calloc(1, sizeof(*v));
	prior = NULL;
	if (slots == NULL || v == NULL) {
		error = -API_ERR_NO_MEMORY;
		goto out;
	}
	selected = NULL;
	v->disk = disk;
	v->readonly = readonly || (disk->flags & DISK_F_READONLY) != 0;
	mtx_init(&v->collect_lock, "nsfs orphan collection", LO_NSFS_COLLECT);
	mtx_init(&v->commit_lock, "nsfs commit", LO_NSFS_COMMIT);
	mtx_init(&v->state_lock, "nsfs allocation", LO_NSFS_STATE);
	mtx_init(&v->cache_lock, "nsfs cache", LO_NSFS_CACHE);
	spin_init(&v->open_lock, "nsfs open inodes", LO_NSFS_OPEN);
	valid[0] = read_checkpoint(disk, 0, &slots[0]);
	valid[1] = read_checkpoint(disk, 1, &slots[1]);
	index = valid[0] != 0 ||
	    (valid[1] == 0 && slots[1].generation > slots[0].generation);
	error = -API_ERR_NOT_FOUND;
	if (uuid != NULL) {
		index = generation & 1;
		if (valid[index] != 0 ||
		    slots[index].generation != generation ||
		    memcmp(uuid, slots[index].uuid,
		    sizeof(slots[index].uuid)) != 0) {
			goto out;
		}
	}
	memset(&key, 0, sizeof(key));
	key.object = NSFS_ROOT;
	key.kind = NSFS_INODE;
	for (attempt = 0; attempt < (uuid != NULL ? 1 : 2);
	    attempt++, index ^= 1) {
		if (valid[index] != 0) {
			if (error == -API_ERR_NOT_FOUND) {
				error = valid[index];
			}
			continue;
		}
		selected = &slots[index];
		bytes = (size_t)selected->map_pages * NSFS_MAP_BYTES;
		kmem_free(v->map);
		v->map = kmem_alloc(bytes);
		if (v->map == NULL) {
			error = -API_ERR_NO_MEMORY;
			goto out;
		}
		v->blocks = selected->blocks;
		v->first = map_address(1, selected->map_pages,
		    selected->map_pages);
		error = map_load(disk, selected, v->map);
		if (error == 0) {
			error = nsfs_tree_find(v, selected->root, &key, NULL,
			    &root, 0);
			if (error == 0 &&
			    root.value.inode.type != NSFS_DIRECTORY) {
				error = -API_ERR_IO;
			}
		}
		if (error == 0) {
			break;
		}
	}
	if (error != 0 || selected == NULL) {
		if (error == 0) {
			error = -API_ERR_IO;
		}
		goto out;
	}

	v->checkpoint = *selected;
	v->map_pages = selected->map_pages;
	v->next_inode = selected->next_inode;
	v->busy_count = selected->used;
	v->cursor = v->first;
	v->fallback = selected->generation;
	v->busy = kmem_alloc(bytes);
	v->stale = kmem_alloc(v->map_pages);
	if (v->busy == NULL || v->stale == NULL) {
		error = -API_ERR_NO_MEMORY;
		goto out;
	}
	memcpy(v->busy, v->map, bytes);
	memset(v->stale, 1, v->map_pages);

	older = &slots[index ^ 1];
	if (valid[index ^ 1] == 0 && older->blocks == selected->blocks &&
	    older->generation == selected->generation - 1 &&
	    memcmp(older->uuid, selected->uuid, sizeof(older->uuid)) == 0) {
		map = kmem_alloc(bytes);
		if (map == NULL) {
			error = -API_ERR_NO_MEMORY;
			goto out;
		}
		if (map_load(disk, older, map) == 0) {
			prior = kmem_calloc(1, sizeof(*prior));
			if (prior == NULL) {
				kmem_free(map);
				error = -API_ERR_NO_MEMORY;
				goto out;
			}
			prior->generation = older->generation;
			v->fallback = older->generation;
			v->retired = prior;
			for (i = 0; i < v->map_pages; i++) {
				v->stale[i] = memcmp(v->map +
				    (size_t)i * NSFS_MAP_BYTES, map +
				    (size_t)i * NSFS_MAP_BYTES,
				    NSFS_MAP_BYTES) != 0;
			}
			for (block = 0; block < bytes; block++) {
				u32 unique, bit;

				unique = map[block] & ~v->map[block];
				while (unique != 0) {
					bit = __builtin_ctz(unique);
					error = nsfs_blocks_add(&prior->blocks,
					    block * 8 + bit);
					if (error != 0) {
						kmem_free(map);
						goto out;
					}
					unique &= unique - 1;
					v->busy_count++;
				}
				v->busy[block] |= map[block];
			}
		}
		kmem_free(map);
	}
	v->has_orphans = !v->readonly;
	*out = v;
	v = NULL;
out:
	kmem_free(slots);
	nsfs_unmount_disk(v);
	return (error);
}

void
nsfs_unmount_disk(struct nsfs_volume *v)
{
	struct nsfs_retired *list;
	u32 i;

	if (v == NULL) {
		return;
	}
	while (v->retired != NULL) {
		list = v->retired;
		v->retired = list->next;
		kmem_free(list->blocks.ids);
		kmem_free(list);
	}
	for (i = 0; i < NSFS_CACHE_SLOTS; i++) {
		kmem_free(v->cache[i]);
	}
	kmem_free(v->map);
	kmem_free(v->busy);
	kmem_free(v->stale);
	kmem_free(v);
}

int
nsfs_format_disk(disk_t *disk, u64 blocks)
{
	struct timespec now;
	struct nsfs_bitmap_page *page;
	struct nsfs_super *super;
	struct nsfs_inode *root;
	struct nsfs_node *node;
	struct nsfs_leaf *leaf;
	u8 *bits;
	u64 available, pages, first, i;
	u32 index;
	int error;

	if (disk == NULL || disk->sector_size == 0 ||
	    NSFS_UNIT % disk->sector_size != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if ((disk->flags & DISK_F_READONLY) != 0) {
		return (-API_ERR_READ_ONLY);
	}
	available = disk->total_sectors / (NSFS_UNIT / disk->sector_size);
	if (blocks == 0) {
		blocks = available;
	}
	pages = map_pages(blocks);
	first = 2 + 2 * pages;
	if (blocks > available || blocks < NSFS_MIN_UNITS || pages > ~0U) {
		return (-API_ERR_BAD_VALUE);
	}
	page = kmem_calloc(1, NSFS_UNIT);
	super = kmem_calloc(1, NSFS_UNIT);
	bits = kmem_calloc(1, NSFS_UNIT);
	if (page == NULL || super == NULL || bits == NULL) {
		error = -API_ERR_NO_MEMORY;
		goto out;
	}

	node = (void *)page;
	leaf = (void *)(node + 1);
	root = (void *)(leaf + 1);
	node->magic = NSFS_NODE_MAGIC;
	node->count = 1;
	node->used = sizeof(*node) + sizeof(*leaf) + sizeof(*root);
	leaf->key.object = NSFS_ROOT;
	leaf->key.kind = NSFS_INODE;
	leaf->length = sizeof(*root);
	root->links = 2;
	root->revision = 1;
	root->parent = NSFS_ROOT;
	root->type = NSFS_DIRECTORY;
	root->mode = 0755;
	nanotime(&now);
	root->created.seconds = now.tv_sec;
	root->created.nanoseconds = now.tv_nsec;
	root->accessed = root->created;
	root->modified = root->created;
	root->changed = root->created;

	super->magic = NSFS_MAGIC;
	super->version = NSFS_VERSION;
	super->unit_size = NSFS_UNIT;
	super->generation = 1;
	super->slot = 1;
	super->blocks = blocks;
	super->map_pages = (u32)pages;
	super->used = first + 1;
	super->next_inode = NSFS_ROOT + 1;
	super->inodes = 1;
	super->root.block = first;
	super->root.crc = nsfs_crc(page, NSFS_UNIT);
	if (crypto_rng_bytes(super->uuid, sizeof(super->uuid)) != 0) {
		error = -API_ERR_IO;
		goto out;
	}
	/* Preflight completed before either existing checkpoint is cleared. */
	error = nsfs_block_write(disk, 0, bits);
	if (error == 0) {
		error = nsfs_block_write(disk, 1, bits);
	}
	if (error != 0 || bio_flush(disk) != BIO_STATUS_OK) {
		error = -API_ERR_IO;
		goto out;
	}
	error = nsfs_block_write(disk, first, page);
	if (error != 0) {
		goto out;
	}
	for (index = 0; index < pages; index++) {
		memset(bits, 0, NSFS_MAP_BYTES);
		for (i = (u64)index * NSFS_MAP_BITS; i <= first &&
		    i < ((u64)index + 1) * NSFS_MAP_BITS; i++) {
			map_mark(bits, i % NSFS_MAP_BITS, 1);
		}
		super->map_digest ^= map_digest(bits, index);
		error = map_write(disk, page, super, index, bits);
		if (error != 0) {
			goto out;
		}
	}
	if (bio_flush(disk) != BIO_STATUS_OK) {
		error = -API_ERR_IO;
		goto out;
	}
	super->crc = nsfs_crc(super, NSFS_UNIT);
	error = nsfs_block_write(disk, 1, super);
	if (error == 0 && bio_flush(disk) != BIO_STATUS_OK) {
		error = -API_ERR_IO;
	}
out:
	kmem_free(bits);
	kmem_free(super);
	kmem_free(page);
	return (error);
}

int
nsfs_blocks_add(struct nsfs_blocks *blocks, u64 block)
{
	u64 *ids;
	size_t capacity;

	if (blocks->count == blocks->capacity) {
		capacity = blocks->capacity == 0 ? 32 : 2 * blocks->capacity;
		if (capacity < blocks->capacity ||
		    capacity > (size_t)-1 / sizeof(*ids)) {
			return (-API_ERR_NO_MEMORY);
		}
		ids = kmem_alloc(capacity * sizeof(*ids));
		if (ids == NULL) {
			return (-API_ERR_NO_MEMORY);
		}
		if (blocks->ids != NULL) {
			memcpy(ids, blocks->ids, blocks->count * sizeof(*ids));
			kmem_free(blocks->ids);
		}
		blocks->ids = ids;
		blocks->capacity = capacity;
	}
	blocks->ids[blocks->count++] = block;
	return (0);
}

int
nsfs_reserve(struct nsfs_volume *v, int data, u64 *out)
{
	u64 block, limit;
	int error;

	mtx_lock(&v->state_lock);
	if (v->failed || v->readonly) {
		error = -API_ERR_READ_ONLY;
		goto out;
	}
	limit = v->blocks - (data ? (v->blocks < 1024 ? 8 : 128) : 0);
	if (v->busy_count >= limit) {
		error = -API_ERR_NO_SPACE;
		goto out;
	}
	block = v->cursor;
	while (map_test(v->busy, block)) {
		if ((block & 7) == 0 && v->busy[block / 8] == 255) {
			block += 8;
		} else {
			block++;
		}
		if (block >= v->blocks) {
			block = v->first;
		}
	}
	map_mark(v->busy, block, 1);
	v->busy_count++;
	v->cursor = block + 1 < v->blocks ? block + 1 : v->first;
	*out = block;
	error = 0;
out:
	mtx_unlock(&v->state_lock);
	return (error);
}

void
nsfs_unreserve(struct nsfs_volume *v, u64 block)
{
	mtx_lock(&v->state_lock);
	map_mark(v->busy, block, 0);
	v->busy_count--;
	mtx_unlock(&v->state_lock);
}

static void
reclaim(struct nsfs_volume *v)
{
	struct nsfs_retired **link, *old;
	struct nsfs_tx *view;
	size_t i;
	u64 horizon;

	horizon = v->fallback;
	for (view = v->views; view != NULL; view = view->next) {
		if (view->generation < horizon) {
			horizon = view->generation;
		}
	}
	for (link = &v->retired; *link != NULL;) {
		old = *link;
		if (old->generation >= horizon) {
			link = &old->next;
			continue;
		}
		*link = old->next;
		for (i = 0; i < old->blocks.count; i++) {
			map_mark(v->busy, old->blocks.ids[i], 0);
		}
		v->busy_count -= old->blocks.count;
		kmem_free(old->blocks.ids);
		kmem_free(old);
	}
}

void
nsfs_pin_view(struct nsfs_volume *v, struct nsfs_tx *tx)
{
	memset(tx, 0, sizeof(*tx));
	mtx_lock(&v->state_lock);
	tx->volume = v;
	tx->root = v->checkpoint.root;
	tx->generation = v->checkpoint.generation;
	tx->next = v->views;
	v->views = tx;
	mtx_unlock(&v->state_lock);
}

void
nsfs_unpin_view(struct nsfs_tx *tx)
{
	struct nsfs_volume *v;
	struct nsfs_tx **link;

	v = tx->volume;
	mtx_lock(&v->state_lock);
	for (link = &v->views; *link != NULL; link = &(*link)->next) {
		if (*link == tx) {
			*link = tx->next;
			break;
		}
	}
	reclaim(v);
	mtx_unlock(&v->state_lock);
}

int
nsfs_publish(struct nsfs_volume *v, struct nsfs_ref root,
    struct nsfs_blocks *added, struct nsfs_blocks *removed, s64 inode_delta)
{
	struct nsfs_bitmap_page *page;
	struct nsfs_super *next;
	struct nsfs_retired *retired;
	u8 *changed, *bits;
	size_t i, added_count, removed_count;
	u32 index, digest;
	int error;

	if (v->checkpoint.generation == ~0ULL ||
	    (inode_delta < 0 && (u64)-inode_delta >= v->checkpoint.inodes) ||
	    added->count > v->blocks - v->checkpoint.used ||
	    removed->count > v->checkpoint.used) {
		return (-API_ERR_IO);
	}
	page = kmem_alloc(NSFS_UNIT);
	next = kmem_alloc(NSFS_UNIT);
	retired = kmem_calloc(1, sizeof(*retired));
	changed = kmem_calloc(v->map_pages, 1);
	if (page == NULL || next == NULL || retired == NULL ||
	    changed == NULL) {
		error = -API_ERR_NO_MEMORY;
		goto out;
	}
	for (i = 0; i < added->count; i++) {
		if (added->ids[i] < v->first || added->ids[i] >= v->blocks) {
			error = -API_ERR_IO;
			goto out;
		}
		changed[added->ids[i] / NSFS_MAP_BITS] = 1;
	}
	for (i = 0; i < removed->count; i++) {
		if (removed->ids[i] < v->first ||
		    removed->ids[i] >= v->blocks) {
			error = -API_ERR_IO;
			goto out;
		}
		changed[removed->ids[i] / NSFS_MAP_BITS] = 1;
	}

	*next = v->checkpoint;
	next->slot ^= 1;
	next->generation++;
	next->root = root;
	next->used += added->count;
	next->used -= removed->count;
	next->inodes += inode_delta;
	mtx_lock(&v->state_lock);
	next->next_inode = v->next_inode;
	mtx_unlock(&v->state_lock);

	digest = next->map_digest;
	for (index = 0; index < v->map_pages; index++) {
		if (changed[index]) {
			digest ^= map_digest(v->map +
			    (size_t)index * NSFS_MAP_BYTES, index);
		}
	}
	added_count = 0;
	removed_count = 0;
	error = -API_ERR_IO;
	for (i = 0; i < removed->count; i++) {
		if (!map_test(v->map, removed->ids[i])) {
			goto revert;
		}
		map_mark(v->map, removed->ids[i], 0);
		removed_count++;
	}
	for (i = 0; i < added->count; i++) {
		if (map_test(v->map, added->ids[i])) {
			goto revert;
		}
		map_mark(v->map, added->ids[i], 1);
		added_count++;
	}
	for (index = 0; index < v->map_pages; index++) {
		bits = v->map + (size_t)index * NSFS_MAP_BYTES;
		if (changed[index]) {
			digest ^= map_digest(bits, index);
		}
		if (changed[index] || v->stale[index]) {
			error = map_write(v->disk, page, next, index, bits);
			if (error != 0) {
				goto failed;
			}
		}
	}
	if (bio_flush(v->disk) != BIO_STATUS_OK) {
		error = -API_ERR_IO;
		goto failed;
	}
	next->map_digest = digest;
	next->crc = 0;
	next->crc = nsfs_crc(next, NSFS_UNIT);
	error = nsfs_block_write(v->disk, next->slot, next);
	if (error != 0 || bio_flush(v->disk) != BIO_STATUS_OK) {
		error = -API_ERR_IO;
		goto failed;
	}

	memcpy(v->stale, changed, v->map_pages);
	mtx_lock(&v->state_lock);
	v->fallback = v->checkpoint.generation;
	v->checkpoint = *next;
	retired->generation = v->fallback;
	retired->blocks = *removed;
	retired->next = v->retired;
	v->retired = retired;
	memset(removed, 0, sizeof(*removed));
	reclaim(v);
	mtx_unlock(&v->state_lock);
	retired = NULL;
	goto out;
failed:
	mtx_lock(&v->state_lock);
	v->failed = 1;
	mtx_unlock(&v->state_lock);
revert:
	for (i = 0; i < added_count; i++) {
		map_mark(v->map, added->ids[i], 0);
	}
	for (i = 0; i < removed_count; i++) {
		map_mark(v->map, removed->ids[i], 1);
	}
out:
	kmem_free(changed);
	kmem_free(retired);
	kmem_free(next);
	kmem_free(page);
	return (error);
}
