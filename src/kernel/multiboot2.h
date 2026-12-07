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

#ifndef MULTIBOOT2_H
#define MULTIBOOT2_H

#include <mlibc/mlibc.h>

#define MULTIBOOT2_BOOTLOADER_MAGIC 0x36D76289

#define MULTIBOOT2_TAG_TYPE_END 0
#define MULTIBOOT2_TAG_TYPE_CMDLINE 1
#define MULTIBOOT2_TAG_TYPE_BOOT_LOADER_NAME 2
#define MULTIBOOT2_TAG_TYPE_MODULE 3
#define MULTIBOOT2_TAG_TYPE_BASIC_MEMINFO 4
#define MULTIBOOT2_TAG_TYPE_BOOTDEV 5
#define MULTIBOOT2_TAG_TYPE_MMAP 6
#define MULTIBOOT2_TAG_TYPE_VBE 7
#define MULTIBOOT2_TAG_TYPE_FRAMEBUFFER 8
#define MULTIBOOT2_TAG_TYPE_ELF_SECTIONS 9
#define MULTIBOOT2_TAG_TYPE_APM 10
#define MULTIBOOT2_TAG_TYPE_EFI32 11
#define MULTIBOOT2_TAG_TYPE_EFI64 12
#define MULTIBOOT2_TAG_TYPE_SMBIOS 13
#define MULTIBOOT2_TAG_TYPE_ACPI_OLD 14
#define MULTIBOOT2_TAG_TYPE_ACPI_NEW 15
#define MULTIBOOT2_TAG_TYPE_NETWORK 16
#define MULTIBOOT2_TAG_TYPE_EFI_MMAP 17
#define MULTIBOOT2_TAG_TYPE_EFI_BS 18
#define MULTIBOOT2_TAG_TYPE_EFI32_IH 19
#define MULTIBOOT2_TAG_TYPE_EFI64_IH 20
#define MULTIBOOT2_TAG_TYPE_LOAD_BASE_ADDR 21
#define MULTIBOOT2_TAG_TYPE_ROOT_VOLUME 0x4f545301U

typedef struct multiboot2_root_volume {
	u32	type;
	u32	size;
	u8	uuid[16];
	u64	generation;
} multiboot2_root_volume_t;

#define MULTIBOOT2_MEMORY_AVAILABLE 1
#define MULTIBOOT2_MEMORY_RESERVED 2
#define MULTIBOOT2_MEMORY_ACPI_RECLAIMABLE 3
#define MULTIBOOT2_MEMORY_NVS 4
#define MULTIBOOT2_MEMORY_BADRAM 5

#define MULTIBOOT2_FRAMEBUFFER_TYPE_INDEXED 0
#define MULTIBOOT2_FRAMEBUFFER_TYPE_RGB 1
#define MULTIBOOT2_FRAMEBUFFER_TYPE_EGA_TEXT 2

typedef struct {
  u32 total_size;
  u32 reserved;
} __attribute__((packed)) multiboot2_info_t;

typedef struct {
  u32 type;
  u32 size;
} __attribute__((packed)) multiboot2_tag_t;

typedef struct {
  u32 type;
  u32 size;
  u32 mem_lower;
  u32 mem_upper;
} __attribute__((packed)) multiboot2_tag_basic_meminfo_t;

typedef struct {
  u64 base_addr;
  u64 length;
  u32 type;
  u32 reserved;
} __attribute__((packed)) multiboot2_mmap_entry_t;

typedef struct {
  u32 type;
  u32 size;
  u32 entry_size;
  u32 entry_version;
} __attribute__((packed)) multiboot2_tag_mmap_t;

typedef struct {
  u32 type;
  u32 size;
  u64 framebuffer_addr;
  u32 framebuffer_pitch;
  u32 framebuffer_width;
  u32 framebuffer_height;
  u8 framebuffer_bpp;
  u8 framebuffer_type;
  u16 reserved;
} __attribute__((packed)) multiboot2_tag_framebuffer_t;

typedef struct {
  u32 type;
  u32 size;
  char string[];
} __attribute__((packed)) multiboot2_tag_cmdline_t;

typedef struct {
  u32 type;
  u32 size;
  char string[];
} __attribute__((packed)) multiboot2_tag_boot_loader_name_t;

typedef struct {
  u32 type;
  u32 size;
  u32 mod_start;
  u32 mod_end;
  char cmdline[];
} __attribute__((packed)) multiboot2_tag_module_t;

