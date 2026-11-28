/* !DEFINES!

$define %type key as three unsigned words in NSFS tree order
$define %type reference as a checksummed NSFS allocation unit
$define %type checkpoint as the checked subset of a volume header
$define %func load16 as function with args const u8 *
$define %func load32 as function with args const u8 *
$define %func load64 as function with args const u8 *
$define %func checksum as function with args const void *, u32
$define %func read_block as function with args nsfsr_volume_t *, u64
$define %func header as function with args nsfsr_volume_t *, u64, u32,
	checkpoint *
$define %func load_checkpoint as function with args nsfsr_volume_t *,
	const checkpoint *
$define %func nsfsr_mount as function with args nsfsr_volume_t *, nsfsr_read_fn,
	void *, u64, u64
$define %func key_at as function with args const u8 *
$define %func key_cmp as function with args key, key
$define %func reference_at as function with args const u8 *
$define %func load_node as function with args nsfsr_volume_t *, reference
$define %func tree_get as function with args nsfsr_volume_t *, key,
	key *, const u8 **, u16 *
$define %func inode_get as function with args nsfsr_volume_t *, u64,
	nsfsr_entry_t *
$define %func child_get as function with args nsfsr_volume_t *, u64,
	const char *, u32, nsfsr_entry_t *
$define %func nsfsr_lookup as function with args nsfsr_volume_t *,
	const char *, nsfsr_entry_t *
$define %func nsfsr_read as function with args nsfsr_volume_t *,
	const nsfsr_entry_t *, void *, u32, u32 *

*/

