/*
 * yes - output a string repeatedly until killed (Otsos userspace).
 *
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

#include <native.h>
#include <string.h>

static int
write_all(int output, const char *buffer, size_t length)
{
	ssize_t written;

	while (length != 0) {
		written = entityWrite(output, buffer, length);
		if (written <= 0) {
			return (-1);
		}
		buffer += written;
		length -= (size_t)written;
	}
	return (0);
}

static void
yes_write_pieces(int output, long argc, char **argv)
{
	long index;

	for (;;) {
		for (index = 1; index < argc; index++) {
			if (write_all(output, argv[index],
				    strlen(argv[index])) < 0) {
				procExit(1);
			}
			if (index + 1 < argc && write_all(output, " ", 1) < 0) {
				procExit(1);
			}
		}
		if (write_all(output, "\n", 1) < 0) {
			procExit(1);
		}
	}
}

int
main(int argc, char **argv, char **envp)
{
	char buffer[4096];
	size_t used, length;
	long index;
	int output, fits;

	(void)envp;
	(void)personality(API_PERSONALITY_NATIVE);
	output = ioGetStandard(IO_STANDARD_OUTPUT);
	if (argc <= 1 || argv == NULL) {
		for (;;) {
			if (write_all(output, "y\n", 2) < 0) {
				procExit(1);
			}
		}
	}
	used = 0;
	fits = 1;
	for (index = 1; index < argc; index++) {
		length = strlen(argv[index]);
		if (length >= sizeof(buffer) - used) {
			fits = 0;
			break;
		}
		memcpy(buffer + used, argv[index], length);
		used += length;
		if (index + 1 < argc) {
			buffer[used++] = ' ';
		}
	}
	if (!fits || used == sizeof(buffer)) {
		yes_write_pieces(output, argc, argv);
	}
	buffer[used++] = '\n';
	for (;;) {
		if (write_all(output, buffer, used) < 0) {
			procExit(1);
		}
	}
}
