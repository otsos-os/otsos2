# ChainFS (CFS) — Specification v4.0 (4096-byte Clusters)

> **Note**: ChainFS v4 uses **4096-byte clusters** as the logical allocation unit.
> This replaces the 512-byte blocks used in v3. All on-disk offsets, counts, and
> sizes expressed in "blocks" below are now measured in clusters. The magic
> value remains 0xCAFEBABE.

## Key Characteristics
- **Cluster Size**: 4096 bytes (was 512-byte block in v3; 8 sectors on a 512-byte-sector device).
- **File/Directory Name**: 30 bytes (fixed).
- **Max Disk Size**: 8 Terabytes (with 32-bit cluster addressing).
- **Structure**: **Hierarchical** (supports directories and nested paths).
- **Byte Order**: Little-Endian.
- **Max File Size**: ~4GB bound by cluster chain (u32 size field still ~2GB by size).
- **Max Path Length**: 256 characters.
- **Entry Types**: File (0), Directory (1), Symlink (2).

## 1. Disk Layout
The disk is divided into 4 distinct regions. All addresses are cluster numbers, starting from 0.
Cluster index `k` occupies on-disk bytes `k*4096 .. k*4096+4095`.

| Zone       | Start (Cluster) | Size (Clusters) | Description                                    |
|------------|--------------|-----------------|---------------------------------------------|
| Superblock | 0            | 1               | System information + root directory reference |
| File Table | 1            | M               | Array of file and directory descriptors      |
| Block Map  | 1 + M        | N               | Chain map (defines the next cluster in a sequence) |
| Data Area  | 1 + M + N    | Remaining       | Actual file contents                         |

*Note: M (File Table size) and N (Block Map size) are calculated during formatting and stored in the Superblock.*

## 2. Data Structures

### 2.1. Superblock (Cluster 0)
Cluster 0 is 4096 bytes; the superblock fields occupy the first 512 bytes, and the
remaining 3584 bytes are reserved (zero-filled).

| Offset | Type    | Name                   | Description                                    |
|--------|---------|----------------------|---------------------------------------------|
| 0x00   | u32     | Magic                | 0xCAFEBABE (Identification magic)           |
| 0x04   | u32     | ClusterCount         | Total number of clusters on the disk          |
| 0x08   | u32     | FileTableClusterCount | Size of "File Table" in clusters (M)         |
| 0x0C   | u32     | BlockMapClusterCount | Size of "Block Map" in clusters (N)          |
| 0x10   | u32     | TotalFiles           | Maximum number of files/directories         |
| 0x14   | u32     | RootDirBlock         | Index of the root directory in the file table |
| 0x18   | u8[488] | Padding              | Zero-filled padding                         |

### 2.2. File Entry
The File Table is an array of these structures.
Size: 60 bytes, packed (68 entries per 4096-byte cluster).

*Note: the entry is 60 bytes (status, type, name[30], size, start_block,
parent_block, nlink, reserved[12]).  Each 4096-byte cluster therefore holds 68
entries and 16 trailing bytes are unused.*

| Offset | Type     | Name         | Description                                           |
|--------|----------|-------------|---------------------------------------------------|
| 0x00   | u8       | Status      | 0 = Free, 1 = Allocated                            |
| 0x01   | u8       | Type        | 0 = File, 1 = Directory, 2 = Symlink               |
| 0x02   | char[30] | Name        | Name (ASCII, NOT guaranteed to be null-terminated)  |
| 0x20   | u32      | Size        | File size in bytes (0 for directories, target len for symlinks) |
| 0x24   | u32      | StartBlock  | First block map index (0 for directories, EOF_MARKER for short symlinks) |
| 0x28   | u32      | ParentBlock | File-table index of the parent directory            |
| 0x2C   | u32      | Nlink       | Hard link reference count (1 = only this entry)     |
| 0x30   | u8[12]   | Reserved    | Short symlink target storage; zero otherwise        |

### 2.3. The Block Map
Each element corresponds to a cluster in the Data Area.
It acts as a linked list (chain) for file clusters.

