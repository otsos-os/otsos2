/* !DEFINES!

$define %func print_padded as procedure with args int v, int width
$define %func is_leap as function with args int y
$define %func days_in_month_int as function with args int y, int m
$define %func print_datetime as procedure with args uint64_t sec
$define %func print_duration as procedure with args uint64_t sec
$define %func main as start with args void

*/

/* !SPACE!

$space %internal print_padded
$space %internal is_leap
$space %internal days_in_month_int
$space %internal print_datetime
$space %internal print_duration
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
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "yabox.h"

static void
print_padded(int v, int width)
{
	char tmp[12];
	int t;

	t = 0;
	if (v == 0) {
		tmp[t++] = '0';
	} else {
		while (v > 0) {
			tmp[t++] = (char)('0' + (v % 10));
			v /= 10;
		}
	}
	while (t < width) {
		putchar('0');
		width--;
	}
	while (t > 0) {
		putchar(tmp[--t]);
	}
}

static int
is_leap(int y)
{
	return ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0));
}

static uint32_t
days_in_month_int(int y, int m)
{
	static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30,
		31};

	if (m == 2 && is_leap(y)) {
		return (29);
	}
	return ((uint32_t)days[m - 1]);
}

static void
print_datetime(uint64_t sec)
{
	uint64_t days;
	int sec_of_day, rem, hour, min, s, year, month, day, ydays, mdays;

	days = sec / 86400UL;
	sec_of_day = (int)(sec % 86400UL);
	hour = sec_of_day / 3600;
	rem = sec_of_day % 3600;
	min = rem / 60;
	s = rem % 60;

	year = 1970;
	for (;;) {
		ydays = is_leap(year) ? 366 : 365;
		if ((int)days < ydays) {
			break;
		}
		days -= (uint64_t)ydays;
		year++;
	}

	month = 1;
	for (;;) {
		mdays = (int)days_in_month_int(year, month);
		if ((int)days < mdays) {
			break;
		}
		days -= (uint64_t)mdays;
		month++;
	}
	day = (int)days + 1;

	print_padded(year, 4);
	putchar('-');
	print_padded(month, 2);
	putchar('-');
	print_padded(day, 2);
	putchar(' ');
	print_padded(hour, 2);
	putchar(':');
	print_padded(min, 2);
	putchar(':');
	print_padded(s, 2);
}

static void
print_duration(uint64_t sec)
{
	int d, h, m, s, rem;

	d = (int)(sec / 86400UL);
	rem = (int)(sec % 86400UL);
	h = rem / 3600;
	rem %= 3600;
	m = rem / 60;
	s = rem % 60;

	if (d > 0) {
		printf("%d", d);
		printf("d ");
	}
	print_padded(h, 2);
	putchar(':');
	print_padded(m, 2);
	putchar(':');
	print_padded(s, 2);
}

int
main(void)
{
	struct api_timeinfo ti;
	int code;

	if (sysTimeInfo(&ti) < 0) {
		code = errno;
		ybx_error("time", NULL, code);
		return (1);
	}
	puts("=== Time Info ===");
	printf("Local date     : ");
	print_datetime(ti.local_sec);
	putchar('\n');
	printf("Wall-clock date: ");
	print_datetime(ti.wall_sec);
	putchar('\n');
	printf("Timezone offset: ");
	printf("%d", (int)(ti.timezone_offset / 3600));
	printf(" hours\n");
	printf("Wall-clock sec : ");
	printf("%lu", ti.wall_sec);
	putchar('\n');
	printf("Wall-clock ns  : ");
	printf("%lu", ti.wall_nsec);
	putchar('\n');
	printf("Uptime         : ");
	print_duration(ti.uptime_sec);
	putchar('\n');
	printf("Uptime sec     : ");
	printf("%lu", ti.uptime_sec);
	putchar('\n');
	printf("Uptime ns      : ");
	printf("%lu", ti.uptime_nsec);
	putchar('\n');
	printf("Timer ticks    : ");
	printf("%lu", ti.ticks);
	putchar('\n');
	printf("Timer frequency: ");
	printf("%lu", ti.frequency);
	putchar('\n');
	printf("Clocksource    : ");
	puts(ti.clocksource);
	return (0);
}
