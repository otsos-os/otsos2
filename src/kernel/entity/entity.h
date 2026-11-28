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
$define %type s32 as 32 bit signed
$define %type entity_id as 64 bit packed archetype/generation/index
$define %type process as struct with process control block
$define %type entity_io_ops as table of entity I/O callbacks
$define %type entity_snapshot_t as copied entity metadata and namespace name

$define %func entity_id_archetype as function with args entity_id_t id
$define %func entity_id_generation as function with args entity_id_t id
$define %func entity_id_index as function with args entity_id_t id
$define %func entity_id_make as function with args u16 arch, u16 gen, u32 index
$define %func entity_init as procedure with args void
$define %func entity_is_initialized as function with args void
$define %func entity_arch_release_register as function with args u16 arch,
	entity_release_fn fn
$define %func entity_slot_used as function with args u16 arch, u32 index
$define %func entity_id_at as function with args u16 arch, u32 index
$define %func entity_retain_checked as function with args entity_id_t id
$define %func entity_pin as function with args entity_id_t id
$define %func entity_saturations as function with args void
$define %func entity_create as function with args u16 arch, u32 flags, u32
	owner_pid, u32 uid, u32 gid, u32 euid, u32 egid, int kusr
$define %func entity_attach as function with args u16 arch, u32 index, u32
	flags, u32 owner_pid, u32 uid, u32 gid, u32 euid, u32 egid, int kusr
$define %func entity_meta_register as function with args u16 arch,
	entity_meta_block_t *meta, u32 base, u32 count
$define %func entity_destroy as function with args entity_id_t id
$define %func entity_retain as procedure with args entity_id_t id
$define %func entity_release as procedure with args entity_id_t id
$define %func entity_valid as function with args entity_id_t id
$define %func entity_snapshot as function with args entity_id_t id,
	entity_snapshot_t *snapshot
$define %func entity_arch as function with args entity_id_t id
$define %func entity_state as function with args entity_id_t id
$define %func entity_refs as function with args entity_id_t id
$define %func entity_flags as function with args entity_id_t id
$define %func entity_owner as function with args entity_id_t id
$define %func entity_uid as function with args entity_id_t id
$define %func entity_gid as function with args entity_id_t id
$define %func entity_euid as function with args entity_id_t id
$define %func entity_egid as function with args entity_id_t id
$define %func entity_size as function with args entity_id_t id
$define %func entity_created as function with args entity_id_t id
$define %func entity_set_size as function with args entity_id_t id, u64 size
$define %func entity_get_data as function with args entity_id_t id, u32 index,
	u64 *value
$define %func entity_set_data as function with args entity_id_t id, u32 index,
	u64 value
$define %func entity_data_compare_exchange as function with args entity_id_t id,
	u32 index, u64 expected, u64 replacement, u64 *previous
$define %func entity_get_i32 as function with args entity_id_t id, u32 index,
	s32 *value
$define %func entity_set_i32 as function with args entity_id_t id, u32 index,
	s32 value
$define %func entity_name as function with args entity_id_t id, char *buf, u32
	bufsize
$define %func entity_access as function with args const struct process *proc,
	entity_id_t id, u32 want
$define %func entity_foreach as function with args u16 arch, u32 start, int
	(*cb)(entity_id_t id, void *ctx), void *ctx
$define %func entity_dump as procedure with args void
$define %func entity_event_set_notify as procedure with args void
	(*fn)(entity_id_t id, u32 fflags)
$define %func entity_handle_init_process as procedure with args struct process
	*proc
$define %func entity_handle_init as procedure with args void
$define %func entity_handle_alloc as function with args struct process *proc,
	entity_id_t id, u32 access
$define %func entity_handle_alloc_flags as function with args struct process
	*proc, entity_id_t id, u32 access, u32 flags
$define %func entity_handle_lookup as function with args const struct process
	*proc, int handle, entity_id_t *id, u32 *access
