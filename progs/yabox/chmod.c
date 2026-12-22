/* !DEFINES!

$define %type uint32_t as 32 bit unsigned
$define %func parse_mode as function with args const char *, uint32_t *
$define %func chmod_path as function with args const char *, uint32_t
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal parse_mode, chmod_path
$space %export main

*/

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

#include <errno.h>
#include <native.h>
#include <stdint.h>
#include <stdio.h>
#include "yabox.h"

static int
parse_mode(const char *text, uint32_t *mode)
{
	const char	*p;
	uint32_t	value;

	if (text == NULL || text[0] == '\0') {
		return (-1);
	}
	value = 0;
	for (p = text; *p != '\0'; p++) {
		if (*p < '0' || *p > '7') {
			return (-1);
		}
		value = (value << 3) | (uint32_t)(*p - '0');
		if (value > 07777U) {
			return (-1);
		}
	}
	*mode = value;
	return (0);
}

static int
chmod_path(const char *path, uint32_t mode)
{
	struct api_fs_attr	attr;
	int			code;

	attr.mask = API_FS_ATTR_MODE;
	attr.mode = mode;
	attr.uid = 0;
	attr.gid = 0;
	attr.atime = 0;
	attr.mtime = 0;
	attr.atime_nsec = 0;
	attr.mtime_nsec = 0;
	if (fsSetAttr(path, &attr) < 0) {
		code = errno;
		ybx_error("chmod", path, code);
		return (1);
	}
	return (0);
}

int
main(int argc, char **argv, char **envp)
{
	uint32_t	mode;
	int		i, status;

	(void)envp;
	if (argc < 3 || parse_mode(argv[1], &mode) != 0) {
		fprintf(stderr, "usage: chmod mode file ...\n");
		return (1);
	}
	status = 0;
	for (i = 2; i < argc; i++) {
		if (chmod_path(argv[i], mode) != 0) {
			status = 1;
		}
	}
	return (status);
}
