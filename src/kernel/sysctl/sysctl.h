/* !DEFINES!

$define %type ctl_source as a group sampled once per request
$define %type ctl_field as a typed projection of a kernel snapshot
$define %type ctl_item as a resolved read with optional sample ownership
$define %type ctl_value as a resolved query
$define %func ctl_init as procedure with args void
$define %func ctl_find as function with args const char *name, int next
$define %func ctl_sample as function with args struct ctl_item *items, u32 count
$define %func ctl_release as procedure with args struct ctl_item *items,
    u32 count
$define %func ctl_update as function with args const struct ctl_value
    *value, const void *data, size_t length

*/

/* !SPACE!

$space %export ctl_init
$space %export ctl_find
$space %export ctl_sample
$space %export ctl_release
$space %export ctl_update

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

#ifndef KERNEL_SYSCTL_H
#define KERNEL_SYSCTL_H

#include <kernel/api/sysctl_abi.h>
#include <kernel/api/errno.h>
#include <mlibc/mlibc.h>

/* Offsets are private. A provider never sees user memory. */
struct ctl_field {
	struct sysctl_info info;
	u32 offset, count_offset;
};

struct ctl_source {
	const struct ctl_field *fields;
	size_t count, size;
	int (*sample)(void *);
	int (*update)(const struct ctl_field *, const void *, size_t);
};

struct ctl_value {
	const struct ctl_source *source;
	const struct ctl_field *field;
	const void *data;
	size_t length;
};

struct ctl_item {
	struct ctl_value value;
	void *sample;
};

#define CTL_OFF(t, m) __builtin_offsetof(struct t, m)
#define CTL_SIZE(t, m) sizeof(((struct t *)0)->m)
#define CTL_FIELD(t, m, path, kind, access, desc) \
	{ { path, desc, "", kind, access, CTL_SIZE(t, m), 1 }, \
	    CTL_OFF(t, m), 0 }
#define CTL_TABLE(t, m, count, path, format, desc) \
	{ { path, desc, format, SYSCTL_TABLE, 0, CTL_SIZE(t, m[0]), \
	    CTL_SIZE(t, m) / CTL_SIZE(t, m[0]) }, \
	    CTL_OFF(t, m), CTL_OFF(t, count) }
#define CTL_SOURCE(id, t, fields, sample, update) \
	static const struct ctl_source id \
	__attribute__((used, section(".ctl.sources"), aligned(8))) = { \
	    fields, sizeof(fields) / sizeof(fields[0]), sizeof(struct t), \
	    sample, update \
	}

void
ctl_init(void);
const struct ctl_value *
ctl_find(const char *name, int next);
int
ctl_sample(struct ctl_item *items, u32 count);
void
ctl_release(struct ctl_item *items, u32 count);
int
ctl_update(const struct ctl_value *value, const void *data, size_t length);

#endif