$define %func entity_handle_pin as function with args const struct process
	*proc, int handle, entity_id_t *id, u32 *access
$define %func entity_handle_find as function with args const struct process
	*proc, entity_id_t id, u32 access
$define %func entity_handle_get_flags as function with args const struct process
	*proc, int handle, u32 *flags
$define %func entity_handle_set_flags as function with args struct process
	*proc, int handle, u32 flags
$define %func entity_handle_free as function with args struct process *proc, int
	handle
$define %func entity_handle_dup as function with args struct process *proc, int
	handle, u32 access
$define %func entity_handle_copy_all as function with args struct process *dst,
	const struct process *src
$define %func entity_handle_copy_inheritable as function with args struct
	process *dst, const struct process *src
$define %func entity_handle_release_all as procedure with args struct process
	*proc
$define %func entity_handle_drop as function with args struct process *proc, int
	handle, int release
$define %func entity_handle_foreach as function with args const struct process
	*proc, int (*cb)(int handle, entity_id_t id, u32 access, void *ctx),
	void *ctx
$define %func entity_ns_is_path as function with args const char *name
$define %func entity_ns_init as procedure with args void
$define %func entity_ns_name_copy as function with args entity_id_t id, char
	*buf, u32 bufsize
$define %func entity_ns_bind as function with args const char *name, entity_id_t
	id
$define %func entity_ns_unbind as function with args const char *name
$define %func entity_ns_unbind_id as function with args entity_id_t id
$define %func entity_ns_unbind_all_id as function with args entity_id_t id
$define %func entity_ns_lookup as function with args const char *name,
	entity_id_t *id
$define %func entity_ns_list as function with args const char *path, struct
	api_entity_entry *entries, u32 max_entries, u32 *count
$define %func entity_arch_io_register as function with args u16 arch, const
	entity_io_ops_t *ops
$define %func entity_arch_io_get as function with args u16 arch

*/

/* !SPACE!

$space %internal entity_id_archetype
$space %internal entity_id_generation
$space %internal entity_id_index
$space %internal entity_id_make
$space %export entity_init
$space %export entity_is_initialized
$space %export entity_arch_release_register
$space %export entity_slot_used
$space %export entity_id_at
$space %export entity_retain_checked
$space %export entity_pin
$space %export entity_saturations
$space %export entity_create
$space %export entity_attach
$space %export entity_meta_register
$space %export entity_destroy
$space %export entity_retain
$space %export entity_release
$space %export entity_valid
$space %export entity_snapshot
$space %export entity_arch
$space %export entity_state
$space %export entity_refs
$space %export entity_flags
$space %export entity_owner
$space %export entity_uid
$space %export entity_gid
$space %export entity_euid
$space %export entity_egid
$space %export entity_size
$space %export entity_created
$space %export entity_set_size
$space %export entity_get_data
$space %export entity_set_data
$space %export entity_data_compare_exchange
$space %export entity_get_i32
$space %export entity_set_i32
$space %export entity_name
$space %export entity_access
$space %export entity_foreach
$space %export entity_dump
$space %export entity_event_set_notify
$space %export entity_handle_init_process
$space %export entity_handle_init
$space %export entity_handle_alloc
$space %export entity_handle_alloc_flags
$space %export entity_handle_lookup
$space %export entity_handle_pin
$space %export entity_handle_find
$space %export entity_handle_get_flags
$space %export entity_handle_set_flags
$space %export entity_handle_free
$space %export entity_handle_dup
$space %export entity_handle_copy_all
$space %export entity_handle_copy_inheritable
$space %export entity_handle_release_all
$space %export entity_handle_drop
$space %export entity_handle_foreach
$space %export entity_ns_is_path
$space %export entity_ns_init
$space %export entity_ns_name_copy
$space %export entity_ns_bind
$space %export entity_ns_unbind
$space %export entity_ns_unbind_id
$space %export entity_ns_unbind_all_id
$space %export entity_ns_lookup
$space %export entity_ns_list
$space %export entity_arch_io_register
$space %export entity_arch_io_get

*/

