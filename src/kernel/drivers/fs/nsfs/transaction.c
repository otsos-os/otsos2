/* !DEFINES!

$define %func change_index as function with args const nsfs_tx *,
	const nsfs_key *, size_t *
$define %func observe as function with args nsfs_tx *, const nsfs_key *,
	nsfs_change **
$define %func nsfs_get as function with args nsfs_tx *, const nsfs_key *,
	nsfs_record *
$define %func nsfs_put as function with args nsfs_tx *, const nsfs_key *,
	const nsfs_record *, u64
$define %func nsfs_next as function with args nsfs_tx *, nsfs_key *,
	nsfs_record *
$define %func nsfs_tx_end as procedure with args nsfs_tx *
$define %func conflicts as function with args nsfs_tx *, nsfs_ref
$define %func edit_changes as function with args nsfs_tx *, nsfs_edit *,
	nsfs_ref *, nsfs_blocks *, int *, s64 *
$define %func nsfs_tx_commit as function with args nsfs_tx *

*/

/* !SPACE!

$space %internal change_index, observe, conflicts, edit_changes
$space %export nsfs_get, nsfs_put, nsfs_next, nsfs_tx_end, nsfs_tx_commit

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

static int
change_index(const struct nsfs_tx *tx, const struct nsfs_key *key,
    size_t *found)
{
	size_t start, end, middle;

	start = 0;
	end = tx->count;
	while (start < end) {
		middle = start + (end - start) / 2;
		if (nsfs_key_cmp(&tx->changes[middle]->key, key) < 0) {
			start = middle + 1;
		} else {
			end = middle;
		}
	}
	*found = start;
	return (start < tx->count &&
	    nsfs_key_cmp(&tx->changes[start]->key, key) == 0);
}

static int
observe(struct nsfs_tx *tx, const struct nsfs_key *key,
    struct nsfs_change **out)
{
	struct nsfs_record record;
	struct nsfs_change **changes, *change;
	size_t index, capacity;
	int error;

	if (change_index(tx, key, &index)) {
		*out = tx->changes[index];
		return (0);
	}
	error = nsfs_tree_find(tx->volume, tx->root, key, NULL, &record, 0);
	if (error != 0 && error != -API_ERR_NOT_FOUND) {
		return (error);
	}
	if (tx->count == tx->capacity) {
		capacity = tx->capacity == 0 ? 32 : tx->capacity * 2;
		if (capacity < tx->capacity ||
		    capacity > (size_t)-1 / sizeof(*changes)) {
			return (-API_ERR_NO_MEMORY);
		}
		changes = kmem_alloc(capacity * sizeof(*changes));
		if (changes == NULL) {
			return (-API_ERR_NO_MEMORY);
		}
		if (tx->changes != NULL) {
			memcpy(changes, tx->changes,
			    tx->count * sizeof(*changes));
			kmem_free(tx->changes);
		}
		tx->changes = changes;
		tx->capacity = capacity;
	}
	change = kmem_calloc(1, sizeof(*change) + record.length);
	if (change == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	change->key = *key;
	change->original_length = record.length;
	if (record.length != 0) {
		change->original = (void *)(change + 1);
		memcpy(change->original, record.value.bytes, record.length);
	}
	memmove(tx->changes + index + 1, tx->changes + index,
	    (tx->count - index) * sizeof(*changes));
	tx->changes[index] = change;
	tx->count++;
	*out = change;
	return (0);
}

int
nsfs_get(struct nsfs_tx *tx, const struct nsfs_key *key,
    struct nsfs_record *record)
{
	struct nsfs_change *change;
	int error;

	if (!tx->writable) {
		return (nsfs_tree_find(tx->volume, tx->root, key, NULL,
		    record, 0));
	}
	error = observe(tx, key, &change);
	if (error != 0) {
		return (error);
	}
	if (change->modified) {
		record->length = change->replacement_length;
		if (record->length != 0) {
			memcpy(record->value.bytes, change->replacement,
			    record->length);
		}
	} else {
		record->length = change->original_length;
		if (record->length != 0) {
			memcpy(record->value.bytes, change->original,
			    record->length);
		}
	}
	return (record->length != 0 ? 0 : -API_ERR_NOT_FOUND);
}

int
nsfs_put(struct nsfs_tx *tx, const struct nsfs_key *key,
    const struct nsfs_record *record, u64 staged)
{
	struct nsfs_change *change;
	u8 *replacement;
	int error;

	if (!tx->writable) {
		return (-API_ERR_READ_ONLY);
	}
	error = observe(tx, key, &change);
	if (error != 0) {
		return (error);
	}
	replacement = NULL;
	if (record->length != 0) {
		error = nsfs_record_check(tx->volume, key, record);
		if (error != 0) {
			return (error);
		}
		replacement = kmem_alloc(record->length);
		if (replacement == NULL) {
			return (-API_ERR_NO_MEMORY);
		}
		memcpy(replacement, record->value.bytes, record->length);
	}
	if (change->staged != 0 && change->staged != staged) {
		nsfs_unreserve(tx->volume, change->staged);
	}
	kmem_free(change->replacement);
	change->replacement = replacement;
	change->replacement_length = record->length;
	change->modified = 1;
	change->staged = staged;
	tx->mutation++;
	return (0);
}

int
nsfs_next(struct nsfs_tx *tx, struct nsfs_key *key,
    struct nsfs_record *record)
{
	struct nsfs_key base;
	struct nsfs_change *change;
	size_t index;
	int error;

	for (;;) {
		error = nsfs_tree_find(tx->volume, tx->root, key, &base,
		    record, 1);
		if (!tx->writable ||
		    (error != 0 && error != -API_ERR_NOT_FOUND)) {
			if (error == 0) {
				*key = base;
			}
			return (error);
		}
		(void)change_index(tx, key, &index);
		while (index < tx->count && !tx->changes[index]->modified) {
			index++;
		}
		change = index < tx->count ? tx->changes[index] : NULL;
		if (change == NULL ||
		    (error == 0 && nsfs_key_cmp(&base, &change->key) < 0)) {
			if (error == 0) {
				*key = base;
			}
			return (error);
		}
		*key = change->key;
		record->length = change->replacement_length;
		if (record->length != 0) {
			memcpy(record->value.bytes, change->replacement,
			    record->length);
			return (0);
		}
		if (++key->index == 0 && ++key->kind == 0 &&
		    ++key->object == 0) {
			return (-API_ERR_NOT_FOUND);
		}
	}
}

void
nsfs_tx_end(struct nsfs_tx *tx)
{
	struct nsfs_change *change;
	size_t i;

	for (i = 0; i < tx->count; i++) {
		change = tx->changes[i];
		if (change->staged != 0) {
			nsfs_unreserve(tx->volume, change->staged);
		}
		kmem_free(change->replacement);
		kmem_free(change);
	}
	kmem_free(tx->changes);
	nsfs_unpin_view(tx);
}

static int
conflicts(struct nsfs_tx *tx, struct nsfs_ref latest)
{
	struct nsfs_record current;
	struct nsfs_change *change;
	size_t i;
	int error;

	for (i = 0; i < tx->count; i++) {
		change = tx->changes[i];
		error = nsfs_tree_find(tx->volume, latest, &change->key,
		    NULL, &current, 0);
		if (error != 0 && error != -API_ERR_NOT_FOUND) {
			return (error);
		}
		if (current.length != change->original_length ||
		    (current.length != 0 && memcmp(current.value.bytes,
		    change->original, current.length) != 0)) {
			return (-API_ERR_RETRY);
		}
	}
	return (0);
}

static int
edit_changes(struct nsfs_tx *tx, struct nsfs_edit *edit,
    struct nsfs_ref *root, struct nsfs_blocks *added, int *orphans,
    s64 *inodes)
{
	struct nsfs_record record;
	struct nsfs_ref previous;
	struct nsfs_change *change;
	size_t i;
	int error;

	for (i = 0; i < tx->count; i++) {
		change = tx->changes[i];
		if (!change->modified ||
		    (change->original_length == change->replacement_length &&
		    (change->original_length == 0 || memcmp(change->original,
		    change->replacement, change->original_length) == 0))) {
			continue;
		}
		record.length = change->replacement_length;
		if (record.length != 0) {
			memcpy(record.value.bytes, change->replacement,
			    record.length);
		}
		if (change->key.kind == NSFS_ORPHAN && record.length != 0) {
			record.value.orphan =
			    tx->volume->checkpoint.generation + 1;
			*orphans = 1;
		}
		if (change->key.kind == NSFS_INODE) {
			*inodes += (record.length != 0) -
			    (change->original_length != 0);
		}
		if (change->key.kind == NSFS_DATA) {
			if (change->original_length != 0) {
				memcpy(&previous, change->original,
				    sizeof(previous));
				error = nsfs_blocks_add(&edit->retired,
				    previous.block);
				if (error != 0) {
					return (error);
				}
			}
			if (change->staged != 0) {
				error = nsfs_blocks_add(added, change->staged);
				if (error != 0) {
					return (error);
				}
			}
		}
		error = nsfs_tree_change(edit, root, &change->key, &record);
		if (error != 0) {
			return (error);
		}
	}
	return (0);
}

int
nsfs_tx_commit(struct nsfs_tx *tx)
{
	struct nsfs_blocks added;
	struct nsfs_ref root;
	struct nsfs_volume *v;
	struct nsfs_edit *edit;
	size_t i;
	s64 inodes;
	int error, orphans;

	if (tx->error != 0 || !tx->writable) {
		return (tx->error != 0 ? tx->error : -API_ERR_READ_ONLY);
	}
	v = tx->volume;
	edit = kmem_calloc(1, sizeof(*edit));
	if (edit == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	edit->volume = v;
	memset(&added, 0, sizeof(added));
	orphans = 0;
	inodes = 0;
	mtx_lock(&v->commit_lock);
	if (v->failed || v->readonly) {
		error = -API_ERR_READ_ONLY;
		goto out;
	}
	root = v->checkpoint.root;
	if (tx->generation != v->checkpoint.generation) {
		error = conflicts(tx, root);
		if (error != 0) {
			goto out;
		}
	}
	error = edit_changes(tx, edit, &root, &added, &orphans, &inodes);
	if (error != 0 || edit->pages == NULL) {
		goto out;
	}
	if (root.block == 0) {
		error = -API_ERR_IO;
		goto out;
	}
	error = nsfs_tree_write(edit, &root, &added, 0);
	if (error == 0) {
		error = nsfs_publish(v, root, &added, &edit->retired, inodes);
	}
	if (error == 0) {
		for (i = 0; i < tx->count; i++) {
			tx->changes[i]->staged = 0;
		}
		if (orphans) {
			__atomic_store_n(&v->has_orphans, 1, __ATOMIC_RELEASE);
		}
	}
out:
	nsfs_tree_discard(edit, error == 0);
	mtx_unlock(&v->commit_lock);
	kmem_free(added.ids);
	kmem_free(edit);
	return (error);
}
