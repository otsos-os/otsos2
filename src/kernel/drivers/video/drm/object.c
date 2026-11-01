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
 * and/or other materials provided with the distribution.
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
#include <drm/object.h>
#include <kernel/entity/entity.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

#define OBJ_TABLE_SIZE 256
#define OBJ_SLOT_BITS 9
#define OBJ_SLOT_MASK ((1U << OBJ_SLOT_BITS) - 1U)

typedef struct obj_entry {
	void *ptr;
	u64 entity;
	drm_id_t id;
	drm_object_type_t type;
	u32 index;
} obj_entry_t;

static obj_entry_t g_obj_table[OBJ_TABLE_SIZE];
static u32 g_obj_next;
static u32 g_obj_generation;

static obj_entry_t *
object_lookup(drm_id_t id)
{
	u32 slot;

	slot = id & OBJ_SLOT_MASK;
	if (slot == 0 || slot > OBJ_TABLE_SIZE ||
		g_obj_table[slot - 1].id != id) {
		return (NULL);
	}
	return (&g_obj_table[slot - 1]);
}

drm_id_t
drm_object_register(drm_object_type_t type, void *pointer, u32 index)
{
	char name[64];
	obj_entry_t *entry;
	drm_id_t id;
	u32 slot, i, generation;

	if (pointer == NULL) {
		return (DRM_ID_NONE);
	}
	for (i = 0; i < OBJ_TABLE_SIZE; i++) {
		slot = (g_obj_next + i) % OBJ_TABLE_SIZE;
		entry = &g_obj_table[slot];
		if (entry->id != DRM_ID_NONE) {
			continue;
		}
		generation =
			g_obj_generation++ & (0xFFFFFFFFU >> OBJ_SLOT_BITS);
		id = (generation << OBJ_SLOT_BITS) | (slot + 1);
		entry->id = id;
		entry->type = type;
		entry->ptr = pointer;
		entry->index = index;
		entry->entity = 0;
		if (entity_is_initialized()) {
			entry->entity = entity_create(ENTITY_ARCH_DRM, 0, 0, 0,
				0, 0, 0, 1);
			if (entry->entity != 0) {
				entity_set_i32(entry->entity, 0, (s32)type);
				entity_set_i32(entry->entity, 1, (s32)index);
				snprintf(name, sizeof(name), "/Entity/Drm/%u",
					id);
				entity_ns_bind(name, entry->entity);
			}
		}
		g_obj_next = (slot + 1) % OBJ_TABLE_SIZE;
		return (id);
	}
	return (DRM_ID_NONE);
}

void *
drm_object_get(drm_id_t id, drm_object_type_t type)
{
	obj_entry_t *entry;

	entry = object_lookup(id);
	return (entry != NULL && entry->type == type ? entry->ptr : NULL);
}

int
drm_object_get_index(drm_id_t id, drm_object_type_t type, u32 *out_index)
{
	obj_entry_t *entry;

	if (id == DRM_ID_NONE || out_index == NULL) {
		return (DRM_ERR_INVAL);
	}
	entry = object_lookup(id);
	if (entry == NULL || entry->type != type) {
		return (DRM_ERR_NOENT);
	}
	*out_index = entry->index;
	return (DRM_OK);
}

int
drm_object_unregister(drm_id_t id)
{
	obj_entry_t *entry;

	entry = object_lookup(id);
	if (entry == NULL) {
		return (DRM_ERR_NOENT);
	}
	if (entry->entity != 0) {
		entity_destroy(entry->entity);
	}
	memset(entry, 0, sizeof(*entry));
	return (DRM_OK);
}

void
drm_object_reset_all(void)
{
	u32 i;

	for (i = 0; i < OBJ_TABLE_SIZE; i++) {
		if (g_obj_table[i].entity != 0) {
			entity_destroy(g_obj_table[i].entity);
		}
	}
	memset(g_obj_table, 0, sizeof(g_obj_table));
	g_obj_next = 0;
	/* Keep ID generations across topology resets and driver replacements. */
}
