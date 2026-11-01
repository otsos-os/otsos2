/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type char as 8 bit signed
$define %type chainfs_superblock_t as
	packed struct with magic, block counts, root dir
$define %type chainfs_file_entry_t as
	packed struct with status, type, name, size, blocks
$define %type chainfs_t as
	struct with superblock, data area, sector buffer, disk
$define %type disk_t as struct with one registered block device and its geometry

$define %func cfs_sector_read as function with args u32, u8 *
$define %func cfs_sector_write as function with args u32, const u8 *
$define %func chainfs_init as function with args disk_t *
$define %func chainfs_root_disk as function with args void
$define %func chainfs_format as function with args u32, u32
$define %func chainfs_find_free_file_entry as function with args u32 *, u32 *
$define %func chainfs_read_block_map_entry as function with args u32, u32 *
$define %func chainfs_write_block_map_entry as function with args u32, u32
$define %func chainfs_find_free_blocks as function with args u32, u32 *
$define %func chainfs_free_block_chain as procedure with args u32
$define %func chainfs_read_file as function with args
	const char *, u8 *, u32, u32 *
$define %func chainfs_read_file_range as function with args
	const char *, u8 *, u32, u32, u32 *
$define %func chainfs_write_file as function with args
	const char *, const u8 *, u32, u32
$define %func chainfs_write_file_range as function with args
	const char *, const u8 *, u32, u32
$define %func chainfs_truncate as function with args const char *, u64
$define %func chainfs_split_parent as function with args
	const char *, u32 *, char *
$define %func chainfs_read_entry_at as function with args
	u32, u32, chainfs_file_entry_t *
$define %func chainfs_setattr as function with args
	const char *, u32, u32, u32, u32, s64, u32, s64, u32
$define %func cfs_inode_allocate as function with args u64 *
$define %func cfs_inode_sync as function with args
	const chainfs_file_entry_t *
$define %func cfs_entry_initialize as function with args
	chainfs_file_entry_t *, u8, const char *, u32
$define %func cfs_seek_block as function with args
	u32, u32, u32, u32, u32 *
$define %func chainfs_link as function with args const char *, const char *
$define %func chainfs_rename as function with args const char *, const char *
$define %func chainfs_delete_file as function with args const char *
$define %func read_entry_by_index as function with args
	u32, chainfs_file_entry_t *, u32 *, u32 *
$define %func chainfs_find_in_directory as function with args
	u32, const char *, chainfs_file_entry_t *, u32 *, u32 *
$define %func chainfs_resolve_path as function with args
	const char *, chainfs_file_entry_t *, u32 *, u32 *
$define %func chainfs_mkdir as function with args const char *
$define %func chainfs_create_socket as function with args const char *
$define %func chainfs_list_dir_range as function with args
	const char *, u32, chainfs_file_entry_t *, u32, u32 *, u32 *
$define %func chainfs_rmdir as function with args const char *
$define %func chainfs_live_boot as function with args void

*/

/* !SPACE!

$space %internal cfs_sector_read, cfs_sector_write
$space %internal cfs_sectors_read, cfs_sectors_write
$space %internal cfs_cluster_read, cfs_cluster_write
$space %internal cfs_name_eq, cfs_entry_at, cfs_file_table_flush, cfs_map_load
$space %internal cfs_map_flush
$space %internal cfs_inode_allocate, cfs_inode_sync, cfs_entry_initialize
$space %internal cfs_seek_block
$space %internal read_entry_by_index, chainfs_live_boot
$space %export chainfs_split_parent, chainfs_read_entry_at
$space %export chainfs_setattr
$space %export chainfs_init, chainfs_root_disk, chainfs_format
$space %export chainfs_find_free_file_entry, chainfs_read_block_map_entry
$space %export chainfs_write_block_map_entry, chainfs_find_free_blocks
$space %export chainfs_free_block_chain, chainfs_read_file
$space %export chainfs_read_file_range, chainfs_write_file
$space %export chainfs_link, chainfs_delete_file
$space %export chainfs_rename
$space %export chainfs_find_in_directory, chainfs_resolve_path
$space %export chainfs_mkdir, chainfs_create_socket
$space %export chainfs_list_dir_range
$space %export chainfs_rmdir
$space %export g_chainfs, g_chainfs_phys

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

#include <kernel/drivers/fs/chainFS/chainfs.h>
#include <kernel/api/errno.h>
#include <kernel/drivers/disk/bio.h>
#include <kernel/drivers/fs/vfs/back/vfs_back.h>
#include <kernel/drivers/newbus/newbus.h>
#include <kernel/multiboot2.h>
#include <kernel/sync/sync.h>
#include <kernel/time.h>
#include <mm/kmem.h>
#include <mm/vm/pmap.h>

chainfs_t	g_chainfs;
u64		g_chainfs_phys;
static int	chainfs_root_is_ram = 1;

static disk_t		*chainfs_root_dev;
static chainfs_t	*cfs = &g_chainfs;
static mtx_t		chainfs_ctx_lock;
static int		chainfs_ctx_lock_ready;

#define	ENTRIES_PER_BLOCK \
    (CHAINFS_CLUSTER_SIZE / sizeof(chainfs_file_entry_t))
#define	CHAINFS_BOOT_MAX_FILES	32768
#define	CFS_FORMAT_BATCH		64U
#define	CFS_MAX_RUN_SECTORS	256U
#define	CFS_LIVE_MODULE		"init"

/*
 * ChainFS addresses allocation units (clusters) of CHAINFS_CLUSTER_SIZE
 * bytes.  A cluster occupies sectors_per_cluster device sectors, where
 * sectors_per_cluster = CHAINFS_CLUSTER_SIZE / disk->sector_size.  The
 * on-disk layout (superblock, file table, block map, data area) is expressed
 * in clusters, so cluster k begins at device LBA k * sectors_per_cluster.
 *
 * The I/O helpers below accept a CLUSTER index and translate it to a device
 * LBA internally.  Every cluster I/O moves CHAINFS_CLUSTER_SIZE bytes.
 */

int	chainfs_split_parent(const char *path, u32 *parent_block,
	    char *leaf_out);
static int	cfs_seek_block(u32 entry_block, u32 entry_offset,
	    u32 start_block, u32 block_index, u32 *out_block);

static int
cfs_io_limit(void)
{
	u32	limit, sectors_per_cluster;

	limit = cfs->disk != NULL ? cfs->disk->max_io_sectors : 1;
	if (limit == 0) {
		limit = 1;
	}
	if (limit > CFS_MAX_RUN_SECTORS) {
		limit = CFS_MAX_RUN_SECTORS;
	}
	sectors_per_cluster = cfs->sectors_per_cluster;
	if (sectors_per_cluster == 0) {
		sectors_per_cluster = 1;
	}
	limit /= sectors_per_cluster;
	if (limit == 0) {
		limit = 1;
	}
	return ((int)limit);
}

/* Read a contiguous run of clusters starting at cluster index `cluster`. */
static int
cfs_sectors_read(u32 cluster, u32 count, u8 *buffer)
{
	u32	limit, chunk, done;
	u64	lba;
	int	error;

	limit = (u32)cfs_io_limit();
	lba = (u64)cluster * cfs->sectors_per_cluster;
	done = 0;
	while (done < count) {
		chunk = count - done;
		if (chunk > limit) {
			chunk = limit;
		}
		error = bio_read(cfs->disk, lba,
		    chunk * cfs->sectors_per_cluster, buffer);
		if (error != BIO_STATUS_OK) {
			drivers_log("[CHAINFS] read cluster %u+%u failed: %s\n",
			    cluster + done, chunk, bio_status_name(error));
			return (error);
		}
		buffer += (u64)chunk * CHAINFS_CLUSTER_SIZE;
		lba += (u64)chunk * cfs->sectors_per_cluster;
		done += chunk;
	}
	return (BIO_STATUS_OK);
}

/* Write a contiguous run of clusters starting at cluster index `cluster`. */
static int
cfs_sectors_write(u32 cluster, u32 count, const u8 *buffer)
{
	u32	limit, chunk, done;
	u64	lba;
	int	error;

	limit = (u32)cfs_io_limit();
	lba = (u64)cluster * cfs->sectors_per_cluster;
	done = 0;
	while (done < count) {
		chunk = count - done;
		if (chunk > limit) {
			chunk = limit;
		}
		error = bio_write(cfs->disk, lba,
		    chunk * cfs->sectors_per_cluster, buffer);
		if (error != BIO_STATUS_OK) {
			drivers_log("[CHAINFS] write cluster %u+%u failed: %s\n",
			    cluster + done, chunk, bio_status_name(error));
			return (error);
		}
		buffer += (u64)chunk * CHAINFS_CLUSTER_SIZE;
		lba += (u64)chunk * cfs->sectors_per_cluster;
		done += chunk;
	}
	return (BIO_STATUS_OK);
}

/* Read a single cluster into buffer (buffer is CHAINFS_CLUSTER_SIZE bytes). */
static int
cfs_cluster_read(u32 cluster, u8 *buffer)
{
	return (cfs_sectors_read(cluster, 1, buffer));
}

/* Write a single cluster from buffer (buffer is CHAINFS_CLUSTER_SIZE bytes). */
static int
cfs_cluster_write(u32 cluster, const u8 *buffer)
{
	return (cfs_sectors_write(cluster, 1, buffer));
}

/*
 * Single-cluster read/write.  These keep the historical `sector` name to
 * minimise churn at call sites, but each operates on one CHAINFS_CLUSTER_SIZE
 * unit addressed by cluster index.
 *
 * File-table clusters (index [1, 1+file_table_blocks)) are served from the
 * in-memory cache; writes go to the cache and set the per-cluster dirty bit.
 * All other clusters go straight to the disk.
 */
static int
cfs_sector_read(u32 cluster, u8 *buffer)
{
	u32	ft_off;

	if (cluster >= 1 &&
	    cluster < 1 + cfs->superblock.file_table_block_count &&
	    cfs->file_table != NULL) {
		ft_off = (cluster - 1) * CHAINFS_CLUSTER_SIZE;
		memcpy(buffer, cfs->file_table + ft_off,
		    CHAINFS_CLUSTER_SIZE);
		return (BIO_STATUS_OK);
	}
	return (cfs_cluster_read(cluster, buffer));
}

static int
cfs_sector_write(u32 cluster, const u8 *buffer)
{
	u32	ft_off;

	if (cluster >= 1 &&
	    cluster < 1 + cfs->superblock.file_table_block_count &&
	    cfs->file_table != NULL) {
		ft_off = (cluster - 1) * CHAINFS_CLUSTER_SIZE;
		memcpy(cfs->file_table + ft_off, buffer,
		    CHAINFS_CLUSTER_SIZE);
		cfs->file_table_dirty[cluster - 1] = 1;
		return (BIO_STATUS_OK);
	}
	return (cfs_cluster_write(cluster, buffer));
}

/* Write back any dirty file-table clusters to the backing disk. */
static int
cfs_file_table_flush(void)
{
	u32	cluster;
	u32	count;
	int	error;

	if (cfs->file_table == NULL || cfs->file_table_dirty == NULL) {
		return (0);
	}
	count = cfs->superblock.file_table_block_count;
	for (cluster = 0; cluster < count; cluster++) {
		if (cfs->file_table_dirty[cluster] == 0) {
			continue;
		}
		error = cfs_cluster_write(1 + cluster,
		    cfs->file_table + (u64)cluster * CHAINFS_CLUSTER_SIZE);
		if (error != BIO_STATUS_OK) {
			return (-API_ERR_IO);
		}
		cfs->file_table_dirty[cluster] = 0;
	}
	return (0);
}

