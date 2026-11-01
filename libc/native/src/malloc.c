/* !DEFINES!

$define %type malloc_block as heap block header
$define %type malloc_free_links as links stored inside a free block payload
$define %func free_insert as procedure with args malloc_block *
$define %func free_remove as procedure with args malloc_block *
$define %func calloc as function with args size_t, size_t
$define %func realloc as function with args void *, size_t
$define %func malloc as function with args size_t
$define %func free as procedure with args void *

*/

/* !SPACE!

$space %internal align_up, find_free, split_block, more_memory, coalesce
$space %internal free_insert, free_remove
$space %export malloc, free, calloc, realloc

*/

/*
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

#include <errno.h>
#include <native.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "private.h"

#define MALLOC_ALIGN 16UL
#define MALLOC_CHUNK 65536UL

struct malloc_block {
	size_t size;
	int free;
	struct malloc_block *next;
	struct malloc_block *prev;
};

struct malloc_free_links {
	struct malloc_block *next, *prev;
};

_Static_assert(sizeof(struct malloc_free_links) <= MALLOC_ALIGN,
	       "minimum free payload must hold list links");
_Static_assert(sizeof(struct malloc_block) % MALLOC_ALIGN == 0,
	       "heap header must preserve allocation alignment");

static struct malloc_block *heap_tail;
static struct malloc_block *free_head;

static struct malloc_block *
coalesce(struct malloc_block *block);

/* Allocated payloads are never touched by the free-list bookkeeping. */
static void
free_insert(struct malloc_block *block)
{
	struct malloc_free_links *links, *head;

	links = (struct malloc_free_links *)(block + 1);
	links->prev = NULL;
	links->next = free_head;
	if (free_head != NULL) {
		head = (struct malloc_free_links *)(free_head + 1);
		head->prev = block;
	}
	free_head = block;
}

static void
free_remove(struct malloc_block *block)
{
	struct malloc_free_links *links, *adjacent;

	links = (struct malloc_free_links *)(block + 1);
	if (links->prev != NULL) {
		adjacent = (struct malloc_free_links *)(links->prev + 1);
		adjacent->next = links->next;
	} else {
		free_head = links->next;
	}
	if (links->next != NULL) {
		adjacent = (struct malloc_free_links *)(links->next + 1);
		adjacent->prev = links->prev;
	}
}

static size_t
align_up(size_t value)
{
	return ((value + MALLOC_ALIGN - 1) & ~(MALLOC_ALIGN - 1));
}

static struct malloc_block *
find_free(size_t size)
{
	struct malloc_block *block;

	/* A growing document must not rescan all its live allocations. */
	block = free_head;
	while (block) {
		if (block->size >= size) {
			return (block);
		}
		block = ((struct malloc_free_links *)(block + 1))->next;
	}
	return (NULL);
}

static void
split_block(struct malloc_block *block, size_t size)
{
	struct malloc_block *next;
	char *base;

	if (size > block->size ||
	    block->size - size < sizeof(*next) + MALLOC_ALIGN) {
		return;
	}

	base = (char *)(block + 1);
	next = (struct malloc_block *)(base + size);
	next->size = block->size - size - sizeof(*next);
	next->free = 1;
	next->next = block->next;
	next->prev = block;
	if (next->next) {
		next->next->prev = next;
	} else {
		heap_tail = next;
	}
	block->next = next;
	block->size = size;
	free_insert(coalesce(next));
}

static struct malloc_block *
more_memory(size_t size)
{
	struct mem_map_args args;
	struct malloc_block *block;
	size_t total;
	long ret;

	total = align_up(size + sizeof(*block));
	if (total < MALLOC_CHUNK) {
		total = MALLOC_CHUNK;
	}

	memset(&args, 0, sizeof(args));
	args.length = total;
	args.prot = API_MAP_READ | API_MAP_WRITE;
	args.flags = API_MAP_PRIVATE | API_MAP_ANON;
	args.fd = -1;

	ret = __syscall1(CALL_MEM_MAP, (long)&args);
	if (ret < 0) {
		errno = (int)-ret;
		return (NULL);
	}

	block = (struct malloc_block *)ret;
	block->size = total - sizeof(*block);
	block->free = 1;
	block->next = NULL;
	block->prev = heap_tail;
	if (heap_tail) {
		heap_tail->next = block;
	}
	heap_tail = block;
	block = coalesce(block);
	free_insert(block);
	return (block);
}

/* Input is free but not on the free list; all free neighbours are listed. */
static struct malloc_block *
coalesce(struct malloc_block *block)
{
	struct malloc_block *adjacent;
	char *end;

	if (block->prev != NULL && block->prev->free) {
		adjacent = block->prev;
		end = (char *)(adjacent + 1) + adjacent->size;
		if (end == (char *)block) {
			free_remove(adjacent);
			adjacent->size += sizeof(*block) + block->size;
			adjacent->next = block->next;
			if (adjacent->next != NULL)
				adjacent->next->prev = adjacent;
			else
				heap_tail = adjacent;
			block = adjacent;
		}
	}
	while (block->next && block->next->free) {
		end = (char *)(block + 1) + block->size;
		if (end != (char *)block->next)
			break;
		adjacent = block->next;
		free_remove(adjacent);
		block->size += sizeof(*block) + adjacent->size;
		block->next = adjacent->next;
		if (block->next) {
			block->next->prev = block;
		} else {
			heap_tail = block;
		}
	}
	return (block);
}

void *
malloc(size_t size)
{
	struct malloc_block *block;

	if (size == 0) {
		size = 1;
	}
	if (size > SIZE_MAX - sizeof(*block) - (MALLOC_ALIGN - 1)) {
		errno = ENOMEM;
		return (NULL);
	}
	size = align_up(size);
	block = find_free(size);
	if (!block) {
		block = more_memory(size);
		if (!block) {
			return (NULL);
		}
	}
	free_remove(block);
	block->free = 0;
	split_block(block, size);
	return ((void *)(block + 1));
}

void
free(void *ptr)
{
	struct malloc_block *block;

	if (!ptr) {
		return;
	}
	block = ((struct malloc_block *)ptr) - 1;
	if (block->free)
		return;
	block->free = 1;
	free_insert(coalesce(block));
}

void *
calloc(size_t nmemb, size_t size)
{
	void *ptr;
	size_t total;

	if (size != 0 && nmemb > (SIZE_MAX / size)) {
		errno = ENOMEM;
		return (NULL);
	}
	total = nmemb * size;
	ptr = malloc(total);
	if (!ptr) {
		return (NULL);
	}
	memset(ptr, 0, total);
	return (ptr);
}

void *
realloc(void *ptr, size_t size)
{
	struct malloc_block *block;
	void *next;
	size_t copy;

	if (!ptr) {
		return (malloc(size));
	}
	if (size == 0) {
		free(ptr);
		return (NULL);
	}

	block = ((struct malloc_block *)ptr) - 1;
	if (block->size >= size) {
		split_block(block, align_up(size));
		return (ptr);
	}

	next = malloc(size);
	if (!next) {
		return (NULL);
	}
	copy = block->size;
	if (copy > size) {
		copy = size;
	}
	memcpy(next, ptr, copy);
	free(ptr);
	return (next);
}