**Block Map Values:**
- `0x00000000` (`CHAINFS_FREE_BLOCK`): Cluster is Free.
- `0xFFFFFFFF` (`CHAINFS_EOF_MARKER`): End Of File (EOF).
- Any other number: Index of the next cluster in the file's chain.

**Example:**
If a file occupies clusters 5, 6, and 9:
- Map[5] = 6
- Map[6] = 9
- Map[9] = 0xFFFFFFFF (End)

## 3. Hierarchical Directory Structure

### 3.1. Root Directory
- Automatically created during formatting.
- Name: `/`, Type: 1.
- ParentBlock: 0xFFFFFFFF (no parent).
- StartBlock: 0 (directories do not use data clusters).

### 3.2. Path Resolution
To find `/test/file.txt`:
1. Start at `RootDirBlock`.
2. Search for an entry with `Name = "test"` and `Type = 1` where `ParentBlock = RootDirBlock`.
3. Move to the found "test" directory.
4. Search for an entry with `Name = "file.txt"` where `ParentBlock = CurrentBlock`.

### 3.3. Child Elements
Child files, directories, and symlinks are identified by their `ParentBlock` field matching the index of their parent directory.

## 4. File Types

### 4.1. Regular Files (Type 0)
- `Size` = file content length in bytes.
- `StartBlock` = first block map index of the data chain.
- Data clusters are linked via the block map.

### 4.2. Directories (Type 1)
- `Size` = 0.
- `StartBlock` = 0 (no data clusters; membership is implicit via `ParentBlock`).
- Children are found by scanning the File Table for entries with matching `ParentBlock`.

### 4.3. Symbolic Links (Type 2)
- `Size` = target path length in bytes.
- **Short symlink** (target_len <= 12): target string stored inline in `Reserved[0..target_len-1]`, `StartBlock = 0xFFFFFFFF` (EOF_MARKER).
- **Long symlink** (target_len > 12): target string stored as data clusters (same mechanism as regular files), `StartBlock` points to the first cluster.
- Symlinks are followed by the VFS layer during path resolution (up to 40 hops).

## 5. Hard Links

ChainFS supports hard links. Each file entry has an `Nlink` field.

- When a file is first created: `Nlink = 1`.
- `chainfs_link(oldpath, newpath)`: creates a new entry with the same `StartBlock` and `Size` as `oldpath`, sets `Nlink = 1` on the new entry, increments `Nlink` on the original.
- `chainfs_delete_file`: decrements `Nlink`. Data clusters are freed only when `Nlink` reaches 0.
- Hard links to directories are not permitted.
- `Stat` reports `Nlink` as the link count.

## 6. Public API Functions

All functions return 0 on success, -1 on error (unless noted).

### Initialization & Formatting
- `chainfs_init(disk_t *disk)` — Attach and validate an existing ChainFS disk.
- `chainfs_format(u32 total_clusters, u32 max_files)` — Format a disk for ChainFS.

### File Operations
- `chainfs_find_free_file_entry(*entry_cluster, *entry_offset)` — Find a free slot in the File Table.
- `chainfs_find_free_blocks(count, *blocks)` — Find `count` free data clusters.
- `chainfs_read_block_map_entry(block_index, *next_block)` — Read a block map entry.
- `chainfs_write_block_map_entry(block_index, next_block)` — Write a block map entry.
- `chainfs_free_block_chain(start_block)` — Free the entire cluster chain (void).
- `chainfs_read_file(filename, *buffer, buffer_size, *bytes_read)` — Read entire file.
- `chainfs_read_file_range(filename, *buffer, buffer_size, offset, *bytes_read)` — Read file at offset.
- `chainfs_write_file(filename, *data, size)` — Create or overwrite a file.
- `chainfs_delete_file(filename)` — Unlink a file (decrements nlink, frees data only at nlink==0).
- `chainfs_symlink(target, linkpath)` — Create a symbolic link.
- `chainfs_link(oldpath, newpath)` — Create a hard link.

