/* !DEFINES!

$define %type test_input as fragmented compressed input
$define %type test_output as expected decompression output cursor
$define %func test_versions as procedure with args void
$define %func test_control as procedure with args void
$define %func test_solver as procedure with args void
$define %func test_read as function with args input, buffer, size
$define %func test_write as function with args output, bytes, size
$define %func test_file as function with args path, allocated bytes, size
$define %func test_compressed as function with args kind, input, expected
$define %func main as start with args argc, argv

*/

/* !SPACE!

$space %internal test_versions, test_control, test_solver
$space %internal test_read, test_write, test_file, test_compressed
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

#include <archive_stream.h>
#include <pkg_db.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct test_input {
	const unsigned char *data;
	size_t size, offset, fragment;
};

struct test_output {
	const unsigned char *data;
	size_t size, offset;
};

static void
test_versions(void)
{
	static const char *const ordered[] = {
	    "0~",      "0",
	    "0+",      "1.0~beta",
	    "1.0~rc1", "1.0",
	    "1.0-1",   "1.0-2",
	    "1.0-10",  "1.0a",
	    "1.0z",    "1.0+",
	    "1.0.1",   "1.00000000000000000000000000002",
	    "2",       "1:0",
	    "2:0"};
	size_t i, j;

	for (i = 0; i < sizeof(ordered) / sizeof(ordered[0]); i++) {
		assert(pkg_version_valid(ordered[i]));
		assert(pkg_version_compare(ordered[i], ordered[i]) == 0);
		for (j = i + 1; j < sizeof(ordered) / sizeof(ordered[0]); j++) {
			assert(pkg_version_compare(ordered[i], ordered[j]) < 0);
			assert(pkg_version_compare(ordered[j], ordered[i]) > 0);
		}
	}
	assert(pkg_version_compare("1.0", "0:1.0-0") == 0);
	assert(pkg_version_compare("0002:1", "2:1") == 0);
	assert(pkg_version_compare("1.00", "1.0") == 0);
	assert(!pkg_version_valid("one"));
	assert(!pkg_version_valid("1:"));
	assert(!pkg_version_valid("1.0-"));
	assert(!pkg_version_valid("a:1.0"));
	assert(!pkg_version_valid("1.0 2"));
	assert(pkg_version_satisfies("2", PKG_REL_GE, "1"));
	assert(!pkg_version_satisfies("1", PKG_REL_GT, "1"));
}

static void
test_control(void)
{
	static const char text[] =
	    "Package: alpha\r\nVersion: 1\r\nArchitecture: amd64\r\n"
	    "Description: first\r\n second\r\n .\r\n third\r\n\r\n";
	struct pkg_field field;
	struct pkg_control cursor;
	static const char duplicate[] = "Package: alpha\npackage: beta\n";
	struct pkg_slice paragraph;
	char *description;

	pkg_control_init(&cursor, text, sizeof(text) - 1);
	assert(pkg_control_next(&cursor, &paragraph) == PKG_ITEM);
	assert(pkg_field_get(paragraph, "DESCRIPTION", &field) == PKG_ITEM);
	assert(pkg_field_text(&field, &description) == PKG_OK);
	assert(strcmp(description, "first\nsecond\n\nthird") == 0);
	free(description);
	assert(pkg_control_next(&cursor, &paragraph) == PKG_DONE);
	paragraph.data = duplicate;
	paragraph.size = sizeof(duplicate) - 1;
	assert(pkg_field_get(paragraph, "Package", &field) == PKG_EFORMAT);
}

static void
test_solver(void)
{
	static const char catalogue[] =
	    "Package: app\nVersion: 1\nArchitecture: amd64\n"
	    "Depends: libx (>= 2) | fallback\nRecommends: trouble\n\n"
	    "Package: app\nVersion: 2\nArchitecture: amd64\n"
	    "Depends: unavailable\n\n"
	    "Package: libx\nVersion: 2\nArchitecture: amd64\n"
	    "Conflicts: blocked\n\n"
	    "Package: fallback\nVersion: 1\nArchitecture: amd64\n\n"
	    "Package: blocked\nVersion: 1\nArchitecture: amd64\n\n"
	    "Package: trouble\nVersion: 1\nArchitecture: amd64\n"
	    "Conflicts: blocked\n\n"
	    "Package: provider\nVersion: 5\nArchitecture: amd64\n"
	    "Provides: virtual-api (= 3)\n\n"
	    "Package: unused\nVersion: 1\nArchitecture: amd64\n"
	    "Depends: fallback\n\n";
	static const char bad[] =
	    "Package: valid\nVersion: 1\nArchitecture: amd64\n\nBroken\n";
	struct pkg_request request;
	struct pkg_solve_policy policy;
	struct pkg_plan plan;
	struct pkg_db db;
	size_t initial;

	pkg_db_init(&db);
	assert(pkg_db_import(&db, catalogue, sizeof(catalogue) - 1, "test") ==
	       0);
	db.packages[4].flags = PKG_INSTALLED;
	memset(&policy, 0, sizeof(policy));
	policy.architecture = "amd64";
	policy.install_recommends = 1;
	memset(&request, 0, sizeof(request));
	request.name = "app";
	assert(pkg_solve(&db, &request, 1, &policy, &plan) == PKG_OK);
	assert(plan.selected[0] && !plan.selected[1] && !plan.selected[2]);
	assert(plan.selected[3] && plan.selected[4] && !plan.selected[5]);
	assert(!plan.selected[6] && !plan.selected[7]);
	pkg_plan_free(&plan);
	request.name = "virtual-api";
	request.version = "3";
	assert(pkg_solve(&db, &request, 1, &policy, &plan) == PKG_OK);
	assert(plan.selected[6]);
	pkg_plan_free(&plan);
	request.version = "4";
	assert(pkg_solve(&db, &request, 1, &policy, &plan) == PKG_ENOTFOUND);
	initial = db.count;
	assert(pkg_db_import(&db, bad, sizeof(bad) - 1, "bad") == PKG_EFORMAT);
	assert(db.count == initial);
	pkg_db_free(&db);
}

static long
test_read(void *argument, void *buffer, size_t size)
{
	struct test_input *input;

	input = argument;
	if (size > input->size - input->offset) {
		size = input->size - input->offset;
	}
	if (size > input->fragment) {
		size = input->fragment;
	}
	memcpy(buffer, input->data + input->offset, size);
	input->offset += size;
	return ((long)size);
}

static int
test_write(void *argument, const void *data, size_t size)
{
	struct test_output *output;

	output = argument;
	if (size > output->size - output->offset ||
	    memcmp(data, output->data + output->offset, size) != 0) {
		return (LA_INF_CORRUPT);
	}
	output->offset += size;
	return (0);
}

static int
test_file(const char *path, unsigned char **data, size_t *size)
{
	FILE *file;
	long length;

	file = fopen(path, "rb");
	if (file == NULL || fseek(file, 0, SEEK_END) != 0) {
		return (-1);
	}
	length = ftell(file);
	if (length < 0 || fseek(file, 0, SEEK_SET) != 0) {
		fclose(file);
		return (-1);
	}
	*size = (size_t)length;
	*data = malloc(*size + 1);
	if (*data == NULL || fread(*data, 1, *size, file) != *size) {
		free(*data);
		fclose(file);
		return (-1);
	}
	fclose(file);
	return (0);
}

static int
test_compressed(const char *kind, const char *encoded, const char *plain)
{
	struct test_input input;
	struct test_output output;
	unsigned char *compressed, *expected;
	size_t compressed_size, expected_size, fragment;
	int ret;

	assert(test_file(encoded, &compressed, &compressed_size) == 0);
	assert(test_file(plain, &expected, &expected_size) == 0);
	for (fragment = 1; fragment <= 4096; fragment *= 16) {
		input.data = compressed;
		input.size = compressed_size;
		input.offset = 0;
		input.fragment = fragment;
		output.data = expected;
		output.size = expected_size;
		output.offset = 0;
		ret = strcmp(kind, "xz") == 0
			  ? la_xz_stream(test_read, &input, compressed_size,
					 test_write, &output)
			  : la_gzip_stream(test_read, &input, compressed_size,
					   test_write, &output);
		if (ret != 0 || output.offset != expected_size) {
			fprintf(stderr,
				"%s: fragment=%zu error=%d output=%zu/%zu\n",
				encoded, fragment, ret, output.offset,
				expected_size);
			free(compressed);
			free(expected);
			return (1);
		}
	}
	/* A damaged footer/trailer must fail after producing the content. */
	compressed[compressed_size - 1] ^= 1;
	input.offset = 0;
	output.offset = 0;
	ret = strcmp(kind, "xz") == 0
		  ? la_xz_stream(test_read, &input, compressed_size, test_write,
				 &output)
		  : la_gzip_stream(test_read, &input, compressed_size,
				   test_write, &output);
	assert(ret != 0);
	free(compressed);
	free(expected);
	return (0);
}

int
main(int argc, char **argv)
{
	if (argc == 4) {
		return (test_compressed(argv[1], argv[2], argv[3]));
	}
	assert(argc == 1);
	test_versions();
	test_control();
	test_solver();
	puts("LibPkg metadata and dependency tests passed");
	return (0);
}