/* !SPACE!

$space %internal load16, load32, load64, checksum, read_block, header
$space %internal load_checkpoint, key_at, key_cmp, reference_at, load_node
$space %internal tree_get, inode_get, child_get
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

#include <boot/bootloader/lib/nsfsread.h>
#include <boot/bootloader/lib/string.h>

#define MAGIC		0x3153464e534f544fULL
#define NODE_MAGIC	0x444f4e4eU
#define MAP_BITS	32640U
#define MAX_DEPTH	12U
#define NODE_HEAD	16U
#define BRANCH_SIZE	40U
#define LEAF_HEAD	32U
#define NSFSR_DIR	2U

struct key {
	u64 object, type, index;
};

struct reference {
	u64 block;
	u32 crc;
};

struct checkpoint {
	struct reference tree;
	u64 generation, blocks, first, used;
	u32 pages, digest, slot;
	u8 uuid[16];
};

static u16
load16(const u8 *p)
{
	return ((u16)p[0] | (u16)p[1] << 8);
}

static u32
load32(const u8 *p)
{
	return ((u32)load16(p) | (u32)load16(p + 2) << 16);
}

static u64
load64(const u8 *p)
{
	return ((u64)load32(p) | (u64)load32(p + 4) << 32);
}

static u32
checksum(const void *data, u32 size)
{
	static const u32 nibble[16] = {
		0x00000000U, 0x105ec76fU, 0x20bd8edeU, 0x30e349b1U,
		0x417b1dbcU, 0x5125dad3U, 0x61c69362U, 0x7198540dU,
		0x82f63b78U, 0x92a8fc17U, 0xa24bb5a6U, 0xb21572c9U,
		0xc38d26c4U, 0xd3d3e1abU, 0xe330a81aU, 0xf36e6f75U
	};
	const u8 *p;
	u32 crc;

	p = data;
	crc = ~0U;
	while (size-- != 0) {
		crc ^= *p++;
		crc = (crc >> 4) ^ nibble[crc & 15];
		crc = (crc >> 4) ^ nibble[crc & 15];
	}
	return (~crc);
}

static int
read_block(nsfsr_volume_t *vol, u64 block)
{
	vol->cached = 0;
	if (block >= vol->blocks) {
		return (-1);
	}
	return (vol->read(vol->ctx, vol->base_lba + (block << 3), 8,
	    vol->page));
}

static int
header(nsfsr_volume_t *vol, u64 capacity, u32 slot, struct checkpoint *out)
{
	u8 *page;
	u32 crc;

	vol->blocks = capacity;
	if (read_block(vol, slot) != 0) {
		return (-1);
	}
	page = vol->page;
	crc = load32(page + 84);
	bl_memset(page + 84, 0, 4);
	if (load64(page) != MAGIC || load32(page + 8) != 1 ||
	    load32(page + 12) != NSFSR_UNIT || load64(page + 16) != 0 ||
	    load32(page + 80) != slot || checksum(page, NSFSR_UNIT) != crc) {
		return (-1);
	}
	out->generation = load64(page + 24);
	out->blocks = load64(page + 32);
	out->used = load64(page + 40);
	out->tree.block = load64(page + 56);
	out->tree.crc = load32(page + 64);
	out->pages = load32(page + 72);
	out->digest = load32(page + 76);
	out->first = 2 + 2ULL * out->pages;
	out->slot = slot;
	bl_memcpy(out->uuid, page + 88, sizeof(out->uuid));
	if (out->generation == 0 || (out->generation & 1) != slot ||
	    out->blocks > capacity || out->blocks < 64 || out->pages == 0 ||
	    (u64)out->pages * MAP_BITS < out->blocks ||
	    (u64)(out->pages - 1) * MAP_BITS >= out->blocks ||
	    out->used <= out->first || out->used > out->blocks ||
	    out->tree.block < out->first || out->tree.block >= out->blocks ||
	    load32(page + 68) != 0 || load64(page + 48) <= 1 ||
	    load64(page + 104) == 0 ||
	    load64(page + 104) >= load64(page + 48)) {
		return (-1);
	}
	return (0);
}

static int
load_checkpoint(nsfsr_volume_t *vol, const struct checkpoint *selected)
{
	nsfsr_entry_t root;
	u8 *page;
	u64 base, start, root_bit, used;
	u32 i, j, crc, digest, shift, bits;
	int root_used;

	vol->blocks = selected->blocks;
	vol->first = selected->first;
	vol->root = selected->tree.block;
	vol->root_crc = selected->tree.crc;
	vol->generation = selected->generation;
	bl_memcpy(vol->uuid, selected->uuid, sizeof(vol->uuid));
	page = vol->page;
	base = 2 + (u64)selected->slot * selected->pages;
	digest = 0;
	used = 0;
	root_used = 0;
	for (i = 0; i < selected->pages; i++) {
		if (read_block(vol, base + i) != 0) {
			return (-1);
		}
		crc = load32(page + 12);
		bl_memset(page + 12, 0, 4);
		if (load32(page + 8) != i || load64(page) == 0 ||
		    load64(page) > selected->generation ||
		    checksum(page, NSFSR_UNIT) != crc) {
			return (-1);
		}
		crc = checksum(page + 16, NSFSR_UNIT - 16);
		shift = i & 31;
		digest ^= (crc << shift) | (crc >> ((32 - shift) & 31));
		start = (u64)i * MAP_BITS;
		if (vol->root >= start && vol->root - start < MAP_BITS) {
			root_bit = vol->root - start;
			root_used = (page[16 + (u32)(root_bit >> 3)] >>
			    (root_bit & 7)) & 1;
		}
		for (j = 16; j < NSFSR_UNIT; j++) {
			bits = page[j];
			bits -= (bits >> 1) & 0x55;
			bits = (bits & 0x33) + ((bits >> 2) & 0x33);
			used += (bits + (bits >> 4)) & 15;
		}
		if (i + 1 == selected->pages) {
			for (j = (u32)(vol->blocks - start);
			    j < MAP_BITS; j++) {
				if ((page[16 + j / 8] & (1U << (j & 7))) != 0) {
					return (-1);
				}
			}
		}
		for (j = 0; j < MAP_BITS && start + j < vol->first; j++) {
			if ((page[16 + j / 8] & (1U << (j & 7))) == 0) {
				return (-1);
			}
		}
	}
	if (!root_used || digest != selected->digest ||
	    used != selected->used ||
	    nsfsr_lookup(vol, "/", &root) != 0 || root.type != NSFSR_DIR) {
		return (-1);
	}
	return (0);
}

int
nsfsr_mount(nsfsr_volume_t *vol, nsfsr_read_fn callback, void *ctx,
    u64 base_lba, u64 sectors)
{
	struct checkpoint views[2];
	u64 capacity;
	int valid[2], first;

	if (callback == NULL || sectors > ~0ULL - base_lba) {
		return (-1);
	}
	capacity = sectors >> 3;
	vol->read = callback;
	vol->ctx = ctx;
	vol->base_lba = base_lba;
	valid[0] = header(vol, capacity, 0, &views[0]) == 0;
	valid[1] = header(vol, capacity, 1, &views[1]) == 0;
	first = !valid[0] || (valid[1] &&
	    views[1].generation > views[0].generation);
	if (valid[first] && load_checkpoint(vol, &views[first]) == 0) {
		return (0);
	}
	first ^= 1;
	return (valid[first] ? load_checkpoint(vol, &views[first]) : -1);
}

static struct key
key_at(const u8 *p)
{
	struct key result;

	result.object = load64(p);
	result.type = load64(p + 8);
	result.index = load64(p + 16);
	return (result);
}

static int
key_cmp(struct key a, struct key b)
{
	if (a.object != b.object) {
		return (a.object < b.object ? -1 : 1);
	}
	if (a.type != b.type) {
		return (a.type < b.type ? -1 : 1);
	}
	if (a.index != b.index) {
		return (a.index < b.index ? -1 : 1);
	}
	return (0);
}

static struct reference
reference_at(const u8 *p)
{
	struct reference ref;

	ref.block = load64(p);
	ref.crc = load32(p + 8);
	if (load32(p + 12) != 0) {
		ref.block = 0;
	}
	return (ref);
}

static int
load_node(nsfsr_volume_t *vol, struct reference ref)
{
	if (ref.block < vol->first || ref.block >= vol->blocks) {
		return (-1);
	}
	if (vol->cached == ref.block && vol->cached_crc == ref.crc) {
		return (0);
	}
	if (read_block(vol, ref.block) != 0 ||
	    checksum(vol->page, NSFSR_UNIT) != ref.crc ||
	    load32(vol->page) != NODE_MAGIC) {
		return (-1);
	}
	vol->cached = ref.block;
	vol->cached_crc = ref.crc;
	return (0);
}

/* Return the first record at or above key, or 1 at end of tree. */
static int
tree_get(nsfsr_volume_t *vol, struct key key, struct key *found,
    const u8 **value, u16 *length)
{
	struct key expected, next_key, current, previous;
	struct reference ref, next;
	const u8 *page, *p;
	u32 i, cursor, width, count, used, selected;
	int level, expected_level, next_level;

	ref.block = vol->root;
	ref.crc = vol->root_crc;
	next.block = 0;
	expected_level = -1;
	next_level = -1;
	for (;;) {
		if (load_node(vol, ref) != 0) {
			return (-1);
		}
		page = vol->page;
		level = load16(page + 4);
		count = load16(page + 6);
		used = load16(page + 8);
		if ((u32)level > MAX_DEPTH || count == 0 || used > NSFSR_UNIT ||
		    used < NODE_HEAD || load16(page + 10) != 0 ||
		    load32(page + 12) != 0 ||
		    (expected_level >= 0 && (level != expected_level ||
		    key_cmp(key_at(page + NODE_HEAD), expected) != 0))) {
			return (-1);
		}
		if (level > 0) {
			if (used != NODE_HEAD + count * BRANCH_SIZE) {
				return (-1);
			}
			p = page + NODE_HEAD;
			previous = key_at(p);
			selected = 0;
			for (i = 0; i < count; i++) {
				ref = reference_at(p + i * BRANCH_SIZE + 24);
				if (ref.block < vol->first ||
				    ref.block >= vol->blocks) {
					return (-1);
				}
				current = key_at(p + i * BRANCH_SIZE);
				if (i != 0 && key_cmp(previous, current) >= 0) {
					return (-1);
				}
				if (key_cmp(current, key) <= 0) {
					selected = i;
				}
				previous = current;
			}
			p += selected * BRANCH_SIZE;
			ref = reference_at(p + 24);
			expected = key_at(p);
			expected_level = level - 1;
			if (selected + 1 < count) {
				p += BRANCH_SIZE;
				next_key = key_at(p);
				next = reference_at(p + 24);
				next_level = expected_level;
				if (next.block == 0) {
					return (-1);
				}
			}
			continue;
		}
		cursor = NODE_HEAD;
		selected = ~0U;
		for (i = 0; i < count; i++) {
			if (cursor + LEAF_HEAD > used) {
				return (-1);
			}
			p = page + cursor;
			*length = load16(p + 24);
			width = (LEAF_HEAD + *length + 7) & ~7U;
			if (*length == 0 || *length > 272 ||
			    cursor + width > used || load16(p + 26) != 0 ||
			    load32(p + 28) != 0) {
				return (-1);
			}
			current = key_at(p);
			if (i != 0 && key_cmp(previous, current) >= 0) {
				return (-1);
			}
			if (selected == ~0U && key_cmp(current, key) >= 0) {
				selected = cursor;
			}
			previous = current;
			cursor += width;
		}
		if (cursor != used) {
			return (-1);
		}
		if (selected != ~0U) {
			p = page + selected;
			*found = key_at(p);
			*length = load16(p + 24);
			*value = p + LEAF_HEAD;
			return (0);
		}
		if (next.block == 0) {
			return (1);
		}
		ref = next;
		expected = next_key;
		expected_level = next_level;
		next.block = 0;
	}
}

