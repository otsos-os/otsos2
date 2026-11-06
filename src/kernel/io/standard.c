/* !DEFINES!

$define %func io_standard_init as procedure with args struct process *proc
$define %func io_standard_get as function with args const struct process *proc,
	int handles[IO_STANDARD_COUNT]
$define %func io_standard_pin as function with args const struct process *proc,
	u32 index, entity_id_t *id, u32 *access
$define %func io_standard_adopt as function with args struct process *proc,
	const int handles[IO_STANDARD_COUNT]
$define %func io_standard_assign as function with args struct process *dst,
	const struct process *src, const int handles[IO_STANDARD_COUNT]
$define %func io_standard_map as function with args struct process *dst, const
	struct process *src, int inheritable_only
$define %func io_standard_inherit as function with args struct process *dst,
	const struct process *src
$define %func io_standard_fork as function with args struct process *dst, const
	struct process *src
$define %func io_standard_set as function with args struct process *proc, const
	int handles[IO_STANDARD_COUNT]

*/

/* !SPACE!

$space %export io_standard_init
$space %export io_standard_get
$space %export io_standard_pin
$space %export io_standard_adopt
$space %export io_standard_assign
$space %internal io_standard_map
$space %export io_standard_inherit
$space %export io_standard_fork
$space %export io_standard_set

*/

