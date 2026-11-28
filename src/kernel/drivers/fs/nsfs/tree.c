/* !DEFINES!

$define %type nsfs_dirty as a mutable tree page within a single commit
$define %type nsfs_split as the optional right half of a changed node
$define %func nsfs_key_cmp as function with args const nsfs_key *,
	const nsfs_key *
$define %func ref_ok as function with args const nsfs_volume *, nsfs_ref
$define %func nsfs_record_check as function with args nsfs_volume *,
	const nsfs_key *, const nsfs_record *
$define %func leaf_size as function with args u16
$define %func node_first as function with args const nsfs_node *
$define %func node_check as function with args nsfs_volume *, const nsfs_node *
$define %func node_read as function with args nsfs_volume *, nsfs_ref,
	nsfs_node *
$define %func branch_index as function with args const nsfs_node *,
	const nsfs_key *
$define %func leaf_find as function with args nsfs_node *, const nsfs_key *
$define %func nsfs_tree_find as function with args nsfs_volume *, nsfs_ref,
	const nsfs_key *, nsfs_key *, nsfs_record *, int
$define %func dirty_find as function with args nsfs_edit *, u64
$define %func dirty_alloc as function with args nsfs_edit *, nsfs_dirty **
$define %func edit_node as function with args nsfs_edit *, nsfs_ref *,
	nsfs_dirty **
$define %func split_node as function with args nsfs_edit *, nsfs_node *,
	nsfs_split *
$define %func change_leaf as function with args nsfs_node *, const nsfs_key *,
	const nsfs_record *
$define %func change_node as function with args nsfs_edit *, nsfs_ref *,
	const nsfs_key *, const nsfs_record *, nsfs_split *, u16
$define %func nsfs_tree_change as function with args nsfs_edit *, nsfs_ref *,
	const nsfs_key *, const nsfs_record *
$define %func nsfs_tree_write as function with args nsfs_edit *, nsfs_ref *,
	nsfs_blocks *, u16
$define %func nsfs_tree_discard as procedure with args nsfs_edit *, int

*/