### Directory Operations
- `chainfs_mkdir(path)` — Create a directory.
- `chainfs_rmdir(path)` — Remove an empty directory.
- `chainfs_list_dir_range(path, start, *files, max_files, *file_count, *total_count)` — List a directory range, optionally returning its total entry count.
- `chainfs_find_in_directory(dir_block, name, entry, *entry_cluster, *entry_offset)` — Search for name under a specific parent.
- `chainfs_resolve_path(path, entry, *entry_cluster, *entry_offset)` — Resolve a path from the selected volume root.

ChainFS has no working-directory state. Both `/dir/file` and `dir/file` refer
to the selected volume root. VFS alone resolves user-relative paths against
its working directory before dispatching to a backend. Direct block-device
operations use the selected volume independently of VFS. Directory listings
require an explicit path; use `/` for the volume root.

### Internal Helpers
- `read_entry_by_index(index, entry, *cluster, *offset)` — Read entry by flat file-table index.
- `split_path(path, components[][32], max_components)` — Split path into components.

## 7. Algorithms

### 7.1. Reading a file (`/test/file.txt`)
1. **Load Superblock**: Find `RootDirBlock`.
2. **Parse Path**: Split into components `["test", "file.txt"]`.
3. **Find "test" directory**: Scan File Table for `ParentBlock = RootDirBlock` and `Name = "test"`. Record its index as `CurrentDirBlock`.
4. **Find "file.txt"**: Scan File Table for `ParentBlock = CurrentDirBlock` and `Name = "file.txt"`. Get `StartBlock` and `Size`.
5. **Read Data**: Follow the cluster chain in the Block Map.

### 7.2. Reading a file range (at offset)
1. Find the file entry (same as 7.1).
2. Compute cluster skip: `offset / 4096` clusters are skipped from `StartBlock`.
3. Compute intra-cluster offset: `offset % 4096`.
4. Walk the cluster chain to skip clusters, then read from intra-cluster offset up to `buffer_size`.

### 7.3. Creating a file (`/test/newfile.txt`)
1. **Parse Path**: Extract parent path `/test` and file name `newfile.txt`.
2. **Find Parent Directory**: Resolve the `/test` path.
3. **Validate**: Ensure the parent is a directory (`Type = 1`).
4. **Allocate Entry**: Find a free slot (`Status = 0`) in the File Table.
5. **Allocate Clusters**: Find free data clusters via `chainfs_find_free_blocks`.
6. **Write Data**: Write to each cluster, link them in the block map.
7. **Initialize Entry**: Status=1, Type=0, Name="newfile.txt", Nlink=1, ParentBlock, StartBlock, Size.

### 7.4. Creating a directory (`/test/newdir`)
1. **Parse Path**: Extract parent path `/test` and name `newdir`.
2. **Find Parent Directory**: `/test`.
3. **Allocate Entry**: Find a free slot in the File Table.
4. **Initialize Directory**: Status=1, Type=1, Name="newdir", ParentBlock, Nlink=1, StartBlock=0, Size=0.

### 7.5. Deleting a file (unlink)
1. **Find entry** by path.
2. **Decrement Nlink** on the entry.
3. If `Nlink > 1`: write entry back with decremented Nlink (do not free data — other hard links still reference it).
4. If `Nlink == 0`: free the cluster chain via `chainfs_free_block_chain`, set `Status = 0`.

### 7.6. Deleting a directory
1. Locate the directory via its path.
2. **Check empty**: Scan File Table — no entries with `ParentBlock = this_block`.
3. **Release**: Set `Status = 0` for the entry.

### 7.7. Creating a symbolic link
1. **Parse Path**: Extract parent and name from `linkpath`.
2. **Allocate Entry**: Find a free slot.
3. If `target_len <= 12`: store target in `Reserved[0..target_len-1]`, set `StartBlock = CHAINFS_EOF_MARKER`.
4. If `target_len > 12`: allocate data clusters, write target as data, chain them in the block map.
5. **Initialize Entry**: Status=1, Type=2 (SYMLINK), Nlink=1, ParentBlock, Size=target_len.

### 7.8. Reading a symbolic link
1. **Find entry** by `path`.
2. If short symlink (Size <= 12 AND StartBlock == CHAINFS_EOF_MARKER): copy from `Reserved[]` to buffer.
3. If long symlink: read data clusters (same as file read).

