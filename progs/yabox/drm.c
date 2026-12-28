/* !DEFINES!

$define %func main as start with args int argc, char **argv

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
#include <stdio.h>
#include <string.h>
#include "yabox.h"

int
main(int argc, char **argv)
{
	struct api_drm_driver_entry drivers[32];
	uint32_t count, id, i;

	if (argc == 2 && !strcmp(argv[1], "list")) {
		if (drmDriverList(drivers, 32, &count) < 0) {
			ybx_error("drm", "list", errno);
			return (1);
		}
		puts("ID\tNAME\tSTATUS");
		for (i = 0; i < count && i < 32; i++) {
			printf("%u\t%s\t%s\n", drivers[i].id, drivers[i].name,
			    drivers[i].active ? "active" : "");
		}
		return (0);
	}
	if (argc == 4 && !strcmp(argv[1], "switch") &&
	    !strcmp(argv[2], "--id") && argv[3][0] >= '0' &&
	    argv[3][0] <= '9' && !ybx_parse_u32(argv[3], &id)) {
		if (drmDriverSwitch(id) < 0) {
			ybx_error("drm", "switch", errno);
			return (1);
		}
		return (0);
	}
	fprintf(stderr, "usage: drm list | drm switch --id <id>\n");
	return (2);
}
