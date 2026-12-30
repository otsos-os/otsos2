/*
 * Copyright (c) 2026, otsos team
 *
 * BSD 2-clause license.
 */

#include <kernel/api/api.h>
#include <kernel/sysctl/sysctl.h>
#include <kernel/bootmem.h>
#include <kernel/process.h>
#include <mm/vm/vm_page.h>
#include <mm/kmem.h>
#include <mlibc/mlibc.h>

struct memory_view {
	u64 ram_total_kb;
	u64 ram_free_kb;
	u64 pages_total;
	u64 pages_free;
	u64 pages_active;
	u64 pages_inactive;
	u64 pages_cache;
	u64 pages_wired;
	u64 mmap_base;
	u64 mmap_limit;
};

struct heap_view {
	u64 kmem_heap_total_kb;
	u64 kmem_heap_used_kb;
	u64 kmem_heap_free_kb;
	u64 bootmem_free_kb;
};

static int
sample_meminfo(void *data)
{
	struct memory_view *info;
	u64 free_pages, total_pages;

	info = data;
	free_pages = vm_page_count_free();
	total_pages = vm_page_count_total();
	info->ram_total_kb = total_pages * (PAGE_SIZE / 1024);
	info->ram_free_kb = free_pages * (PAGE_SIZE / 1024);
	info->pages_total = total_pages;
	info->pages_free = free_pages;
	vm_page_queue_counts(&info->pages_active, &info->pages_inactive,
	    &info->pages_cache, &info->pages_wired);
	info->mmap_base = MMAP_BASE;
	info->mmap_limit = MMAP_LIMIT;
	return (0);
}

static int
sample_kmeminfo(void *data)
{
	struct heap_view *info;

	info = data;
	info->kmem_heap_total_kb = kmem_total_bytes() / 1024;
	info->kmem_heap_used_kb = kmem_used_bytes() / 1024;
	info->kmem_heap_free_kb = kmem_free_bytes() / 1024;
	info->bootmem_free_kb = bootmem_free_bytes() / 1024;
	return (0);
}

static const struct ctl_field memory_fields[] = {
	CTL_FIELD(memory_view, ram_total_kb,
	    "vm.ram.total_kb", SYSCTL_U64, 0,
	    "VM-managed physical memory in KiB"),
	CTL_FIELD(memory_view, ram_free_kb,
	    "vm.ram.free_kb", SYSCTL_U64, 0,
	    "Free physical memory in KiB"),
	CTL_FIELD(memory_view, pages_total,
	    "vm.page.total", SYSCTL_U64, 0,
	    "Managed pages"),
	CTL_FIELD(memory_view, pages_free,
	    "vm.page.free", SYSCTL_U64, 0,
	    "Free pages"),
	CTL_FIELD(memory_view, pages_active,
	    "vm.page.active", SYSCTL_U64, 0,
	    "Active pages"),
	CTL_FIELD(memory_view, pages_inactive,
	    "vm.page.inactive", SYSCTL_U64, 0,
	    "Inactive pages"),
	CTL_FIELD(memory_view, pages_cache,
	    "vm.page.cache", SYSCTL_U64, 0,
	    "Cached pages"),
	CTL_FIELD(memory_view, pages_wired,
	    "vm.page.wired", SYSCTL_U64, 0,
	    "Wired pages"),
	CTL_FIELD(memory_view, mmap_base,
	    "vm.map.base", SYSCTL_U64, 0,
	    "Start of user mappings"),
	CTL_FIELD(memory_view, mmap_limit,
	    "vm.map.limit", SYSCTL_U64, 0,
	    "End of user mappings"),
};
CTL_SOURCE(memory_source, memory_view, memory_fields,
    sample_meminfo, NULL);

static const struct ctl_field heap_fields[] = {
	CTL_FIELD(heap_view, kmem_heap_total_kb,
	    "vm.kmem.total_kb", SYSCTL_U64, SYSCTL_PRIV,
	    "Kernel heap capacity in KiB"),
	CTL_FIELD(heap_view, kmem_heap_used_kb,
	    "vm.kmem.used_kb", SYSCTL_U64, SYSCTL_PRIV,
	    "Allocated kernel heap in KiB"),
	CTL_FIELD(heap_view, kmem_heap_free_kb,
	    "vm.kmem.free_kb", SYSCTL_U64, SYSCTL_PRIV,
	    "Free kernel heap in KiB"),
	CTL_FIELD(heap_view, bootmem_free_kb,
	    "vm.boot.free_kb", SYSCTL_U64, SYSCTL_PRIV,
	    "Free boot memory in KiB"),
};
CTL_SOURCE(heap_source, heap_view, heap_fields,
    sample_kmeminfo, NULL);
