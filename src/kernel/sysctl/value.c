/* !DEFINES!

$define %func ctl_project as function with args struct ctl_value *value,
    const void *sample
$define %func ctl_sample as function with args struct ctl_item *items, u32 count
$define %func ctl_release as procedure with args struct ctl_item *items,
    u32 count
$define %func ctl_update as function with args const struct ctl_value
    *value, const void *data, size_t length

*/

/* !SPACE!

$space %internal ctl_project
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

#include <kernel/sysctl/sysctl.h>
#include <mm/kmem.h>

static int
ctl_project(struct ctl_value *value, const void *sample)
{
	const struct ctl_field *field;
	const char *data;
	u32 count;

	field = value->field;
	data = (const char *)sample + field->offset;
	value->data = data;
	value->length = field->info.stride;
	if (field->info.type == SYSCTL_TABLE) {
		memcpy(&count, (const char *)sample + field->count_offset,
		    sizeof(count));
		if (count > field->info.limit) {
			return (-API_ERR_IO);
		}
		value->length *= count;
	} else if (field->info.type == SYSCTL_STRING) {
		for (count = 0; count < value->length; count++) {
			if (!data[count]) {
				value->length = count + 1;
				return (0);
			}
		}
		return (-API_ERR_IO);
	}
	return (0);
}

/* The first item for a source owns its sample until ctl_release(),
 * including on partial failure. Items are zeroed before resolution.
 */
int
ctl_sample(struct ctl_item *items, u32 count)
{
	const struct ctl_source *source;
	struct ctl_value *value;
	u32 i, j;
	int error;

	for (i = 0; i < count; i++) {
		value = &items[i].value;
		source = value->source;
		for (j = 0; j < i; j++) {
			if (items[j].value.source == source) {
				break;
			}
		}
		if (j == i) {
			items[i].sample = kmem_calloc(1, source->size);
			if (!items[i].sample) {
				return (-API_ERR_NO_MEMORY);
			}
			error = source->sample(items[i].sample);
			if (error) {
				return (error);
			}
		}
		error = ctl_project(value, items[j].sample);
		if (error) {
			return (error);
		}
	}
	return (0);
}

void
ctl_release(struct ctl_item *items, u32 count)
{
	u32 i;

	for (i = 0; i < count; i++) {
		if (items[i].sample) {
			kmem_free(items[i].sample);
		}
	}
}

int
ctl_update(const struct ctl_value *value, const void *data, size_t length)
{
	const struct sysctl_info *info;
	const char *text;

	info = &value->field->info;
	if (!(info->flags & SYSCTL_WR)) {
		return (-API_ERR_READ_ONLY);
	}
	if (!length || length > info->stride) {
		return (-API_ERR_BAD_VALUE);
	}
	if (info->type == SYSCTL_STRING) {
		text = data;
		if (text[length - 1] || (size_t)strlen(text) + 1 != length) {
			return (-API_ERR_BAD_VALUE);
		}
	} else if (length != info->stride) {
		return (-API_ERR_BAD_VALUE);
	}
	return (value->source->update(value->field, data, length));
}