/* Check the complete chain before returning any borrowed tag pointer. */
static inline int
multiboot2_valid(const multiboot2_info_t *info)
{
	const multiboot2_tag_t *tag;
	const multiboot2_tag_mmap_t *map;
	const multiboot2_tag_module_t *module;
	const multiboot2_mmap_entry_t *entry;
	const multiboot2_tag_framebuffer_t *fb;
	u64 offset, step, index;
	u32 size, minimum;

	if (info == NULL || ((u64)info & 7) != 0 || info->reserved != 0) {
		return (0);
	}
	size = info->total_size;
	if (size < 16 || (size & 7) != 0 || (u64)info > ~0ULL - size) {
		return (0);
	}
	for (offset = 8; offset <= size - 8; offset += step) {
		tag = (const void *)((const u8 *)info + offset);
		if (tag->size < 8 || tag->size > size - offset) {
			return (0);
		}
		if (tag->type == MULTIBOOT2_TAG_TYPE_END) {
			return (tag->size == 8 && offset == size - 8);
		}
		minimum = 8;
		switch (tag->type) {
		case MULTIBOOT2_TAG_TYPE_CMDLINE:
		case MULTIBOOT2_TAG_TYPE_BOOT_LOADER_NAME:
			minimum = 9;
			if (((const u8 *)tag)[tag->size - 1] != 0) {
				return (0);
			}
			break;
		case MULTIBOOT2_TAG_TYPE_MODULE:
			minimum = 17;
			if (tag->size < minimum) {
				return (0);
			}
			module = (const void *)tag;
			if (module->mod_start > module->mod_end ||
			    ((const u8 *)tag)[tag->size - 1] != 0) {
				return (0);
			}
			break;
		case MULTIBOOT2_TAG_TYPE_MMAP:
			minimum = sizeof(*map);
			if (tag->size < minimum) {
				return (0);
			}
			map = (const void *)tag;
			if (map->entry_size < sizeof(*entry) ||
			    (tag->size - minimum) % map->entry_size != 0) {
				return (0);
			}
			for (index = minimum; index < tag->size;
			    index += map->entry_size) {
				entry = (const void *)((const u8 *)tag + index);
				if (entry->base_addr > ~0ULL - entry->length) {
					return (0);
				}
			}
			break;
		case MULTIBOOT2_TAG_TYPE_FRAMEBUFFER:
			minimum = sizeof(*fb);
			if (tag->size < minimum) {
				return (0);
			}
			fb = (const void *)tag;
			if (fb->framebuffer_type == MULTIBOOT2_FRAMEBUFFER_TYPE_RGB) {
				minimum += 6;
			}
			break;
		case MULTIBOOT2_TAG_TYPE_BASIC_MEMINFO:
		case MULTIBOOT2_TAG_TYPE_EFI64:
		case MULTIBOOT2_TAG_TYPE_EFI64_IH:
		case MULTIBOOT2_TAG_TYPE_SMBIOS:
			minimum = 16;
			break;
		case MULTIBOOT2_TAG_TYPE_EFI32:
		case MULTIBOOT2_TAG_TYPE_EFI32_IH:
		case MULTIBOOT2_TAG_TYPE_LOAD_BASE_ADDR:
			minimum = 12;
			break;
		case MULTIBOOT2_TAG_TYPE_ACPI_OLD:
			minimum = 28;
			break;
		case MULTIBOOT2_TAG_TYPE_ACPI_NEW:
			minimum = 44;
			break;
		case MULTIBOOT2_TAG_TYPE_ROOT_VOLUME:
			minimum = sizeof(multiboot2_root_volume_t);
			break;
		}
		if (tag->size < minimum) {
			return (0);
		}
		step = ((u64)tag->size + 7) & ~7ULL;
	}
	return (0);
}

static inline multiboot2_tag_t *
multiboot2_find_tag(multiboot2_info_t *info, u32 type)
{
	multiboot2_tag_t *tag;
	u64 offset;

	if (!multiboot2_valid(info)) {
		return (NULL);
	}
	for (offset = 8; offset < info->total_size - 8;
	    offset += ((u64)tag->size + 7) & ~7ULL) {
		tag = (void *)((u8 *)info + offset);
		if (tag->type == type) {
			return (tag);
		}
	}
	return (NULL);
}

static inline int
multiboot2_find_module(multiboot2_info_t *info, const char *name,
    void **out_start, u32 *out_size)
{
	multiboot2_tag_module_t *module;
	multiboot2_tag_t *tag;
	u64 offset;

	if (!multiboot2_valid(info) || name == NULL) {
		return (-1);
	}
	for (offset = 8; offset < info->total_size - 8;
	    offset += ((u64)tag->size + 7) & ~7ULL) {
		tag = (void *)((u8 *)info + offset);
		if (tag->type != MULTIBOOT2_TAG_TYPE_MODULE) {
			continue;
		}
		module = (void *)tag;
		if (strcmp(module->cmdline, name) != 0) {
			continue;
		}
		if (out_start != NULL) {
			*out_start = (void *)(u64)module->mod_start;
		}
		if (out_size != NULL) {
			*out_size = module->mod_end - module->mod_start;
		}
		return (0);
	}
	return (-1);
}

static inline u64
multiboot2_get_ram_kb(multiboot2_info_t *info)
{
	multiboot2_tag_basic_meminfo_t *basic;
	multiboot2_tag_mmap_t *map;
	multiboot2_mmap_entry_t *entry;
	u64 total, offset;

	map = (void *)multiboot2_find_tag(info, MULTIBOOT2_TAG_TYPE_MMAP);
	if (map == NULL) {
		basic = (void *)multiboot2_find_tag(info,
		    MULTIBOOT2_TAG_TYPE_BASIC_MEMINFO);
		return (basic != NULL ? (u64)basic->mem_lower +
		    basic->mem_upper + 1024 : 0);
	}
	total = 0;
	for (offset = sizeof(*map); offset < map->size;
	    offset += map->entry_size) {
		entry = (void *)((u8 *)map + offset);
		if (entry->type == MULTIBOOT2_MEMORY_AVAILABLE) {
			if (entry->length > ~0ULL - total) {
				return (~0ULL / 1024);
			}
			total += entry->length;
		}
	}
	return (total / 1024);
}

#endif
