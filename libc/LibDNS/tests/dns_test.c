/* !DEFINES!

$define %func test_fail as procedure with args name
$define %func test_check as procedure with args condition, name
$define %func test_u16 as procedure with args output, value
$define %func test_answer as function with args packet, offset, owner,
	type, data, size
$define %func test_ipv4 as procedure with args void
$define %func test_query as procedure with args packet, size
$define %func test_responses as procedure with args query, query size
$define %func main as start with args void

*/

/* !SPACE!

$space %internal test_fail, test_check, test_u16, test_answer
$space %internal test_ipv4, test_query, test_responses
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

#include <libdns.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_DNS_ID	0x1234
#define TEST_DNS_A	1
#define TEST_DNS_CNAME	5

static unsigned int test_count;

static void
test_fail(const char *name)
{
	fprintf(stderr, "DNS test failed: %s\n", name);
	exit(1);
}

static void
test_check(int condition, const char *name)
{
	test_count++;
	if (!condition) {
		test_fail(name);
	}
}

static void
test_u16(unsigned char *output, uint16_t value)
{
	output[0] = (unsigned char)(value >> 8);
	output[1] = (unsigned char)value;
}

static size_t
test_answer(unsigned char *packet, size_t offset, uint16_t owner,
    uint16_t type, const unsigned char *data, uint16_t size)
{
	packet[offset++] = (unsigned char)(0xc0 | (owner >> 8));
	packet[offset++] = (unsigned char)owner;
	test_u16(packet + offset, type);
	offset += 2;
	test_u16(packet + offset, 1);
	offset += 2;
	packet[offset++] = 0;
	packet[offset++] = 0;
	packet[offset++] = 0;
	packet[offset++] = 60;
	test_u16(packet + offset, size);
	offset += 2;
	memcpy(packet + offset, data, size);
	return (offset + size);
}

static void
test_ipv4(void)
{
	const char *invalid[] = {
		"", "0.0.0.0", "1.2.3", "1.2.3.4.5", "256.1.1.1",
		"1..2.3", "01x.2.3.4"
	};
	uint32_t address;
	size_t i;
	int ret;

	ret = dns_ipv4_parse("192.0.2.15", &address);
	test_check(ret == DNS_OK && address == 0xc000020f,
	    "IPv4 literal");
	for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
		ret = dns_ipv4_parse(invalid[i], &address);
		test_check(ret == DNS_EFORMAT, invalid[i]);
	}
}

static void
test_query(unsigned char *packet, size_t *size)
{
	unsigned char small[16];
	int ret;

	ret = dns_query_build("example.org", TEST_DNS_ID, packet, 512, size);
	test_check(ret == DNS_OK, "DNS query");
	test_check(*size == 29, "DNS query size");
	test_check(packet[0] == 0x12 && packet[1] == 0x34 &&
	    packet[2] == 0x01 && packet[5] == 0x01,
	    "DNS query header");
	ret = dns_query_build("-bad.example", TEST_DNS_ID, packet, 512, size);
	test_check(ret == DNS_EFORMAT, "DNS bad label");
	ret = dns_query_build("example.org", TEST_DNS_ID, small, sizeof(small),
	    size);
	test_check(ret != DNS_OK, "DNS small output");
}

static void
test_responses(const unsigned char *query, size_t query_size)
{
	unsigned char packet[512], cname[8], address_data[4];
	size_t size, cname_offset;
	uint32_t address;
	int ret;

	address_data[0] = 192;
	address_data[1] = 0;
	address_data[2] = 2;
	address_data[3] = 42;
	memcpy(packet, query, query_size);
	packet[2] = 0x81;
	packet[3] = 0x80;
	test_u16(packet + 6, 1);
	size = test_answer(packet, query_size, 12, TEST_DNS_A,
	    address_data, sizeof(address_data));
	ret = dns_response_parse(packet, size, TEST_DNS_ID, "example.org",
	    &address);
	test_check(ret == DNS_OK && address == 0xc000022a,
	    "direct DNS answer");

	memcpy(packet, query, query_size);
	packet[2] = 0x81;
	packet[3] = 0x80;
	test_u16(packet + 6, 2);
	cname[0] = 5;
	memcpy(cname + 1, "alias", 5);
	cname[6] = 0xc0;
	cname[7] = 0x0c;
	cname_offset = query_size + 12;
	size = test_answer(packet, query_size, 12, TEST_DNS_CNAME, cname,
	    sizeof(cname));
	size = test_answer(packet, size, (uint16_t)cname_offset, TEST_DNS_A,
	    address_data, sizeof(address_data));
	ret = dns_response_parse(packet, size, TEST_DNS_ID, "example.org",
	    &address);
	test_check(ret == DNS_OK && address == 0xc000022a,
	    "CNAME DNS answer");

	packet[0] = 0x99;
	ret = dns_response_parse(packet, size, TEST_DNS_ID, "example.org",
	    &address);
	test_check(ret == DNS_ENOMATCH, "DNS transaction ID");
	packet[0] = 0x12;
	packet[2] |= 0x02;
	ret = dns_response_parse(packet, size, TEST_DNS_ID, "example.org",
	    &address);
	test_check(ret == DNS_EFORMAT, "truncated DNS response");
	packet[2] &= (unsigned char)~0x02;
	packet[3] = 0x83;
	ret = dns_response_parse(packet, size, TEST_DNS_ID, "example.org",
	    &address);
	test_check(ret == DNS_ENOTFOUND, "DNS name error");
	packet[3] = 0x80;
	test_u16(packet + 4, 2);
	ret = dns_response_parse(packet, size, TEST_DNS_ID, "example.org",
	    &address);
	test_check(ret == DNS_EFORMAT, "DNS question count");
	test_u16(packet + 4, 1);
	packet[12] = 0xc0;
	packet[13] = 0x0c;
	ret = dns_response_parse(packet, size, TEST_DNS_ID, "example.org",
	    &address);
	test_check(ret == DNS_EFORMAT, "DNS compression loop");

	memcpy(packet, query, query_size);
	packet[2] = 0x81;
	packet[3] = 0x80;
	test_u16(packet + 6, 2);
	size = test_answer(packet, query_size, 12, TEST_DNS_A,
	    address_data, sizeof(address_data));
	packet[size++] = 0xc0;
	ret = dns_response_parse(packet, size, TEST_DNS_ID, "example.org",
	    &address);
	test_check(ret == DNS_EFORMAT, "trailing malformed DNS answer");
}

int
main(void)
{
	unsigned char query[512];
	size_t query_size;

	test_ipv4();
	test_query(query, &query_size);
	test_responses(query, query_size);
	printf("DNS: %u query and response checks passed\n", test_count);
	return (0);
}
