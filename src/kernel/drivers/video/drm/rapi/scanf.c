/* !DEFINES!

$define %func gui_scan_integer as function with args const char **cursor, u32
	width, u32 base, int *value
$define %func gui_scan_values as function with args const char *format,
	__builtin_va_list args
$define %func scanf as function with args const char *format, ...
$define %func ps2Scanf as function with args const char *format, ...

*/

/* !SPACE!

$space %internal gui_scan_integer
$space %internal gui_scan_values
$space %export scanf
$space %export ps2Scanf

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

#include <drm/rapi/kernel_ui.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

static int
gui_scan_integer(const char **cursor, u32 width, u32 base, int *value)
{
	const char *text;
	u64 number, limit;
	u32 count, digit, digits;
	int negative;

	text = *cursor;
	count = 0;
	digits = 0;
	number = 0;
	negative = 0;
	if (count < width && (*text == '-' || *text == '+')) {
		negative = *text == '-';
		text++;
		count++;
	}
	if (base == 16 && count + 2 <= width && text[0] == '0' &&
		(text[1] == 'x' || text[1] == 'X')) {
		text += 2;
		count += 2;
	}
	limit = negative ? 0x80000000ULL : 0x7FFFFFFFULL;
	while (count < width && *text != '\0') {
		if (*text >= '0' && *text <= '9') {
			digit = (u32)(*text - '0');
		} else if (*text >= 'a' && *text <= 'f') {
			digit = (u32)(*text - 'a' + 10);
		} else if (*text >= 'A' && *text <= 'F') {
			digit = (u32)(*text - 'A' + 10);
		} else {
			break;
		}
		if (digit >= base) {
			break;
		}
		if (number > (limit - digit) / base) {
			return (0);
		}
		number = number * base + digit;
		digits++;
		count++;
		text++;
	}
	if (digits == 0) {
		return (0);
	}
	*value = negative ? (int)(-(s64)number) : (int)number;
	*cursor = text;
	return (1);
}

static int
gui_scan_values(const char *format, __builtin_va_list args)
{
	char line[1024];
	const char *cursor;
	char *target;
	int *integer;
	u32 width, length;
	int count, value;

	if (format == NULL) {
		return (0);
	}
	(void)kernel_gui_status("Kernel input", "Enter the requested values.");
	if (kernel_gui_read_text(line, sizeof(line), "Value") < 0) {
		return (-1);
	}
	cursor = line;
	count = 0;
	while (*format != '\0') {
		if (*format == ' ' || *format == '\t' || *format == '\n') {
			while (*cursor == ' ' || *cursor == '\t' ||
				*cursor == '\n') {
				cursor++;
			}
			format++;
			continue;
		}
		if (*format != '%') {
			if (*cursor++ != *format++) {
				break;
			}
			continue;
		}
		format++;
		width = 0;
		while (*format >= '0' && *format <= '9') {
			if (width < sizeof(line)) {
				width = width * 10 + (u32)(*format - '0');
			}
			format++;
		}
		if (width == 0 || width > sizeof(line) - 1) {
			width = *format == 'c' ? 1 : sizeof(line) - 1;
		}
		if (*format != 'c') {
			while (*cursor == ' ' || *cursor == '\t' ||
				*cursor == '\n') {
				cursor++;
			}
		}
		if (*format == 'd' || *format == 'x') {
			integer = __builtin_va_arg(args, int *);
			if (!gui_scan_integer(&cursor, width,
				    *format == 'x' ? 16 : 10, &value)) {
				break;
			}
			*integer = value;
			count++;
		} else if (*format == 's' || *format == 'c') {
			target = __builtin_va_arg(args, char *);
			length = 0;
			while (length < width && cursor[length] != '\0' &&
				(*format == 'c' ||
					(cursor[length] != ' ' &&
						cursor[length] != '\t' &&
						cursor[length] != '\n'))) {
				length++;
			}
			if (length == 0 || (*format == 'c' && length < width)) {
				break;
			}
			memcpy(target, cursor, length);
			if (*format == 's') {
				target[length] = '\0';
			}
			cursor += length;
			count++;
		} else if (*format == '%') {
			if (*cursor++ != '%') {
				break;
			}
		} else {
			break;
		}
		format++;
	}
	memset(line, 0, sizeof(line));
	return (count);
}

int
scanf(const char *format, ...)
{
	__builtin_va_list args;
	int result;

	__builtin_va_start(args, format);
	result = gui_scan_values(format, args);
	__builtin_va_end(args);
	return (result);
}

int
ps2Scanf(const char *format, ...)
{
	__builtin_va_list args;
	int result;

	__builtin_va_start(args, format);
	result = gui_scan_values(format, args);
	__builtin_va_end(args);
	return (result);
}
