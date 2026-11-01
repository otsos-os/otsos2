/* !DEFINES!

$define %func sysfs_memory_present as function with args block index
$define %func sysfs_memory_show as function with args identity, attr, buffer, size
$define %func sysfs_build_memory as procedure with args catalog

*/

/* !SPACE!

$space %export sysfs_build_memory
$space %internal sysfs_memory_present, sysfs_memory_show

*/

/*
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

#include <kernel/drivers/fs/posix/sysfs/internal.h>
#include <mm/vm/vm_phys.h>
#include <kernel/api/errno.h>

#define MEMORY_BLOCK_SIZE (128ULL * 1024 * 1024)

enum { MEMORY_BLOCK_BYTES, MEMORY_INDEX, MEMORY_STATE, MEMORY_ONLINE };

static int
sysfs_memory_present(u64 block)
{
	vm_phys_seg_t segment;
	u32 index;

	for (index = 0; vm_phys_segment_get(index, &segment) == 0; index++) {
		if (segment.end > segment.start &&
		    block >= segment.start / MEMORY_BLOCK_SIZE &&
		    block <= (segment.end - 1) / MEMORY_BLOCK_SIZE) {
			return (1);
		}
	}
	return (0);
}

static int
sysfs_memory_show(u64 identity, u32 attr, char *buf, size_t size)
{
	if (attr == MEMORY_BLOCK_BYTES) {
		return (sysfs_format(buf, size, "%llx\n", MEMORY_BLOCK_SIZE));
	}
	if (identity == 0 || !sysfs_memory_present(identity - 1)) {
		return (-API_ERR_NODEV);
	}
	switch (attr) {
	case MEMORY_INDEX:
		return (sysfs_format(buf, size, "%08llx\n", identity - 1));
	case MEMORY_STATE:
		return (sysfs_format(buf, size, "online\n"));
	case MEMORY_ONLINE:
		return (sysfs_format(buf, size, "1\n"));
	default:
		return (-API_ERR_BAD_VALUE);
	}
}

#define ATTR(name, id) { name, id, 0444, sysfs_memory_show, NULL }
static const sysfs_attribute_t memory_root_attributes[] = {
	ATTR("block_size_bytes", MEMORY_BLOCK_BYTES)
};
static const sysfs_attribute_t memory_attributes[] = {
	ATTR("phys_index", MEMORY_INDEX), ATTR("state", MEMORY_STATE),
	ATTR("online", MEMORY_ONLINE)
};

void
sysfs_build_memory(sysfs_catalog_t *catalog)
{
	vm_phys_seg_t segment;
	char path[128], link[128];
	u64 block, end, previous;
	u32 index;

	sysfs_directory(catalog, "/bus/memory/devices", 0);
	sysfs_directory(catalog, "/bus/memory/drivers", 0);
	sysfs_attributes(catalog, "/devices/system/memory", 0,
	    memory_root_attributes, SYSFS_COUNT(memory_root_attributes));
	previous = (u64)-1;
	for (index = 0; vm_phys_segment_get(index, &segment) == 0; index++) {
		if (segment.end <= segment.start) {
			continue;
		}
		end = (segment.end - 1) / MEMORY_BLOCK_SIZE;
		for (block = segment.start / MEMORY_BLOCK_SIZE; block <= end; block++) {
			if (block == previous) {
				continue;
			}
			previous = block;
			sysfs_format(path, sizeof(path), "/devices/system/memory/memory%llu", block);
			sysfs_directory(catalog, path, block + 1);
			sysfs_attributes(catalog, path, block + 1, memory_attributes,
			    SYSFS_COUNT(memory_attributes));
			sysfs_format(link, sizeof(link), "/bus/memory/devices/memory%llu", block);
			sysfs_symlink(catalog, link, path);
			sysfs_format(link, sizeof(link), "%s/subsystem", path);
			sysfs_symlink(catalog, link, "/bus/memory");
		}
	}
}