static int
inode_get(nsfsr_volume_t *vol, u64 id, nsfsr_entry_t *out)
{
	struct key key, found;
	const u8 *record;
	u16 length;

	key = (struct key){ id, 1, 0 };
	if (id == 0 || tree_get(vol, key, &found, &record, &length) != 0 ||
	    key_cmp(key, found) != 0 || length != 120 ||
	    load64(record + 32) == 0) {
		return (-1);
	}
	out->inode = id;
	out->size = load64(record);
	out->type = record[116];
	return (0);
}

static int
child_get(nsfsr_volume_t *vol, u64 id, const char *name, u32 size,
    nsfsr_entry_t *out)
{
	struct key key, found;
	const u8 *record;
	u64 hash;
	u32 i;
	u16 length;
	u8 type;

	hash = 14695981039346656037ULL;
	for (i = 0; i < size; i++) {
		hash = (hash ^ (u8)name[i]) * 1099511628211ULL;
	}
	hash &= ~0xffffULL;
	key = (struct key){ id, 2, hash };
	for (;;) {
		if (tree_get(vol, key, &found, &record, &length) != 0 ||
		    found.object != id || found.type != 2 ||
		    (found.index & ~0xffffULL) != hash ||
		    length < 13 || length > 267 ||
		    load16(record + 8) != length - 12) {
			return (-1);
		}
		if (length == 12 + size &&
		    bl_memcmp(record + 12, name, size) == 0) {
			type = record[10];
			if (inode_get(vol, load64(record), out) != 0 ||
			    out->type != type) {
				return (-1);
			}
			return (0);
		}
		if ((found.index & 0xffff) == 0xffff) {
			return (-1);
		}
		key.index = found.index + 1;
	}
}

