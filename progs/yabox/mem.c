/* !DEFINES!

$define %func main as start with args void

*/

/* !SPACE!

$space %export main

*/

/*
 * BSD 2-Clause License
 *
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

#include <errno.h>
#include <native.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "yabox.h"

int
main(void)
{
	struct api_meminfo mi;
	struct api_kmeminfo ki;
	int code;

	if (sysMemInfo(&mi) < 0) {
		code = errno;
		ybx_error("mem", NULL, code);
		return (1);
	}

	puts("=== Memory Info ===");
	printf("RAM total      : ");
	printf("%lu", mi.ram_total_kb);
	puts(" KB");
	printf("RAM free       : ");
	printf("%lu", mi.ram_free_kb);
	puts(" KB");
	puts("");
	printf("Pages total    : ");
	printf("%lu", mi.pages_total);
	putchar('\n');
	printf("Pages free     : ");
	printf("%lu", mi.pages_free);
	putchar('\n');
	printf("Pages active   : ");
	printf("%lu", mi.pages_active);
	putchar('\n');
	printf("Pages inactive : ");
	printf("%lu", mi.pages_inactive);
	putchar('\n');
	printf("Pages cache    : ");
	printf("%lu", mi.pages_cache);
	putchar('\n');
	printf("Pages wired    : ");
	printf("%lu", mi.pages_wired);
	putchar('\n');
	puts("");
	printf("User mmap base : 0x");
	printf("%lx", mi.mmap_base);
	putchar('\n');
	printf("User mmap limit: 0x");
	printf("%lx", mi.mmap_limit);
	putchar('\n');
	printf("User heap size : ");
	printf("%lu", mi.user_heap_size_kb / 1024);
	puts(" MB");

	if (procPerm(0) != API_PROC_PERM_KUSR) {
		return (0);
	}
	if (sysKmemInfo(&ki) < 0) {
		code = errno;
		puts("");
		if (code == EPERM) {
			puts("kmem info: permission denied");
		} else {
			ybx_error("kmem info", NULL, code);
		}
		return (1);
	}
	puts("");
	puts("=== Kernel Memory (kusr) ===");
	printf("Kmem heap total: ");
	printf("%lu", ki.kmem_heap_total_kb);
	puts(" KB");
	printf("Kmem heap used : ");
	printf("%lu", ki.kmem_heap_used_kb);
	puts(" KB");
	printf("Kmem heap free : ");
	printf("%lu", ki.kmem_heap_free_kb);
	puts(" KB");
	printf("Bootmem free   : ");
	printf("%lu", ki.bootmem_free_kb);
	puts(" KB");
	return (0);
}