static int	cfs_map_flush(void);

/* Flush both the block map and the file-table cache (metadata). */
static int
cfs_flush_metadata(void)
{
	if (cfs_map_flush() != 0) {
		return (-API_ERR_IO);
	}
	return (cfs_file_table_flush());
}

static void
cfs_map_invalidate(void)
{
	cfs->map_cached = CHAINFS_MAP_NONE;
	cfs->map_dirty = 0;
	cfs->seek_entry_block = CHAINFS_MAP_NONE;
}

static int
cfs_map_flush(void)
{
	u32	sector;
	int	error;

	if (cfs->map_cached == CHAINFS_MAP_NONE || !cfs->map_dirty) {
		return (0);
	}
	sector = 1 + cfs->superblock.file_table_block_count +
	    cfs->map_cached;
	error = cfs_sector_write(sector, cfs->map_buffer);
	if (error != BIO_STATUS_OK) {
		return (-API_ERR_IO);
	}
	cfs->map_dirty = 0;
	return (0);
}

static int
cfs_map_load(u32 map_block)
{
	u32	sector;

	if (map_block >= cfs->superblock.block_map_block_count) {
		return (-API_ERR_BAD_VALUE);
	}
	if (cfs->map_cached == map_block) {
		return (0);
	}
	if (cfs_map_flush() != 0) {
		return (-API_ERR_IO);
	}
	sector = 1 + cfs->superblock.file_table_block_count + map_block;
	if (cfs_sector_read(sector, cfs->map_buffer) != BIO_STATUS_OK) {
		cfs_map_invalidate();
		return (-API_ERR_IO);
	}
	cfs->map_cached = map_block;
	cfs->map_dirty = 0;
	return (0);
}

int
chainfs_sync(void)
{
	int	ret;

	ret = cfs_map_flush();
	if (ret == 0) {
		ret = cfs_file_table_flush();
	}
	if (ret == 0 && cfs->disk != NULL &&
	    bio_flush(cfs->disk) != BIO_STATUS_OK) {
		ret = -API_ERR_IO;
	}
	return (ret);
}

int
chainfs_init(disk_t *disk)
{
	chainfs_superblock_t	*sb;
	u64			ft_bytes;
	u64			ft_dirty_bytes;
	u32			spc;

	if (!disk) {
		drivers_log("ChainFS: init failed, disk is NULL\n");
		return (-1);
	}
	if (disk->sector_size == 0 ||
	    CHAINFS_CLUSTER_SIZE % disk->sector_size != 0) {
		drivers_log("ChainFS: sector size %u does not divide %u\n",
		    disk->sector_size, CHAINFS_CLUSTER_SIZE);
		return (-1);
	}
	spc = CHAINFS_CLUSTER_SIZE / disk->sector_size;

	cfs->disk = disk;
	cfs->sectors_per_cluster = spc;
	cfs->entries_per_cluster =
	    CHAINFS_CLUSTER_SIZE / sizeof(chainfs_file_entry_t);
	cfs_map_invalidate();
	drivers_log("ChainFS: Initializing... "
	    "(ctx at %p, disk: %s)\n",
	    cfs, disk ? disk->name : "NULL");

	if (cfs_cluster_read(0, cfs->sector_buffer) != BIO_STATUS_OK) {
		drivers_log("ChainFS: superblock read failed\n");
		return (-1);
	}

	sb = (chainfs_superblock_t *)cfs->sector_buffer;

	if (sb->magic != CHAINFS_MAGIC) {
		drivers_log("ChainFS: Invalid magic number "
		    "0x%x, expected 0x%x\n",
		    sb->magic, CHAINFS_MAGIC);
		return (-1);
	}

	cfs->superblock = *sb;

	cfs->data_area_start = 1 +
	    cfs->superblock.file_table_block_count +
	    cfs->superblock.block_map_block_count;

	cfs->alloc_hint = 0;
	cfs_map_invalidate();

	/*
	 * Load the whole file table into a writable cache so metadata lookups
	 * (find_in_directory, list_dir, find_free_file_entry) never re-read the
	 * disk per cluster.  A per-cluster dirty byte flushes only clusters that
	 * changed.
	 */
	ft_bytes = (u64)cfs->superblock.file_table_block_count *
	    CHAINFS_CLUSTER_SIZE;
	ft_dirty_bytes = cfs->superblock.file_table_block_count;
	cfs->file_table = kmem_alloc((u32)ft_bytes);
	cfs->file_table_dirty = kmem_alloc((u32)ft_dirty_bytes);
	if (cfs->file_table == NULL || cfs->file_table_dirty == NULL) {
		if (cfs == &g_chainfs) {
			g_chainfs_phys = 0;
		}
		return (-API_ERR_NO_MEMORY);
	}
	memset(cfs->file_table_dirty, 0, (u32)ft_dirty_bytes);
	if (cfs_sectors_read(1, cfs->superblock.file_table_block_count,
	    cfs->file_table) != BIO_STATUS_OK) {
		drivers_log("ChainFS: file table load failed\n");
		return (-API_ERR_IO);
	}

	if (cfs == &g_chainfs) {
		g_chainfs_phys = pmap_extract((u64)&g_chainfs);
		drivers_log("[CHAINFS] g_chainfs phys=%p\n",
		    (void *)g_chainfs_phys);
	}

	drivers_log("ChainFS: Initialized successfully\n");
	drivers_log("  Total clusters: %u\n",
	    cfs->superblock.block_count);
	drivers_log("  File table clusters: %u\n",
	    cfs->superblock.file_table_block_count);
	drivers_log("  Block map clusters: %u\n",
	    cfs->superblock.block_map_block_count);
	drivers_log("  Data area start: %u\n",
	    cfs->data_area_start);
	drivers_log("  Root directory block: %u\n",
	    cfs->superblock.root_dir_block);
	drivers_log("  Sectors per cluster: %u\n", spc);

	return (0);
}

int
chainfs_probe_sector(const void *sector)
{
	const chainfs_superblock_t	*sb;

	if (sector == NULL) {
		return (-1);
	}
	sb = (const chainfs_superblock_t *)sector;
	if (sb->magic != CHAINFS_MAGIC) {
		return (-1);
	}
	if (sb->block_count < 8) {
		return (-1);
	}
	if (sb->file_table_block_count == 0 ||
	    sb->block_map_block_count == 0) {
		return (-1);
	}
	if (1 + sb->file_table_block_count + sb->block_map_block_count >=
	    sb->block_count) {
		return (-1);
	}
	return (0);
}

/*
 * Fill `count` contiguous CLUSTERS starting at cluster index `cluster` with
 * either a zero pattern or the CHAINFS_CLUSTER_SIZE byte pattern in `pattern`.
 */
static int
cfs_fill_range(disk_t *disk, u64 cluster, u64 count, const u8 *pattern)
{
	u8	*buf;
	u32	spc;
	u32	batch;
	u32	chunk;
	u32	i;
	u64	lba;

	if (count == 0) {
		return (BIO_STATUS_OK);
	}
	if (disk == NULL || disk->sector_size == 0) {
		return (BIO_STATUS_NODEV);
	}
	spc = CHAINFS_CLUSTER_SIZE / disk->sector_size;
	batch = disk->max_io_sectors;
	if (batch > CFS_FORMAT_BATCH) {
		batch = CFS_FORMAT_BATCH;
	}
	if (batch == 0) {
		batch = 1;
	}
	buf = kmem_alloc(batch * CHAINFS_CLUSTER_SIZE);
	while (buf == NULL && batch > 1) {
		batch /= 2;
		buf = kmem_alloc(batch * CHAINFS_CLUSTER_SIZE);
	}
	if (buf == NULL) {
		return (BIO_STATUS_NOMEM);
	}
	for (i = 0; i < batch; i++) {
		if (pattern != NULL) {
			memcpy(buf + (u64)i * CHAINFS_CLUSTER_SIZE, pattern,
			    CHAINFS_CLUSTER_SIZE);
		} else {
			memset(buf + (u64)i * CHAINFS_CLUSTER_SIZE, 0,
			    CHAINFS_CLUSTER_SIZE);
		}
	}
	lba = cluster * spc;
	while (count > 0) {
		int	error;

		chunk = count > batch ? batch : (u32)count;
		error = bio_write(disk, lba, (u32)((u64)chunk * spc), buf);
		if (error != BIO_STATUS_OK) {
			kmem_free(buf);
			return (error);
		}
		lba += (u64)chunk * spc;
		count -= chunk;
	}
	kmem_free(buf);
	return (BIO_STATUS_OK);
}

int
chainfs_format_disk(disk_t *disk, u64 total_blocks, u32 max_files)
{
	u32	entries_per_block, file_table_blocks;
	u32	data_blocks, map_entries_per_block;
	u32	block_map_blocks;
	chainfs_superblock_t	sb;
	chainfs_file_entry_t	*entries;
	u32	*block_map;
	u8	*buffer;
	u32	blocks;
	u32	spc;
	u32	i;
	int	error;

	if (disk == NULL) {
		drivers_log("ChainFS: format failed, disk is NULL\n");
		return (-1);
	}
	if (disk->sector_size == 0 ||
	    CHAINFS_CLUSTER_SIZE % disk->sector_size != 0) {
		drivers_log("ChainFS: %s sector size %u unsupported\n",
		    disk->name, disk->sector_size);
		return (-1);
	}
	spc = CHAINFS_CLUSTER_SIZE / disk->sector_size;
	if ((disk->flags & DISK_F_READONLY) != 0) {
		drivers_log("ChainFS: %s is read-only\n", disk->name);
		return (-1);
	}
	if (total_blocks == 0 ||
	    total_blocks > disk->total_sectors / spc) {
		total_blocks = disk->total_sectors / spc;
	}
	if (total_blocks > 0xFFFFFFFFULL) {
		total_blocks = 0xFFFFFFFFULL;
	}
	blocks = (u32)total_blocks;
	if (max_files == 0) {
		max_files = CHAINFS_BOOT_MAX_FILES;
	}
	if (blocks < 8) {
		drivers_log("ChainFS: format failed, invalid params "
		    "blocks=%u files=%u\n", blocks, max_files);
		return (-1);
	}

	entries_per_block =
	    CHAINFS_CLUSTER_SIZE / sizeof(chainfs_file_entry_t);
	file_table_blocks =
	    (max_files + entries_per_block - 1) / entries_per_block;
	if (file_table_blocks >= (blocks - 2)) {
		drivers_log("ChainFS: format failed, file table too "
		    "large (%u blocks)\n", file_table_blocks);
		return (-1);
	}

	data_blocks = blocks - 1 - file_table_blocks;
	map_entries_per_block = CHAINFS_CLUSTER_SIZE / sizeof(u32);
	block_map_blocks =
	    (data_blocks + map_entries_per_block - 1) /
	    map_entries_per_block;
	if (1 + file_table_blocks + block_map_blocks >= blocks) {
		drivers_log("ChainFS: format failed, no data area left\n");
		return (-1);
	}

	buffer = kmem_alloc(CHAINFS_CLUSTER_SIZE);
	if (buffer == NULL) {
		return (-1);
	}

	drivers_log("ChainFS: formatting %s with %u blocks, %u max files\n",
	    disk->name, blocks, max_files);

	memset(&sb, 0, sizeof(sb));
	sb.magic = CHAINFS_MAGIC;
	sb.block_count = blocks;
	sb.file_table_block_count = file_table_blocks;
	sb.block_map_block_count = block_map_blocks;
	sb.total_files = max_files;
	sb.root_dir_block = 0;

	memset(buffer, 0, CHAINFS_CLUSTER_SIZE);
	*((chainfs_superblock_t *)buffer) = sb;
	error = bio_write(disk, 0, spc, buffer);
	if (error != BIO_STATUS_OK) {
		goto fail;
	}

	memset(buffer, 0, CHAINFS_CLUSTER_SIZE);
	entries = (chainfs_file_entry_t *)buffer;
	entries[0].status = 1;
	entries[0].type = CHAINFS_TYPE_DIR;
	entries[0].name[0] = '/';
	entries[0].name[1] = 0;
	entries[0].size = 0;
	entries[0].start_block = CHAINFS_EOF_MARKER;
	entries[0].parent_block = 0xFFFFFFFF;
	entries[0].inode = 1;
	entries[0].nlink = 1;
	entries[0].mode = POSIX_S_IFDIR | 0755;
	error = bio_write(disk, spc, spc, buffer);
	if (error != BIO_STATUS_OK) {
		goto fail;
	}

	error = cfs_fill_range(disk, 2, file_table_blocks - 1, NULL);
	if (error != BIO_STATUS_OK) {
		goto fail;
	}

	memset(buffer, 0, CHAINFS_CLUSTER_SIZE);
	block_map = (u32 *)buffer;
	for (i = 0; i < map_entries_per_block; i++) {
		block_map[i] = CHAINFS_FREE_BLOCK;
	}
	error = cfs_fill_range(disk, 1 + file_table_blocks, block_map_blocks,
	    buffer);
	if (error != BIO_STATUS_OK) {
		goto fail;
	}

	kmem_free(buffer);
	if ((disk->flags & DISK_F_NO_FLUSH) == 0) {
		(void)bio_flush(disk);
	}
	drivers_log("ChainFS: format of %s complete\n", disk->name);
	return (0);

fail:
	kmem_free(buffer);
	drivers_log("ChainFS: format of %s failed: %s\n", disk->name,
	    bio_status_name(error));
	return (-1);
}

