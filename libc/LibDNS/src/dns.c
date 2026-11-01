/* !DEFINES!

$define %func dns_lower as function with args character
$define %func dns_equal as function with args left, right
$define %func dns_u16 as function with args data
$define %func dns_name as function with args data, size, offset, name
$define %func dns_question as function with args data, size, offset, host
$define %func dns_answer as function with args data, size, offset, count,
	name, next, address
$define %func dns_ipv4_parse as function with args text, address
$define %func dns_query_build as function with args host, id, output, capacity,
	size
$define %func dns_response_parse as function with args data, size, id, host,
	address

*/

/* !SPACE!

$space %internal dns_lower, dns_equal, dns_u16, dns_name, dns_question
$space %internal dns_answer
$space %export dns_ipv4_parse, dns_query_build, dns_response_parse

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

#include <libdns.h>

#include <string.h>

#define DNS_HEADER_SIZE	12
#define DNS_NAME_SIZE	254
#define DNS_TYPE_A	1
#define DNS_TYPE_CNAME	5
#define DNS_CLASS_IN	1

static unsigned char
dns_lower(unsigned char character)
{
	if (character >= 'A' && character <= 'Z') {
		return ((unsigned char)(character + ('a' - 'A')));
	}
	return (character);
}

static int
dns_equal(const char *left, const char *right)
{
	size_t i;

	for (i = 0; left[i] != 0 && right[i] != 0; i++) {
		if (dns_lower((unsigned char)left[i]) !=
		    dns_lower((unsigned char)right[i])) {
			return (0);
		}
	}
	return (left[i] == 0 && right[i] == 0);
}

static uint16_t
dns_u16(const unsigned char *data)
{
	return ((uint16_t)(((uint16_t)data[0] << 8) | data[1]));
}

static int
dns_name(const unsigned char *data, size_t size, size_t *offset,
    char name[DNS_NAME_SIZE])
{
	size_t position, next, used, label, i, hops;
	unsigned int pointer;
	int jumped;

	position = *offset;
	next = position;
	used = 0;
	hops = 0;
	jumped = 0;
	for (;;) {
		if (position >= size || hops++ > size) {
			return (DNS_EFORMAT);
		}
		label = data[position++];
		if ((label & 0xc0) == 0xc0) {
			if (position >= size) {
				return (DNS_EFORMAT);
			}
			pointer = (unsigned int)((label & 0x3f) << 8) |
			    data[position++];
			if (pointer >= size) {
				return (DNS_EFORMAT);
			}
			if (!jumped) {
				next = position;
				jumped = 1;
			}
			position = pointer;
			continue;
		}
		if ((label & 0xc0) != 0 || label > 63 ||
		    position > size || label > size - position) {
			return (DNS_EFORMAT);
		}
		if (label == 0) {
			if (!jumped) {
				next = position;
			}
			break;
		}
		if (used != 0) {
			if (used >= DNS_NAME_SIZE - 1) {
				return (DNS_EFORMAT);
			}
			name[used++] = '.';
		}
		if (label > DNS_NAME_SIZE - 1 - used) {
			return (DNS_EFORMAT);
		}
		for (i = 0; i < label; i++) {
			if (data[position + i] <= 0x20 ||
			    data[position + i] >= 0x7f) {
				return (DNS_EFORMAT);
			}
			name[used++] = (char)data[position + i];
		}
		position += label;
	}
	if (used == 0) {
		return (DNS_EFORMAT);
	}
	name[used] = 0;
	*offset = next;
	return (DNS_OK);
}

static int
dns_question(const unsigned char *data, size_t size, size_t *offset,
    const char *host)
{
	char name[DNS_NAME_SIZE];
	int ret;

	ret = dns_name(data, size, offset, name);
	if (ret != DNS_OK) {
		return (ret);
	}
	if (*offset > size || size - *offset < 4 || !dns_equal(name, host) ||
	    dns_u16(data + *offset) != DNS_TYPE_A ||
	    dns_u16(data + *offset + 2) != DNS_CLASS_IN) {
		return (DNS_EFORMAT);
	}
	*offset += 4;
	return (DNS_OK);
}

static int
dns_answer(const unsigned char *data, size_t size, size_t offset,
    uint16_t count, const char *name, char next[DNS_NAME_SIZE],
    uint32_t *address)
{
	char owner[DNS_NAME_SIZE], target[DNS_NAME_SIZE];
	size_t rdata, target_offset;
	uint32_t found_address;
	uint16_t type, class, length;
	unsigned int i;
	int found, have_address, ret;

	found = 0;
	have_address = 0;
	found_address = 0;
	next[0] = 0;
	for (i = 0; i < count; i++) {
		ret = dns_name(data, size, &offset, owner);
		if (ret != DNS_OK || offset > size || size - offset < 10) {
			return (DNS_EFORMAT);
		}
		type = dns_u16(data + offset);
		class = dns_u16(data + offset + 2);
		length = dns_u16(data + offset + 8);
		offset += 10;
		if (length > size - offset) {
			return (DNS_EFORMAT);
		}
		rdata = offset;
		offset += length;
		if (class != DNS_CLASS_IN || !dns_equal(owner, name)) {
			continue;
		}
		if (type == DNS_TYPE_A && length == 4) {
			found_address = ((uint32_t)data[rdata] << 24) |
			    ((uint32_t)data[rdata + 1] << 16) |
			    ((uint32_t)data[rdata + 2] << 8) | data[rdata + 3];
			have_address = 1;
			continue;
		}
		if (type != DNS_TYPE_CNAME) {
			continue;
		}
		target_offset = rdata;
		ret = dns_name(data, size, &target_offset, target);
		if (ret != DNS_OK || target_offset != rdata + length) {
			return (DNS_EFORMAT);
		}
		if (found && !dns_equal(next, target)) {
			return (DNS_EFORMAT);
		}
		memcpy(next, target, strlen(target) + 1);
		found = 1;
	}
	if (found && have_address) {
		return (DNS_EFORMAT);
	}
	if (have_address) {
		*address = found_address;
		return (found_address == 0 ? DNS_ENOTFOUND : DNS_OK);
	}
	return (found ? DNS_OK : DNS_ENOTFOUND);
}

int
dns_ipv4_parse(const char *text, uint32_t *address)
{
	const char *cursor;
	uint32_t value, result;
	unsigned int part, digits;

	if (text == NULL || address == NULL) {
		return (DNS_EINVAL);
	}
	cursor = text;
	result = 0;
	for (part = 0; part < 4; part++) {
		value = 0;
		digits = 0;
		while (*cursor >= '0' && *cursor <= '9') {
			value = value * 10 + (unsigned int)(*cursor - '0');
			if (value > 255 || ++digits > 3) {
				return (DNS_EFORMAT);
			}
			cursor++;
		}
		if (digits == 0 || (part != 3 && *cursor != '.') ||
		    (part == 3 && *cursor != 0)) {
			return (DNS_EFORMAT);
		}
		result = (result << 8) | value;
		if (part != 3) {
			cursor++;
		}
	}
	if (result == 0) {
		return (DNS_EFORMAT);
	}
	*address = result;
	return (DNS_OK);
}

int
dns_query_build(const char *host, uint16_t id, unsigned char *output,
    size_t capacity, size_t *size)
{
	const char *cursor, *dot;
	size_t used, label, i;

	if (host == NULL || output == NULL || size == NULL) {
		return (DNS_EINVAL);
	}
	if (capacity < DNS_HEADER_SIZE + 6) {
		return (DNS_EOVERFLOW);
	}
	memset(output, 0, DNS_HEADER_SIZE);
	output[0] = (unsigned char)(id >> 8);
	output[1] = (unsigned char)id;
	output[2] = 0x01;
	output[5] = 0x01;
	used = DNS_HEADER_SIZE;
	cursor = host;
	if (*cursor == 0 || strlen(host) > 253) {
		return (DNS_EFORMAT);
	}
	while (*cursor != 0) {
		dot = strchr(cursor, '.');
		label = dot == NULL ? strlen(cursor) : (size_t)(dot - cursor);
		if (label == 0 || label > 63 || used > capacity - 2 ||
		    label > capacity - used - 2) {
			return (DNS_EFORMAT);
		}
		for (i = 0; i < label; i++) {
			if (!((cursor[i] >= 'a' && cursor[i] <= 'z') ||
			    (cursor[i] >= 'A' && cursor[i] <= 'Z') ||
			    (cursor[i] >= '0' && cursor[i] <= '9') ||
			    cursor[i] == '-') ||
			    (i == 0 && cursor[i] == '-') ||
			    (i + 1 == label && cursor[i] == '-')) {
				return (DNS_EFORMAT);
			}
		}
		output[used++] = (unsigned char)label;
		memcpy(output + used, cursor, label);
		used += label;
		if (dot == NULL) {
			break;
		}
		cursor = dot + 1;
	}
	if (used > capacity - 5) {
		return (DNS_EOVERFLOW);
	}
	output[used++] = 0;
	output[used++] = 0;
	output[used++] = DNS_TYPE_A;
	output[used++] = 0;
	output[used++] = DNS_CLASS_IN;
	*size = used;
	return (DNS_OK);
}

int
dns_response_parse(const void *data, size_t size, uint16_t id,
    const char *host, uint32_t *address)
{
	const unsigned char *bytes;
	char current[DNS_NAME_SIZE], next[DNS_NAME_SIZE];
	size_t offset, answers;
	uint16_t flags, questions, count;
	unsigned int chain;
	int ret;

	if (data == NULL || host == NULL || address == NULL) {
		return (DNS_EINVAL);
	}
	if (size < DNS_HEADER_SIZE) {
		return (DNS_EFORMAT);
	}
	bytes = data;
	flags = dns_u16(bytes + 2);
	questions = dns_u16(bytes + 4);
	count = dns_u16(bytes + 6);
	if (dns_u16(bytes) != id) {
		return (DNS_ENOMATCH);
	}
	if ((flags & 0x8000) == 0 || (flags & 0x7800) != 0 ||
	    (flags & 0x0200) != 0) {
		return (DNS_EFORMAT);
	}
	if ((flags & 0x000f) != 0 || count == 0) {
		return (DNS_ENOTFOUND);
	}
	if (questions != 1) {
		return (DNS_EFORMAT);
	}
	offset = DNS_HEADER_SIZE;
	ret = dns_question(bytes, size, &offset, host);
	if (ret != DNS_OK) {
		return (ret);
	}
	answers = offset;
	if (strlen(host) >= sizeof(current)) {
		return (DNS_EFORMAT);
	}
	memcpy(current, host, strlen(host) + 1);
	for (chain = 0; chain <= count; chain++) {
		ret = dns_answer(bytes, size, answers, count, current, next,
		    address);
		if (ret != DNS_OK || next[0] == 0) {
			return (ret);
		}
		memcpy(current, next, strlen(next) + 1);
	}
	return (DNS_EFORMAT);
}
