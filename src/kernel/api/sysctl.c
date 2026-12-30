/* !DEFINES!

$define %func api_sysctl as function with args u64 op, void *user, u64 arg
$define %func resolve as function with args const char *path, int next,
    struct ctl_value *value
$define %func write_value as function with args struct ctl_value *value,
    const struct sysctl_io *io
$define %func transfer as function with args struct ctl_item *items, struct
    sysctl_io *io, u32 count, int write

*/

/* !SPACE!

$space %export api_sysctl
$space %internal resolve
$space %internal write_value
$space %internal transfer

*/

/*
 * BSD 2-Clause License
 *
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <kernel/api/api.h>
#include <kernel/sysctl/sysctl.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mm/kmem.h>

static int
resolve(const char *path, int next, struct ctl_value *value)
{
	char name[SYSCTL_NAMELEN];
	const struct ctl_value *match;
	int error;

	error = copyinstr(path, name, sizeof(name));
	if (error) {
		return (error == -2 ? -API_ERR_TOO_BIG : -API_ERR_BAD_ADDR);
	}
	match = ctl_find(name, next);
	if (!match) {
		return (-API_ERR_NOT_FOUND);
	}
	*value = *match;
	return (0);
}

static int
write_value(struct ctl_value *value, const struct sysctl_io *io)
{
	const struct sysctl_info *info;
	void *data;
	int error;

	info = &value->field->info;
	if (!(info->flags & SYSCTL_WR)) {
		return (-API_ERR_READ_ONLY);
	}
	if (!proc_has_privilege(process_current())) {
		return (-API_ERR_PERM);
	}
	if (!io->length || io->length > info->stride || io->flags) {
		return (-API_ERR_BAD_VALUE);
	}
	data = kmem_alloc(io->length);
	if (!data) {
		return (-API_ERR_NO_MEMORY);
	}
	error = copyin(io->data, data, io->length) ? -API_ERR_BAD_ADDR :
	    ctl_update(value, data, io->length);
	kmem_free(data);
	return (error);
}

/* Resolve the entire vector before taking any samples. No provider lock
 * survives a callback or a user copy. Only the first item owns the sample.
 */
static int
transfer(struct ctl_item *items, struct sysctl_io *io, u32 count, int write)
{
	const struct sysctl_info *info;
	struct ctl_value *value;
	size_t capacity;
	u32 i;
	int error, short_read;

	for (i = 0; i < count; i++) {
		value = &items[i].value;
		error = resolve(io[i].name, 0, value);
		if (error) {
			return (error);
		}
		info = &value->field->info;
		if ((info->flags & SYSCTL_PRIV) &&
		    !proc_has_privilege(process_current())) {
			return (-API_ERR_PERM);
		}
		if ((io[i].type && io[i].type != info->type) ||
		    (io[i].flags && (io[i].flags != SYSCTL_PREFIX ||
		    info->type != SYSCTL_TABLE))) {
			return (-API_ERR_BAD_VALUE);
		}
	}
	if (write) {
		return (write_value(&items[0].value, io));
	}
	error = ctl_sample(items, count);
	if (error) {
		return (error);
	}
	short_read = 0;
	for (i = 0; i < count; i++) {
		value = &items[i].value;
		capacity = io[i].length;
		io[i].length = value->length;
		if (io[i].data && capacity < value->length) {
			if (io[i].flags & SYSCTL_PREFIX) {
				io[i].length = capacity -
				    capacity % value->field->info.stride;
			} else {
				short_read = 1;
			}
		}
	}
	if (short_read) {
		return (-API_ERR_NO_SPACE);
	}
	for (i = 0; i < count; i++) {
		if (io[i].data && io[i].length &&
		    copyout(items[i].value.data, io[i].data, io[i].length)) {
			return (-API_ERR_BAD_ADDR);
		}
	}
	return (0);
}

int
api_sysctl(u64 op, void *user, u64 arg)
{
	struct ctl_value value;
	struct sysctl_io *io;
	struct ctl_item *items;
	int error;

	if (op == SYSCTL_NEXT || op == SYSCTL_INFO) {
		error = resolve(user, op == SYSCTL_NEXT, &value);
		if (error) {
			return (error);
		}
		return (copyout(&value.field->info, (void *)arg,
		    sizeof(value.field->info)) ? -API_ERR_BAD_ADDR : 0);
	}
	if ((op != SYSCTL_READ && op != SYSCTL_WRITE) || !arg ||
	    arg > SYSCTL_BATCH || (op == SYSCTL_WRITE && arg != 1)) {
		return (-API_ERR_INVAL);
	}
	items = kmem_calloc(arg, sizeof(*items) + sizeof(*io));
	if (!items) {
		return (-API_ERR_NO_MEMORY);
	}
	io = (struct sysctl_io *)(items + arg);
	error = copyin(user, io, arg * sizeof(*io)) ? -API_ERR_BAD_ADDR :
	    transfer(items, io, arg, op == SYSCTL_WRITE);
	if (op == SYSCTL_READ && (!error || error == -API_ERR_NO_SPACE) &&
	    copyout(io, user, arg * sizeof(*io))) {
		error = -API_ERR_BAD_ADDR;
	}
	ctl_release(items, arg);
	kmem_free(items);
	return (error);
}
