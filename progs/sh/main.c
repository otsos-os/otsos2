/* !DEFINES!

$define %func script as function with args int fd, int check
$define %func interactive as function with args void
$define %func main as start with args int argc, char **argv, char **envp

*/

/* !SPACE!

$space %internal script
$space %internal interactive
$space %export main
$space %export sh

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

#include "sh.h"

struct shell sh;

static int
script(int fd, int check)
{
	Node *source, *program;

	source = read_text(fd);
	if (fd != ioGetStandard(IO_STANDARD_INPUT)) {
		dataClose(fd);
	}
	program = source ? parse(source->text) : NULL;
	interpret(check ? NULL : program);
	return (sh.status);
}

static int
interactive(void)
{
	char line[4096];
	char *source, *copy;
	Node *program;
	size_t len;
	int n;

	len = 0;
	source = NULL;
	while (!sh.exiting) {
		n = edit_line(line, sizeof(line), len != 0);
		if (n == -1) {
			if (len) {
				interpret(parse(source));
			}
			break;
		}
		if (n == -2) {
			len = 0;
			sh.status = 130;
			continue;
		}
		copy = realloc(source, len + n + 2);
		if (!copy) {
			free(source);
			return (1);
		}
		source = copy;
		if (len) {
			source[len++] = '\n';
		}
		memcpy(source + len, line, n + 1);
		len += n;
		program = parse(source);
		if (sh.incomplete) {
			collect(NULL);
			continue;
		}
		interpret(program);
		len = 0;
	}
	free(source);
	return (sh.status);
}

int
main(int argc, char **argv, char **envp)
{
	struct api_con_mode mode;
	Node *args;
	int fd, first, i, command, check;

	personality(API_PERSONALITY_NATIVE);
	sh.scope = sh.global = node(SCOPE, NULL, 0);
	sh.source = "sh";
	if (environment_init(envp) < 0) {
		fprintf(stderr, "sh: %s\n", sh.error);
		return (2);
	}
	if (argc == 2 && SAME(argv[1], "--help")) {
		puts("sh [-c code | -n file | file | -] [args...]");
		puts("  cmd | cmd   < file   > file   >> file   &&   ||");
		puts("  local name = $(pwd)    print(name, status)");
		puts("  for x in arg do print(x) end");
		puts("  function show(x) print(x) end");
		puts("  cd [dir]   exit [status]   source('file')");
		puts("  Tab complete   Right accept   Ctrl-R search");
		return (0);
	}
	command = argc > 1 && SAME(argv[1], "-c");
	check = argc > 1 && SAME(argv[1], "-n");
	if ((command || check) && argc < 3) {
		fprintf(stderr,
		    "usage: sh [-c code | -n file | file | -] [args...]\n");
		return (2);
	}
	first = command || check ? 3 : 2;
	args = list();
	for (i = first; i < argc; i++) {
		append(args, string(argv[i]));
	}
	bind_value("arg", args, 1);
	if (command) {
		interpret(parse(argv[2]));
		return (sh.status);
	}
	fd = ioGetStandard(IO_STANDARD_INPUT);
	if (argc < 2) {
		return (conGetMode(fd, &mode) == 0 ? interactive() :
		    script(fd, check));
	}
	sh.source = argv[check ? 2 : 1];
	if (SAME(sh.source, "-")) {
		return (script(fd, check));
	}
	fd = dataOpen(sh.source, API_OPEN_READ);
	if (fd < 0) {
		fprintf(stderr, "sh: %s: %s\n", sh.source, strerror(errno));
		return (1);
	}
	return (script(fd, check));
}
