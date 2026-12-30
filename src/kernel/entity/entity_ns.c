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

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type entity_id as 64 bit packed archetype/generation/index
$define %type api_entity_entry as struct with entity list entry

$define %func entity_ns_component_valid as function with args const char *, int
$define %func entity_ns_canonical as function with args const char *, char *, u32
$define %func entity_ns_find_name as function with args const char *
$define %func entity_ns_find_entity as function with args entity_id
$define %func entity_ns_free_slot as procedure with args u32
$define %type ns_usage as Entity namespace occupancy
$define %func sample_namespace as function with args void *
$define %func entity_ns_init as procedure with args void
$define %func entity_ns_is_path as function with args const char *
$define %func entity_ns_name_copy as function with args entity_id, char *, u32
$define %func entity_ns_bind as function with args const char *, entity_id
$define %func entity_ns_unbind as function with args const char *
$define %func entity_ns_unbind_id as function with args entity_id
$define %func entity_ns_unbind_all_id as function with args entity_id
$define %func entity_ns_lookup as function with args const char *, u64 *
$define %func entity_ns_list as function with args path, entries, count

*/

/* !SPACE!

$space %internal entity_ns_component_valid, entity_ns_canonical
$space %internal entity_ns_find_name, entity_ns_find_entity
$space %internal entity_ns_free_slot
$space %export entity_ns_init
$space %export entity_ns_is_path, entity_ns_name_copy
$space %internal entity_ns_spin, sample_namespace
$space %export entity_ns_bind, entity_ns_unbind, entity_ns_unbind_id
$space %export entity_ns_unbind_all_id
$space %export entity_ns_lookup, entity_ns_list

*/

#include <kernel/api/api.h>
#include <kernel/api/errno.h>
#include <kernel/entity/entity.h>
#include <kernel/smp/smp.h>
#include <kernel/sync/sync.h>
#include <kernel/sysctl/sysctl.h>
#include <mlibc/mlibc.h>

#define	ENTITY_NS_NONE		0xFFFFFFFFU
#define	ENTITY_NS_COMPONENT_MAX	(ENTITY_NAME_MAX - 1)

static u32	entity_ns_used[ENTITY_MAX_NS_NODES];
static u64	entity_ns_entity[ENTITY_MAX_NS_NODES];
static char	entity_ns_names[ENTITY_MAX_NS_NODES][ENTITY_PATH_MAX];
static u32	entity_ns_free_next[ENTITY_MAX_NS_NODES];
static u32	entity_ns_free_head;
static u32	entity_ns_count;

static spin_t	entity_ns_spin =
    SPIN_INITIALIZER("entity_ns", LO_ENTITY_NS);

struct ns_usage {
	u32 used, limit;
};

static int
sample_namespace(void *data)
{
	struct ns_usage *usage;

	usage = data;
	spin_lock(&entity_ns_spin);
	usage->used = entity_ns_count;
	spin_unlock(&entity_ns_spin);
	usage->limit = ENTITY_MAX_NS_NODES;
	return (0);
}

static const struct ctl_field namespace_fields[] = {
	CTL_FIELD(ns_usage, used,
	    "kern.entity.names.used", SYSCTL_U32, 0,
	    "Bound names"),
	CTL_FIELD(ns_usage, limit,
	    "kern.entity.names.limit", SYSCTL_U32, 0,
	    "Namespace capacity"),
};
CTL_SOURCE(namespace_source, ns_usage, namespace_fields,
    sample_namespace, NULL);

static int
entity_ns_component_valid(const char *comp, int len)
{
	if (len <= 0 || len >= ENTITY_NS_COMPONENT_MAX) {
		return (0);
	}
	if ((len == 1 && comp[0] == '.') ||
	    (len == 2 && comp[0] == '.' && comp[1] == '.')) {
		return (0);
	}
	return (1);
}

