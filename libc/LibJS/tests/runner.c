/* !DEFINES!
$define %func main as start with args int, char **
*/
/* !SPACE!
$space %export main
*/

/*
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

#include <js.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
run_file(js_vm *vm, const char *path)
{
	js_value result;
	FILE *file;
	char *source;
	long size;
	int status;

	file = fopen(path, "rb");
	if (file == NULL)
		return (-1);
	if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) < 0 ||
	    size > 1024 * 1024 || fseek(file, 0, SEEK_SET) != 0) {
		fclose(file);
		return (-1);
	}
	source = malloc((size_t)size + 1);
	if (source == NULL) {
		fclose(file);
		return (-1);
	}
	if (fread(source, 1, (size_t)size, file) != (size_t)size) {
		free(source);
		fclose(file);
		return (-1);
	}
	fclose(file);
	source[size] = '\0';
	status = js_eval(vm, source, (size_t)size, path, &result);
	if (status != 0)
		fprintf(stderr, "%s: %s\n", path, js_error(vm));
	else
		printf("PASS %s\n", path);
	free(source);
	return (status);
}

int
main(int argc, char **argv)
{
	js_options options;
	js_vm *vm;
	static const char *invalid[] = {"(a, ...rest, b) => b",
					"function f(...a, b) {}", "const f = ;",
					"throw\n42", "try {}"};
	const char *limited;
	size_t i;
	int status;

	vm = js_create(NULL);
	if (vm == NULL)
		return (1);
	status = run_file(vm, argc > 1 ? argv[1] : "tests/regression.js");
	for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
		if (js_eval(vm, invalid[i], strlen(invalid[i]), "<invalid>",
			    NULL) == 0) {
			fprintf(stderr, "Accepted invalid syntax: %s\n",
				invalid[i]);
			status = -1;
		}
	}
	js_destroy(vm);
	memset(&options, 0, sizeof(options));
	options.step_limit = 1000;
	vm = js_create(&options);
	if (vm == NULL)
		return (1);
	limited = "while (true) { try { while (true) {} } catch (e) {} }";
	if (js_eval(vm, limited, strlen(limited), "<budget>", NULL) == 0 ||
	    strstr(js_error(vm), "step limit") == NULL)
		status = -1;
	js_destroy(vm);
	return (status != 0);
}
