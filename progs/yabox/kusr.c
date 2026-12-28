/* !DEFINES!

$define %func authenticate as function with args int input
$define %func main as start with args int argc, char **argv, char **envp

*/

/* !SPACE!

$space %internal authenticate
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

static int
authenticate(int input)
{
	struct api_con_mode saved;
	char pass[128], byte;
	volatile char *wipe;
	size_t n;
	int done, result;

	if (conEnterRaw(input, &saved) < 0) {
		fprintf(stderr, "kusr: interactive console required\n");
		return (-1);
	}
	fprintf(stderr, "kusr password: ");
	fflush(stderr);
	n = done = 0;
	while (entityRead(input, &byte, 1) == 1) {
		if (byte == '\r' || byte == '\n') {
			done = 1;
			break;
		}
		if (byte == 3 || byte == 4 || !byte) {
			break;
		}
		if (byte == '\b' || byte == 127) {
			if (n) {
				do {
					n--;
				} while (n && (pass[n] & 0xc0) == 0x80);
			}
		} else if (n < sizeof(pass) - 1) {
			pass[n++] = byte;
		} else {
			conFlush(input, CON_FLUSH_INPUT);
			break;
		}
	}
	pass[n] = 0;
	result = -1;
	if (!conRestoreMode(input, &saved) && done && n) {
		result = kusrAuth(pass);
	}
	wipe = pass;
	for (n = 0; n < sizeof(pass); n++) {
		wipe[n] = 0;
	}
	fprintf(stderr, "\n");
	return (result);
}

int
main(int argc, char **argv, char **envp)
{
	struct api_con_mode saved;
	char path[YBX_PATH_MAX];
	int io[IO_STANDARD_COUNT];
	int pid, got, status, tty;

	if (argc < 2 || !argv[1][0]) {
		fprintf(stderr, "usage: kusr command [args...]\n");
		return (2);
	}
	if (strchr(argv[1], '/')) {
		if (ybx_copy_path(path, sizeof(path), argv[1]) < 0) {
			return (126);
		}
	} else if (ybx_join_path(path, sizeof(path), "/usr/bin",
	    argv[1]) < 0) {
		return (126);
	}
	if (ioGetStandards(io) < 0) {
		return (1);
	}
	if (procPerm(0) != API_PROC_PERM_KUSR && authenticate(io[0])) {
		fprintf(stderr, "kusr: authentication failed\n");
		return (1);
	}
	tty = conGetMode(io[0], &saved) == 0;
	pid = procSpawnIo(path, argv + 1, envp, io, API_PROC_SPAWN_ABI_POSIX);
	if (pid < 0) {
		status = errno;
		ybx_error("kusr", path, status);
		return (status == ENOENT ? 127 : 126);
	}
	if (tty) {
		conSetForeground(io[0], pid);
	}
	do {
		got = procWait(&status);
	} while (got < 0 && errno == EINTR);
	if (tty) {
		conSetForeground(io[0], procGetpid());
		conRestoreMode(io[0], &saved);
	}
	return (got == pid ? status : 1);
}
