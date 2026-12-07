/*
 * Copyright (c) 2026, otsos team
 *
 * BSD 2-clause license.
 */

#include <kernel/api/api.h>
#include <kernel/useraddr.h>
#include <kernel/bootmem.h>
#include <kernel/process.h>
#include <mm/vm/vm_page.h>
#include <mm/kmem.h>
#include <mlibc/mlibc.h>

int
api_meminfo(struct api_meminfo *buf)
{
	struct api_meminfo info;
	u64 free_pages, total_pages;

	memset(&info, 0, sizeof(info));
	free_pages = vm_page_count_free();
	total_pages = vm_page_count_total();
	info.ram_total_kb = bootmem_highest_addr() / 1024;
	info.ram_free_kb = free_pages * 4;
	info.pages_total = total_pages;
	info.pages_free = free_pages;
	vm_page_queue_counts(&info.pages_active, &info.pages_inactive,
	    &info.pages_cache, &info.pages_wired);
	info.user_heap_base = MMAP_BASE;
	info.user_heap_size_kb = (MMAP_LIMIT - MMAP_BASE) / 1024;
	info.mmap_base = MMAP_BASE;
	info.mmap_limit = MMAP_LIMIT;
	return (copyout(&info, buf, sizeof(info)) == 0 ?
	    0 : -API_ERR_BAD_ADDR);
}

int
api_kmeminfo(struct api_kmeminfo *buf)
{
	struct api_kmeminfo info;

	if (!proc_has_privilege(process_current())) {
		return (-API_ERR_PERM);
	}
	memset(&info, 0, sizeof(info));
	info.kmem_heap_total_kb = kmem_total_bytes() / 1024;
	info.kmem_heap_used_kb = kmem_used_bytes() / 1024;
	info.kmem_heap_free_kb = kmem_free_bytes() / 1024;
	info.bootmem_free_kb = bootmem_free_bytes() / 1024;
	return (copyout(&info, buf, sizeof(info)) == 0 ?
	    0 : -API_ERR_BAD_ADDR);
}