/*
 * BSD 2-Clause License
 *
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

#include <kernel/api/errno.h>
#include <kernel/io/io.h>
#include <kernel/process.h>

static spin_t io_standard_lock = SPIN_INITIALIZER("io_standard", LO_PROC);

void
io_standard_init(struct process *proc)
{
	int i;

	for (i = 0; i < IO_STANDARD_COUNT; i++) {
		proc->io_standard[i] = IO_HANDLE_CLOSED;
	}
}

int
io_standard_get(const struct process *proc, int handles[IO_STANDARD_COUNT])
{
	entity_id_t id;
	u32 access;
	int i, closing;

	if (proc == NULL || handles == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	spin_lock(&io_standard_lock);
	closing = __atomic_load_n(&proc->resources_closing, __ATOMIC_ACQUIRE);
	for (i = 0; i < IO_STANDARD_COUNT; i++) {
		handles[i] =
			closing != 0 ? IO_HANDLE_CLOSED : proc->io_standard[i];
		if (handles[i] >= 0 && entity_handle_lookup(proc, handles[i],
					       &id, &access) != 0) {
			handles[i] = IO_HANDLE_CLOSED;
		}
	}
	spin_unlock(&io_standard_lock);
	return (0);
}

int
io_standard_pin(const struct process *proc, u32 index, entity_id_t *id,
	u32 *access)
{
	int error;

	if (proc == NULL || id == NULL || index >= IO_STANDARD_COUNT) {
		return (-API_ERR_BAD_VALUE);
	}
	*id = 0;
	spin_lock(&io_standard_lock);
	if (__atomic_load_n(&proc->resources_closing, __ATOMIC_ACQUIRE)) {
		error = -API_ERR_BAD_HANDLE;
	} else {
		error = entity_handle_pin(proc, proc->io_standard[index], id,
		    access);
	}
	spin_unlock(&io_standard_lock);
	return (error);
}

int
io_standard_adopt(struct process *proc, const int handles[IO_STANDARD_COUNT])
{
	int old[IO_STANDARD_COUNT];
	int i, j, retained, error;

	if (proc == NULL || handles == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	spin_lock(&io_standard_lock);
	error = 0;
	if (__atomic_load_n(&proc->resources_closing, __ATOMIC_ACQUIRE) != 0) {
		for (i = 0; i < IO_STANDARD_COUNT; i++) {
			if (handles[i] >= 0) {
				error = -API_ERR_BAD_HANDLE;
			}
		}
	}
	for (i = 0; i < IO_STANDARD_COUNT; i++) {
		old[i] = error == 0 ? proc->io_standard[i] : handles[i];
		if (error == 0) {
			proc->io_standard[i] = handles[i];
		}
	}
	spin_unlock(&io_standard_lock);
	for (i = 0; i < IO_STANDARD_COUNT; i++) {
		retained = old[i] < 0;
		for (j = 0; j < IO_STANDARD_COUNT; j++) {
			if ((error == 0 && old[i] == handles[j]) ||
				(j < i && old[i] == old[j])) {
				retained = 1;
			}
		}
		if (!retained) {
			(void)entity_handle_free(proc, old[i]);
		}
	}
	return (error);
}

int
io_standard_assign(struct process *dst, const struct process *src,
	const int handles[IO_STANDARD_COUNT])
{
	struct api_io_info info;
	entity_id_t ids[IO_STANDARD_COUNT];
	u32 rights[IO_STANDARD_COUNT];
	int mapped[IO_STANDARD_COUNT];
	u32 access, required;
	int i, error;

	if (dst == NULL || src == NULL || handles == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	for (i = 0; i < IO_STANDARD_COUNT; i++) {
		ids[i] = 0;
		rights[i] = 0;
		mapped[i] = IO_HANDLE_CLOSED;
	}
	error = 0;
	for (i = 0; i < IO_STANDARD_COUNT; i++) {
		if (handles[i] == IO_HANDLE_CLOSED) {
			continue;
		}
		error = entity_handle_pin(src, handles[i], &ids[i], &access);
		if (error != 0) {
			break;
		}
		required = i == IO_STANDARD_INPUT ? ENTITY_ACCESS_READ
						  : ENTITY_ACCESS_WRITE;
		if ((required & ~access) != 0) {
			error = -API_ERR_ACCESS;
			break;
		}
		(void)io_poll(ids[i], NULL, &info);
		if ((info.capabilities &
			    (i == IO_STANDARD_INPUT ? IO_CAP_READ
						    : IO_CAP_WRITE)) == 0) {
			error = -API_ERR_NOT_SUPPORTED;
			break;
		}
		rights[i] = access;
	}
	if (error == 0) {
		for (i = 0; i < IO_STANDARD_COUNT; i++) {
			if (ids[i] == 0) {
				continue;
			}
			mapped[i] = entity_handle_alloc_flags(dst, ids[i],
				rights[i], ENTITY_HANDLE_F_INHERIT);
			if (mapped[i] < 0) {
				error = mapped[i];
				break;
			}
		}
	}
	for (i = 0; i < IO_STANDARD_COUNT; i++) {
		if (ids[i] != 0) {
			entity_release(ids[i]);
		}
		if (error != 0 && mapped[i] >= 0) {
			(void)entity_handle_free(dst, mapped[i]);
		}
	}
	if (error == 0) {
		error = io_standard_adopt(dst, mapped);
	}
	return (error);
}

static int
io_standard_map(struct process *dst, const struct process *src,
	int inheritable_only)
{
	int old[IO_STANDARD_COUNT], mapped[IO_STANDARD_COUNT];
	int fresh[IO_STANDARD_COUNT];
	entity_id_t source, target;
	u32 access, flags, target_access;
	int i, j, error;

	error = io_standard_get(src, old);
	if (error != 0 || dst == NULL) {
		return (error != 0 ? error : -API_ERR_BAD_VALUE);
	}
	(void)io_standard_get(dst, mapped);
	for (i = 0; i < IO_STANDARD_COUNT; i++) {
		fresh[i] = IO_HANDLE_CLOSED;
	}
	for (i = 0; i < IO_STANDARD_COUNT; i++) {
		if (old[i] < 0 ||
			entity_handle_pin(src, old[i], &source, &access) != 0) {
			mapped[i] = IO_HANDLE_CLOSED;
			continue;
		}
		if (entity_handle_get_flags(src, old[i], &flags) != 0 ||
			(inheritable_only &&
				(flags & ENTITY_HANDLE_F_INHERIT) == 0)) {
			mapped[i] = IO_HANDLE_CLOSED;
			entity_release(source);
			continue;
		}
		/* Preserve distinct stdout/stderr rows mapped by handle_copy.
		 * Different source handles may share one backing entity.
		 */
		if (mapped[i] < 0 ||
			entity_handle_lookup(dst, mapped[i], &target,
				&target_access) != 0 ||
			target != source || (access & ~target_access) != 0) {
			mapped[i] = entity_handle_alloc_flags(dst, source,
				access, flags & ENTITY_HANDLE_F_INHERIT);
			fresh[i] = mapped[i];
		}
		entity_release(source);
		if (mapped[i] < 0) {
			for (j = 0; j < IO_STANDARD_COUNT; j++) {
				if (fresh[j] >= 0) {
					(void)entity_handle_free(dst, fresh[j]);
				}
			}
			return (mapped[i]);
		}
	}
	return (io_standard_adopt(dst, mapped));
}

int
io_standard_inherit(struct process *dst, const struct process *src)
{
	return (io_standard_map(dst, src, 1));
}

int
io_standard_fork(struct process *dst, const struct process *src)
{
	return (io_standard_map(dst, src, 0));
}

int
io_standard_set(struct process *proc, const int handles[IO_STANDARD_COUNT])
{
	return (io_standard_assign(proc, proc, handles));
}