/* !SPACE!

$space %internal ref_ok, leaf_size, node_first, node_check, node_read
$space %internal branch_index, leaf_find, dirty_find, dirty_alloc, edit_node
$space %internal split_node, change_leaf, change_node
$space %export nsfs_key_cmp, nsfs_record_check, nsfs_tree_find
$space %export nsfs_tree_change, nsfs_tree_write, nsfs_tree_discard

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
#include <mm/kmem.h>

#include "nsfs.h"

struct nsfs_dirty {
	struct nsfs_dirty *next, *hash_next;
	u64 block;
	int written;
	u32 padding;
	struct nsfs_node node;
	u8 records[NSFS_UNIT + NSFS_RECORD_MAX + sizeof(struct nsfs_leaf)];
};

struct nsfs_split {
	struct nsfs_branch right;
	struct nsfs_key first;
	u16 level;
};

int
nsfs_key_cmp(const struct nsfs_key *a, const struct nsfs_key *b)
{
	if (a->object != b->object) {
		return (a->object < b->object ? -1 : 1);
	}
	if (a->kind != b->kind) {
		return (a->kind < b->kind ? -1 : 1);
	}
	if (a->index != b->index) {
		return (a->index < b->index ? -1 : 1);
	}
	return (0);
}

static int
ref_ok(const struct nsfs_volume *v, struct nsfs_ref ref)
{
	return (ref.block >= v->first && ref.block < v->blocks &&
	    ref.reserved == 0);
}

int
nsfs_record_check(struct nsfs_volume *v, const struct nsfs_key *key,
    const struct nsfs_record *record)
{
	const struct nsfs_inode *inode;
	const struct nsfs_name *name;
	u16 i;

	if (key->kind == NSFS_ORPHAN) {
		if (key->object != 0 || key->index <= NSFS_ROOT ||
		    record->length != sizeof(record->value.orphan) ||
		    record->value.orphan == 0) {
			return (-API_ERR_IO);
		}
		return (0);
	}
	if (key->object == 0) {
		return (-API_ERR_IO);
	}
	switch (key->kind) {
	case NSFS_INODE:
		inode = &record->value.inode;
		if (key->index != 0 || record->length != sizeof(*inode) ||
		    inode->size > NSFS_MAX_SIZE || inode->revision == 0 ||
		    inode->type < NSFS_REGULAR || inode->type > NSFS_SOCKET ||
		    (inode->mode & ~07777U) != 0 ||
		    inode->allocated > (inode->size + NSFS_UNIT - 1) /
		    NSFS_UNIT || inode->allocated > v->blocks ||
		    inode->created.nanoseconds >= 1000000000 ||
		    inode->changed.nanoseconds >= 1000000000 ||
		    inode->modified.nanoseconds >= 1000000000 ||
		    inode->accessed.nanoseconds >= 1000000000 ||
		    (inode->type == NSFS_DIRECTORY && inode->parent == 0)) {
			return (-API_ERR_IO);
		}
		return (0);
	case NSFS_NAME:
		name = &record->value.name;
		if (record->length < NSFS_NAME_HEADER ||
		    name->length == 0 || name->length > NSFS_NAME_MAX ||
		    record->length != NSFS_NAME_HEADER + name->length ||
		    name->inode <= NSFS_ROOT || name->type < NSFS_REGULAR ||
		    name->type > NSFS_SOCKET || name->reserved != 0) {
			return (-API_ERR_IO);
		}
		for (i = 0; i < name->length; i++) {
			if (name->name[i] == '\0' || name->name[i] == '/') {
				return (-API_ERR_IO);
			}
		}
		if (name->name[0] == '.' && (name->length == 1 ||
		    (name->length == 2 && name->name[1] == '.'))) {
			return (-API_ERR_IO);
		}
		return (0);
	case NSFS_DATA:
		if (record->length != sizeof(record->value.extent) ||
		    key->index > NSFS_MAX_SIZE / NSFS_UNIT ||
		    !ref_ok(v, record->value.extent)) {
			return (-API_ERR_IO);
		}
		return (0);
	default:
		return (-API_ERR_IO);
	}
}

static u16
leaf_size(u16 length)
{
	return ((sizeof(struct nsfs_leaf) + length + 7) & ~7U);
}

static const struct nsfs_key *
node_first(const struct nsfs_node *node)
{
	const struct nsfs_branch *branch;
	const struct nsfs_leaf *leaf;

	if (node->count == 0) {
		return (NULL);
	}
	if (node->level != 0) {
		branch = (const void *)(node + 1);
		return (&branch->first);
	}
	leaf = (const void *)(node + 1);
	return (&leaf->key);
}

static int
node_check(struct nsfs_volume *v, const struct nsfs_node *node)
{
	const struct nsfs_branch *branches;
	const struct nsfs_leaf *leaf;
	const struct nsfs_key *previous;
	const u8 *bytes;
	u16 offset, width, i;

	if (node->magic != NSFS_NODE_MAGIC || node->level > NSFS_TREE_DEPTH ||
	    node->flags != 0 || node->reserved != 0 || node->count == 0 ||
	    node->used > NSFS_UNIT || node->used < sizeof(*node)) {
		return (-API_ERR_IO);
	}
	if (node->level != 0) {
		if (node->used != sizeof(*node) +
		    sizeof(*branches) * node->count) {
			return (-API_ERR_IO);
		}
		branches = (const void *)(node + 1);
		for (i = 0; i < node->count; i++) {
			if (!ref_ok(v, branches[i].child) ||
			    (i != 0 && nsfs_key_cmp(&branches[i - 1].first,
			    &branches[i].first) >= 0)) {
				return (-API_ERR_IO);
			}
		}
		return (0);
	}
	previous = NULL;
	bytes = (const void *)node;
	offset = sizeof(*node);
	for (i = 0; i < node->count; i++) {
		if (offset + sizeof(*leaf) > node->used) {
			return (-API_ERR_IO);
		}
		leaf = (const void *)(bytes + offset);
		width = leaf_size(leaf->length);
		if (leaf->length == 0 || leaf->length > NSFS_RECORD_MAX ||
		    leaf->reserved != 0 || leaf->padding != 0 ||
		    offset + width > node->used ||
		    (previous != NULL && nsfs_key_cmp(previous, &leaf->key)
		    >= 0)) {
			return (-API_ERR_IO);
		}
		previous = &leaf->key;
		offset += width;
	}
	return (offset == node->used ? 0 : -API_ERR_IO);
}

static int
node_read(struct nsfs_volume *v, struct nsfs_ref ref, struct nsfs_node *node)
{
	struct nsfs_cache_page *entry, *old;
	u32 slot;
	int error;

	if (!ref_ok(v, ref)) {
		return (-API_ERR_IO);
	}
	slot = (ref.block ^ (ref.block >> 6)) % NSFS_CACHE_SLOTS;
	mtx_lock(&v->cache_lock);
	entry = v->cache[slot];
	if (entry != NULL && entry->block == ref.block &&
	    entry->crc == ref.crc) {
		memcpy(node, entry->bytes, NSFS_UNIT);
		mtx_unlock(&v->cache_lock);
		return (0);
	}
	mtx_unlock(&v->cache_lock);

	error = nsfs_block_read(v->disk, ref.block, node);
	if (error != 0 || nsfs_crc(node, NSFS_UNIT) != ref.crc) {
		return (-API_ERR_IO);
	}
	error = node_check(v, node);
	if (error != 0) {
		return (error);
	}
	entry = kmem_alloc(sizeof(*entry));
	if (entry != NULL) {
		entry->block = ref.block;
		entry->crc = ref.crc;
		memcpy(entry->bytes, node, NSFS_UNIT);
		mtx_lock(&v->cache_lock);
		old = v->cache[slot];
		v->cache[slot] = entry;
		mtx_unlock(&v->cache_lock);
		kmem_free(old);
	}
	return (0);
}

static u16
branch_index(const struct nsfs_node *node, const struct nsfs_key *key)
{
	const struct nsfs_branch *branches;
	u16 start, end, middle;

	branches = (const void *)(node + 1);
	start = 0;
	end = node->count;
	while (start + 1 < end) {
		middle = start + (end - start) / 2;
		if (nsfs_key_cmp(&branches[middle].first, key) <= 0) {
			start = middle;
		} else {
			end = middle;
		}
	}
	return (start);
}

static struct nsfs_leaf *
leaf_find(struct nsfs_node *node, const struct nsfs_key *key)
{
	struct nsfs_leaf *entry;
	u8 *p, *end;

	p = (void *)(node + 1);
	end = (u8 *)node + node->used;
	while (p < end) {
		entry = (void *)p;
		if (nsfs_key_cmp(&entry->key, key) >= 0) {
			break;
		}
		p += leaf_size(entry->length);
	}
	return ((void *)p);
}

int
nsfs_tree_find(struct nsfs_volume *v, struct nsfs_ref ref,
    const struct nsfs_key *key, struct nsfs_key *found,
    struct nsfs_record *record, int lower_bound)
{
	struct nsfs_branch next;
	struct nsfs_key expected;
	const struct nsfs_branch *branches;
	struct nsfs_node *node;
	struct nsfs_leaf *entry;
	int level, next_level, error;
	u16 index;

	record->length = 0;
	if (ref.block == 0) {
		return (-API_ERR_NOT_FOUND);
	}
	node = kmem_alloc(NSFS_UNIT);
	if (node == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	next.child.block = 0;
	next_level = -1;
	level = -1;
	for (;;) {
		error = node_read(v, ref, node);
		if (error != 0) {
			break;
		}
		if (level >= 0 && (node->level != level ||
		    nsfs_key_cmp(&expected, node_first(node)) != 0)) {
			error = -API_ERR_IO;
			break;
		}
		if (node->level != 0) {
			branches = (const void *)(node + 1);
			index = branch_index(node, key);
			level = node->level - 1;
			expected = branches[index].first;
			ref = branches[index].child;
			if (lower_bound && index + 1 < node->count) {
				next = branches[index + 1];
				next_level = level;
			}
			continue;
		}
		entry = leaf_find(node, key);
		if ((u8 *)entry < (u8 *)node + node->used &&
		    (lower_bound || nsfs_key_cmp(key, &entry->key) == 0)) {
			record->length = entry->length;
			memcpy(record->value.bytes, entry + 1, entry->length);
			error = nsfs_record_check(v, &entry->key, record);
			if (error == 0 && found != NULL) {
				*found = entry->key;
			}
			break;
		}
		if (next.child.block == 0) {
			error = -API_ERR_NOT_FOUND;
			break;
		}
		ref = next.child;
		expected = next.first;
		level = next_level;
		next.child.block = 0;
	}
	kmem_free(node);
	return (error);
}

static struct nsfs_dirty *
dirty_find(struct nsfs_edit *edit, u64 block)
{
	struct nsfs_dirty *page;

	page = edit->buckets[block % NSFS_EDIT_BUCKETS];
	while (page != NULL && page->block != block) {
		page = page->hash_next;
	}
	return (page);
}

static int
dirty_alloc(struct nsfs_edit *edit, struct nsfs_dirty **out)
{
	struct nsfs_dirty *page;
	u32 bucket;
	int error;

	page = kmem_calloc(1, sizeof(*page));
	if (page == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	error = nsfs_reserve(edit->volume, 0, &page->block);
	if (error != 0) {
		kmem_free(page);
		return (error);
	}
	bucket = page->block % NSFS_EDIT_BUCKETS;
	page->hash_next = edit->buckets[bucket];
	edit->buckets[bucket] = page;
	page->next = edit->pages;
	edit->pages = page;
	page->node.magic = NSFS_NODE_MAGIC;
	page->node.used = sizeof(page->node);
	*out = page;
	return (0);
}

static int
edit_node(struct nsfs_edit *edit, struct nsfs_ref *ref, struct nsfs_dirty **out)
{
	struct nsfs_dirty *page;
	int error;

	page = dirty_find(edit, ref->block);
	if (page == NULL) {
		error = dirty_alloc(edit, &page);
		if (error != 0) {
			return (error);
		}
		if (ref->block != 0) {
			error = node_read(edit->volume, *ref, &page->node);
			if (error != 0) {
				return (error);
			}
			error = nsfs_blocks_add(&edit->retired, ref->block);
			if (error != 0) {
				return (error);
			}
		}
		ref->block = page->block;
		ref->crc = 0;
		ref->reserved = 0;
	}
	*out = page;
	return (0);
}

static int
split_node(struct nsfs_edit *edit, struct nsfs_node *node,
    struct nsfs_split *split)
{
	struct nsfs_dirty *right;
	struct nsfs_leaf *entry;
	u16 count, middle;
	int error;

	error = dirty_alloc(edit, &right);
	if (error != 0) {
		return (error);
	}
	if (node->level == 0) {
		middle = sizeof(*node);
		count = 0;
		while (middle < node->used / 2) {
			entry = (void *)((u8 *)node + middle);
			middle += leaf_size(entry->length);
			count++;
		}
	} else {
		count = node->count / 2;
		middle = sizeof(*node) + count * sizeof(struct nsfs_branch);
	}
	right->node.level = node->level;
	right->node.count = node->count - count;
	right->node.used = sizeof(*node) + node->used - middle;
	memcpy(right->records, (u8 *)node + middle, node->used - middle);
	node->count = count;
	node->used = middle;
	split->right.first = *node_first(&right->node);
	split->right.child.block = right->block;
	return (0);
}

static int
change_leaf(struct nsfs_node *node, const struct nsfs_key *key,
    const struct nsfs_record *record)
{
	struct nsfs_leaf *entry;
	u8 *end;
	u16 previous, width;

	entry = leaf_find(node, key);
	end = (u8 *)node + node->used;
	previous = 0;
	if ((u8 *)entry < end && nsfs_key_cmp(&entry->key, key) == 0) {
		previous = leaf_size(entry->length);
		node->count--;
	}
	width = 0;
	if (record->length != 0) {
		width = leaf_size(record->length);
		node->count++;
	}
	if (previous != width) {
		memmove((u8 *)entry + width, (u8 *)entry + previous,
		    end - (u8 *)entry - previous);
		node->used += width - previous;
	}
	if (width != 0) {
		memset(entry, 0, width);
		entry->key = *key;
		entry->length = record->length;
		memcpy(entry + 1, record->value.bytes, record->length);
	}
	return (0);
}

static int
change_node(struct nsfs_edit *edit, struct nsfs_ref *ref,
    const struct nsfs_key *key, const struct nsfs_record *record,
    struct nsfs_split *split, u16 depth)
{
	struct nsfs_split child;
	struct nsfs_dirty *page;
	struct nsfs_node *node;
	struct nsfs_branch *branches;
	u16 index, left;
	int error;

	if (depth > NSFS_TREE_DEPTH) {
		return (-API_ERR_IO);
	}
	memset(split, 0, sizeof(*split));
	error = edit_node(edit, ref, &page);
	if (error != 0) {
		return (error);
	}
	node = &page->node;
	if (depth != 0 && node->level != depth - 1) {
		return (-API_ERR_IO);
	}
	split->level = node->level;
	if (node->level == 0) {
		error = change_leaf(node, key, record);
		if (error != 0) {
			return (error);
		}
	} else {
		index = branch_index(node, key);
		branches = (void *)page->records;
		error = change_node(edit, &branches[index].child, key,
		    record, &child, node->level);
		if (error != 0) {
			return (error);
		}
		left = node->count - index - 1;
		if (branches[index].child.block == 0) {
			memmove(branches + index, branches + index + 1,
			    left * sizeof(*branches));
			node->used -= sizeof(*branches);
			node->count--;
		} else {
			branches[index].first = child.first;
			if (child.right.child.block != 0) {
				memmove(branches + index + 2,
				    branches + index + 1,
				    left * sizeof(*branches));
				branches[index + 1] = child.right;
				node->used += sizeof(*branches);
				node->count++;
			}
		}
	}
	if (node->count == 0) {
		memset(ref, 0, sizeof(*ref));
		return (0);
	}
	split->first = *node_first(node);
	if (node->used > NSFS_UNIT) {
		return (split_node(edit, node, split));
	}
	return (0);
}

int
nsfs_tree_change(struct nsfs_edit *edit, struct nsfs_ref *root,
    const struct nsfs_key *key, const struct nsfs_record *record)
{
	struct nsfs_split split;
	struct nsfs_dirty *page;
	struct nsfs_branch *branches;
	int error;

	error = change_node(edit, root, key, record, &split, 0);
	if (error != 0 || root->block == 0) {
		return (error);
	}
	if (split.right.child.block != 0) {
		if (split.level >= NSFS_TREE_DEPTH) {
			return (-API_ERR_NO_SPACE);
		}
		error = dirty_alloc(edit, &page);
		if (error != 0) {
			return (error);
		}
		branches = (void *)page->records;
		branches[0].first = split.first;
		branches[0].child = *root;
		branches[1] = split.right;
		page->node.level = split.level + 1;
		page->node.count = 2;
		page->node.used = sizeof(page->node) + 2 * sizeof(*branches);
		root->block = page->block;
		root->crc = 0;
	} else {
		page = dirty_find(edit, root->block);
		if (page->node.level != 0 && page->node.count == 1) {
			branches = (void *)page->records;
			*root = branches[0].child;
		}
	}
	return (0);
}

int
nsfs_tree_write(struct nsfs_edit *edit, struct nsfs_ref *ref,
    struct nsfs_blocks *added, u16 depth)
{
	struct nsfs_dirty *page;
	struct nsfs_branch *branches;
	u16 i;
	int error;

	page = dirty_find(edit, ref->block);
	if (page == NULL) {
		return (0);
	}
	if (depth > NSFS_TREE_DEPTH || page->written ||
	    page->node.used > NSFS_UNIT || page->node.count == 0) {
		return (-API_ERR_IO);
	}
	if (page->node.level != 0) {
		branches = (void *)page->records;
		for (i = 0; i < page->node.count; i++) {
			error = nsfs_tree_write(edit, &branches[i].child, added,
			    depth + 1);
			if (error != 0) {
				return (error);
			}
		}
	}
	memset((u8 *)&page->node + page->node.used, 0,
	    NSFS_UNIT - page->node.used);
	ref->crc = nsfs_crc(&page->node, NSFS_UNIT);
	error = nsfs_block_write(edit->volume->disk, page->block, &page->node);
	if (error == 0) {
		error = nsfs_blocks_add(added, page->block);
	}
	page->written = error == 0;
	return (error);
}

void
nsfs_tree_discard(struct nsfs_edit *edit, int committed)
{
	struct nsfs_dirty *page;

	while (edit->pages != NULL) {
		page = edit->pages;
		edit->pages = page->next;
		if (!committed || !page->written) {
			nsfs_unreserve(edit->volume, page->block);
		}
		kmem_free(page);
	}
	kmem_free(edit->retired.ids);
}
