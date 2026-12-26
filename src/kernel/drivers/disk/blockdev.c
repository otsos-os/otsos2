/*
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
#include "blockdev.h"

#include <kernel/drivers/disk/bio.h>
#include <kernel/drivers/disk/gpt.h>
#include <kernel/api/errno.h>
#include <kernel/drivers/fs/nsfs/nsfs.h>
#include <kernel/drivers/fs/posix/devfs.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/entity/entity.h>
#include <kernel/smp/smp.h>
#include <kernel/drivers/fs/fat32/fat32.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>
#include <mm/kmem.h>

#define	BLOCKDEV_MAX		DISK_MAX
#define	BLOCKDEV_BOUNCE_SECTORS	64

typedef struct blockdev_slot {
	disk_t		*disk;
	device_t	dev;
	int		used;
	int		pad;
} blockdev_slot_t;

static blockdev_slot_t	blockdev_slots[BLOCKDEV_MAX];

static int
blockdev_privileged(void)
{
	process_t	*proc;

	proc = process_current();
	if (proc == NULL) {
		return (1);
	}
	return (proc_has_privilege(proc));
}

static disk_t *
blockdev_lookup(device_t dev)
{
	int	i;

	for (i = 0; i < BLOCKDEV_MAX; i++) {
		if (blockdev_slots[i].used && blockdev_slots[i].dev == dev) {
			return (blockdev_slots[i].disk);
		}
	}
	return (NULL);
}

static int
blockdev_range_ok(const disk_t *disk, u64 offset, u64 count, u64 *lba,
    u32 *nsectors)
{
	u64	end_sector;
	u64	sectors;

	if (disk->sector_size == 0 || count == 0 || count > 0x7FFFFFFFULL) {
		return (-1);
	}
	if ((offset % disk->sector_size) != 0 ||
	    (count % disk->sector_size) != 0) {
		return (-1);
	}
	sectors = count / disk->sector_size;
	if (sectors == 0 || sectors > 0xFFFFFFFFULL) {
		return (-1);
	}
	*lba = offset / disk->sector_size;
	end_sector = *lba + sectors;
	if (end_sector > disk->total_sectors || end_sector < *lba) {
		return (-1);
	}
	*nsectors = (u32)sectors;
	return (0);
}

static int
blockdev_read(device_t dev, void *buf, u64 count, u64 offset)
{
	disk_t	*disk;
	u8	*bounce, *dst;
	u64	lba, bytes;
	u32	nsectors, bounce_sectors, done, chunk;
	int	error;

	if (!blockdev_privileged()) {
		return (-1);
	}
	disk = blockdev_lookup(dev);
	if (disk == NULL || buf == NULL) {
		return (-1);
	}
	if (blockdev_range_ok(disk, offset, count, &lba, &nsectors) != 0) {
		return (-1);
	}
	error = disk_pin(disk);
	if (error != 0) {
		return (error);
	}
	bounce_sectors = nsectors < BLOCKDEV_BOUNCE_SECTORS ? nsectors :
	    BLOCKDEV_BOUNCE_SECTORS;
	bounce = kmem_alloc((u64)bounce_sectors * disk->sector_size);
	if (bounce == NULL) {
		disk_unpin(disk);
		return (-API_ERR_NO_MEMORY);
	}
	dst = (u8 *)buf;
	done = 0;
	error = BIO_STATUS_OK;
	while (done < nsectors) {
		chunk = nsectors - done;
		if (chunk > bounce_sectors) {
			chunk = bounce_sectors;
		}
		bytes = (u64)chunk * disk->sector_size;
		error = bio_read(disk, lba + done, chunk, bounce);
		if (error != BIO_STATUS_OK) {
			memset(buf, 0, count);
			break;
		}
		memcpy(dst, bounce, bytes);
		dst += bytes;
		done += chunk;
	}
	kmem_free(bounce);
	disk_unpin(disk);
	return (error == BIO_STATUS_OK ? (int)count : bio_error(error));
}

static int
blockdev_write(device_t dev, const void *buf, u64 count, u64 offset)
{
	disk_t		*disk;
	const u8	*src;
	u8		*bounce;
	u64		lba, bytes;
	u32		nsectors, bounce_sectors, done, chunk;
	int		error;

	if (!blockdev_privileged()) {
		return (-1);
	}
	disk = blockdev_lookup(dev);
	if (disk == NULL || buf == NULL) {
		return (-1);
	}
	if ((disk->flags & DISK_F_READONLY) != 0) {
		return (-API_ERR_READ_ONLY);
	}
	if (blockdev_range_ok(disk, offset, count, &lba, &nsectors) != 0) {
		return (-1);
	}
	error = disk_claim(disk, DISK_CLAIM_WRITE);
	if (error != 0) {
		return (error);
	}
	bounce_sectors = nsectors < BLOCKDEV_BOUNCE_SECTORS ? nsectors :
	    BLOCKDEV_BOUNCE_SECTORS;
	bounce = kmem_alloc((u64)bounce_sectors * disk->sector_size);
	if (bounce == NULL) {
		disk_unclaim(disk);
		return (-API_ERR_NO_MEMORY);
	}
	src = (const u8 *)buf;
	done = 0;
	error = BIO_STATUS_OK;
	while (done < nsectors) {
		chunk = nsectors - done;
		if (chunk > bounce_sectors) {
			chunk = bounce_sectors;
		}
		bytes = (u64)chunk * disk->sector_size;
		memcpy(bounce, src, bytes);
		error = bio_write(disk, lba + done, chunk, bounce);
		if (error != BIO_STATUS_OK) {
			break;
		}
		src += bytes;
		done += chunk;
	}
	kmem_free(bounce);
	disk_unclaim(disk);
	return (error == BIO_STATUS_OK ? (int)count : bio_error(error));
}


static void
blockdev_fill_info(const disk_t *disk, dioc_info_t *info)
{
	const disk_t	*root;

	memset(info, 0, sizeof(*info));
	strncpy(info->name, disk->name, DISK_NAME_MAX - 1);
	strncpy(info->model, disk->model, DIOC_MODEL_MAX - 1);
	if (disk->parent != NULL) {
		strncpy(info->parent, disk->parent->name, DISK_NAME_MAX - 1);
	}
	info->total_sectors = disk->total_sectors;
	info->base_lba = disk->base_lba;
	info->sector_size = disk->sector_size;
	info->max_io_sectors = disk->max_io_sectors;
	info->type = (u32)disk->type;
	info->index = (u32)disk->index;

	if ((disk->flags & DISK_F_READONLY) != 0) {
		info->flags |= DIOC_INFO_F_READONLY;
	}
	if ((disk->flags & DISK_F_NO_FLUSH) != 0) {
		info->flags |= DIOC_INFO_F_NOFLUSH;
	}
	if ((disk->flags & DISK_F_SLICE) != 0) {
		info->flags |= DIOC_INFO_F_SLICE;
	}

	root = vfs_root_disk();
	if (root != NULL && (disk == root ||
	    (root->parent != NULL && disk == root->parent))) {
		info->flags |= DIOC_INFO_F_ROOT;
	}
}

static int
blockdev_probe_fs(const disk_t *disk, dioc_info_t *info)
{
	u8	*probe;

	blockdev_fill_info(disk, info);
	if (disk->sector_size == 0) {
		return (0);
	}
	probe = kmem_alloc(disk->sector_size);
	if (probe == NULL) {
		return (0);
	}
	if (nsfs_probe_disk((disk_t *)disk) == 0) {
		info->flags |= DIOC_INFO_F_NSFS;
	}
	if (bio_read((disk_t *)disk, 0, 1, probe) == BIO_STATUS_OK) {
		if (fat32_probe_sector(probe) == 0) {
			info->flags |= DIOC_INFO_F_FAT;
		}
	}
	kmem_free(probe);
	return (0);
}

static int
blockdev_copyin(void *dst, const void *src, u64 len)
{
	if (src == NULL || len == 0) {
		return (-1);
	}
	if (process_current() != NULL) {
		return (copyin(src, dst, (size_t)len));
	}
	memcpy(dst, src, (unsigned long)len);
	return (0);
}

static int
blockdev_copyout(void *dst, const void *src, u64 len)
{
	if (dst == NULL || len == 0) {
		return (-1);
	}
	if (process_current() != NULL) {
		return (copyout(src, dst, (size_t)len));
	}
	memcpy(dst, src, (unsigned long)len);
	return (0);
}

static int
blockdev_file_arg(void *arg, dioc_file_t *out)
{
	if (blockdev_copyin(out, arg, sizeof(*out)) != 0) {
		return (-1);
	}
	out->path[DIOC_PATH_MAX - 1] = '\0';
	if (out->path[0] == '\0') {
		return (-1);
	}
	return (0);
}

static u8 *
blockdev_file_payload(const dioc_file_t *req)
{
	u8	*buf;

	if (req->size == 0) {
		return (NULL);
	}
	if (req->size > DIOC_FILE_MAX) {
		return (NULL);
	}
	buf = kmem_alloc((u32)req->size);
	if (buf == NULL) {
		return (NULL);
	}
	if (blockdev_copyin(buf, (const void *)req->data, req->size) != 0) {
		kmem_free(buf);
		return (NULL);
	}
	return (buf);
}

static int
blockdev_fat_write(disk_t *disk, void *arg)
{
	dioc_file_t	req;
	u8		*buf;
	int		ret;

	if (blockdev_file_arg(arg, &req) != 0) {
		return (-1);
	}
	buf = blockdev_file_payload(&req);
	if (buf == NULL) {
		return (-1);
	}
	ret = fat32_write_file(disk, req.path, buf, (u32)req.size);
	kmem_free(buf);
	return (ret < 0 ? -1 : 0);
}

static int
blockdev_fat_mkdir(disk_t *disk, void *arg)
{
	dioc_file_t	req;

	if (blockdev_file_arg(arg, &req) != 0) {
		return (-1);
	}
	return (fat32_mkdir(disk, req.path));
}


static int
blockdev_bootinst_check(const disk_t *disk, const dioc_bootinst_t *req,
    const u8 *stage1)
{
	u32	i;

	if (disk->sector_size != DIOC_BOOT_SECTOR) {
		printk("[BLOCKDEV] %s: BIOS boot needs %u byte sectors, "
		    "have %u\n", disk->name, DIOC_BOOT_SECTOR,
		    disk->sector_size);
		return (-1);
	}
	if ((disk->flags & DISK_F_SLICE) != 0) {
		printk("[BLOCKDEV] %s: boot block goes on the whole disk, "
		    "not a slice\n", disk->name);
		return (-1);
	}
	if ((disk->flags & DISK_F_READONLY) != 0) {
		printk("[BLOCKDEV] %s: read-only\n", disk->name);
		return (-1);
	}
	if (req->stage1_size != DIOC_BOOT_SECTOR) {
		printk("[BLOCKDEV] %s: stage1 must be %u bytes, got %lu\n",
		    disk->name, DIOC_BOOT_SECTOR,
		    (unsigned long)req->stage1_size);
		return (-1);
	}
	if (req->stage2_size == 0 ||
	    req->stage2_size > DIOC_BOOT_STAGE2_MAX) {
		printk("[BLOCKDEV] %s: stage2 size %lu out of range\n",
		    disk->name, (unsigned long)req->stage2_size);
		return (-1);
	}

	if (*(const u32 *)(stage1 + DIOC_BOOT_PARAM_OFF) !=
	    DIOC_BOOT_PARAM_MAGIC) {
		printk("[BLOCKDEV] %s: stage1 has no parameter block\n",
		    disk->name);
		return (-1);
	}

	for (i = DIOC_BOOT_CODE_MAX; i < DIOC_BOOT_SIG_OFF; i++) {
		if (stage1[i] != 0) {
			printk("[BLOCKDEV] %s: stage1 occupies byte %u, "
			    "past the %u byte limit\n", disk->name, i,
			    DIOC_BOOT_CODE_MAX);
			return (-1);
		}
	}
	if (stage1[DIOC_BOOT_SIG_OFF] != 0x55 ||
	    stage1[DIOC_BOOT_SIG_OFF + 1] != 0xAA) {
		printk("[BLOCKDEV] %s: stage1 lacks the 55AA signature\n",
		    disk->name);
		return (-1);
	}
	return (0);
}


static int
blockdev_bootinst_stage1(disk_t *disk, const dioc_bootinst_t *req,
    const u8 *stage1)
{
	u8	*mbr;
	u32	sectors;

	mbr = kmem_alloc(disk->sector_size);
	if (mbr == NULL) {
		return (-1);
	}
	if (bio_read(disk, 0, 1, mbr) != BIO_STATUS_OK) {
		printk("[BLOCKDEV] %s: cannot read LBA 0\n", disk->name);
		kmem_free(mbr);
		return (-1);
	}
	if (mbr[DIOC_BOOT_SIG_OFF] != 0x55 ||
	    mbr[DIOC_BOOT_SIG_OFF + 1] != 0xAA) {
		printk("[BLOCKDEV] %s: no protective MBR, commit the GPT "
		    "first\n", disk->name);
		kmem_free(mbr);
		return (-1);
	}

	memcpy(mbr, stage1, DIOC_BOOT_CODE_MAX);
	sectors = (u32)((req->stage2_size + DIOC_BOOT_SECTOR - 1) /
	    DIOC_BOOT_SECTOR);
	*(u32 *)(mbr + DIOC_BOOT_PARAM_OFF + 4) = (u32)req->stage2_lba;
	*(u32 *)(mbr + DIOC_BOOT_PARAM_OFF + 8) =
	    (u32)(req->stage2_lba >> 32);
	*(u16 *)(mbr + DIOC_BOOT_PARAM_OFF + 12) = (u16)sectors;

	if (bio_write(disk, 0, 1, mbr) != BIO_STATUS_OK) {
		printk("[BLOCKDEV] %s: cannot write LBA 0\n", disk->name);
		kmem_free(mbr);
		return (-1);
	}
	kmem_free(mbr);
	return (0);
}


static int
blockdev_bootinst_stage2(disk_t *disk, const dioc_bootinst_t *req,
    const u8 *stage2)
{
	u8	*buf;
	u64	last;
	u32	bytes;
	u32	sectors;

	sectors = (u32)((req->stage2_size + DIOC_BOOT_SECTOR - 1) /
	    DIOC_BOOT_SECTOR);
	bytes = sectors * DIOC_BOOT_SECTOR;

	if (req->stage2_lba == 0) {
		printk("[BLOCKDEV] %s: stage2 cannot live at LBA 0\n",
		    disk->name);
		return (-1);
	}
	last = req->stage2_lba + (u64)sectors;
	if (last < req->stage2_lba || last > disk->total_sectors) {
		printk("[BLOCKDEV] %s: stage2 range %lu+%u past the end\n",
		    disk->name, (unsigned long)req->stage2_lba, sectors);
		return (-1);
	}

	buf = kmem_alloc(bytes);
	if (buf == NULL) {
		return (-1);
	}
	memcpy(buf, stage2, (unsigned long)req->stage2_size);
	memset(buf + req->stage2_size, 0, bytes - (u32)req->stage2_size);

	if (bio_write(disk, req->stage2_lba, sectors, buf) != BIO_STATUS_OK) {
		printk("[BLOCKDEV] %s: cannot write stage2 at %lu\n",
		    disk->name, (unsigned long)req->stage2_lba);
		kmem_free(buf);
		return (-1);
	}
	kmem_free(buf);
	return (0);
}


static int
blockdev_bootinst(disk_t *disk, void *arg)
{
	dioc_bootinst_t	req;
	u8		*stage1;
	u8		*stage2;
	int		ret;

	if (arg == NULL) {
		return (-1);
	}
	if (blockdev_copyin(&req, arg, sizeof(req)) != 0) {
		return (-1);
	}
	if (req.stage1_size != DIOC_BOOT_SECTOR ||
	    req.stage2_size == 0 ||
	    req.stage2_size > DIOC_BOOT_STAGE2_MAX) {
		printk("[BLOCKDEV] %s: bad boot image sizes\n", disk->name);
		return (-1);
	}

	stage1 = kmem_alloc((u32)req.stage1_size);
	if (stage1 == NULL) {
		return (-1);
	}
	stage2 = kmem_alloc((u32)req.stage2_size);
	if (stage2 == NULL) {
		kmem_free(stage1);
		return (-1);
	}
	if (blockdev_copyin(stage1, (const void *)req.stage1,
	    req.stage1_size) != 0 ||
	    blockdev_copyin(stage2, (const void *)req.stage2,
	    req.stage2_size) != 0) {
		kmem_free(stage2);
		kmem_free(stage1);
		return (-1);
	}

	ret = blockdev_bootinst_check(disk, &req, stage1);
	if (ret == 0) {
		ret = blockdev_bootinst_stage2(disk, &req, stage2);
	}
	if (ret == 0) {
		ret = blockdev_bootinst_stage1(disk, &req, stage1);
	}
	kmem_free(stage2);
	kmem_free(stage1);

	if (ret != 0) {
		return (-1);
	}
	if (bio_flush(disk) != BIO_STATUS_OK) {
		return (-API_ERR_IO);
	}
	printk("[BLOCKDEV] %s: boot block installed, stage2 at %lu\n",
	    disk->name, (unsigned long)req.stage2_lba);
	return (0);
}

static int
blockdev_control(disk_t *disk, u64 cmd, void *arg)
{
	dioc_info_t		info;
	dioc_gpt_add_t		add;
	dioc_mkfs_fat32_t	fat;
	dioc_mkfs_nsfs_t	mkfs;

	switch (cmd) {
	case DIOC_GETINFO:
		if (arg == NULL) {
			return (-1);
		}
		blockdev_fill_info(disk, &info);
		return (blockdev_copyout(arg, &info, sizeof(info)));
	case DIOC_PROBEFS:
		if (arg == NULL) {
			return (-1);
		}
		if (blockdev_probe_fs(disk, &info) != 0) {
			return (-1);
		}
		return (blockdev_copyout(arg, &info, sizeof(info)));
	case DIOC_FLUSH:
		return (bio_error(bio_flush(disk)));
	case DIOC_MKFS_NSFS:
		if (arg == NULL) {
			return (-1);
		}
		if (blockdev_copyin(&mkfs, arg, sizeof(mkfs)) != 0) {
			return (-1);
		}
		return (nsfs_format_disk(disk, mkfs.total_blocks));
	case DIOC_MKFS_FAT32:
		if (arg == NULL) {
			return (-1);
		}
		if (blockdev_copyin(&fat, arg, sizeof(fat)) != 0) {
			return (-1);
		}
		fat.label[sizeof(fat.label) - 1] = '\0';
		return (fat32_format_disk(disk, fat.label));
	case DIOC_GPT_INIT:
		return (gpt_layout_init(disk));
	case DIOC_GPT_ADD:
		if (arg == NULL) {
			return (-1);
		}
		if (blockdev_copyin(&add, arg, sizeof(add)) != 0) {
			return (-1);
		}
		add.name[sizeof(add.name) - 1] = '\0';
		if (gpt_layout_add(disk, &add) != 0) {
			return (-1);
		}
		return (blockdev_copyout(arg, &add, sizeof(add)));
	case DIOC_FAT_WRITE:
		return (blockdev_fat_write(disk, arg));
	case DIOC_FAT_MKDIR:
		return (blockdev_fat_mkdir(disk, arg));
	case DIOC_BOOTINST:
		return (blockdev_bootinst(disk, arg));
	default:
		return (-1);
	}
}

static int
blockdev_ioctl(device_t dev, u64 cmd, void *arg)
{
	disk_t	*disk;
	int	read, error;

	if (!blockdev_privileged()) {
		return (-API_ERR_PERM);
	}
	disk = blockdev_lookup(dev);
	if (disk == NULL) {
		return (-API_ERR_NODEV);
	}

	/* GPT owns the media reservation through its partition refresh. */
	if (cmd == DIOC_RESCAN) {
		return (gpt_rescan(disk));
	}
	if (cmd == DIOC_GPT_COMMIT) {
		return (gpt_layout_commit(disk));
	}
	read = cmd == DIOC_GETINFO || cmd == DIOC_PROBEFS ||
	    cmd == DIOC_FLUSH;
	error = read ? disk_pin(disk) : disk_claim(disk, DISK_CLAIM_WRITE);
	if (error != 0) {
		return (error);
	}
	error = blockdev_control(disk, cmd, arg);
	if (read) {
		disk_unpin(disk);
	} else {
		disk_unclaim(disk);
	}
	return (error);
}

