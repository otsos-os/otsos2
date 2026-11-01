/* !DEFINES!

$define %type sysfs_node_t as immutable catalog entry
$define %type sysfs_catalog_t as reference counted namespace snapshot
$define %type sysfs_attribute_t as Linux text attribute with live callbacks
$define %type sysfs_show_t as text metadata reader
$define %type sysfs_store_t as whole attribute writer
$define %type sysfs_binary_t as binary range reader
$define %type sysfs_open_t as vnode context retaining a namespace snapshot
$define %func sysfs_directory as function with args catalog, path, identity
$define %func sysfs_attributes as procedure with args catalog, path, identity,
	table, count
$define %func sysfs_symlink as procedure with args catalog, path, target
$define %func sysfs_binary as procedure with args catalog, path, identity,
	length, mode, reader
$define %func sysfs_format as function with args buffer, size, format, ...
$define %func sysfs_format_path as procedure with args catalog, buffer, format, ...
$define %func sysfs_topology as function with args void
$define %func sysfs_build_devices as procedure with args catalog
$define %func sysfs_build_cpu as procedure with args catalog
$define %func sysfs_build_network as procedure with args catalog
$define %func sysfs_build_block as procedure with args catalog
$define %func sysfs_build_graphics as procedure with args catalog
$define %func sysfs_build_firmware as procedure with args catalog
$define %func sysfs_build_usb as procedure with args catalog
$define %func sysfs_build_memory as procedure with args catalog
$define %func sysfs_hardware_path as function with args device, buffer, size

*/

/* !SPACE!

$space %export sysfs_directory, sysfs_attributes, sysfs_symlink, sysfs_binary
$space %export sysfs_format, sysfs_format_path, sysfs_topology
$space %export sysfs_build_devices, sysfs_build_cpu, sysfs_build_network
$space %export sysfs_build_block, sysfs_build_graphics, sysfs_build_firmware
$space %export sysfs_build_usb, sysfs_build_memory, sysfs_hardware_path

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

#ifndef KERNEL_DRIVERS_FS_POSIX_SYSFS_INTERNAL_H
#define KERNEL_DRIVERS_FS_POSIX_SYSFS_INTERNAL_H

#include <kernel/drivers/fs/vfs/vfs.h>
#include <kernel/drivers/newbus/newbus.h>

#define SYSFS_PAGE_SIZE 4096
#define SYSFS_COUNT(a) (sizeof(a) / sizeof((a)[0]))

typedef int sysfs_show_t(u64, u32, char *, size_t);
typedef int sysfs_store_t(u64, u32, const char *, size_t);
typedef int sysfs_binary_t(u64, void *, u64, u64);

typedef struct sysfs_attribute {
	const char	*name;
	u32		id, mode;
	sysfs_show_t	*show;
	sysfs_store_t	*store;
} sysfs_attribute_t;

struct sysfs_catalog;

typedef struct sysfs_node {
	struct sysfs_node	*parent, *child, *next;
	struct sysfs_catalog	*catalog;
	char			*path, *name, *target;
	sysfs_show_t		*show;
	sysfs_store_t		*store;
	sysfs_binary_t		*binary;
	u64			identity, inode, size;
	u32			attr, mode;
	int			type;
} sysfs_node_t;

typedef struct sysfs_catalog {
	sysfs_node_t	*root;
	u64		topology;
	u32		refs;
	int		error;
} sysfs_catalog_t;

typedef struct sysfs_open {
	sysfs_node_t	*node;
	char		*text;
	int		length;
} sysfs_open_t;

/* Catalog construction is private to fs/posix/sysfs. Subsystems only expose
 * their own general metadata APIs; they never register anything here. */
sysfs_node_t *sysfs_directory(sysfs_catalog_t *, const char *, u64);
void	sysfs_attributes(sysfs_catalog_t *, const char *, u64,
	    const sysfs_attribute_t *, u32);
void	sysfs_symlink(sysfs_catalog_t *, const char *, const char *);
void	sysfs_binary(sysfs_catalog_t *, const char *, u64, u64, u32,
	    sysfs_binary_t *);
int	sysfs_format(char *, size_t, const char *, ...);
void	sysfs_format_path(sysfs_catalog_t *, char *, const char *, ...);
u64	sysfs_topology(void);
void	sysfs_build_devices(sysfs_catalog_t *);
void	sysfs_build_cpu(sysfs_catalog_t *);
void	sysfs_build_network(sysfs_catalog_t *);
void	sysfs_build_block(sysfs_catalog_t *);
void	sysfs_build_graphics(sysfs_catalog_t *);
void	sysfs_build_firmware(sysfs_catalog_t *);
void	sysfs_build_usb(sysfs_catalog_t *);
void	sysfs_build_memory(sysfs_catalog_t *);
int	sysfs_hardware_path(device_t, char *, size_t);

#endif

