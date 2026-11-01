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

#include <drm/drm.h>
#include <drm/gem.h>
#include <kernel/api/api.h>
#include <kernel/entity/entity.h>
#include <kernel/sync/sync.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

#define GEM_MAX_BUFFERS 128

static drm_gem_buffer_t g_gem_table[GEM_MAX_BUFFERS];
static spin_t g_gem_lock = SPIN_INITIALIZER("gem", LO_KMEM);
static u32 g_gem_next;
static u8 g_gem_reserved[GEM_MAX_BUFFERS];

static int
gem_alloc_slot(void)
{
	u32 index, i;
	int slot;

	slot = -1;
	spin_lock(&g_gem_lock);
	for (i = 0; i < GEM_MAX_BUFFERS; i++) {
		index = (g_gem_next + i) % GEM_MAX_BUFFERS;
		if (g_gem_table[index].data == NULL && !g_gem_reserved[index]) {
			g_gem_reserved[index] = 1;
			g_gem_next = (index + 1) % GEM_MAX_BUFFERS;
			slot = (int)index;
			break;
		}
	}
	spin_unlock(&g_gem_lock);
	return (slot);
}

static void
gem_entity_release(entity_id_t id)
{
	drm_gem_buffer_t *buffer;

	buffer = entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	entity_io_set_ptr(id, ENTITY_IO_PTR_BACKING, NULL);
	if (buffer == NULL) {
		return;
	}
	spin_lock(&g_gem_lock);
	buffer->entity = 0;
	buffer->handle = 0;
	buffer->handle_open = 0;
	spin_unlock(&g_gem_lock);
	/* The Entity, including handles and knotes, owns this backing ref. */
	drm_gem_unref(buffer);
}

drm_handle_t
drm_gem_create(u64 size)
{
	char name[64];
	drm_gem_buffer_t *buffer;
	void *data;
	entity_id_t id;
	u64 aligned;
	int slot, handle;

	if (size == 0 || size > ~0ULL - 4095) {
		return (0);
	}
	slot = gem_alloc_slot();
	if (slot < 0) {
		return (0);
	}
	aligned = (size + 4095) & ~4095ULL;
	data = kmem_alloc_aligned(aligned, 4096);
	if (data == NULL) {
		spin_lock(&g_gem_lock);
		g_gem_reserved[slot] = 0;
		spin_unlock(&g_gem_lock);
		return (0);
	}
	memset(data, 0, aligned);
	buffer = &g_gem_table[slot];
	memset(buffer, 0, sizeof(*buffer));
	buffer->data = data;
	buffer->size = aligned;
	buffer->refcount = 1;
	buffer->handle_open = 1;
	if (entity_is_initialized()) {
		(void)entity_arch_release_register(ENTITY_ARCH_GEM,
			gem_entity_release);
		id = entity_create(ENTITY_ARCH_GEM, 0, 0, 0, 0, 0, 0, 1);
		if (id == 0) {
			drm_gem_unref(buffer);
			return (0);
		}
		buffer->entity = id;
		entity_io_set_ptr(id, ENTITY_IO_PTR_BACKING, buffer);
		entity_set_size(id, aligned);
		handle = entity_handle_alloc(NULL, id,
			ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE);
		if (handle < 0) {
			/* Destroy drops the creator ref and runs the backing hook. */
			(void)entity_destroy(id);
			return (0);
		}
		buffer->handle = (drm_handle_t)handle;
		snprintf(name, sizeof(name), "/Entity/Gem/%u", (u32)handle);
		(void)entity_ns_bind(name, id);
		entity_release(id);
	} else {
		buffer->handle = (drm_handle_t)slot + 1;
	}
	spin_lock(&g_gem_lock);
	g_gem_reserved[slot] = 0;
	spin_unlock(&g_gem_lock);
	return (buffer->handle);
}

static drm_gem_buffer_t *
gem_raw_lookup(drm_handle_t handle)
{
	u32 index;

	if (handle == 0) {
		return (NULL);
	}
	index = handle - 1;
	if (index >= GEM_MAX_BUFFERS || !g_gem_table[index].handle_open ||
		g_gem_table[index].handle != handle) {
		return (NULL);
	}
	return (&g_gem_table[index]);
}