int
nsfsr_lookup(nsfsr_volume_t *vol, const char *path, nsfsr_entry_t *out)
{
	const char *start;
	u32 length;

	if (path == NULL || *path != '/' || inode_get(vol, 1, out) != 0) {
		return (-1);
	}
	while (*path != '\0') {
		while (*path == '/') {
			path++;
		}
		if (*path == '\0') {
			break;
		}
		if (out->type != NSFSR_DIR) {
			return (-1);
		}
		start = path;
		while (*path != '/' && *path != '\0') {
			path++;
		}
		length = path - start;
		if (length > 255 || child_get(vol, out->inode, start, length,
		    out) != 0) {
			return (-1);
		}
	}
	return (0);
}

int
nsfsr_read(nsfsr_volume_t *vol, const nsfsr_entry_t *entry, void *data,
    u32 limit, u32 *size)
{
	struct key key, found;
	struct reference ref;
	const u8 *record;
	u8 *destination;
	u32 amount, offset;
	u16 length;
	int error;

	*size = 0;
	if (entry->type != NSFSR_TYPE_FILE || entry->size > limit) {
		return (-1);
	}
	destination = data;
	for (offset = 0; offset < entry->size; offset += amount) {
		amount = (u32)entry->size - offset;
		if (amount > NSFSR_UNIT) {
			amount = NSFSR_UNIT;
		}
		key = (struct key){ entry->inode, 3, offset >> 12 };
		error = tree_get(vol, key, &found, &record, &length);
		if (error < 0) {
			return (-1);
		}
		if (error == 1 || key_cmp(key, found) != 0) {
			bl_memset(destination + offset, 0, amount);
			continue;
		}
		if (length != 16) {
			return (-1);
		}
		ref = reference_at(record);
		if (ref.block < vol->first || read_block(vol, ref.block) != 0 ||
		    checksum(vol->page, NSFSR_UNIT) != ref.crc) {
			return (-1);
		}
		bl_memcpy(destination + offset, vol->page, amount);
	}
	*size = offset;
	return (0);
}