static int
blockdev_stat(device_t dev, posix_stat_t *st)
{
	disk_t	*disk;

	disk = blockdev_lookup(dev);
	if (disk == NULL || st == NULL) {
		return (-1);
	}
	memset(st, 0, sizeof(*st));
	st->st_mode = POSIX_S_IFBLK | 0600;
	st->st_size = (s64)disk_capacity_bytes(disk);
	st->st_blksize = (s64)disk->sector_size;
	st->st_blocks = (s64)disk->total_sectors;
	st->st_nlink = 1;
	return (0);
}

static const newbus_interface_t blockdev_interface = {
	.name	= DIOC_IFACE_NAME,
	.read	= blockdev_read,
	.write	= blockdev_write,
	.ioctl	= blockdev_ioctl,
	.stat	= blockdev_stat,
};

static disk_t *
blockdev_device_by_id(u64 id)
{
	disk_t	*disk;
	int	i;

	for (i = 0; i < disk_count(); i++) {
		disk = disk_get(i);
		if (disk != NULL && disk->id == id) {
			return (disk);
		}
	}
	return (NULL);
}

static int
blockdev_node_stat(vnode_t *vn, posix_stat_t *st)
{
	disk_t	*disk;
	int	error;

	smp_lock();
	disk = blockdev_device_by_id((u64)vn->data);
	error = disk != NULL ? blockdev_stat(disk->dev, st) : -API_ERR_NODEV;
	smp_unlock();
	return (error);
}