int
chainfs_format(u32 total_blocks, u32 max_files)
{
	if (cfs->disk == NULL) {
		drivers_log("ChainFS: format failed, disk is NULL\n");
		return (-1);
	}
	if (chainfs_format_disk(cfs->disk, total_blocks, max_files) != 0) {
		return (-1);
	}
	return (chainfs_init(cfs->disk));
}

static chainfs_file_entry_t *
cfs_entry_at(u32 i)
{
	u32	cluster;
	u32	offset;

	cluster = i / cfs->entries_per_cluster;
	offset = i % cfs->entries_per_cluster;
	return ((chainfs_file_entry_t *)(cfs->file_table +
	    (u64)cluster * CHAINFS_CLUSTER_SIZE) + offset);
}

static int
cfs_inode_allocate(u64 *inode)
{
	u64	maximum;
	u32	i, total_slots;

	if (inode == NULL || cfs->file_table == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	total_slots = cfs->superblock.file_table_block_count *
	    cfs->entries_per_cluster;
	if (total_slots > cfs->superblock.total_files) {
		total_slots = cfs->superblock.total_files;
	}
	maximum = 0;
	for (i = 0; i < total_slots; i++) {
		if (cfs_entry_at(i)->status == 1 &&
		    cfs_entry_at(i)->inode > maximum) {
			maximum = cfs_entry_at(i)->inode;
		}
	}
	if (maximum == 0xFFFFFFFFFFFFFFFFULL) {
		return (-API_ERR_NO_SPACE);
	}
	*inode = maximum + 1;
	return (0);
}

static int
cfs_inode_sync(const chainfs_file_entry_t *source)
{
	chainfs_file_entry_t	*entry;
	u32			i, total_slots;

	if (source == NULL || source->inode == 0 ||
	    cfs->file_table == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	total_slots = cfs->superblock.file_table_block_count *
	    cfs->entries_per_cluster;
	if (total_slots > cfs->superblock.total_files) {
		total_slots = cfs->superblock.total_files;
	}
	for (i = 0; i < total_slots; i++) {
		entry = cfs_entry_at(i);
		if (entry->status != 1 || entry->inode != source->inode) {
			continue;
		}
		entry->type = source->type;
		entry->flags = source->flags;
		entry->size = source->size;
		entry->start_block = source->start_block;
		entry->nlink = source->nlink;
		entry->mode = source->mode;
		entry->uid = source->uid;
		entry->gid = source->gid;
		entry->atime = source->atime;
		entry->mtime = source->mtime;
		entry->ctime = source->ctime;
		entry->atime_nsec = source->atime_nsec;
		entry->mtime_nsec = source->mtime_nsec;
		entry->ctime_nsec = source->ctime_nsec;
		memcpy(entry->reserved, source->reserved,
		    sizeof(entry->reserved));
		cfs->file_table_dirty[i / cfs->entries_per_cluster] = 1;
	}
	return (0);
}

static int
cfs_entry_initialize(chainfs_file_entry_t *entry, u8 type,
    const char *name, u32 parent)
{
	struct timespec	now;
	u64		inode;
	u32		mode;
	int		ret;

	if (entry == NULL || name == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = cfs_inode_allocate(&inode);
	if (ret != 0) {
		return (ret);
	}
	if (type == CHAINFS_TYPE_DIR) {
		mode = POSIX_S_IFDIR | 0755;
	} else if (type == CHAINFS_TYPE_SYMLINK) {
		mode = POSIX_S_IFLNK | 0777;
	} else if (type == CHAINFS_TYPE_SOCK) {
		mode = POSIX_S_IFSOCK | 0600;
	} else {
		mode = POSIX_S_IFREG | 0644;
	}
	getnanotime(&now);
	memset(entry, 0, sizeof(*entry));
	entry->status = 1;
	entry->type = type;
	strcpy(entry->name, name);
	entry->parent_block = parent;
	entry->start_block = CHAINFS_EOF_MARKER;
	entry->inode = inode;
	entry->nlink = 1;
	entry->mode = mode;
	entry->atime = (s64)now.tv_sec;
	entry->mtime = (s64)now.tv_sec;
	entry->ctime = (s64)now.tv_sec;
	entry->atime_nsec = (u32)now.tv_nsec;
	entry->mtime_nsec = (u32)now.tv_nsec;
	entry->ctime_nsec = (u32)now.tv_nsec;
	return (0);
}

int
chainfs_find_free_file_entry(u32 *entry_block, u32 *entry_offset)
{
	u32			total_slots, i;

	if (cfs->superblock.magic != CHAINFS_MAGIC) {
		return (-API_ERR_IO);
	}
	if (entry_block == NULL || entry_offset == NULL ||
	    cfs->file_table == NULL) {
		return (-API_ERR_BAD_VALUE);
	}

	total_slots = cfs->superblock.file_table_block_count *
	    cfs->entries_per_cluster;
	if (total_slots > cfs->superblock.total_files) {
		total_slots = cfs->superblock.total_files;
	}

	for (i = 0; i < total_slots; i++) {
		if (cfs_entry_at(i)->status == 0) {
			*entry_block = 1 + i / cfs->entries_per_cluster;
			*entry_offset = i % cfs->entries_per_cluster;
			return (0);
		}
	}

	return (-API_ERR_NO_SPACE);
}

int
chainfs_read_block_map_entry(u32 block_index, u32 *next_block)
{
	const u32	*map_entries;
	u32		entries_per_block, map_block, map_offset;
	int		ret;

	if (next_block == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	entries_per_block = CHAINFS_CLUSTER_SIZE / sizeof(u32);
	map_block = block_index / entries_per_block;
	map_offset = block_index % entries_per_block;

	ret = cfs_map_load(map_block);
	if (ret != 0) {
		return (ret);
	}

	map_entries = (const u32 *)cfs->map_buffer;
	*next_block = map_entries[map_offset];

	return (0);
}

int
chainfs_write_block_map_entry(u32 block_index, u32 next_block)
{
	u32	*map_entries;
	u32	entries_per_block, map_block, map_offset;
	int	ret;

	entries_per_block = CHAINFS_CLUSTER_SIZE / sizeof(u32);
	map_block = block_index / entries_per_block;
	map_offset = block_index % entries_per_block;

	ret = cfs_map_load(map_block);
	if (ret != 0) {
		return (ret);
	}

	map_entries = (u32 *)cfs->map_buffer;
	map_entries[map_offset] = next_block;
	cfs->map_dirty = 1;

	return (0);
}

int
chainfs_find_free_blocks(u32 count, u32 *blocks)
{
	u32	found, total_data_blocks;
	u32	i, next_block, scanned;

	if (blocks == NULL || count == 0) {
		return (-API_ERR_BAD_VALUE);
	}
	found = 0;
	if (cfs->superblock.block_count <= cfs->data_area_start) {
		return (-API_ERR_NO_SPACE);
	}
	total_data_blocks = cfs->superblock.block_count -
	    cfs->data_area_start;
	if (cfs->alloc_hint >= total_data_blocks) {
		cfs->alloc_hint = 0;
	}

	scanned = 0;
	i = cfs->alloc_hint;
	while (scanned < total_data_blocks && found < count) {
		if (chainfs_read_block_map_entry(i, &next_block) == 0 &&
		    next_block == CHAINFS_FREE_BLOCK) {
			blocks[found++] = i;
		}
		scanned++;
		i++;
		if (i >= total_data_blocks) {
			i = 0;
		}
	}
	cfs->alloc_hint = i;

	return (found == count) ? 0 : -API_ERR_NO_SPACE;
}

void
chainfs_free_block_chain(u32 start_block)
{
	u32	current_block, next_block;
	u32	total_data_blocks, walked;

	current_block = start_block;
	cfs->seek_entry_block = CHAINFS_MAP_NONE;
	total_data_blocks = cfs->superblock.block_count -
	    cfs->data_area_start;
	walked = 0;

	while (current_block != CHAINFS_EOF_MARKER) {
		if (walked++ >= total_data_blocks) {
			/* Corrupt cyclic chain: stop instead of looping forever. */
			break;
		}
		if (chainfs_read_block_map_entry(current_block,
		    &next_block) != 0) {
			break;
		}

		chainfs_write_block_map_entry(current_block,
		    CHAINFS_FREE_BLOCK);
		current_block = next_block;
	}
}

int
chainfs_read_file(const char *filename, u8 *buffer, u32 buffer_size,
    u32 *bytes_read)
{
	chainfs_file_entry_t	entry;
	u32			entry_block, entry_offset;
	u32			remaining, copied, current_block;
	u32			real_sector, to_copy, next_block;
	u32			run, full, last_block;
	int			ret;

	ret = chainfs_resolve_path(filename, &entry, &entry_block,
	    &entry_offset);
	if (ret != 0) {
		drivers_log("ChainFS: File '%s' not found\n",
		    filename);
		return (ret);
	}
	if (entry.type == CHAINFS_TYPE_DIR) {
		return (-API_ERR_IS_DIR);
	}

	if (buffer == NULL || bytes_read == NULL) {
		return (-API_ERR_BAD_VALUE);
	}

	remaining = entry.size;
	if (remaining > buffer_size) {
		remaining = buffer_size;
	}
	copied = 0;
	current_block = entry.start_block;

	while (remaining > 0 && current_block != CHAINFS_EOF_MARKER) {
		run = 1;
		last_block = current_block;
		while ((u64)run * CHAINFS_CLUSTER_SIZE < remaining) {
			if (chainfs_read_block_map_entry(last_block,
			    &next_block) != 0) {
				return (-API_ERR_IO);
			}
			if (next_block == CHAINFS_EOF_MARKER ||
			    next_block != last_block + 1) {
				break;
			}
			last_block = next_block;
			run++;
		}

		real_sector = cfs->data_area_start + current_block;
		full = remaining / CHAINFS_CLUSTER_SIZE;
		if (full > run) {
			full = run;
		}
		if (full > 0) {
			if (cfs_sectors_read(real_sector, full,
			    buffer + copied) != BIO_STATUS_OK) {
				return (-API_ERR_IO);
			}
			copied += full * CHAINFS_CLUSTER_SIZE;
			remaining -= full * CHAINFS_CLUSTER_SIZE;
		}
		if (full < run && remaining > 0) {
			if (cfs_sector_read(real_sector + full,
			    cfs->sector_buffer) != BIO_STATUS_OK) {
				return (-API_ERR_IO);
			}
			to_copy = remaining;
			memcpy(buffer + copied, cfs->sector_buffer,
			    to_copy);
			copied += to_copy;
			remaining -= to_copy;
			full++;
		}
		if (remaining == 0) {
			break;
		}

		last_block = current_block + (full - 1);
		if (chainfs_read_block_map_entry(last_block,
		    &next_block) != 0) {
			return (-API_ERR_IO);
		}
		current_block = next_block;
	}

	*bytes_read = copied;
	/*drivers_log("ChainFS: Read %u bytes from '%s'\n",
	    copied, filename);*/
	return (0);
}

int
chainfs_truncate(const char *filename, u64 size)
{
	chainfs_file_entry_t	entry;
	struct timespec		now;
	u32			*blocks;
	u32			entry_block, entry_offset;
	u32			old_blocks, new_blocks, added;
	u32			current, next, tail, i, zero_start;
	u64			block_count;
	int			ret;

	if (cfs->superblock.magic != CHAINFS_MAGIC) {
		return (-API_ERR_IO);
	}
	if (filename == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	block_count = (size + CHAINFS_CLUSTER_SIZE - 1) /
	    CHAINFS_CLUSTER_SIZE;
	if (block_count == 0) {
		block_count = 1;
	}
	if (block_count > 0xFFFFFFFFULL) {
		return (-API_ERR_FILE_TOO_BIG);
	}
	ret = chainfs_resolve_path(filename, &entry, &entry_block,
	    &entry_offset);
	if (ret != 0) {
		return (ret);
	}
	if (entry.type != CHAINFS_TYPE_FILE) {
		return (entry.type == CHAINFS_TYPE_DIR ?
		    -API_ERR_IS_DIR : -API_ERR_BAD_VALUE);
	}
	if (entry.size == size) {
		return (0);
	}
	old_blocks = (u32)((entry.size + CHAINFS_CLUSTER_SIZE - 1) /
	    CHAINFS_CLUSTER_SIZE);
	if (old_blocks == 0) {
		old_blocks = 1;
	}
	new_blocks = (u32)block_count;
	current = entry.start_block;
	if (current == CHAINFS_EOF_MARKER) {
		return (-API_ERR_IO);
	}

	if (new_blocks < old_blocks) {
		ret = cfs_seek_block(entry_block, entry_offset,
		    entry.start_block, new_blocks - 1, &current);
		if (ret != 0) {
			return (ret);
		}
		ret = chainfs_read_block_map_entry(current, &tail);
		if (ret != 0) {
			return (ret);
		}
		ret = chainfs_write_block_map_entry(current,
		    CHAINFS_EOF_MARKER);
		if (ret != 0) {
			return (ret);
		}
		if (tail != CHAINFS_EOF_MARKER) {
			chainfs_free_block_chain(tail);
		}
	} else if (new_blocks > old_blocks) {
		added = new_blocks - old_blocks;
		if (added > 0xFFFFFFFFU / sizeof(u32)) {
			return (-API_ERR_FILE_TOO_BIG);
		}
		blocks = kmem_alloc(added * sizeof(u32));
		if (blocks == NULL) {
			return (-API_ERR_NO_MEMORY);
		}
		ret = chainfs_find_free_blocks(added, blocks);
		if (ret != 0) {
			kmem_free(blocks);
			return (ret);
		}
		memset(cfs->sector_buffer, 0, CHAINFS_CLUSTER_SIZE);
		for (i = 0; i < added; i++) {
			if (cfs_sector_write(cfs->data_area_start + blocks[i],
			    cfs->sector_buffer) != BIO_STATUS_OK) {
				kmem_free(blocks);
				return (-API_ERR_IO);
			}
		}
		ret = cfs_seek_block(entry_block, entry_offset,
		    entry.start_block, old_blocks - 1, &current);
		if (ret == 0) {
			ret = chainfs_write_block_map_entry(current, blocks[0]);
		}
		for (i = 0; ret == 0 && i < added; i++) {
			next = i + 1 < added ? blocks[i + 1] :
			    CHAINFS_EOF_MARKER;
			ret = chainfs_write_block_map_entry(blocks[i], next);
		}
		kmem_free(blocks);
		if (ret != 0) {
			return (ret);
		}
	}

	zero_start = (u32)(size % CHAINFS_CLUSTER_SIZE);
	if (zero_start != 0 || size == 0) {
		ret = cfs_seek_block(entry_block, entry_offset,
		    entry.start_block, new_blocks - 1, &current);
		if (ret != 0) {
			return (ret);
		}
		if (cfs_sector_read(cfs->data_area_start + current,
		    cfs->sector_buffer) != BIO_STATUS_OK) {
			return (-API_ERR_IO);
		}
		memset(cfs->sector_buffer + zero_start, 0,
		    CHAINFS_CLUSTER_SIZE - zero_start);
		if (cfs_sector_write(cfs->data_area_start + current,
		    cfs->sector_buffer) != BIO_STATUS_OK) {
			return (-API_ERR_IO);
		}
	}
	entry.size = size;
	getnanotime(&now);
	entry.mtime = (s64)now.tv_sec;
	entry.ctime = (s64)now.tv_sec;
	entry.mtime_nsec = (u32)now.tv_nsec;
	entry.ctime_nsec = (u32)now.tv_nsec;
	ret = cfs_inode_sync(&entry);
	if (ret != 0) {
		return (ret);
	}
	cfs->seek_entry_block = CHAINFS_MAP_NONE;
	return (cfs_flush_metadata());
}

static int
cfs_seek_block(u32 entry_block, u32 entry_offset, u32 start_block,
    u32 block_index, u32 *out_block)
{
	u32	current, next, walked;

	if (out_block == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	current = start_block;
	walked = 0;
	if (cfs->seek_entry_block == entry_block &&
	    cfs->seek_entry_offset == entry_offset &&
	    cfs->seek_block_index <= block_index) {
		current = cfs->seek_block;
		walked = cfs->seek_block_index;
	}
	while (walked < block_index) {
		if (current == CHAINFS_EOF_MARKER) {
			return (-API_ERR_BAD_VALUE);
		}
		if (chainfs_read_block_map_entry(current, &next) != 0) {
			return (-API_ERR_IO);
		}
		current = next;
		walked++;
	}
	if (current == CHAINFS_EOF_MARKER) {
		return (-API_ERR_BAD_VALUE);
	}
	cfs->seek_entry_block = entry_block;
	cfs->seek_entry_offset = entry_offset;
	cfs->seek_block_index = walked;
	cfs->seek_block = current;
	*out_block = current;
	return (0);
}

int
chainfs_write_file_range(const char *filename, const u8 *data, u32 size,
    u32 offset)
{
	chainfs_file_entry_t	entry;
	struct timespec		now;
	u32			entry_block, entry_offset;
	u32			block_index, intra, current_block;
	u32			remaining, done, run, chunk, next_block;
	u32			real_sector, last_block;
	int			ret;

	if (cfs->superblock.magic != CHAINFS_MAGIC) {
		return (-API_ERR_IO);
	}
	if (filename == NULL || (data == NULL && size != 0)) {
		return (-API_ERR_BAD_VALUE);
	}
	if (size == 0) {
		return (0);
	}

	ret = chainfs_resolve_path(filename, &entry, &entry_block,
	    &entry_offset);
	if (ret != 0) {
		return (ret);
	}
	if (entry.type == CHAINFS_TYPE_DIR) {
		return (-API_ERR_IS_DIR);
	}
	if (offset >= entry.size || size > entry.size - offset) {
		return (-API_ERR_BAD_VALUE);
	}

	block_index = offset / CHAINFS_CLUSTER_SIZE;
	intra = offset % CHAINFS_CLUSTER_SIZE;
	ret = cfs_seek_block(entry_block, entry_offset, entry.start_block,
	    block_index, &current_block);
	if (ret != 0) {
		return (ret);
	}

	remaining = size;
	done = 0;

	if (intra != 0) {
		real_sector = cfs->data_area_start + current_block;
		if (cfs_sector_read(real_sector, cfs->sector_buffer) !=
		    BIO_STATUS_OK) {
			return (-API_ERR_IO);
		}
		chunk = CHAINFS_CLUSTER_SIZE - intra;
		if (chunk > remaining) {
			chunk = remaining;
		}
		memcpy(cfs->sector_buffer + intra, data, chunk);
		if (cfs_sector_write(real_sector, cfs->sector_buffer) !=
		    BIO_STATUS_OK) {
			return (-API_ERR_IO);
		}
		done += chunk;
		remaining -= chunk;
		if (remaining == 0) {
			goto complete;
		}
		if (chainfs_read_block_map_entry(current_block,
		    &next_block) != 0) {
			return (-API_ERR_IO);
		}
		current_block = next_block;
		block_index++;
		if (current_block == CHAINFS_EOF_MARKER) {
			return (-API_ERR_BAD_VALUE);
		}
		cfs->seek_block_index = block_index;
		cfs->seek_block = current_block;
	}

	while (remaining > 0) {
		run = 1;
		last_block = current_block;
		while ((u64)run * CHAINFS_CLUSTER_SIZE < remaining) {
			if (chainfs_read_block_map_entry(last_block,
			    &next_block) != 0) {
				return (-API_ERR_IO);
			}
			if (next_block == CHAINFS_EOF_MARKER ||
			    next_block != last_block + 1) {
				break;
			}
			last_block = next_block;
			run++;
		}

		real_sector = cfs->data_area_start + current_block;
		chunk = remaining / CHAINFS_CLUSTER_SIZE;
		if (chunk > run) {
			chunk = run;
		}
		if (chunk > 0) {
			if (cfs_sectors_write(real_sector, chunk,
			    data + done) != BIO_STATUS_OK) {
				return (-API_ERR_IO);
			}
			done += chunk * CHAINFS_CLUSTER_SIZE;
			remaining -= chunk * CHAINFS_CLUSTER_SIZE;
		}
		if (chunk < run && remaining > 0) {
			if (cfs_sector_read(real_sector + chunk,
			    cfs->sector_buffer) != BIO_STATUS_OK) {
				return (-API_ERR_IO);
			}
			memcpy(cfs->sector_buffer, data + done, remaining);
			if (cfs_sector_write(real_sector + chunk,
			    cfs->sector_buffer) != BIO_STATUS_OK) {
				return (-API_ERR_IO);
			}
			done += remaining;
			remaining = 0;
			chunk++;
		}

		block_index += chunk;
		last_block = current_block + (chunk - 1);
		if (remaining == 0) {
			cfs->seek_block_index = block_index - 1;
			cfs->seek_block = last_block;
			break;
		}
		if (chainfs_read_block_map_entry(last_block,
		    &next_block) != 0) {
			return (-API_ERR_IO);
		}
		if (next_block == CHAINFS_EOF_MARKER) {
			return (-API_ERR_BAD_VALUE);
		}
		current_block = next_block;
		cfs->seek_block_index = block_index;
		cfs->seek_block = current_block;
	}

complete:
	getnanotime(&now);
	entry.mtime = (s64)now.tv_sec;
	entry.ctime = (s64)now.tv_sec;
	entry.mtime_nsec = (u32)now.tv_nsec;
	entry.ctime_nsec = (u32)now.tv_nsec;
	ret = cfs_inode_sync(&entry);
	if (ret != 0) {
		return (ret);
	}
	return (cfs_flush_metadata());
}

int
chainfs_read_file_range(const char *filename, u8 *buffer,
    u32 buffer_size, u32 offset, u32 *bytes_read)
{
	chainfs_file_entry_t	entry;
	u32			entry_block, entry_offset;
	u32			remaining, block_index, intra_offset;
	u32			current_block, copied, real_sector;
	u32			to_copy, next_block, run, last_block;
	int			ret;

	if (bytes_read == NULL || buffer == NULL) {
		return (-API_ERR_BAD_VALUE);
	}

	ret = chainfs_resolve_path(filename, &entry, &entry_block,
	    &entry_offset);
	if (ret != 0) {
		return (ret);
	}
	if (entry.type == CHAINFS_TYPE_DIR) {
		return (-API_ERR_IS_DIR);
	}

	if (offset >= entry.size) {
		*bytes_read = 0;
		return (0);
	}

	remaining = entry.size - offset;
	if (remaining > buffer_size) {
		remaining = buffer_size;
	}

	block_index = offset / CHAINFS_CLUSTER_SIZE;
	intra_offset = offset % CHAINFS_CLUSTER_SIZE;

	ret = cfs_seek_block(entry_block, entry_offset, entry.start_block,
	    block_index, &current_block);
	if (ret != 0) {
		return (-API_ERR_IO);
	}

	copied = 0;
	if (intra_offset != 0) {
		real_sector = cfs->data_area_start + current_block;
		if (cfs_sector_read(real_sector,
		    cfs->sector_buffer) != BIO_STATUS_OK) {
			return (-API_ERR_IO);
		}

		to_copy = CHAINFS_CLUSTER_SIZE - intra_offset;
		if (to_copy > remaining) {
			to_copy = remaining;
		}

		memcpy(buffer + copied, cfs->sector_buffer + intra_offset,
		    to_copy);

		copied += to_copy;
		remaining -= to_copy;
		intra_offset = 0;
		if (remaining == 0) {
			goto complete;
		}
		if (chainfs_read_block_map_entry(current_block,
		    &next_block) != 0) {
			return (-API_ERR_IO);
		}
		if (next_block == CHAINFS_EOF_MARKER) {
			return (-API_ERR_IO);
		}
		current_block = next_block;
		block_index++;
	}

	while (remaining >= CHAINFS_CLUSTER_SIZE) {
		run = 1;
		last_block = current_block;
		while ((u64)(run + 1) * CHAINFS_CLUSTER_SIZE <= remaining) {
			if (chainfs_read_block_map_entry(last_block,
			    &next_block) != 0) {
				return (-API_ERR_IO);
			}
			if (next_block == CHAINFS_EOF_MARKER ||
			    next_block != last_block + 1) {
				break;
			}
			last_block = next_block;
			run++;
		}
		real_sector = cfs->data_area_start + current_block;
		if (cfs_sectors_read(real_sector, run, buffer + copied) !=
		    BIO_STATUS_OK) {
			return (-API_ERR_IO);
		}
		to_copy = run * CHAINFS_CLUSTER_SIZE;
		copied += to_copy;
		remaining -= to_copy;
		block_index += run - 1;
		current_block = last_block;
		if (remaining == 0) {
			goto complete;
		}
		if (chainfs_read_block_map_entry(current_block,
		    &next_block) != 0) {
			return (-API_ERR_IO);
		}
		if (next_block == CHAINFS_EOF_MARKER) {
			return (-API_ERR_IO);
		}
		current_block = next_block;
		block_index++;
	}

	if (remaining != 0) {
		real_sector = cfs->data_area_start + current_block;
		if (cfs_sector_read(real_sector,
		    cfs->sector_buffer) != BIO_STATUS_OK) {
			return (-API_ERR_IO);
		}
		memcpy(buffer + copied, cfs->sector_buffer, remaining);
		copied += remaining;
		remaining = 0;
	}

complete:
	/* Record where the walk stopped so the next sequential read of this
	 * file resumes from here instead of re-walking the chain. */
	cfs->seek_entry_block = entry_block;
	cfs->seek_entry_offset = entry_offset;
	cfs->seek_block_index = block_index;
	cfs->seek_block = current_block;

	*bytes_read = copied;
	/*drivers_log("ChainFS: Read %u bytes from '%s' "
	    "(offset %u)\n", copied, filename, offset);*/
	return (0);
}

int
chainfs_split_parent(const char *path, u32 *parent_block, char *leaf_out)
{
	chainfs_file_entry_t	parent_entry;
	char			parent_path[CHAINFS_MAX_PATH];
	const char		*leaf;
	u32			parent_entry_block, parent_entry_offset;
	int			path_len, last_slash, i;
	int			ret;

	if (path == NULL || parent_block == NULL || leaf_out == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	*parent_block = cfs->superblock.root_dir_block;
	leaf = path;

	if (strchr(path, '/') != 0) {
		path_len = strlen(path);
		if (path_len >= (int)sizeof(parent_path)) {
			return (-API_ERR_TOO_BIG);
		}
		last_slash = -1;
		if (path[0] == '/') {
			last_slash = 0;
		}
		for (i = path_len - 1; i > 0; i--) {
			if (path[i] == '/') {
				last_slash = i;
				break;
			}
		}
		if (last_slash == 0) {
			*parent_block = cfs->superblock.root_dir_block;
			leaf = path + 1;
		} else if (last_slash > 0) {
			for (i = 0; i < last_slash; i++) {
				parent_path[i] = path[i];
			}
			parent_path[last_slash] = 0;
			leaf = path + last_slash + 1;

			ret = chainfs_resolve_path(parent_path,
			    &parent_entry, &parent_entry_block,
			    &parent_entry_offset);
			if (ret != 0) {
				drivers_log("ChainFS: Parent directory "
				    "not found: %s\n", parent_path);
				return (ret);
			}
			if (parent_entry.type != CHAINFS_TYPE_DIR) {
				drivers_log("ChainFS: Parent is not "
				    "a directory: %s\n", parent_path);
				return (-API_ERR_NOT_DIR);
			}
			*parent_block = (parent_entry_block - 1) *
			    ENTRIES_PER_BLOCK + parent_entry_offset;
		}
	}
	if (leaf[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	if (strlen(leaf) > CHAINFS_MAX_FILENAME) {
		return (-API_ERR_TOO_BIG);
	}
	strcpy(leaf_out, leaf);
	return (0);
}

int
chainfs_write_file(const char *filename, const u8 *data, u32 size,
    u32 alloc_size)
{
	chainfs_file_entry_t	entry, updated;
	chainfs_file_entry_t	*slot;
	struct timespec		now;
	u32			entry_block, entry_offset;
	u32			parent_block, blocks_needed;
	u32			*allocated_blocks, remaining, data_offset;
	u32			real_sector, next_block, to_copy;
	u32			old_start, index, i, j, run, full;
	char			file_name[CHAINFS_MAX_FILENAME + 1];
	int			file_exists, ret;

	if (cfs->superblock.magic != CHAINFS_MAGIC) {
		drivers_log("ChainFS: write failed, filesystem "
		    "not initialized\n");
		return (-API_ERR_IO);
	}
	if (!filename || (!data && size != 0)) {
		return (-API_ERR_BAD_VALUE);
	}
	if (alloc_size < size) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = chainfs_resolve_path(filename, &entry, &entry_block,
	    &entry_offset);
	file_exists = (ret == 0);

	ret = chainfs_split_parent(filename, &parent_block, file_name);
	if (ret != 0) {
		return (ret);
	}

	if (file_exists) {
		if (entry.type != CHAINFS_TYPE_FILE) {
			return (entry.type == CHAINFS_TYPE_DIR ?
			    -API_ERR_IS_DIR : -API_ERR_BAD_VALUE);
		}
	} else {
		ret = chainfs_find_free_file_entry(&entry_block,
		    &entry_offset);
		if (ret == -API_ERR_IO) {
			drivers_log("ChainFS: Filesystem not "
			    "initialized!\n");
			return (ret);
		} else if (ret != 0) {
			drivers_log("ChainFS: No free file entries "
			    "(disk full or too many files)\n");
			return (ret);
		}
	}
	old_start = file_exists ? entry.start_block : CHAINFS_EOF_MARKER;

	blocks_needed = (alloc_size + CHAINFS_CLUSTER_SIZE - 1) /
	    CHAINFS_CLUSTER_SIZE;
	if (blocks_needed == 0) {
		blocks_needed = 1;
	}

	allocated_blocks = (u32 *)kmem_alloc(
	    blocks_needed * sizeof(u32));
	if (!allocated_blocks) {
		drivers_log("ChainFS: Memory allocation failed\n");
		return (-API_ERR_NO_MEMORY);
	}

	if (chainfs_find_free_blocks(blocks_needed,
	    allocated_blocks) != 0) {
		drivers_log("ChainFS: Not enough free blocks\n");
		kmem_free(allocated_blocks);
		return (-API_ERR_NO_SPACE);
	}

	remaining = size;
	data_offset = 0;

	i = 0;
	while (i < blocks_needed) {
		run = 1;
		while (i + run < blocks_needed &&
		    allocated_blocks[i + run] ==
		    allocated_blocks[i + run - 1] + 1) {
			run++;
		}

		full = remaining / CHAINFS_CLUSTER_SIZE;
		if (full > run) {
			full = run;
		}
		real_sector = cfs->data_area_start + allocated_blocks[i];
		if (full > 0) {
			if (cfs_sectors_write(real_sector, full,
			    data + data_offset) != BIO_STATUS_OK) {
				kmem_free(allocated_blocks);
				return (-API_ERR_IO);
			}
			data_offset += full * CHAINFS_CLUSTER_SIZE;
			remaining -= full * CHAINFS_CLUSTER_SIZE;
		}
		if (full < run) {
			for (j = 0; j < CHAINFS_CLUSTER_SIZE; j++) {
				cfs->sector_buffer[j] = 0;
			}
			to_copy = remaining;
			if (to_copy > CHAINFS_CLUSTER_SIZE) {
				to_copy = CHAINFS_CLUSTER_SIZE;
			}
			if (to_copy > 0) {
				memcpy(cfs->sector_buffer,
				    data + data_offset, to_copy);
			}
			if (cfs_sector_write(real_sector + full,
			    cfs->sector_buffer) != BIO_STATUS_OK) {
				kmem_free(allocated_blocks);
				return (-API_ERR_IO);
			}
			data_offset += to_copy;
			remaining -= to_copy;
			full++;
		}

		for (j = 0; j < full; j++) {
			next_block = (i + j + 1 < blocks_needed) ?
			    allocated_blocks[i + j + 1] :
			    CHAINFS_EOF_MARKER;
			chainfs_write_block_map_entry(
			    allocated_blocks[i + j], next_block);
		}
		i += full;
	}
	if (cfs_flush_metadata() != 0) {
		kmem_free(allocated_blocks);
		return (-API_ERR_IO);
	}

	index = (entry_block - 1) * cfs->entries_per_cluster +
	    entry_offset;
	slot = cfs_entry_at(index);
	if (!file_exists) {
		ret = cfs_entry_initialize(slot, CHAINFS_TYPE_FILE,
		    file_name, parent_block);
		if (ret != 0) {
			kmem_free(allocated_blocks);
			return (ret);
		}
	}
	updated = *slot;
	updated.size = alloc_size;
	updated.start_block = allocated_blocks[0];
	getnanotime(&now);
	updated.mtime = (s64)now.tv_sec;
	updated.ctime = (s64)now.tv_sec;
	updated.mtime_nsec = (u32)now.tv_nsec;
	updated.ctime_nsec = (u32)now.tv_nsec;
	ret = cfs_inode_sync(&updated);
	if (ret == 0) {
		ret = cfs_file_table_flush();
	}

	kmem_free(allocated_blocks);
	if (ret != 0) {
		return (ret);
	}
	if (old_start != CHAINFS_EOF_MARKER) {
		chainfs_free_block_chain(old_start);
	}
	cfs->seek_entry_block = CHAINFS_MAP_NONE;
	ret = cfs_flush_metadata();

	/*drivers_log("ChainFS: Wrote %u bytes to '%s' using "
	    "%u blocks\n", size, filename, blocks_needed);*/
	return (ret);
}
int
chainfs_symlink(const char *target, const char *linkpath)
{
	chainfs_file_entry_t	entry, new_entry;
	u32			entry_block, entry_offset;
	u32			parent_block;
	u32			i, index;
	u32			target_len;
	char			file_name[CHAINFS_MAX_FILENAME + 1];
	u32			*allocated_blocks;
	u32			blocks_needed, remaining, data_offset;
	u32			to_copy, real_sector, next_block, j;
	int			ret;

	if (cfs->superblock.magic != CHAINFS_MAGIC) {
		return (-API_ERR_IO);
	}
	if (!target || !linkpath) {
		return (-API_ERR_BAD_VALUE);
	}

	target_len = strlen(target);
	if (target_len == 0 || target_len >= CHAINFS_MAX_PATH) {
		return (-API_ERR_BAD_VALUE);
	}

	ret = chainfs_split_parent(linkpath, &parent_block, file_name);
	if (ret != 0) {
		return (ret);
	}
	if (chainfs_find_in_directory(parent_block, file_name,
	    &entry, &entry_block, &entry_offset) == 0) {
		return (-API_ERR_EXISTS);
	}

	ret = chainfs_find_free_file_entry(&entry_block,
	    &entry_offset);
	if (ret != 0) {
		return (ret);
	}
	ret = cfs_entry_initialize(&new_entry, CHAINFS_TYPE_SYMLINK,
	    file_name, parent_block);
	if (ret != 0) {
		return (ret);
	}
	new_entry.size = target_len;

	if (target_len <= sizeof(new_entry.reserved)) {
		for (i = 0; i < target_len; i++) {
			new_entry.reserved[i] = (u8)target[i];
		}
	} else {
		blocks_needed = (target_len + CHAINFS_CLUSTER_SIZE -
		    1) / CHAINFS_CLUSTER_SIZE;

		allocated_blocks = (u32 *)kmem_alloc(
		    blocks_needed * sizeof(u32));
		if (!allocated_blocks) {
			return (-API_ERR_NO_MEMORY);
		}

		if (chainfs_find_free_blocks(blocks_needed,
		    allocated_blocks) != 0) {
			kmem_free(allocated_blocks);
			return (-API_ERR_NO_SPACE);
		}

		remaining = target_len;
		data_offset = 0;

		for (i = 0; i < blocks_needed; i++) {
			for (j = 0; j < CHAINFS_CLUSTER_SIZE; j++) {
				cfs->sector_buffer[j] = 0;
			}

			to_copy = remaining;
			if (to_copy > CHAINFS_CLUSTER_SIZE) {
				to_copy = CHAINFS_CLUSTER_SIZE;
			}

			for (j = 0; j < to_copy; j++) {
				cfs->sector_buffer[j] =
				    (u8)target[data_offset + j];
			}

			real_sector = cfs->data_area_start +
			    allocated_blocks[i];
			if (cfs_sector_write(real_sector,
			    cfs->sector_buffer) != BIO_STATUS_OK) {
				kmem_free(allocated_blocks);
				return (-API_ERR_IO);
			}

			next_block = (i + 1 < blocks_needed) ?
			    allocated_blocks[i + 1] :
			    CHAINFS_EOF_MARKER;
			ret = chainfs_write_block_map_entry(
			    allocated_blocks[i], next_block);
			if (ret != 0) {
				kmem_free(allocated_blocks);
				return (ret);
			}

			remaining -= to_copy;
			data_offset += to_copy;
		}

		new_entry.start_block = allocated_blocks[0];
		kmem_free(allocated_blocks);
	}
	index = (entry_block - 1) * cfs->entries_per_cluster +
	    entry_offset;
	*cfs_entry_at(index) = new_entry;
	cfs->file_table_dirty[entry_block - 1] = 1;
	return (cfs_flush_metadata());
}

int
chainfs_link(const char *oldpath, const char *newpath)
{
	chainfs_file_entry_t	old_entry, existing, new_entry;
	struct timespec		now;
	u32			old_block, old_offset;
	u32			entry_block, entry_offset;
	u32			parent_block, index;
	char			file_name[CHAINFS_MAX_FILENAME + 1];
	int			ret;

	if (cfs->superblock.magic != CHAINFS_MAGIC) {
		return (-API_ERR_IO);
	}
	if (!oldpath || !newpath) {
		return (-API_ERR_BAD_VALUE);
	}

	ret = chainfs_resolve_path(oldpath, &old_entry, &old_block,
	    &old_offset);
	if (ret != 0) {
		return (ret);
	}

	if (old_entry.type == CHAINFS_TYPE_DIR) {
		return (-API_ERR_IS_DIR);
	}

	ret = chainfs_split_parent(newpath, &parent_block, file_name);
	if (ret != 0) {
		return (ret);
	}
	if (chainfs_find_in_directory(parent_block, file_name,
	    &existing, &entry_block, &entry_offset) == 0) {
		return (-API_ERR_EXISTS);
	}

	ret = chainfs_find_free_file_entry(&entry_block,
	    &entry_offset);
	if (ret != 0) {
		return (ret);
	}

	if (old_entry.nlink == 0xFFFFFFFFU) {
		return (-API_ERR_TOO_BIG);
	}
	new_entry = old_entry;
	memset(new_entry.name, 0, sizeof(new_entry.name));
	strcpy(new_entry.name, file_name);
	new_entry.parent_block = parent_block;
	new_entry.nlink++;
	getnanotime(&now);
	new_entry.ctime = (s64)now.tv_sec;
	new_entry.ctime_nsec = (u32)now.tv_nsec;
	index = (entry_block - 1) * cfs->entries_per_cluster +
	    entry_offset;
	*cfs_entry_at(index) = new_entry;
	cfs->file_table_dirty[entry_block - 1] = 1;
	ret = cfs_inode_sync(&new_entry);
	if (ret != 0) {
		cfs_entry_at(index)->status = 0;
		return (ret);
	}
	return (cfs_flush_metadata());
}

int
chainfs_readlink(const char *path, char *buf, u32 bufsize)
{
	chainfs_file_entry_t	entry;
	u32			entry_block, entry_offset;
	u32			to_read;
	u32			bytes_read;
	int			ret;

	ret = chainfs_resolve_path(path, &entry, &entry_block,
	    &entry_offset);
	if (ret != 0) {
		return (ret);
	}

	if (entry.type != CHAINFS_TYPE_SYMLINK) {
		return (-API_ERR_BAD_VALUE);
	}

	if (bufsize == 0) {
		return (-API_ERR_BAD_VALUE);
	}

	if (entry.size <= sizeof(entry.reserved) && entry.start_block ==
	    CHAINFS_EOF_MARKER) {
		u32	i;
		u32	copy_len;

		copy_len = entry.size;
		if (copy_len >= bufsize) {
			copy_len = bufsize - 1;
		}

		for (i = 0; i < copy_len; i++) {
			buf[i] = (char)entry.reserved[i];
		}
		buf[copy_len] = '\0';
		return ((int)copy_len);
	}

	to_read = entry.size;
	if (to_read >= bufsize) {
		to_read = bufsize - 1;
	}

	bytes_read = 0;
	ret = chainfs_read_file_range(path, (u8 *)buf, to_read,
	    0, &bytes_read);
	if (ret != 0) {
		return (ret);
	}

	buf[bytes_read] = '\0';
	return ((int)bytes_read);
}

int
chainfs_rename(const char *oldpath, const char *newpath)
{
	chainfs_file_entry_t source, source_shared, target, target_shared;
	chainfs_file_entry_t ancestor;
	struct timespec now;
	char leaf[CHAINFS_MAX_FILENAME + 1];
	chainfs_file_entry_t *src, *dst, *node;
	u32 source_block, source_offset, target_block, target_offset;
	u32 parent, source_index, index, slots, walked, old_start;
	int ret, exists;

	if (oldpath == NULL || newpath == NULL || cfs->file_table == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = chainfs_resolve_path(oldpath, &source, &source_block,
	    &source_offset);
	if (ret != 0) {
		return (ret);
	}
	source_index = (source_block - 1) * cfs->entries_per_cluster +
	    source_offset;
	if (source_index == cfs->superblock.root_dir_block) {
		return (-API_ERR_BUSY);
	}
	ret = chainfs_split_parent(newpath, &parent, leaf);
	if (ret != 0) {
		return (ret);
	}
	ret = chainfs_find_in_directory(parent, leaf, &target,
	    &target_block, &target_offset);
	if (ret != 0 && ret != -API_ERR_NOT_FOUND) {
		return (ret);
	}
	exists = ret == 0;
	if (exists && source_block == target_block &&
	    source_offset == target_offset) {
		return (0);
	}
	if (exists && source.inode == target.inode) {
		return (0);
	}
	slots = cfs->superblock.total_files;
	if (source.type == CHAINFS_TYPE_DIR) {
		if (exists && target.type != CHAINFS_TYPE_DIR) {
			return (-API_ERR_NOT_DIR);
		}
		index = parent;
		walked = 0;
		while (index != cfs->superblock.root_dir_block) {
			if (index == source_index) {
				return (-API_ERR_BAD_VALUE);
			}
			if (index >= slots || walked++ >= slots) {
				return (-API_ERR_IO);
			}
			ancestor = *cfs_entry_at(index);
			if (ancestor.status != 1 ||
			    ancestor.type != CHAINFS_TYPE_DIR) {
				return (-API_ERR_IO);
			}
			index = ancestor.parent_block;
		}
		if (exists) {
			index = (target_block - 1) * cfs->entries_per_cluster +
			    target_offset;
			for (walked = 0; walked < slots; walked++) {
				node = cfs_entry_at(walked);
				if (node->status == 1 && node->parent_block == index) {
					return (-API_ERR_NOT_EMPTY);
				}
			}
		}
	} else if (exists && target.type == CHAINFS_TYPE_DIR) {
		return (-API_ERR_IS_DIR);
	}
	src = cfs_entry_at(source_index);
	old_start = CHAINFS_EOF_MARKER;
	if (exists) {
		index = (target_block - 1) * cfs->entries_per_cluster +
		    target_offset;
		dst = cfs_entry_at(index);
		dst->status = 0;
		cfs->file_table_dirty[target_block - 1] = 1;
		if (target.nlink > 1) {
			target_shared = target;
			target_shared.nlink--;
			getnanotime(&now);
			target_shared.ctime = (s64)now.tv_sec;
			target_shared.ctime_nsec = (u32)now.tv_nsec;
			ret = cfs_inode_sync(&target_shared);
			if (ret != 0) {
				*dst = target;
				return (ret);
			}
		} else if (target.type != CHAINFS_TYPE_DIR &&
		    !(target.type == CHAINFS_TYPE_SYMLINK &&
		    target.start_block == CHAINFS_EOF_MARKER)) {
			old_start = target.start_block;
		}
	}
	memset(src->name, 0, sizeof(src->name));
	strcpy(src->name, leaf);
	src->parent_block = parent;
	cfs->file_table_dirty[source_block - 1] = 1;
	source_shared = source;
	getnanotime(&now);
	source_shared.ctime = (s64)now.tv_sec;
	source_shared.ctime_nsec = (u32)now.tv_nsec;
	ret = cfs_inode_sync(&source_shared);
	if (ret != 0) {
		return (ret);
	}
	ret = cfs_file_table_flush();
	if (ret != 0) {
		return (ret);
	}
	if (old_start != CHAINFS_EOF_MARKER) {
		chainfs_free_block_chain(old_start);
	}
	return (cfs_flush_metadata());
}

int
chainfs_delete_file(const char *filename)
{
	chainfs_file_entry_t	entry, updated;
	chainfs_file_entry_t	*slot;
	struct timespec		now;
	u32			entry_block, entry_offset;
	u32			index, start_block;
	int			ret;

	ret = chainfs_resolve_path(filename, &entry, &entry_block,
	    &entry_offset);
	if (ret != 0) {
		drivers_log("ChainFS: File '%s' not found\n",
		    filename);
		return (ret);
	}
	if (entry.type == CHAINFS_TYPE_DIR) {
		drivers_log("ChainFS: '%s' is a directory\n",
		    filename);
		return (-API_ERR_IS_DIR);
	}

	index = (entry_block - 1) * cfs->entries_per_cluster +
	    entry_offset;
	slot = cfs_entry_at(index);
	start_block = entry.start_block;
	slot->status = 0;
	cfs->file_table_dirty[entry_block - 1] = 1;
	if (entry.nlink > 1) {
		updated = entry;
		updated.nlink--;
		getnanotime(&now);
		updated.ctime = (s64)now.tv_sec;
		updated.ctime_nsec = (u32)now.tv_nsec;
		ret = cfs_inode_sync(&updated);
		if (ret != 0) {
			*slot = entry;
			return (ret);
		}
		ret = cfs_flush_metadata();
	} else {
		ret = cfs_file_table_flush();
		if (ret == 0 && start_block != CHAINFS_EOF_MARKER) {
			chainfs_free_block_chain(start_block);
			ret = cfs_flush_metadata();
		}
	}
	cfs->seek_entry_block = CHAINFS_MAP_NONE;
	//drivers_log("ChainFS: Deleted file '%s'\n", filename);
	return (ret);
}

static int
read_entry_by_index(u32 index, chainfs_file_entry_t *entry,
    u32 *block, u32 *offset)
{
	u32			b, o;

	if (index >= cfs->superblock.total_files ||
	    cfs->file_table == NULL) {
		return (-1);
	}

	b = 1 + (index / cfs->entries_per_cluster);
	o = index % cfs->entries_per_cluster;

	*entry = *cfs_entry_at(index);
	if (block) {
		*block = b;
	}
	if (offset) {
		*offset = o;
	}
	return (0);
}

/*
 * Read a file-table entry directly by its cluster index + slot offset, going
 * straight to the in-memory cache (via cfs_sector_read) instead of resolving
 * a path.  Used by the VFS backend to avoid re-scanning on every read/stat.
 */
int
chainfs_read_entry_at(u32 entry_block, u32 entry_offset,
    chainfs_file_entry_t *out)
{
	chainfs_file_entry_t	*entries;

	if (out == NULL || entry_block < 1 ||
	    entry_block >= 1 + cfs->superblock.file_table_block_count) {
		return (-API_ERR_BAD_VALUE);
	}
	if (entry_offset >= cfs->entries_per_cluster) {
		return (-API_ERR_BAD_VALUE);
	}
	if (cfs->file_table != NULL) {
		entries = (chainfs_file_entry_t *)(cfs->file_table +
		    (u64)(entry_block - 1) * CHAINFS_CLUSTER_SIZE);
		*out = entries[entry_offset];
		return (0);
	}
	if (cfs_cluster_read(entry_block, cfs->sector_buffer) != BIO_STATUS_OK) {
		return (-API_ERR_IO);
	}
	entries = (chainfs_file_entry_t *)cfs->sector_buffer;
	*out = entries[entry_offset];
	return (0);
}

int
chainfs_setattr(const char *path, u32 mask, u32 mode, u32 uid,
    u32 gid, s64 atime, u32 atime_nsec, s64 mtime, u32 mtime_nsec)
{
	chainfs_file_entry_t	entry;
	struct timespec		now;
	u32			entry_block, entry_offset;
	int			ret;

	if (path == NULL || mask == 0 || (mask & ~VFS_ATTR_ALL) != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if (((mask & VFS_ATTR_ATIME) != 0 && atime_nsec >= 1000000000U) ||
	    ((mask & VFS_ATTR_MTIME) != 0 && mtime_nsec >= 1000000000U)) {
		return (-API_ERR_BAD_VALUE);
	}
	ret = chainfs_resolve_path(path, &entry, &entry_block, &entry_offset);
	if (ret != 0) {
		return (ret);
	}
	if ((mask & VFS_ATTR_MODE) != 0) {
		entry.mode = (entry.mode & POSIX_S_IFMT) |
		    (mode & ~POSIX_S_IFMT);
	}
	if ((mask & VFS_ATTR_UID) != 0) {
		entry.uid = uid;
	}
	if ((mask & VFS_ATTR_GID) != 0) {
		entry.gid = gid;
	}
	if ((mask & VFS_ATTR_ATIME) != 0) {
		entry.atime = atime;
		entry.atime_nsec = atime_nsec;
	}
	if ((mask & VFS_ATTR_MTIME) != 0) {
		entry.mtime = mtime;
		entry.mtime_nsec = mtime_nsec;
	}
	getnanotime(&now);
	entry.ctime = (s64)now.tv_sec;
	entry.ctime_nsec = (u32)now.tv_nsec;
	ret = cfs_inode_sync(&entry);
	if (ret != 0) {
		return (ret);
	}
	return (cfs_flush_metadata());
}

/* Compare an on-disk bounded name with a terminated path component. */
static int
cfs_name_eq(const char *a, const char *b)
{
	u32	i;

	for (i = 0; i < sizeof(((chainfs_file_entry_t *)0)->name); i++) {
		if (a[i] != b[i]) {
			return (0);
		}
		if (a[i] == '\0') {
			return (1);
		}
	}
	return (1);
}

int
chainfs_find_in_directory(u32 dir_block, const char *name,
    chainfs_file_entry_t *entry, u32 *entry_block, u32 *entry_offset)
{
	u32			total_slots, i;
	int			block;

	if (!name || name[0] == '\0' || !entry || !entry_block ||
	    !entry_offset || cfs->file_table == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	if (strlen(name) > CHAINFS_MAX_FILENAME) {
		return (-API_ERR_TOO_BIG);
	}

	total_slots = cfs->superblock.file_table_block_count *
	    cfs->entries_per_cluster;
	if (total_slots > cfs->superblock.total_files) {
		total_slots = cfs->superblock.total_files;
	}

	for (i = 0; i < total_slots; i++) {
		if (cfs_entry_at(i)->status == 1 &&
		    cfs_entry_at(i)->parent_block == dir_block &&
		    cfs_name_eq(cfs_entry_at(i)->name, name)) {
			*entry = *cfs_entry_at(i);
			block = 1 + (int)(i / cfs->entries_per_cluster);
			*entry_block = (u32)block;
			*entry_offset = i % cfs->entries_per_cluster;
			return (0);
		}
	}

	return (-API_ERR_NOT_FOUND);
}

int
chainfs_resolve_path(const char *path, chainfs_file_entry_t *entry,
    u32 *entry_block, u32 *entry_offset)
{
	const char		*cursor, *next;
	char			component[CHAINFS_MAX_FILENAME + 1];
	u32	current_block;
	u32	found_block, found_offset, component_len, i;
	chainfs_file_entry_t	found_entry;
	int			ret;

	if (!path || !entry || !entry_block || !entry_offset ||
	    path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}
	if (strlen(path) >= CHAINFS_MAX_PATH) {
		return (-API_ERR_TOO_BIG);
	}

	current_block = cfs->superblock.root_dir_block;
	cursor = path;
	while (*cursor == '/') {
		cursor++;
	}
	if (*cursor == '\0') {
		return (read_entry_by_index(current_block, entry,
		    entry_block, entry_offset));
	}

	for (;;) {
		next = cursor;
		while (*next != '/' && *next != '\0') {
			next++;
		}
		component_len = (u32)(next - cursor);
		if (component_len > CHAINFS_MAX_FILENAME) {
			return (-API_ERR_TOO_BIG);
		}
		for (i = 0; i < component_len; i++) {
			component[i] = cursor[i];
		}
		component[component_len] = '\0';
		while (*next == '/') {
			next++;
		}
		if (component_len == 1 && component[0] == '.') {
			if (*next == '\0') {
				return (read_entry_by_index(current_block, entry,
				    entry_block, entry_offset));
			}
			cursor = next;
			continue;
		}
		if (component_len == 2 && component[0] == '.' &&
		    component[1] == '.') {
			if (current_block != cfs->superblock.root_dir_block) {
				ret = read_entry_by_index(current_block,
				    &found_entry, NULL, NULL);
				if (ret != 0) {
					return (ret);
				}
				current_block = found_entry.parent_block;
			}
			if (*next == '\0') {
				return (read_entry_by_index(current_block, entry,
				    entry_block, entry_offset));
			}
			cursor = next;
			continue;
		}
		ret = chainfs_find_in_directory(current_block,
		    component, &found_entry, &found_block,
		    &found_offset);
		if (ret != 0) {
			return (ret);
		}
		if (*next == '\0') {
			*entry = found_entry;
			*entry_block = found_block;
			*entry_offset = found_offset;
			return (0);
		}
		if (found_entry.type != CHAINFS_TYPE_DIR) {
			return (-API_ERR_NOT_DIR);
		}
		current_block = (found_block - 1) *
		    ENTRIES_PER_BLOCK + found_offset;
		cursor = next;
	}
}

int
chainfs_mkdir(const char *path)
{
	char			dir_name[CHAINFS_MAX_FILENAME + 1];
	chainfs_file_entry_t	existing_entry;
	u32			parent_block;
	u32			existing_block, existing_offset;
	u32			entry_block, entry_offset;
	u32			index;
	int			ret;

	if (cfs->superblock.magic != CHAINFS_MAGIC) {
		drivers_log("ChainFS: mkdir failed, filesystem "
		    "not initialized\n");
		return (-API_ERR_IO);
	}
	if (!path || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}

	ret = chainfs_split_parent(path, &parent_block, dir_name);
	if (ret != 0) {
		return (ret);
	}

	if (chainfs_find_in_directory(parent_block, dir_name,
	    &existing_entry, &existing_block,
	    &existing_offset) == 0) {
		drivers_log("ChainFS: Directory already exists: "
		    "%s\n", path);
		return (-API_ERR_EXISTS);
	}
	ret = chainfs_find_free_file_entry(&entry_block,
	    &entry_offset);
	if (ret != 0) {
		drivers_log("ChainFS: No free file entries\n");
		return (ret);
	}

	index = (entry_block - 1) * cfs->entries_per_cluster +
	    entry_offset;
	ret = cfs_entry_initialize(cfs_entry_at(index), CHAINFS_TYPE_DIR,
	    dir_name, parent_block);
	if (ret != 0) {
		return (ret);
	}
	cfs->file_table_dirty[entry_block - 1] = 1;

	drivers_log("ChainFS: Created directory: %s\n", path);
	return (cfs_flush_metadata());
}

int
chainfs_list_dir_range(const char *path, u32 start,
    chainfs_file_entry_t *files, u32 max_files, u32 *file_count,
    u32 *total_count)
{
	chainfs_file_entry_t	dir_entry;
	u32			dir_block, dir_offset;
	u32			total_slots, i;
	u32			found, seen;
	int			ret;

	if (!path || !file_count || (max_files != 0 && !files)) {
		return (-API_ERR_BAD_VALUE);
	}

	ret = chainfs_resolve_path(path, &dir_entry, &dir_block, &dir_offset);
	if (ret != 0) {
		drivers_log("ChainFS: Directory not found: %s\n", path);
		return (ret);
	}
	if (dir_entry.type != CHAINFS_TYPE_DIR) {
		drivers_log("ChainFS: Not a directory: %s\n", path);
		return (-API_ERR_NOT_DIR);
	}
	dir_block = (dir_block - 1) * ENTRIES_PER_BLOCK + dir_offset;

	found = 0;
	seen = 0;
	if (max_files == 0 && total_count == NULL) {
		*file_count = 0;
		return (0);
	}

	/*
	 * Walk the in-memory file table directly.  entries_per_cluster entries
	 * fit in each file-table cluster; slots beyond total_files are ignored.
	 */
	if (cfs->file_table == NULL) {
		return (-API_ERR_IO);
	}
	total_slots = cfs->superblock.file_table_block_count *
	    cfs->entries_per_cluster;
	if (total_slots > cfs->superblock.total_files) {
		total_slots = cfs->superblock.total_files;
	}

	for (i = 0; i < total_slots; i++) {
		if (total_count == NULL && max_files != 0 &&
		    found >= max_files) {
			break;
		}
		if (cfs_entry_at(i)->status == 1 &&
		    cfs_entry_at(i)->parent_block == dir_block) {
			if (seen >= start && found < max_files) {
				files[found] = *cfs_entry_at(i);
				found++;
			}
			seen++;
		}
	}

	*file_count = found;
	if (total_count) {
		*total_count = seen;
	}
	return (0);
}

int
chainfs_create_socket(const char *path)
{
	char			sock_name[CHAINFS_MAX_FILENAME + 1];
	chainfs_file_entry_t	existing_entry;
	u32			parent_block;
	u32			existing_block, existing_offset;
	u32			entry_block, entry_offset;
	u32			index;
	int			ret;

	if (cfs->superblock.magic != CHAINFS_MAGIC) {
		return (-API_ERR_IO);
	}
	if (!path || path[0] == '\0') {
		return (-API_ERR_BAD_VALUE);
	}

	ret = chainfs_split_parent(path, &parent_block, sock_name);
	if (ret != 0) {
		return (ret);
	}

	if (chainfs_find_in_directory(parent_block, sock_name,
	    &existing_entry, &existing_block, &existing_offset) == 0) {
		return (-API_ERR_EXISTS);
	}
	ret = chainfs_find_free_file_entry(&entry_block,
	    &entry_offset);
	if (ret != 0) {
		return (ret);
	}

	index = (entry_block - 1) * cfs->entries_per_cluster +
	    entry_offset;
	ret = cfs_entry_initialize(cfs_entry_at(index), CHAINFS_TYPE_SOCK,
	    sock_name, parent_block);
	if (ret != 0) {
		return (ret);
	}
	cfs->file_table_dirty[entry_block - 1] = 1;
	return (cfs_flush_metadata());
}

int
chainfs_rmdir(const char *path)
{
	chainfs_file_entry_t	entry, files[1];
	u32			entry_block, entry_offset, file_count;
	chainfs_file_entry_t	*entries;
	int			ret;

	ret = chainfs_resolve_path(path, &entry, &entry_block,
	    &entry_offset);
	if (ret != 0) {
		drivers_log("ChainFS: Directory not found: %s\n",
		    path);
		return (ret);
	}

	if (entry.type != CHAINFS_TYPE_DIR) {
		drivers_log("ChainFS: Not a directory: %s\n",
		    path);
		return (-API_ERR_NOT_DIR);
	}

	if ((entry_block - 1) * ENTRIES_PER_BLOCK + entry_offset ==
	    cfs->superblock.root_dir_block) {
		drivers_log("ChainFS: Cannot remove root "
		    "directory\n");
		return (-API_ERR_BUSY);
	}

	if (chainfs_list_dir_range(path, 0, files, 1, &file_count, NULL) == 0 &&
	    file_count > 0) {
		drivers_log("ChainFS: Directory not empty: %s\n",
		    path);
		return (-API_ERR_NOT_EMPTY);
	}

	cfs_sector_read(entry_block,
	    cfs->sector_buffer);
	entries = (chainfs_file_entry_t *)
	    cfs->sector_buffer;
	entries[entry_offset].status = 0;
	cfs_sector_write(entry_block,
	    cfs->sector_buffer);

	drivers_log("ChainFS: Removed directory: %s\n", path);
	(void)cfs_flush_metadata();
	return (0);
}

static void
chainfs_root_identify(driver_t *driver, device_t parent)
{
	(void)driver;
	if (device_find_child(parent, "chainfs_root", 0) == NULL) {
		device_add_child(parent, "chainfs_root", 0);
	}
}

static int
chainfs_root_probe(device_t dev)
{
	(void)dev;
	return (disk_count() > 0 ? 0 : -1);
}

static int
chainfs_live_boot(void)
{
	const newbus_bootinfo_t	*bi;
	void			*mod;
	u32			sz;

	bi = newbus_get_bootinfo();
	if (bi == NULL || bi->mb2 == NULL) {
		return (0);
	}
	mod = NULL;
	sz = 0;
	if (multiboot2_find_module((multiboot2_info_t *)bi->mb2,
	    CFS_LIVE_MODULE, &mod, &sz) != 0) {
		return (0);
	}
	return (mod != NULL && sz > 0);
}

static disk_t *
chainfs_pick_root(void)
{
	disk_t	*disk;
	disk_t	*fallback;
	u8	*probe;
	int	count;
	int	live;
	int	i;

	fallback = NULL;
	count = disk_count();
	live = chainfs_live_boot();
	probe = kmem_alloc(CHAINFS_CLUSTER_SIZE);
	if (probe == NULL) {
		return (disk_get(0));
	}
	for (i = 0; i < count; i++) {
		disk = disk_get(i);
		if (disk == NULL || disk->sector_size == 0 ||
		    CHAINFS_CLUSTER_SIZE % disk->sector_size != 0) {
			continue;
		}
		if (disk->type == DISK_TYPE_RAM) {
			if (fallback == NULL) {
				fallback = disk;
			}
			continue;
		}
		if (live) {
			continue;
		}
		if (bio_read(disk, 0, 1, probe) != BIO_STATUS_OK) {
			continue;
		}
		if (chainfs_probe_sector(probe) != 0) {
			continue;
		}
		drivers_log("[CHAINFS] installed root found on %s\n",
		    disk->name);
		kmem_free(probe);
		return (disk);
	}
	kmem_free(probe);
	if (fallback != NULL) {
		return (fallback);
	}
	return (disk_get(0));
}

static int
chainfs_root_attach(device_t dev)
{
	const vfs_back_ops_t	*ops;
	disk_t			*disk;
	u64			format_blocks;
	int			ret;

	(void)dev;
	if (!chainfs_ctx_lock_ready) {
		mtx_init(&chainfs_ctx_lock, "chainfs_ctx", 0);
		chainfs_ctx_lock_ready = 1;
	}
	disk = chainfs_pick_root();
	if (disk == NULL) {
		return (-1);
	}
	ops = vfs_chainfs_back_ops();
	if (ops == NULL) {
		return (-1);
	}
	(void)vfs_back_register_ops(ops);
	ret = chainfs_init(disk);
	if (ret != 0) {
		if (disk->type != DISK_TYPE_RAM) {
			drivers_log("[CHAINFS] no filesystem on %s, refusing "
			    "to format a real disk\n", disk->name);
			return (-1);
		}
		format_blocks = 64;
		if (disk->sector_size > 0 && disk->total_sectors > 0) {
			format_blocks = disk->total_sectors /
			    (CHAINFS_CLUSTER_SIZE / disk->sector_size);
		}
		drivers_log("[CHAINFS] init failed on %s, formatting ram "
		    "disk\n", disk->name);
		cfs->disk = disk;
		if (chainfs_format(format_blocks,
		    CHAINFS_BOOT_MAX_FILES) != 0) {
			return (-1);
		}
		ret = chainfs_init(disk);
		if (ret != 0) {
			return (-1);
		}
	}
	chainfs_root_is_ram = (disk->type == DISK_TYPE_RAM) ? 1 : 0;
	chainfs_root_dev = disk;
	if (ops->init != NULL && ops->init() != 0) {
		return (-1);
	}
	ret = vfs_back_mount("/", ops);
	if (ret == -API_ERR_EXISTS) {
		return (0);
	}
	return (ret);
}

int
chainfs_root_is_ramdisk(void)
{
	return (chainfs_root_is_ram);
}

disk_t *
chainfs_root_disk(void)
{
	return (chainfs_root_dev);
}

int
chainfs_ctx_enter(chainfs_t *ctx, disk_t *disk)
{
	if (ctx == NULL || disk == NULL || ctx == &g_chainfs) {
		return (-API_ERR_BAD_VALUE);
	}
	if (!chainfs_ctx_lock_ready) {
		return (-API_ERR_NODEV);
	}
	mtx_lock(&chainfs_ctx_lock);
	if (cfs != &g_chainfs) {
		mtx_unlock(&chainfs_ctx_lock);
		return (-API_ERR_BUSY);
	}
	memset(ctx, 0, sizeof(*ctx));
	cfs = ctx;
	if (chainfs_init(disk) != 0) {
		cfs = &g_chainfs;
		mtx_unlock(&chainfs_ctx_lock);
		return (-API_ERR_IO);
	}
	return (0);
}

void
chainfs_ctx_leave(chainfs_t *ctx)
{
	if (cfs != ctx) {
		return;
	}
	(void)chainfs_sync();
	cfs = &g_chainfs;
	mtx_unlock(&chainfs_ctx_lock);
}

static devclass_t chainfs_root_devclass = {
	.name		= "chainfs",
	.maxunit	= 1,
};

static driver_t chainfs_root_driver = {
	.name		= "chainfs_root",
	.identify	= chainfs_root_identify,
	.probe		= chainfs_root_probe,
	.attach		= chainfs_root_attach,
};

PSEUDO_DRIVER_MODULE(chainfs_root, chainfs_root_driver,
    chainfs_root_devclass, NEWBUS_PASS_FILESYSTEM, NEWBUS_ORDER_MIDDLE);
