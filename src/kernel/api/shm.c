/* !DEFINES!

$define %type shm_segment_t as shared memory segment metadata
$define %type process_t as struct with mmap state
$define %type vm_map_entry_t as address-space range entry

$define %func align_up as function with args u64, u64
$define %func shm_entity_release as procedure with args entity_id_t
$define %func shm_free_if_dead as procedure with args shm_segment_t *
$define %func shm_range_busy as function with args process_t *, u64, u64
$define %func shm_access_allowed as function with args shm_segment_t *,
	process_t *, u32
$define %func shm_handle_get as function with args int, u32, int
$define %func shm_init as procedure with args void
$define %func shm_get as function with args int
$define %func shm_put as procedure with args shm_segment_t *
$define %func shm_get_or_create as function with args u64, u64, int, int *
$define %func shm_remove as function with args int
$define %func shm_attach as function with args int
$define %func shm_detach as procedure with args int
$define %func shm_map as function with args shm_segment_t *, u64, u64, u32, u32
$define %func shm_info as function with args int, struct api_shminfo_args *
$define %func api_shm_get as function with args struct api_shmget_args *
$define %func api_shm_map as function with args struct api_shmmap_args *
$define %func api_shm_ctl as function with args int, int, void *

*/

/* !SPACE!

$space %internal align_up, shm_entity_release, shm_free_if_dead
$space %internal shm_range_busy, shm_access_allowed, shm_handle_get
$space %export shm_init, shm_get, shm_put, shm_get_or_create, shm_remove
$space %export shm_attach, shm_detach
$space %export shm_map, shm_info
$space %export api_shm_get, api_shm_map, api_shm_ctl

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

#include <kernel/api/api.h>
#include <kernel/api/shm.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>
#include <mm/vm/vm_map.h>
#include <mm/vm/vm_object.h>

#define PAGE_SIZE	4096

static shm_segment_t shm_segments[SHM_MAX_SEGMENTS];
static int shm_next_id = 1;

static u64
align_up(u64 val, u64 align)
{
	return ((val + align - 1) & ~(align - 1));
}

static void
shm_entity_release(entity_id_t id)
{
	shm_segment_t	*seg;

	seg = (shm_segment_t *)entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (seg == NULL) {
		return;
	}
	seg->entity = 0;
	seg->entity_owner_ref = 0;
	if (seg->object != NULL) {
		vm_object_unref(seg->object);
	}
	memset(seg, 0, sizeof(*seg));
}

static void
shm_free_if_dead(shm_segment_t *seg)
{
	if (seg == NULL || !seg->used || !seg->removed || seg->refs != 0 ||
	    seg->attaches != 0) {
		return;
	}

	if (seg->entity != 0 && seg->entity_owner_ref) {
		seg->entity_owner_ref = 0;
		entity_release(seg->entity);
		return;
	}
	if (seg->entity == 0) {
		if (seg->object != NULL) {
			vm_object_unref(seg->object);
		}
		memset(seg, 0, sizeof(*seg));
	}
}

static int
shm_range_busy(process_t *proc, u64 start, u64 end)
{
	vm_map_entry_t	*v;

	for (v = vm_map_first(&proc->vm_map); v != NULL;
	    v = vm_map_next(v)) {
		if (start < v->end && end > v->start) {
			return (1);
		}
	}
	return (0);
}

static int
shm_access_allowed(shm_segment_t *seg, process_t *proc, u32 required)
{
	u32	mode;

	if (seg == NULL || proc == NULL) {
		return (proc == NULL);
	}
	if (proc_has_privilege(proc) || proc->euid == 0) {
		return (1);
	}
	if (proc->euid == entity_uid(seg->entity)) {
		mode = (seg->mode >> 6) & 7;
	} else if (proc->egid == entity_gid(seg->entity)) {
		mode = (seg->mode >> 3) & 7;
	} else {
		mode = seg->mode & 7;
	}
	if ((required & ENTITY_ACCESS_READ) != 0 && (mode & 4) == 0) {
		return (0);
	}
	if ((required & ENTITY_ACCESS_WRITE) != 0 && (mode & 2) == 0) {
		return (0);
	}
	return (1);
}

static shm_segment_t *
shm_handle_get(int handle, u32 required_access, int allow_removed)
{
	shm_segment_t	*seg;
	process_t	*proc;
	entity_id_t	id;
	u32		access;
	int		ret;

	proc = process_current();
	ret = entity_handle_lookup(proc, handle, &id, &access);
	if (ret != 0 || entity_arch(id) != ENTITY_ARCH_SHM ||
	    (access & required_access) != required_access) {
		return (NULL);
	}
	seg = (shm_segment_t *)entity_io_ptr(id, ENTITY_IO_PTR_BACKING);
	if (seg == NULL || !seg->used || (!allow_removed && seg->removed)) {
		return (NULL);
	}
	seg->refs++;
	return (seg);
}

void
shm_init(void)
{
	memset(shm_segments, 0, sizeof(shm_segments));
	shm_next_id = 1;
	(void)entity_arch_release_register(ENTITY_ARCH_SHM,
	    shm_entity_release);
}

shm_segment_t *
shm_get(int id)
{
	int	i;

	for (i = 0; i < SHM_MAX_SEGMENTS; i++) {
		if (shm_segments[i].used && shm_segments[i].id == id &&
		    !shm_segments[i].removed) {
			shm_segments[i].refs++;
			return (&shm_segments[i]);
		}
	}
	return (NULL);
}

void
shm_put(shm_segment_t *seg)
{
	if (seg == NULL || seg->refs == 0) {
		return;
	}
	seg->refs--;
	shm_free_if_dead(seg);
}

shm_segment_t *
shm_get_or_create(u64 key, u64 size, int flags, int *error)
{
	shm_segment_t	*free_seg;
	u64		aligned;
	int		i;

	if (error != NULL) {
		*error = 0;
	}
	if (key != SHM_PRIVATE) {
		for (i = 0; i < SHM_MAX_SEGMENTS; i++) {
			if (shm_segments[i].used &&
			    !shm_segments[i].removed &&
			    shm_segments[i].key == key) {
				if ((flags & SHM_CREAT) &&
				    (flags & SHM_EXCL)) {
					if (error != NULL)
						*error = -API_ERR_EXISTS;
					return (NULL);
				}
				if (size > shm_segments[i].size) {
					if (error != NULL)
						*error = -API_ERR_BAD_VALUE;
						return (NULL);
					}
				if (!shm_access_allowed(&shm_segments[i],
				    process_current(),
				    (flags & SHM_RDONLY) != 0 ?
				    ENTITY_ACCESS_READ : ENTITY_ACCESS_READ |
				    ENTITY_ACCESS_WRITE)) {
					if (error != NULL)
						*error = -API_ERR_ACCESS;
					return (NULL);
				}
				shm_segments[i].refs++;
				return (&shm_segments[i]);
			}
		}
		if (!(flags & SHM_CREAT)) {
			if (error != NULL)
				*error = -API_ERR_NOT_FOUND;
			return (NULL);
		}
	}

	if (size == 0) {
		if (error != NULL)
			*error = -API_ERR_BAD_VALUE;
		return (NULL);
	}

	free_seg = NULL;
	for (i = 0; i < SHM_MAX_SEGMENTS; i++) {
		if (!shm_segments[i].used) {
			free_seg = &shm_segments[i];
			break;
		}
	}
	if (free_seg == NULL) {
		if (error != NULL)
			*error = -API_ERR_NO_MEMORY;
		return (NULL);
	}

	aligned = align_up(size, PAGE_SIZE);
	memset(free_seg, 0, sizeof(*free_seg));
	free_seg->object = vm_object_create(VM_OBJ_SHM, aligned, NULL);
	if (free_seg->object == NULL) {
		if (error != NULL)
			*error = -API_ERR_NO_MEMORY;
		return (NULL);
	}
	free_seg->entity = entity_io_create_raw(ENTITY_ARCH_SHM, 0);
	if (free_seg->entity == 0) {
		vm_object_unref(free_seg->object);
		if (error != NULL) {
			*error = -API_ERR_NO_MEMORY;
		}
		return (NULL);
	}
	entity_io_set_ptr(free_seg->entity, ENTITY_IO_PTR_BACKING,
	    free_seg);
	free_seg->entity_owner_ref = 1;

	free_seg->used = 1;
	free_seg->id = shm_next_id++;
	free_seg->key = key;
	free_seg->size = aligned;
	free_seg->mode = (u32)(flags & 0777);
	free_seg->refs = 1;
	if (shm_next_id <= 0) {
		shm_next_id = 1;
	}
	if (free_seg->entity != 0) {
		char	name[64];

		snprintf(name, sizeof(name), "/Entity/Shm/%u",
		    free_seg->id);
		entity_ns_bind(name, free_seg->entity);
	}

	return (free_seg);
}

int
shm_remove(int id)
{
	shm_segment_t	*seg;
	int		i;

	seg = NULL;
	for (i = 0; i < SHM_MAX_SEGMENTS; i++) {
		if (shm_segments[i].used && shm_segments[i].id == id) {
			seg = &shm_segments[i];
			break;
		}
	}
	if (seg == NULL || seg->removed) {
		return (-API_ERR_NOT_FOUND);
	}

	seg->removed = 1;
	if (seg->entity != 0) {
		entity_ns_unbind_all_id(seg->entity);
	}
	shm_free_if_dead(seg);
	return (0);
}

int
shm_attach(int id)
{
	shm_segment_t	*seg;
	int		i;

	for (i = 0; i < SHM_MAX_SEGMENTS; i++) {
		if (shm_segments[i].used && shm_segments[i].id == id) {
			seg = &shm_segments[i];
			seg->attaches++;
			return (0);
		}
	}
	return (-API_ERR_NOT_FOUND);
}

void
shm_detach(int id)
{
	shm_segment_t	*seg;
	int		i;

	for (i = 0; i < SHM_MAX_SEGMENTS; i++) {
		if (shm_segments[i].used && shm_segments[i].id == id) {
			seg = &shm_segments[i];
			if (seg->attaches > 0) {
				seg->attaches--;
			}
			shm_free_if_dead(seg);
			return;
		}
	}
}

u64
shm_map(shm_segment_t *seg, u64 addr, u64 size, u32 prot, u32 flags)
{
	process_t	*proc;
	u64		aligned;

	proc = process_current();
	if (proc == NULL || seg == NULL || seg->object == NULL) {
		return ((u64)-API_ERR_BAD_VALUE);
	}

	if (size == 0 || size > seg->size) {
		size = seg->size;
	}
	aligned = align_up(size, PAGE_SIZE);

	if (flags & API_MAP_FIXED) {
		if (addr == 0 || (addr & (PAGE_SIZE - 1)) != 0) {
			return ((u64)-API_ERR_BAD_VALUE);
		}
		if (shm_range_busy(proc, addr, addr + aligned)) {
			return ((u64)-API_ERR_BAD_VALUE);
		}
	} else {
		addr = vm_map_find_free(&proc->vm_map, aligned);
		if (addr == 0) {
			return ((u64)-API_ERR_NO_MEMORY);
		}
	}

	flags |= API_MAP_SHARED;
	if (vm_map_insert(&proc->vm_map, addr, addr + aligned, prot, flags,
	    (u32)seg->id, seg->object, 0) != 0) {
		return ((u64)-API_ERR_NO_MEMORY);
	}

	return (addr);
}

int
shm_info(int id, struct api_shminfo_args *info)
{
	shm_segment_t	*seg;
	int		i;

	if (info == NULL) {
		return (-API_ERR_BAD_VALUE);
	}

	seg = NULL;
	for (i = 0; i < SHM_MAX_SEGMENTS; i++) {
		if (shm_segments[i].used && shm_segments[i].id == id) {
			seg = &shm_segments[i];
			break;
		}
	}
	if (seg == NULL) {
		return (-API_ERR_NOT_FOUND);
	}

	info->id = (u32)seg->id;
	info->mode = seg->mode;
	info->refs = seg->attaches;
	info->removed = (u32)seg->removed;
	info->key = seg->key;
	info->size = seg->size;
	return (0);
}

int
api_shm_get(struct api_shmget_args *uargs)
{
	struct api_shmget_args	args;
	shm_segment_t		*seg;
	process_t		*proc;
	u32			access;
	int			error, handle;

	if (!is_user_address(uargs, sizeof(args))) {
		return (-API_ERR_BAD_ADDR);
	}

	if (copyin(uargs, &args, sizeof(args)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	seg = shm_get_or_create(args.key, args.size, (int)args.flags,
	    &error);
	if (seg == NULL) {
		return (error);
	}

	proc = process_current();
	access = ENTITY_ACCESS_READ;
	if ((args.flags & SHM_RDONLY) == 0) {
		access |= ENTITY_ACCESS_WRITE;
	}
	handle = entity_handle_alloc(proc, seg->entity, access);
	if (handle < 0) {
		shm_put(seg);
		return (handle);
	}
	args.id = (u32)handle;
	if (copyout(&args, uargs, sizeof(args)) != 0) {
		(void)entity_handle_free(proc, handle);
		shm_put(seg);
		return (-API_ERR_BAD_ADDR);
	}
	shm_put(seg);
	return (0);
}

u64
api_shm_map(struct api_shmmap_args *uargs)
{
	struct api_shmmap_args	args;
	shm_segment_t		*seg;
	u64			addr;
	u32			access;

	if (!is_user_address(uargs, sizeof(args))) {
		return ((u64)-API_ERR_BAD_ADDR);
	}

	if (copyin(uargs, &args, sizeof(args)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	access = 0;
	if (args.prot & API_MAP_READ) {
		access |= ENTITY_ACCESS_READ;
	}
	if (args.prot & API_MAP_WRITE) {
		access |= ENTITY_ACCESS_WRITE;
	}
	if (access == 0) {
		return ((u64)-API_ERR_BAD_VALUE);
	}
	/* Unlink ends discovery; an existing capability can still map it. */
	seg = shm_handle_get((int)args.id, access, 1);
	if (seg == NULL) {
		return ((u64)-API_ERR_BAD_HANDLE);
	}

	addr = shm_map(seg, args.addr, args.size, args.prot, args.flags);
	shm_put(seg);
	return (addr);
}

int
api_shm_ctl(int id, int cmd, void *uarg)
{
	struct api_shminfo_args	info;
	shm_segment_t		*seg;
	u32			access;
	int			ret;

	access = cmd == SHM_CTL_RMID ? ENTITY_ACCESS_WRITE :
	    ENTITY_ACCESS_READ;
	seg = shm_handle_get(id, access, 1);
	if (seg == NULL) {
		return (-API_ERR_BAD_HANDLE);
	}
	if (cmd == SHM_CTL_RMID) {
		ret = shm_remove(seg->id);
		shm_put(seg);
		return (ret);
	}
	if (cmd != SHM_CTL_STAT) {
		shm_put(seg);
		return (-API_ERR_BAD_VALUE);
	}
	if (!is_user_address(uarg, sizeof(info))) {
		shm_put(seg);
		return (-API_ERR_BAD_ADDR);
	}

	ret = shm_info(seg->id, &info);
	shm_put(seg);
	if (ret != 0) {
		return (ret);
	}
	if (copyout(&info, uarg, sizeof(info)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}
