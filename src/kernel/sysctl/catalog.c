/* !DEFINES!

$define %func ctl_init as procedure with args void
$define %func ctl_find as function with args const char *name, int next
$define %func valid_field as function with args const struct ctl_source
    *source, const struct ctl_field *field

*/

/* !SPACE!

$space %export ctl_init
$space %export ctl_find
$space %internal valid_field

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

#include <kernel/sysctl/sysctl.h>
#include <kernel/panic.h>
#include <mm/kmem.h>

extern const struct ctl_source __ctl_start[], __ctl_end[];
static struct ctl_value *catalog;
static size_t entries;

static int
valid_field(const struct ctl_source *source, const struct ctl_field *field)
{
	const struct sysctl_info *info;
	const char *p;

	info = &field->info;
	if (!info->name[0] || info->name[0] == '.' ||
	    info->name[sizeof(info->name) - 1] ||
	    info->description[sizeof(info->description) - 1] ||
	    info->format[sizeof(info->format) - 1]) {
		return (0);
	}
	for (p = info->name; *p; p++) {
		if (*p == '.' && (!p[1] || p[1] == '.')) {
			return (0);
		}
	}
	if (!source->sample || !info->stride || !info->limit ||
	    field->offset >= source->size ||
	    (u64)info->stride * info->limit > source->size - field->offset ||
	    ((info->flags & SYSCTL_WR) && !source->update)) {
		return (0);
	}
	switch (info->type) {
	case SYSCTL_U32:
		return (info->stride == sizeof(u32));
	case SYSCTL_U64:
		return (info->stride == sizeof(u64));
	case SYSCTL_STRING:
	case SYSCTL_BYTES:
		return (1);
	case SYSCTL_TABLE:
		return (field->count_offset + sizeof(u32) <= source->size);
	default:
		return (0);
	}
}

/* Only descriptors live here. Devices and rows are discovered at read time. */
void
ctl_init(void)
{
	const struct ctl_source *source;
	const struct ctl_field *field;
	size_t i, j, total;

	total = 0;
	for (source = __ctl_start; source < __ctl_end; source++) {
		total += source->count;
	}
	catalog = kmem_calloc(total, sizeof(*catalog));
	if (!catalog) {
		panic("sysctl catalog allocation failed");
	}
	for (source = __ctl_start; source < __ctl_end; source++) {
		for (i = 0; i < source->count; i++) {
			field = &source->fields[i];
			if (!valid_field(source, field)) {
				panic("invalid sysctl field");
			}
			j = entries;
			while (j && strcmp(catalog[j - 1].field->info.name,
			    field->info.name) > 0) {
				catalog[j] = catalog[j - 1];
				j--;
			}
			if (j && !strcmp(catalog[j - 1].field->info.name,
			    field->info.name)) {
				panic("duplicate sysctl field");
			}
			catalog[j].field = field;
			catalog[j].source = source;
			entries++;
		}
	}
}

const struct ctl_value *
ctl_find(const char *name, int next)
{
	size_t lo, hi, mid;
	int cmp;

	lo = 0;
	hi = entries;
	while (lo < hi) {
		mid = lo + (hi - lo) / 2;
		cmp = strcmp(catalog[mid].field->info.name, name);
		if (cmp < 0 || (cmp == 0 && next)) {
			lo = mid + 1;
		} else {
			hi = mid;
		}
	}
	if (lo == entries ||
	    (!next && strcmp(catalog[lo].field->info.name, name))) {
		return (NULL);
	}
	return (&catalog[lo]);
}