static int
blockdev_node_read(vnode_t *vn, void *buffer, u64 length, u64 offset)
{
	disk_t	*disk;
	int	error;

	smp_lock();
	disk = blockdev_device_by_id((u64)vn->data);
	error = disk != NULL ? blockdev_read(disk->dev, buffer, length,
	    offset) : -API_ERR_NODEV;
	smp_unlock();
	return (error);
}

static int
blockdev_node_write(vnode_t *vn, const void *buffer, u64 length, u64 offset)
{
	disk_t	*disk;
	int	error;

	smp_lock();
	disk = blockdev_device_by_id((u64)vn->data);
	error = disk != NULL ? blockdev_write(disk->dev, buffer, length,
	    offset) : -API_ERR_NODEV;
	smp_unlock();
	return (error);
}

static vnode_t *
blockdev_open_node(void *data)
{
	disk_t	*disk;
	vnode_t	*vn;

	smp_lock();
	disk = blockdev_device_by_id((u64)data);
	vn = disk != NULL ? vnode_alloc(VBLK, disk->name) : NULL;
	if (vn != NULL) {
		vn->data = data;
		vn->mode = POSIX_S_IFBLK | 0600;
		vn->stat_fn = blockdev_node_stat;
		vn->read_fn = blockdev_node_read;
		vn->write_fn = blockdev_node_write;
	}
	smp_unlock();
	return (vn);
}

