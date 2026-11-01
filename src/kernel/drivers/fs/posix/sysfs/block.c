/* !DEFINES!

$define %func sysfs_disk as function with args identity
$define %func sysfs_disk_name as function with args disk, buffer, size
$define %func sysfs_disk_path as function with args disk, buffer, size
$define %func sysfs_block_show as function with args identity, attr, buffer, size
$define %func sysfs_build_block as procedure with args catalog

*/

/* !SPACE!

$space %export sysfs_build_block
$space %internal sysfs_disk, sysfs_disk_name, sysfs_disk_path, sysfs_block_show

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
#include <kernel/drivers/disk/disk.h>
#ifdef CONFIG_DISK_NVME
#include <kernel/drivers/disk/nvme/nvme.h>
#endif
#include <kernel/api/errno.h>
#include <mm/kmem.h>

enum { BLOCK_SIZE, BLOCK_RO, BLOCK_START, BLOCK_PARTITION, BLOCK_LOGICAL,
	BLOCK_MAX_IO, BLOCK_MODEL, BLOCK_UEVENT,
	BLOCK_SERIAL, BLOCK_CNTLID, BLOCK_NSID, BLOCK_STATE, BLOCK_TRANSPORT };

static disk_t *
sysfs_disk(u64 identity)
{
	disk_t *disk;
	int i;

	for (i = 0; i < disk_count(); i++) {
		disk = disk_get(i);
		if (disk->id == identity) {
			return (disk);
		}
	}
	return (NULL);
}

static int
sysfs_disk_name(disk_t *disk, char *buf, size_t size)
{
	disk_t *parent;
	size_t length;
	int result;

	parent = disk->parent;
	if (parent != NULL) {
		result = sysfs_disk_name(parent, buf, size);
		if (result < 0) {
			return (result);
		}
		length = strlen(buf);
		return (sysfs_format(buf + length, size - length, "%s%u",
		    length != 0 && buf[length - 1] >= '0' && buf[length - 1] <= '9' ?
		    "p" : "", disk->partition_index));
	}
	if (disk->type == DISK_TYPE_NVME) {
		return (sysfs_format(buf, size, "%s", disk->name));
	}
	if (disk->type == DISK_TYPE_RAM) {
		return (sysfs_format(buf, size, "ram%d", atoi(disk->name + 7)));
	}
	/* The native legacy ATA disk is projected as a Linux block disk. */
	if (disk->type == DISK_TYPE_PATA && atoi(disk->name + 4) < 26) {
		return (sysfs_format(buf, size, "sd%c", 'a' + atoi(disk->name + 4)));
	}
	return (-API_ERR_NOT_SUPPORTED);
}

static int
sysfs_disk_path(disk_t *disk, char *buf, size_t size)
{
	char name[64];
	size_t used;
	int result;

	result = sysfs_disk_name(disk, name, sizeof(name));
	if (result < 0) {
		return (result);
	}
	if (disk->parent != NULL) {
		result = sysfs_disk_path(disk->parent, buf, size);
		if (result < 0) {
			return (result);
		}
		used = strlen(buf);
		return (sysfs_format(buf + used, size - used, "/%s", name));
	}
	result = sysfs_hardware_path(disk->dev, buf, size);
	if (result < 0) {
		if (disk->type == DISK_TYPE_PATA) {
			result = sysfs_format(buf, size, "/devices/platform/pata_legacy.0");
		} else {
			result = sysfs_format(buf, size, "/devices/virtual");
		}
	}
	if (result < 0) {
		return (result);
	}
	if (disk->type == DISK_TYPE_NVME && disk->parent == NULL) {
		used = strlen(buf);
		return (sysfs_format(buf + used, size - used, "/nvme/nvme%d/%s",
		    atoi(disk->name + 4), name));
	}
	used = strlen(buf);
	return (sysfs_format(buf + used, size - used, "/block/%s", name));
}

static int
sysfs_block_show(u64 identity, u32 attr, char *buf, size_t size)
{
	disk_t *disk;
#ifdef CONFIG_DISK_NVME
	nvme_info_t info;
#endif
	char name[64];

	disk = sysfs_disk(identity);
	if (disk == NULL) {
		return (-API_ERR_NODEV);
	}
#ifdef CONFIG_DISK_NVME
	if (attr >= BLOCK_SERIAL && nvme_get_info(disk, &info) == 0) {
		switch (attr) {
		case BLOCK_SERIAL:
			return (sysfs_format(buf, size, "%s\n", info.serial));
		case BLOCK_CNTLID:
			return (sysfs_format(buf, size, "%u\n", info.controller_id));
		case BLOCK_NSID:
			return (sysfs_format(buf, size, "%u\n", info.namespace_id));
		case BLOCK_STATE:
			return (sysfs_format(buf, size, "%s\n", info.state == 0 ?
			    "live" : (info.state == 1 ? "resetting" : "dead")));
		case BLOCK_TRANSPORT:
			return (sysfs_format(buf, size, "pcie\n"));
		default:
			break;
		}
	}
#endif
	switch (attr) {
	case BLOCK_SIZE:
		return (sysfs_format(buf, size, "%llu\n", disk_capacity_bytes(disk) / 512));
	case BLOCK_RO:
		return (sysfs_format(buf, size, "%u\n",
		    (disk->flags & DISK_F_READONLY) != 0));
	case BLOCK_START:
		return (sysfs_format(buf, size, "%llu\n",
		    disk->base_lba * disk->sector_size / 512));
	case BLOCK_PARTITION:
		return (sysfs_format(buf, size, "%u\n", disk->partition_index));
	case BLOCK_LOGICAL:
		return (sysfs_format(buf, size, "%u\n", disk->sector_size));
	case BLOCK_MAX_IO:
		return (sysfs_format(buf, size, "%llu\n",
		    (u64)disk->max_io_sectors * disk->sector_size / 1024));
	case BLOCK_MODEL:
		return (sysfs_format(buf, size, "%s\n", disk->model));
	case BLOCK_UEVENT:
		if (sysfs_disk_name(disk, name, sizeof(name)) < 0) {
			return (-API_ERR_NODEV);
		}
		return (sysfs_format(buf, size, "DEVNAME=%s\nDEVTYPE=%s\n",
		    name, disk->parent == NULL ? "disk" : "partition"));
	default:
		return (-API_ERR_BAD_VALUE);
	}
}

