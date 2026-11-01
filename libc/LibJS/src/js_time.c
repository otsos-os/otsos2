/* !DEFINES!
$define %func js_install_time as procedure with args js_vm *
$define %func time_date as function with args native callback
$define %func time_math as function with args native callback
$define %func time_character as function with args native callback
$define %func time_number_string as function with args native callback
*/
/* !SPACE!
$space %export js_install_time
$space %internal time_date, time_math, time_character, time_number_string
$space %internal time_clip, time_iso, time_constructor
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

#include "js_internal.h"
#include <stdio.h>
#include <string.h>

static double
time_clip(double n)
{
	if (n != n || n > 8640000000000000.0 || n < -8640000000000000.0)
		return (__builtin_nan(""));
	return ((double)(int64_t)n);
}

static js_value
time_iso(js_vm *vm, double n)
{
	char text[40], year_text[10];
	int64_t ms, days, z, era, year;
	unsigned day_of_era, year_of_era, day_of_year, month_part;
	unsigned month, day, hour, minute, second, fraction;

	if (n != n) {
		js_throw(vm, "RangeError: invalid date");
		return (js_undefined());
	}
	ms = (int64_t)n;
	days = ms / 86400000;
	ms %= 86400000;
	if (ms < 0) {
		ms += 86400000;
		days--;
	}
	hour = (unsigned)(ms / 3600000);
	minute = (unsigned)(ms / 60000 % 60);
	second = (unsigned)(ms / 1000 % 60);
	fraction = (unsigned)(ms % 1000);
	z = days + 719468;
	era = (z >= 0 ? z : z - 146096) / 146097;
	day_of_era = (unsigned)(z - era * 146097);
	year_of_era = (day_of_era - day_of_era / 1460 + day_of_era / 36524 -
		       day_of_era / 146096) /
		      365;
	year = (int64_t)year_of_era + era * 400;
	day_of_year = day_of_era -
		      (365 * year_of_era + year_of_era / 4 - year_of_era / 100);
	month_part = (5 * day_of_year + 2) / 153;
	day = day_of_year - (153 * month_part + 2) / 5 + 1;
	month = month_part < 10 ? month_part + 3 : month_part - 9;
	year += month <= 2;
	if (year >= 0 && year <= 9999)
		snprintf(year_text, sizeof(year_text), "%04lld",
			 (long long)year);
	else
		snprintf(year_text, sizeof(year_text), "%c%06lld",
			 year < 0 ? '-' : '+',
			 (long long)(year < 0 ? -year : year));
	snprintf(text, sizeof(text), "%s-%02u-%02uT%02u:%02u:%02u.%03uZ",
		 year_text, month, day, hour, minute, second, fraction);
	return (js_string(vm, text));
}

static js_value
time_date(js_vm *vm, js_value self, int argc, const js_value *argv, void *data)
{
	double n;
	int op;

	op = (int)(intptr_t)data;
	if (op == 0) {
		n = vm->options.now_ms
			? vm->options.now_ms(vm->options.userdata)
			: __builtin_nan("");
		return (js_number(time_clip(n)));
	}
	if (self.type != JS_OBJECT || !self.u.object->date) {
		js_throw(vm, "TypeError: Date receiver required");
		return (js_undefined());
	}
	if (op == 2) {
		n = time_clip(argc ? js_to_number(vm, argv[0])
				   : __builtin_nan(""));
		self.u.object->date_ms = n;
	}
	if (op == 3)
		return (time_iso(vm, self.u.object->date_ms));
	return (js_number(self.u.object->date_ms));
}

static js_value
time_constructor(js_vm *vm, js_value self, int argc, const js_value *argv,
		 void *data)
{
	js_value result;
	double n;

	if (argc > 1 || (argc && argv[0].type == JS_STRING)) {
		js_throw(vm,
			 "NotSupportedError: Date needs a numeric timestamp");
		return (js_undefined());
	}
	n = argc
		? js_to_number(vm, argv[0])
		: (vm->options.now_ms ? vm->options.now_ms(vm->options.userdata)
				      : __builtin_nan(""));
	n = time_clip(n);
	if (self.type != JS_OBJECT || self.u.object->prototype != data)
		return (time_iso(vm, n));
	result = self;
	result.u.object->date = 1;
	result.u.object->date_ms = n;
	return (result);
}

static js_value
time_math(js_vm *vm, js_value self, int argc, const js_value *argv, void *data)
{
	double base, exponent, result;
	int64_t power;
	uint64_t magnitude;
	uint32_t state;
	int op;

	(void)self;
	op = (int)(intptr_t)data;
	if (op == 0) {
		state = vm->random_state;
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		vm->random_state = state;
		return (js_number((double)state / 4294967296.0));
	}
	base = argc ? js_to_number(vm, argv[0]) : __builtin_nan("");
	exponent = argc > 1 ? js_to_number(vm, argv[1]) : __builtin_nan("");
	if (exponent == 0)
		return (js_number(1));
	if (base != base || exponent != exponent)
		return (js_number(__builtin_nan("")));
	if (exponent > 1000000 || exponent < -1000000 ||
	    exponent != (double)(int64_t)exponent) {
		js_throw(vm, "NotSupportedError: Math.pow needs a bounded "
			     "integer exponent");
		return (js_undefined());
	}
	power = (int64_t)exponent;
	magnitude = (uint64_t)(power < 0 ? -power : power);
	result = 1;
	while (magnitude && js_step(vm)) {
		if (magnitude & 1)
			result *= base;
		magnitude >>= 1;
		if (magnitude)
			base *= base;
	}
	return (js_number(power < 0 ? 1 / result : result));
}

static js_value
time_character(js_vm *vm, js_value self, int argc, const js_value *argv,
	       void *data)
{
	const char *text;
	char buffer[JS_MAX_ARGS * 3 + 1];
	double number;
	size_t length, used;
	unsigned code;
	int i;

	if (data) {
		used = 0;
		for (i = 0; i < argc; i++) {
			number = js_to_number(vm, argv[i]);
			if (number != number || number == __builtin_inf() ||
			    number == -__builtin_inf())
				number = 0;
			number = js_remainder(number, 65536.0);
			code = (unsigned)((int64_t)number & 65535);
			if (code >= 0xd800 && code <= 0xdfff)
				code = 0xfffd;
			used += (size_t)js_utf8_write(buffer + used, code);
		}
		return (js_string_n(vm, buffer, used));
	}
	text = js_to_string(vm, self);
	if (text == NULL)
		return (js_undefined());
	length = js_text_length(self, text);
	number = argc ? js_to_number(vm, argv[0]) : 0;
	if (number != number)
		number = 0;
	if (number < 0 && number > -1)
		number = 0;
	if (number < 0 || number >= (double)length)
		return (js_number(__builtin_nan("")));
	return (js_number((unsigned char)text[(size_t)number]));
}

static js_value
time_number_string(js_vm *vm, js_value self, int argc, const js_value *argv,
		   void *data)
{
	char buffer[70], *p;
	double number, radix;
	uint64_t magnitude;
	unsigned base, digit;
	int negative;

	(void)data;
	number = js_to_number(vm, self);
	radix = argc && argv[0].type != JS_UNDEFINED ? js_to_number(vm, argv[0])
						     : 10;
	if (!(radix >= 2 && radix < 37)) {
		js_throw(vm, "RangeError: radix must be between 2 and 36");
		return (js_undefined());
	}
	base = (unsigned)radix;
	if (base == 10 || number != number || number == __builtin_inf() ||
	    number == -__builtin_inf())
		return (js_string(vm, js_to_string(vm, self)));
	if (number < -9007199254740991.0 || number > 9007199254740991.0 ||
	    number != (double)(int64_t)number) {
		js_throw(vm, "NotSupportedError: nondecimal formatting needs "
			     "an integer");
		return (js_undefined());
	}
	negative = number < 0;
	magnitude = (uint64_t)(negative ? -number : number);
	p = buffer + sizeof(buffer);
	*--p = '\0';
	do {
		digit = (unsigned)(magnitude % base);
		*--p = "0123456789abcdefghijklmnopqrstuvwxyz"[digit];
		magnitude /= base;
	} while (magnitude);
	if (negative)
		*--p = '-';
	return (js_string(vm, p));
}

void
js_install_time(js_vm *vm)
{
	js_value date, prototype, math, string;

	prototype = js_new_object(vm);
	date = js_new_native(vm, time_constructor, prototype.u.object);
	js_set(vm, date, "prototype", prototype);
	js_set(vm, prototype, "constructor", date);
	js_set(vm, date, "now", js_new_native(vm, time_date, NULL));
	js_set(vm, prototype, "getTime",
	       js_new_native(vm, time_date, (void *)(intptr_t)1));
	js_set(vm, prototype, "valueOf",
	       js_new_native(vm, time_date, (void *)(intptr_t)1));
	js_set(vm, prototype, "setTime",
	       js_new_native(vm, time_date, (void *)(intptr_t)2));
	js_set(vm, prototype, "toISOString",
	       js_new_native(vm, time_date, (void *)(intptr_t)3));
	js_set(vm, vm->global, "Date", date);
	math = js_get(vm, vm->global, "Math");
	js_set(vm, math, "random", js_new_native(vm, time_math, NULL));
	js_set(vm, math, "pow",
	       js_new_native(vm, time_math, (void *)(intptr_t)1));
	string = js_get(vm, vm->global, "String");
	js_set(vm, string, "fromCharCode",
	       js_new_native(vm, time_character, (void *)(intptr_t)1));
	js_set(vm, vm->string_proto, "charCodeAt",
	       js_new_native(vm, time_character, NULL));
	vm->number_proto = js_new_object(vm);
	js_set(vm, vm->number_proto, "toString",
	       js_new_native(vm, time_number_string, NULL));
}