### 7.9. Creating a hard link
1. **Find oldpath entry**; reject if it is a directory.
2. **Parse newpath**: extract parent and name.
3. **Allocate Entry**: Find a free slot.
4. **Increment Nlink** on the old entry.
5. **Create new entry**: same `Type`, `StartBlock`, `Size` as old; `Nlink = 1`.

## 8. Shell Operations

### Directory Commands:
- `mkdir <path>` - Create directory.
- `rmdir <path>` - Remove empty directory.
- `cd <path>` - Change current directory.
- `cd` - Go to root.
- `ls` - List current directory.
- `ls <path>` - List specified directory.
- `mydir` - Print current working directory.

### Path Support:
- **Absolute**: `/test/file.txt`
- **Relative**: `file.txt`, `subdir/file.txt`
- **Max Length**: 256 characters.

## 9. Detailed Example

Imagine a small disk with 15 clusters. Cluster size = 4096 bytes.

**Cluster 0 (Superblock)**: 
- FileTableClusterCount = 2, BlockMapClusterCount = 1, RootDirBlock = 0 (index 0 in file table)

**Clusters 1-2 (File Table)**:
```
Cluster 1:
  Entry 0: Status=1, Type=1, Name="/", ParentBlock=0xFFFFFFFF, Nlink=1 (root dir)
  Entry 1: Status=1, Type=1, Name="test", ParentBlock=0, Nlink=1 (test dir)
  Entry 2: Status=1, Type=0, Name="root.txt", ParentBlock=0, Nlink=1, Start=0, Size=600
  ...

Cluster 2:  
  Entry 0: Status=1, Type=0, Name="file1.txt", ParentBlock=0, Nlink=2, Start=2, Size=300 (hard linked)
  Entry 1: Status=1, Type=0, Name="hardlink1", ParentBlock=2, Nlink=1, Start=2, Size=300 (hard link to file1.txt)
  Entry 2: Status=1, Type=0, Name="deep.txt", ParentBlock=1 (test dir), Nlink=1, Start=4, Size=200
  Entry 3: Status=1, Type=2, Name="link.ln", ParentBlock=0, Nlink=1, Size=8, Start=EOF, Reserved="deep.txt" (symlink)
```

**Cluster 3 (Block Map)**: 
```
[1, EOF, 3, EOF, EOF, 0, 0, ...]
Index 0: value 1 (root.txt: cluster 0 -> cluster 1)
Index 1: value EOF (root.txt: end)  
Index 2: value 3 (file1.txt/hardlink1: cluster 2 -> cluster 3)
Index 3: value EOF (file1.txt/hardlink1: end)
Index 4: value EOF (deep.txt: single cluster)
```

**Cluster 4+ (Data Area)**:
```
Data Area Cluster 0 (Physical Cluster 4): root.txt data (part 1)
Data Area Cluster 1 (Physical Cluster 5): root.txt data (part 2) 
Data Area Cluster 2 (Physical Cluster 6): file1.txt data (part 1)
Data Area Cluster 3 (Physical Cluster 7): file1.txt data (part 2)
Data Area Cluster 4 (Physical Cluster 8): deep.txt data
```

**Directory Structure Representation**:
```
/
├── root.txt (600 bytes)
├── file1.txt (300 bytes, nlink=2)
├── hardlink1 (300 bytes, hard link to file1.txt)
├── link.ln -> deep.txt
└── test/
    └── deep.txt (200 bytes)
```

## 10. System Limits
- **Max File Size**: ~2GB (u32 size field); chains may span up to 2^32 clusters.
- **Max Disk Size**: 8TB (u32 cluster addressing at 4096 bytes/cluster).  
- **Files 4KB+**:  Fully supported (automatic cluster fragmentation).
- **Max Files/Directories**: Configured during formatting.
- **Nesting Depth**: Virtually unlimited.
- **Name Length**: 30 characters.
- **Path Length**: 256 characters.
- **Short Symlink Target**: 12 characters inline.
- **Max Symlink Follow**: 40 hops (VFS limit).
