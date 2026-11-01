/* !DEFINES!

$define %func probe_allocations as function with args text, size
$define %func main as start with args argc, argv

*/

/* !SPACE!

$space %internal probe_allocations
$space %export main

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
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

#include <pm_release.h>
#include <pm_file.h>
#include "../../../libc/LibPkg/tests/host_fault.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
probe_allocations(const char *text, size_t size)
{
	struct pm_release release;
	size_t successes;
	int ret;

	for (successes = 0;; successes++) {
		host_fault_alloc(successes);
		ret = pm_release_parse(text, size, &release);
		host_fault_alloc(-1);
		if (ret == PKG_OK) {
			pm_release_free(&release);
			return (PKG_OK);
		}
		if (ret != PKG_ENOMEM || release.count != 0 ||
		    release.indexes != NULL) {
			return (PKG_EVERIFY);
		}
	}
}

int
main(int argc, char **argv)
{
	struct pm_release release;
	struct pm_file file;
	const struct pm_index *index;
	char *text;
	size_t size, i, j;
	int ret;

	if (argc < 5) {
		return (2);
	}
	ret = pm_file_read_all(argv[2], &text, &size);
	if (ret != PKG_OK) {
		return (1);
	}
	if (strcmp(argv[1], "alloc") == 0) {
		ret = probe_allocations(text, size);
		free(text);
		return (ret == PKG_OK ? 0 : 1);
	}
	ret = pm_release_parse(text, size, &release);
	free(text);
	if (ret == PKG_OK) {
		ret = pm_release_check(&release, argv[3],
		    strtoll(argv[4], NULL, 10), 1);
		if (ret == PKG_OK && argc == 7) {
			index = NULL;
			for (i = 0; i < release.count; i++) {
				if (strcmp(release.indexes[i].path,
				    argv[5]) == 0) {
					index = &release.indexes[i];
					break;
				}
			}
			ret = index == NULL ? PKG_ENOTFOUND :
			    pm_file_open(argv[6], &file);
			if (ret == PKG_OK) {
				ret = pm_index_verify(index, &file.source);
				pm_file_close(&file);
			}
		}
		if (ret == PKG_OK) {
			printf("%zu %lld %lld %d\n", release.count,
			    (long long)release.date,
			    (long long)release.valid_until, release.by_hash);
			index = pm_release_index(&release, "main", "amd64");
			printf("%s\n", index == NULL ? "-" : index->path);
			for (i = 0; i < release.count; i++) {
				index = &release.indexes[i];
				printf("%s %llu ", index->path,
				    (unsigned long long)index->size);
				for (j = 0; j < 32; j++) {
					printf("%02x", index->sha256[j]);
				}
				putchar(' ');
				for (j = 0; j < 64; j++) {
					printf("%02x", index->sha512[j]);
				}
				putchar('\n');
			}
		}
		pm_release_free(&release);
	}
	if (ret != PKG_OK) {
		fprintf(stderr, "%d\n", ret);
	}
	return (ret == PKG_OK ? 0 : 1);
}