#ifndef KERNEL_ENTITY_ENTITY_H
#define KERNEL_ENTITY_ENTITY_H

#include <mlibc/mlibc.h>

#define	ENTITY_MAX_ENTITIES		8192
#define	ENTITY_MAX_ARCHETYPES		64
#define	ENTITY_MAX_HANDLES		4096
#define	ENTITY_MAX_NS_NODES		8192
#define	ENTITY_NAME_MAX			64
#define	ENTITY_PATH_MAX			256
#define	ENTITY_DATA_COUNT		8
#define	ENTITY_I32_COUNT		8
#define	ENTITY_LIST_MAX_ENTRIES		256

/*
 * AoSoA layout: the entity metadata store is an array of blocks; each
 * block holds SoA columns for ENTITY_BLOCK_ENTRIES entities. Archetypes
 * with inline objects (e.g. process/thread tables) register their own
 * block so the objects and their metadata live in the same allocation.
 */
#define	ENTITY_BLOCK_SHIFT		8
#define	ENTITY_BLOCK_ENTRIES		(1U << ENTITY_BLOCK_SHIFT)
#define ENTITY_BLOCK_COUNT (ENTITY_MAX_ENTITIES / ENTITY_BLOCK_ENTRIES)

typedef struct entity_meta_block {
	u16	arch[ENTITY_BLOCK_ENTRIES];
	u16	gen[ENTITY_BLOCK_ENTRIES];
	u32	used[ENTITY_BLOCK_ENTRIES];
	u32	state[ENTITY_BLOCK_ENTRIES];
	u32	flags[ENTITY_BLOCK_ENTRIES];
	s32	refs[ENTITY_BLOCK_ENTRIES];
	u32	owner[ENTITY_BLOCK_ENTRIES];
	u32	uid[ENTITY_BLOCK_ENTRIES];
	u32	gid[ENTITY_BLOCK_ENTRIES];
	u32	euid[ENTITY_BLOCK_ENTRIES];
	u32	egid[ENTITY_BLOCK_ENTRIES];
	u32	kusr[ENTITY_BLOCK_ENTRIES];
	u64	size[ENTITY_BLOCK_ENTRIES];
	u64	born[ENTITY_BLOCK_ENTRIES];
	u64	data[ENTITY_DATA_COUNT][ENTITY_BLOCK_ENTRIES];
	s32	i32[ENTITY_I32_COUNT][ENTITY_BLOCK_ENTRIES];
	u32	name_off[ENTITY_BLOCK_ENTRIES];
} entity_meta_block_t;

#define	ENTITY_ARCH_GENERIC		1
#define	ENTITY_ARCH_FILE		2
#define	ENTITY_ARCH_PIPE		3
#define	ENTITY_ARCH_VNODE		4
#define	ENTITY_ARCH_NET			5
#define	ENTITY_ARCH_IPC			6
#define	ENTITY_ARCH_REG			7
#define	ENTITY_ARCH_KQUEUE		8
#define	ENTITY_ARCH_SHM			9
#define	ENTITY_ARCH_TRACE		10
#define	ENTITY_ARCH_GEM			11
#define	ENTITY_ARCH_KOFO		12
#define	ENTITY_ARCH_NB_INTERFACE	13
#define	ENTITY_ARCH_PROCESS		14
#define	ENTITY_ARCH_THREAD		15
#define	ENTITY_ARCH_DRM			17
#define	ENTITY_ARCH_PTY			18
#define	ENTITY_ARCH_NB_DEVICE		19
#define	ENTITY_ARCH_AUDIO		20
#define	ENTITY_ARCH_AUDIO_STREAM	21
#define ENTITY_ARCH_CON 22
#define ENTITY_ARCH_FUTEX_OBSERVER 23
#define ENTITY_ARCH_FS_TRANSACTION	24
#define	ENTITY_ARCH_MAX			63