static int
entity_ns_canonical(const char *path, char *out, u32 out_size)
{
	const char	*p;
	u32		pos;
	int		len;

	if (!path || !out || out_size == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if (strncmp(path, ENTITY_NS_PREFIX, ENTITY_NS_PREFIX_LEN) != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if (path[ENTITY_NS_PREFIX_LEN] != '\0' &&
	    path[ENTITY_NS_PREFIX_LEN] != '/') {
		return (-API_ERR_BAD_VALUE);
	}
	p = path + ENTITY_NS_PREFIX_LEN;
	if (*p == '\0') {
		if (ENTITY_NS_PREFIX_LEN + 1 > out_size) {
			return (-API_ERR_TOO_BIG);
		}
		memcpy(out, ENTITY_NS_PREFIX, ENTITY_NS_PREFIX_LEN + 1);
		return (0);
	}
	pos = ENTITY_NS_PREFIX_LEN;
	memcpy(out, ENTITY_NS_PREFIX, ENTITY_NS_PREFIX_LEN);
	out[pos] = '\0';
	while (*p != '\0') {
		const char	*start;

		while (*p == '/') {
			p++;
		}
		if (*p == '\0') {
			break;
		}
		start = p;
		while (*p != '\0' && *p != '/') {
			p++;
		}
		len = (int)(p - start);
		if (!entity_ns_component_valid(start, len)) {
			return (-API_ERR_BAD_VALUE);
		}
		if (pos + 1 + (u32)len + 1 > out_size) {
			return (-API_ERR_TOO_BIG);
		}
		out[pos++] = '/';
		memcpy(out + pos, start, (u32)len);
		pos += (u32)len;
		out[pos] = '\0';
	}
	return (0);
}

static int
entity_ns_find_name(const char *name)
{
	u32	i;

	for (i = 0; i < ENTITY_MAX_NS_NODES; i++) {
		if (entity_ns_used[i] &&
		    strcmp(entity_ns_names[i], name) == 0) {
			return ((int)i);
		}
	}
	return (-1);
}

static int
entity_ns_find_entity(entity_id_t id)
{
	u32	i;

	for (i = 0; i < ENTITY_MAX_NS_NODES; i++) {
		if (entity_ns_used[i] && entity_ns_entity[i] == id) {
			return ((int)i);
		}
	}
	return (-1);
}

static void
entity_ns_free_slot(u32 slot)
{
	entity_ns_used[slot] = 0;
	entity_ns_count--;
	entity_ns_entity[slot] = 0;
	memset(entity_ns_names[slot], 0, sizeof(entity_ns_names[slot]));
	entity_ns_free_next[slot] = entity_ns_free_head;
	entity_ns_free_head = slot;
}

void
entity_ns_init(void)
{
	u32	i;

	memset(entity_ns_used, 0, sizeof(entity_ns_used));
	memset(entity_ns_entity, 0, sizeof(entity_ns_entity));
	memset(entity_ns_names, 0, sizeof(entity_ns_names));
	memset(entity_ns_free_next, 0, sizeof(entity_ns_free_next));
	entity_ns_free_head = 0;
	entity_ns_count = 0;
	for (i = 0; i < ENTITY_MAX_NS_NODES - 1; i++) {
		entity_ns_free_next[i] = i + 1;
	}
	entity_ns_free_next[ENTITY_MAX_NS_NODES - 1] = ENTITY_NS_NONE;
}

int
entity_ns_is_path(const char *name)
{
	char	canon[ENTITY_PATH_MAX];

	if (!name) {
		return (0);
	}
	return (entity_ns_canonical(name, canon, sizeof(canon)) == 0);
}

int
entity_ns_name_copy(entity_id_t id, char *buf, u32 bufsize)
{
	u32	len;
	int	slot;

	if (!buf || bufsize == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	spin_lock(&entity_ns_spin);
	slot = entity_ns_find_entity(id);
	if (slot < 0) {
		spin_unlock(&entity_ns_spin);
		buf[0] = '\0';
		return (-API_ERR_NOT_FOUND);
	}
	len = (u32)strlen(entity_ns_names[(u32)slot]);
	if (len >= bufsize) {
		len = bufsize - 1;
	}
	memcpy(buf, entity_ns_names[(u32)slot], len);
	spin_unlock(&entity_ns_spin);
	buf[len] = '\0';
	return (0);
}

int
entity_ns_bind(const char *path, entity_id_t id)
{
	char	canon[ENTITY_PATH_MAX];
	u32	slot;
	int	ret;

	if (id == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = entity_ns_canonical(path, canon, sizeof(canon));
	if (ret != 0) {
		return (ret);
	}
	spin_lock(&entity_ns_spin);
	if (entity_ns_find_name(canon) >= 0) {
		spin_unlock(&entity_ns_spin);
		return (-API_ERR_EXISTS);
	}
	if (entity_ns_free_head == ENTITY_NS_NONE) {
		spin_unlock(&entity_ns_spin);
		return (-API_ERR_NO_SPACE);
	}
	slot = entity_ns_free_head;
	entity_ns_free_head = entity_ns_free_next[slot];
	entity_ns_free_next[slot] = ENTITY_NS_NONE;
	entity_ns_used[slot] = 1;
	entity_ns_count++;
	entity_ns_entity[slot] = id;
	memset(entity_ns_names[slot], 0, sizeof(entity_ns_names[slot]));
	memcpy(entity_ns_names[slot], canon, strlen(canon) + 1);
	spin_unlock(&entity_ns_spin);
	return (0);
}

int
entity_ns_unbind(const char *path)
{
	char	canon[ENTITY_PATH_MAX];
	int	slot;
	int	ret;

	ret = entity_ns_canonical(path, canon, sizeof(canon));
	if (ret != 0) {
		return (ret);
	}
	spin_lock(&entity_ns_spin);
	slot = entity_ns_find_name(canon);
	if (slot < 0) {
		spin_unlock(&entity_ns_spin);
		return (-API_ERR_NOT_FOUND);
	}
	entity_ns_free_slot((u32)slot);
	spin_unlock(&entity_ns_spin);
	return (0);
}

int
entity_ns_unbind_id(entity_id_t id)
{
	int	slot;

	spin_lock(&entity_ns_spin);
	slot = entity_ns_find_entity(id);
	if (slot >= 0) {
		entity_ns_free_slot((u32)slot);
	}
	spin_unlock(&entity_ns_spin);
	return (0);
}

int
entity_ns_unbind_all_id(entity_id_t id)
{
	int	slot;
	int	count;

	if (id == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	count = 0;
	spin_lock(&entity_ns_spin);
	for (;;) {
		slot = entity_ns_find_entity(id);
		if (slot < 0) {
			break;
		}
		entity_ns_free_slot((u32)slot);
		count++;
	}
	spin_unlock(&entity_ns_spin);
	return (count > 0 ? 0 : -API_ERR_NOT_FOUND);
}

int
entity_ns_lookup(const char *path, entity_id_t *id)
{
	char	canon[ENTITY_PATH_MAX];
	int	slot;
	int	ret;

	if (!id) {
		return (-API_ERR_BAD_VALUE);
	}
	*id = 0;
	ret = entity_ns_canonical(path, canon, sizeof(canon));
	if (ret != 0) {
		return (ret);
	}
	spin_lock(&entity_ns_spin);
	slot = entity_ns_find_name(canon);
	if (slot < 0) {
		spin_unlock(&entity_ns_spin);
		return (-API_ERR_NOT_FOUND);
	}
	*id = entity_ns_entity[(u32)slot];
	spin_unlock(&entity_ns_spin);
	if (*id == 0) {
		return (-API_ERR_NOT_FOUND);
	}
	return (0);
}

int
entity_ns_list(const char *path, struct api_entity_entry *entries,
    u32 max_entries, u32 *count)
{
	char		prefix[ENTITY_PATH_MAX + 1];
	u32		prefix_len;
	u32		out;
	u32		i;
	int		ret;

	if (!entries || !count) {
		return (-API_ERR_BAD_VALUE);
	}
	*count = 0;
	if (max_entries == 0) {
		return (0);
	}
	ret = entity_ns_canonical(path, prefix, ENTITY_PATH_MAX);
	if (ret != 0) {
		return (ret);
	}
	prefix_len = (u32)strlen(prefix);
	if (prefix_len + 1 > sizeof(prefix)) {
		return (-API_ERR_TOO_BIG);
	}
	prefix[prefix_len] = '/';
	prefix[prefix_len + 1] = '\0';
	prefix_len++;

	spin_lock(&entity_ns_spin);
	out = 0;
	for (i = 0; i < ENTITY_MAX_NS_NODES && out < max_entries; i++) {
		const char	*name;
		const char	*rest;
		const char	*comp_end;
		u32		comp_len;
		u32		j;
		int		seen;

		if (!entity_ns_used[i]) {
			continue;
		}
		name = entity_ns_names[i];
		if (strncmp(name, prefix, prefix_len) != 0) {
			continue;
		}
		rest = name + prefix_len;
		if (*rest == '\0') {
			continue;
		}
		comp_end = rest;
		while (*comp_end != '\0' && *comp_end != '/') {
			comp_end++;
		}
		comp_len = (u32)(comp_end - rest);
		if (comp_len == 0) {
			continue;
		}
		seen = 0;
		for (j = 0; j < out; j++) {
			if (strncmp(entries[j].name, rest, comp_len) == 0 &&
			    entries[j].name[comp_len] == '\0') {
				seen = 1;
				break;
			}
		}
		if (seen) {
			if (entries[j].id == 0 && *comp_end == '\0' &&
			    entity_ns_entity[i] != 0) {
				entries[j].id = entity_ns_entity[i];
			}
			continue;
		}
		memset(&entries[out], 0, sizeof(entries[out]));
		if (*comp_end == '\0') {
			entries[out].id = entity_ns_entity[i];
		}
		memcpy(entries[out].name, rest, comp_len);
		entries[out].name[comp_len] = '\0';
		out++;
	}
	spin_unlock(&entity_ns_spin);

	for (i = 0; i < out; i++) {
		if (entries[i].id == 0) {
			continue;
		}
		entries[i].archetype = entity_arch(entries[i].id);
		entries[i].state = entity_state(entries[i].id);
		entries[i].owner_pid = entity_owner(entries[i].id);
	}

	*count = out;
	return (0);
}