#define ATTR(name, id) { name, id, 0444, sysfs_block_show, NULL }
static const sysfs_attribute_t block_attributes[] = {
	ATTR("size", BLOCK_SIZE), ATTR("ro", BLOCK_RO), ATTR("uevent", BLOCK_UEVENT)
};
static const sysfs_attribute_t partition_attributes[] = {
	ATTR("start", BLOCK_START), ATTR("partition", BLOCK_PARTITION)
};
static const sysfs_attribute_t queue_attributes[] = {
	ATTR("logical_block_size", BLOCK_LOGICAL),
	ATTR("max_hw_sectors_kb", BLOCK_MAX_IO)
};
static const sysfs_attribute_t nvme_attributes[] = {
	ATTR("model", BLOCK_MODEL), ATTR("serial", BLOCK_SERIAL),
	ATTR("cntlid", BLOCK_CNTLID), ATTR("state", BLOCK_STATE),
	ATTR("transport", BLOCK_TRANSPORT)
};
static const sysfs_attribute_t namespace_attributes[] = {
	ATTR("nsid", BLOCK_NSID)
};

void
sysfs_build_block(sysfs_catalog_t *catalog)
{
	disk_t *disk;
	char *storage, *path, *link, *owner;
	char name[64];
	int i;

	storage = kmem_alloc(3 * VFS_PATH_MAX);
	if (storage == NULL) {
		catalog->error = -API_ERR_NO_MEMORY;
		return;
	}
	path = storage;
	link = path + VFS_PATH_MAX;
	owner = link + VFS_PATH_MAX;
	sysfs_directory(catalog, "/class/block", 0);
	for (i = 0; i < disk_count() && catalog->error == 0; i++) {
		disk = disk_get(i);
		if (sysfs_disk_name(disk, name, sizeof(name)) < 0 ||
		    sysfs_disk_path(disk, path, VFS_PATH_MAX) < 0) {
			continue;
		}
		sysfs_directory(catalog, path, disk->id);
		sysfs_attributes(catalog, path, disk->id, block_attributes,
		    SYSFS_COUNT(block_attributes));
		sysfs_format_path(catalog, link, "/class/block/%s", name);
		sysfs_symlink(catalog, link, path);
		sysfs_format_path(catalog, link, "%s/subsystem", path);
		sysfs_symlink(catalog, link, "/class/block");
		if (disk->parent != NULL) {
			sysfs_attributes(catalog, path, disk->id, partition_attributes,
			    SYSFS_COUNT(partition_attributes));
		} else {
			sysfs_format_path(catalog, link, "/block/%s", name);
			sysfs_symlink(catalog, link, path);
			sysfs_format_path(catalog, link, "%s/queue", path);
			sysfs_attributes(catalog, link, disk->id, queue_attributes,
			    SYSFS_COUNT(queue_attributes));
			if (disk->type == DISK_TYPE_NVME &&
			    sysfs_hardware_path(disk->dev, owner, VFS_PATH_MAX) >= 0) {
				char controller[64];
				int j, first;

				first = 1;
				for (j = 0; j < i; j++) {
					if (disk_get(j)->dev == disk->dev &&
					    disk_get(j)->parent == NULL) {
						first = 0;
					}
				}
				sysfs_format(controller, sizeof(controller), "nvme%d",
				    atoi(disk->name + 4));
				sysfs_format_path(catalog, link, "%s/nvme/%s", owner, controller);
				strcpy(owner, link);
				if (first) {
					sysfs_directory(catalog, owner, (u64)disk->dev);
					sysfs_attributes(catalog, owner, disk->id, nvme_attributes,
					    SYSFS_COUNT(nvme_attributes));
					sysfs_directory(catalog, "/class/nvme", 0);
					sysfs_format_path(catalog, link, "/class/nvme/%s", controller);
					sysfs_symlink(catalog, link, owner);
				}
				sysfs_format_path(catalog, link, "%s/device", path);
				sysfs_symlink(catalog, link, owner);
				sysfs_attributes(catalog, path, disk->id, namespace_attributes,
				    SYSFS_COUNT(namespace_attributes));
			} else if (disk->type == DISK_TYPE_PATA) {
				sysfs_format_path(catalog, link, "%s/device", path);
				sysfs_symlink(catalog, link, "/devices/platform/pata_legacy.0");
			}
		}
	}
	kmem_free(storage);
}