#define	ENTITY_STATE_ACTIVE		1
#define	ENTITY_STATE_DELETED		2
#define	ENTITY_STATE_DYING		3

#define ENTITY_F_PUBLIC_READ 0x0100U
#define ENTITY_F_PUBLIC_WRITE 0x0200U

#define	ENTITY_ACCESS_READ		0x00000001
#define	ENTITY_ACCESS_WRITE		0x00000002
#define	ENTITY_ACCESS_EXEC		0x00000004
#define ENTITY_ACCESS_ALL                                                      \
	(ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE | ENTITY_ACCESS_EXEC)
#define ENTITY_ACCESS_DEFAULT (ENTITY_ACCESS_READ | ENTITY_ACCESS_WRITE)

/*
 * Per-handle properties. A freshly created handle is never inherited by
 * an exec-like spawn: capabilities are delegated explicitly, not leaked
 * into every descendant. fork/clone copy the whole table (POSIX fd
 * semantics), spawn keeps only ENTITY_HANDLE_F_INHERIT entries.
 */
#define	ENTITY_HANDLE_F_INHERIT		0x00000001

#define	ENTITY_CTL_GET_FLAGS		10
#define	ENTITY_CTL_SET_FLAGS		11

#define	ENTITY_EVENT_CREATE		0x00000001
#define	ENTITY_EVENT_DESTROY		0x00000002
#define	ENTITY_EVENT_RETAIN		0x00000004
#define	ENTITY_EVENT_RELEASE		0x00000008
#define	ENTITY_EVENT_STATE		0x00000010

#define	ENTITY_NS_PREFIX		"/Entity"
#define	ENTITY_NS_PREFIX_LEN		7

struct process;
struct api_entity_entry;

typedef u64 entity_id_t;
typedef void (*entity_release_fn)(entity_id_t id);

typedef struct entity_snapshot {
	u64	id, size, created;
	u32	state, flags, owner_pid;
	u32	uid, gid, euid, egid;
	s32	refs;
	u16	archetype;
	char	name[ENTITY_NAME_MAX];
} entity_snapshot_t;

typedef struct entity_io_ops {
	int	(*read)(entity_id_t id, void *buf, u64 count, u64 offset);
	int	(*write)(entity_id_t id, const void *buf, u64 count,
		    u64 offset);
	int	(*append)(entity_id_t id, const void *buf, u64 count,
		    u64 *offset);
	int (*seek)(entity_id_t id, s64 offset, int whence, s64 *result);
	int	(*ioctl)(entity_id_t id, u64 cmd, void *arg);
	int	(*stat)(entity_id_t id, u64 *size);
} entity_io_ops_t;

static inline u16
entity_id_archetype(entity_id_t id)
{
	return ((u16)(id >> 48));
}

static inline u16
entity_id_generation(entity_id_t id)
{
	return ((u16)(id >> 32));
}

static inline u32
entity_id_index(entity_id_t id)
{
	return ((u32)id);
}

static inline entity_id_t
entity_id_make(u16 arch, u16 gen, u32 index)
{
	return (((entity_id_t)(arch & 0xFFFF) << 48) |
		((entity_id_t)(gen & 0xFFFF) << 32) |
		(entity_id_t)(index & 0xFFFFFFFF));
}

void
entity_init(void);
int
entity_is_initialized(void);
int
entity_arch_release_register(u16 arch, entity_release_fn fn);
int
entity_slot_used(u16 arch, u32 index);
entity_id_t
entity_id_at(u16 arch, u32 index);
int
entity_retain_checked(entity_id_t id);
/* Transient memory pins do not publish retain notifications under locks. */
int
entity_pin(entity_id_t id);
u64
entity_saturations(void);

/* Each newly created or attached generation starts with zero data/i32. */
entity_id_t
entity_create(u16 arch, u32 flags, u32 owner_pid, u32 uid, u32 gid, u32 euid,
	u32 egid, int kusr);