drm_gem_buffer_t *
drm_gem_lookup_ref(drm_handle_t handle)
{
	drm_gem_buffer_t *buffer;
	entity_id_t id;
	u32 access;

	if (handle == 0) {
		return (NULL);
	}
	if (!entity_is_initialized()) {
		spin_lock(&g_gem_lock);
		buffer = gem_raw_lookup(handle);
		if (buffer != NULL && drm_gem_ref(buffer) != DRM_OK) {
			buffer = NULL;
		}
		spin_unlock(&g_gem_lock);
		return (buffer);
	}
	if (entity_handle_pin(NULL, (int)handle, &id, &access) != 0) {
		return (NULL);
	}
	buffer = entity_arch(id) == ENTITY_ARCH_GEM
			 ? entity_io_ptr(id, ENTITY_IO_PTR_BACKING)
			 : NULL;
	spin_lock(&g_gem_lock);
	if (buffer != NULL &&
		(!buffer->handle_open || buffer->handle != handle ||
			buffer->entity != id ||
			drm_gem_ref(buffer) != DRM_OK)) {
		buffer = NULL;
	}
	spin_unlock(&g_gem_lock);
	entity_release(id);
	return (buffer);
}

drm_gem_buffer_t *
drm_gem_lookup(drm_handle_t handle)
{
	drm_gem_buffer_t *buffer;

	buffer = drm_gem_lookup_ref(handle);
	if (buffer != NULL) {
		drm_gem_unref(buffer);
	}
	/* Borrowed view: callers serialize the handle's close or own a pin. */
	return (buffer);
}

void *
drm_gem_vaddr(drm_handle_t handle)
{
	drm_gem_buffer_t *buffer;

	buffer = drm_gem_lookup(handle);
	return (buffer != NULL ? buffer->data : NULL);
}

u64
drm_gem_size(drm_handle_t handle)
{
	drm_gem_buffer_t *buffer;

	buffer = drm_gem_lookup(handle);
	return (buffer != NULL ? buffer->size : 0);
}

int
drm_gem_ref(drm_gem_buffer_t *buffer)
{
	u32 expected;

	if (buffer == NULL) {
		return (DRM_ERR_INVAL);
	}
	expected = __atomic_load_n(&buffer->refcount, __ATOMIC_ACQUIRE);
	while (expected != 0 && expected != 0xFFFFFFFFU) {
		if (__atomic_compare_exchange_n(&buffer->refcount, &expected,
			    expected + 1, 0, __ATOMIC_ACQ_REL,
			    __ATOMIC_ACQUIRE)) {
			return (DRM_OK);
		}
	}
	return (DRM_ERR_INVAL);
}

void
drm_gem_unref(drm_gem_buffer_t *buffer)
{
	void *data;
	u32 expected, index;

	if (buffer == NULL) {
		return;
	}
	expected = __atomic_load_n(&buffer->refcount, __ATOMIC_ACQUIRE);
	while (expected != 0) {
		if (!__atomic_compare_exchange_n(&buffer->refcount, &expected,
			    expected - 1, 0, __ATOMIC_ACQ_REL,
			    __ATOMIC_ACQUIRE)) {
			continue;
		}
		if (expected != 1) {
			return;
		}
		index = (u32)(buffer - g_gem_table);
		spin_lock(&g_gem_lock);
		g_gem_reserved[index] = 1;
		data = buffer->data;
		memset(buffer, 0, sizeof(*buffer));
		spin_unlock(&g_gem_lock);
		kmem_free(data);
		spin_lock(&g_gem_lock);
		g_gem_reserved[index] = 0;
		spin_unlock(&g_gem_lock);
		return;
	}
}

int
drm_gem_close(drm_handle_t handle)
{
	drm_gem_buffer_t *buffer;
	entity_id_t id;
	int result;

	buffer = drm_gem_lookup_ref(handle);
	if (buffer == NULL) {
		return (DRM_ERR_NOENT);
	}
	spin_lock(&g_gem_lock);
	if (!buffer->handle_open || buffer->handle != handle) {
		spin_unlock(&g_gem_lock);
		drm_gem_unref(buffer);
		return (DRM_ERR_NOENT);
	}
	buffer->handle_open = 0;
	buffer->handle = 0;
	id = buffer->entity;
	spin_unlock(&g_gem_lock);
	result = DRM_OK;
	if (id != 0) {
		(void)entity_ns_unbind_all_id(id);
		if (entity_handle_free(NULL, (int)handle) != 0) {
			result = DRM_ERR_NOENT;
		}
	} else {
		/* Before Entity init, the raw handle owns the initial ref. */
		drm_gem_unref(buffer);
	}
	drm_gem_unref(buffer);
	return (result);
}
