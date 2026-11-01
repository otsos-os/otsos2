/* !DEFINES!

$define %type host_buffer as owned host file bytes
$define %func host_read as function with args path, buffer
$define %func host_free as procedure with args buffer
$define %func host_write as function with args data, size
$define %func main as start with args count, arguments

*/

/* !SPACE!

$space %internal host_read, host_free, host_write
$space %export main

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES.
 */

#include <openpgp.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct host_buffer {
	uint8_t *data;
	size_t size;
};

static int
host_read(const char *path, struct host_buffer *buffer)
{
	FILE *file;
	long end;

	memset(buffer, 0, sizeof(*buffer));
	file = fopen(path, "rb");
	if (file == NULL || fseek(file, 0, SEEK_END) != 0) {
		if (file != NULL) {
			fclose(file);
		}
		return (-1);
	}
	end = ftell(file);
	if (end < 0 || fseek(file, 0, SEEK_SET) != 0) {
		fclose(file);
		return (-1);
	}
	buffer->size = (size_t)end;
	buffer->data = malloc(buffer->size == 0 ? 1 : buffer->size);
	if (buffer->data == NULL ||
	    fread(buffer->data, 1, buffer->size, file) != buffer->size) {
		fclose(file);
		free(buffer->data);
		memset(buffer, 0, sizeof(*buffer));
		return (-1);
	}
	fclose(file);
	return (0);
}

static void
host_free(struct host_buffer *buffer)
{
	free(buffer->data);
	memset(buffer, 0, sizeof(*buffer));
}

static int
host_write(const void *data, size_t size)
{
	return (fwrite(data, 1, size, stdout) == size ? 0 : -1);
}

int
main(int argc, char **argv)
{
	struct lopgp_keyring keyring;
	struct lopgp_result result;
	struct host_buffer key, message, signature;
	uint8_t *text;
	size_t text_size;
	int ret;

	if (argc < 4 || host_read(argv[2], &key) != 0 ||
	    host_read(argv[3], &message) != 0) {
		return (2);
	}
	memset(&signature, 0, sizeof(signature));
	ret = lopgp_keyring_parse(key.data, key.size, &keyring);
	if (ret != LOPGP_OK) {
		fprintf(stderr, "%s\n", lopgp_error(ret));
		host_free(&message);
		host_free(&key);
		return (1);
	}
	if (strcmp(argv[1], "clear") == 0) {
		ret = lopgp_verify_cleartext(&keyring, message.data,
		    message.size, &text, &text_size, &result);
		if (ret == LOPGP_OK && host_write(text, text_size) != 0) {
			ret = LOPGP_EINVAL;
		}
		lopgp_free(text);
	} else if (strcmp(argv[1], "detached") == 0 && argc == 5 &&
	    host_read(argv[4], &signature) == 0) {
		ret = lopgp_verify_detached(&keyring, message.data,
		    message.size, signature.data, signature.size, &result);
	} else {
		ret = LOPGP_EINVAL;
	}
	if (ret != LOPGP_OK) {
		fprintf(stderr, "%s\n", lopgp_error(ret));
	}
	host_free(&signature);
	lopgp_keyring_free(&keyring);
	host_free(&message);
	host_free(&key);
	return (ret == LOPGP_OK ? 0 : 1);
}