entity_id_t
entity_attach(u16 arch, u32 index, u32 flags, u32 owner_pid, u32 uid, u32 gid,
	u32 euid, u32 egid, int kusr);
int
entity_meta_register(u16 arch, entity_meta_block_t *meta, u32 base, u32 count);
int
entity_destroy(entity_id_t id);
void
entity_retain(entity_id_t id);
void
entity_release(entity_id_t id);
int
entity_valid(entity_id_t id);
/* The caller supplies kernel memory; the snapshot acquires no reference. */
int
entity_snapshot(entity_id_t id, entity_snapshot_t *snapshot);
u16
entity_arch(entity_id_t id);
u32
entity_state(entity_id_t id);
s32
entity_refs(entity_id_t id);
u32
entity_flags(entity_id_t id);
u32
entity_owner(entity_id_t id);
u32
entity_uid(entity_id_t id);
u32
entity_gid(entity_id_t id);
u32
entity_euid(entity_id_t id);
u32
entity_egid(entity_id_t id);
u64
entity_size(entity_id_t id);
u64
entity_created(entity_id_t id);
int
entity_set_size(entity_id_t id, u64 size);
int
entity_get_data(entity_id_t id, u32 index, u64 *value);
int
entity_set_data(entity_id_t id, u32 index, u64 value);
int
entity_data_compare_exchange(entity_id_t id, u32 index, u64 expected,
	u64 replacement, u64 *previous);
int
entity_get_i32(entity_id_t id, u32 index, s32 *value);
int
entity_set_i32(entity_id_t id, u32 index, s32 value);
int
entity_name(entity_id_t id, char *buf, u32 bufsize);
int
entity_access(const struct process *proc, entity_id_t id, u32 want);
int
entity_foreach(u16 arch, u32 start, int (*cb)(entity_id_t id, void *ctx),
	void *ctx);
void
entity_dump(void);
void
entity_event_set_notify(void (*fn)(entity_id_t id, u32 fflags));

void
entity_handle_init_process(struct process *proc);
void
entity_handle_init(void);
int
entity_handle_alloc(struct process *proc, entity_id_t id, u32 access);
int
entity_handle_alloc_flags(struct process *proc, entity_id_t id, u32 access,
	u32 flags);
int
entity_handle_lookup(const struct process *proc, int handle, entity_id_t *id,
	u32 *access);
int
entity_handle_pin(const struct process *proc, int handle, entity_id_t *id,
	u32 *access);
int
entity_handle_find(const struct process *proc, entity_id_t id, u32 access);
int
entity_handle_get_flags(const struct process *proc, int handle, u32 *flags);
int
entity_handle_set_flags(struct process *proc, int handle, u32 flags);
int
entity_handle_free(struct process *proc, int handle);
int
entity_handle_dup(struct process *proc, int handle, u32 access);
int
entity_handle_copy_all(struct process *dst, const struct process *src);
int
entity_handle_copy_inheritable(struct process *dst, const struct process *src);
void
entity_handle_release_all(struct process *proc);
int
entity_handle_drop(struct process *proc, int handle, int release);
int
entity_handle_foreach(const struct process *proc,
	int (*cb)(int handle, entity_id_t id, u32 access, void *ctx),
	void *ctx);

int
entity_ns_is_path(const char *name);
void
entity_ns_init(void);
int
entity_ns_name_copy(entity_id_t id, char *buf, u32 bufsize);
int
entity_ns_bind(const char *name, entity_id_t id);
int
entity_ns_unbind(const char *name);
int
entity_ns_unbind_id(entity_id_t id);
int
entity_ns_unbind_all_id(entity_id_t id);
int
entity_ns_lookup(const char *name, entity_id_t *id);
int
entity_ns_list(const char *path, struct api_entity_entry *entries,
	u32 max_entries, u32 *count);

int
entity_arch_io_register(u16 arch, const entity_io_ops_t *ops);
const entity_io_ops_t *
entity_arch_io_get(u16 arch);

#endif