int
blockdev_mount_source(const char *source, int posix, disk_t **out)
{
	vnode_t		*vn;
	disk_t		*disk;
	device_t	dev;
	entity_id_t	id;
	int		error;

	*out = NULL;
	vn = NULL;
	smp_lock();
	if (posix) {
		error = vfs_resolve(source, &vn);
		if (error != 0) {
			goto done;
		}
		disk = vn->type == VBLK && vn->stat_fn == blockdev_node_stat ?
		    blockdev_device_by_id((u64)vn->data) : NULL;
	} else {
		error = entity_ns_lookup(source, &id);
		if (error != 0) {
			goto done;
		}
		dev = newbus_interface_device(id, &blockdev_interface);
		disk = dev != NULL ? blockdev_lookup(dev) : NULL;
	}
	error = disk_pin(disk);
	if (error == 0) {
		*out = disk;
	}
done:
	vnode_release(vn);
	smp_unlock();
	return (error);
}

int
blockdev_publish(disk_t *disk)
{
	blockdev_slot_t	*slot;
	int		i, free_slot, error;

	if (disk == NULL || disk->dev == NULL) {
		return (-API_ERR_NODEV);
	}
	free_slot = -1;
	for (i = 0; i < BLOCKDEV_MAX; i++) {
		if (blockdev_slots[i].used) {
			if (blockdev_slots[i].disk == disk) {
				return (0);
			}
			continue;
		}
		if (free_slot < 0) {
			free_slot = i;
		}
	}
	if (free_slot < 0) {
		drivers_log("[BLOCK] no slot for %s\n", disk->name);
		return (-API_ERR_NO_SPACE);
	}

	error = devfs_register_open_type(disk->name, 0, VBLK,
	    blockdev_open_node, (void *)disk->id);
	if (error != 0) {
		drivers_log("[BLOCK] unable to publish /dev/%s\n", disk->name);
		return (error);
	}
	slot = &blockdev_slots[free_slot];
	slot->disk = disk;
	slot->dev = disk->dev;
	slot->used = 1;
	error = newbus_interface_register(disk->dev, &blockdev_interface);
	if (error != 0) {
		memset(slot, 0, sizeof(*slot));
		(void)devfs_unregister(disk->name);
		drivers_log("[BLOCK] interface register failed for %s\n",
		    disk->name);
		return (error);
	}
	drivers_log("[BLOCK] %s exposed at /Entity/Interface/Driver/%s/block\n",
	    disk->name, device_get_nameunit(disk->dev));
	return (0);
}

int
blockdev_can_revoke(const disk_t *disk)
{
	return (newbus_interface_can_unregister(disk->dev,
	    &blockdev_interface));
}

int
blockdev_revoke(disk_t *disk)
{
	int	i;

	if (disk == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	for (i = 0; i < BLOCKDEV_MAX; i++) {
		if (!blockdev_slots[i].used || blockdev_slots[i].disk != disk) {
			continue;
		}
		if (newbus_interface_unregister(blockdev_slots[i].dev,
		    &blockdev_interface) != 0) {
			return (-API_ERR_BUSY);
		}
		(void)devfs_unregister(disk->name);
		memset(&blockdev_slots[i], 0, sizeof(blockdev_slots[i]));
		break;
	}
	return (0);
}
