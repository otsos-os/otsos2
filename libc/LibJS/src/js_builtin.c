/* !DEFINES!
$define %type js_method as native standard library operation
*/
/* !SPACE!
$space %internal js_array_method, js_string_method, js_standard
$space %export js_install_builtins, js_builtin_property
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
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
	B_PUSH,
	B_POP,
	B_JOIN,
	B_FOREACH,
	B_MAP,
	B_FILTER,
	B_INDEXOF,
	B_INCLUDES,
	B_SLICE,
	B_SUBSTRING,
	B_TRIM,
	B_LOWER,
	B_UPPER,
	B_SPLIT,
	B_REPLACE,
	B_CHARAT,
	B_TOSTRING,
	B_CALL,
	B_STRING,
	B_NUMBER,
	B_BOOLEAN,
	B_PARSEINT,
	B_PARSEFLOAT,
	B_ISNAN,
	B_KEYS,
	B_ISARRAY,
	B_FLOOR,
	B_CEIL,
	B_ROUND,
	B_ABS,
	B_MIN,
	B_MAX
};

static js_value
js_arg(int argc, const js_value *argv, int index)
{
	return (index < argc ? argv[index] : js_undefined());
}

static long
js_integer(js_vm *vm, js_value value, long limit)
{
	double number;

	number = js_to_number(vm, value);
	if (number != number)
		return (0);
	if (number > (double)limit)
		return (limit);
	if (number < (double)-limit)
		return (-limit);
	return ((long)number);
}

static js_value
js_array_at(js_vm *vm, js_value array, size_t index)
{
	char key[32];

	snprintf(key, sizeof(key), "%u", (unsigned)index);
	return (js_get(vm, array, key));
}

static int
js_same(js_value a, js_value b)
{
	if (a.type != b.type)
		return (0);
	switch (a.type) {
	case JS_UNDEFINED:
	case JS_NULL:
		return (1);
	case JS_BOOL:
		return (a.u.boolean == b.u.boolean);
	case JS_NUMBER:
		return (a.u.number == b.u.number);
	case JS_STRING:
		return (a.length == b.length &&
		    memcmp(a.u.string, b.u.string, a.length) == 0);
	default:
		return (a.u.object == b.u.object);
	}
}

static int
js_array_present(js_vm *vm, js_value array, size_t index)
{
	char key[32];

	snprintf(key, sizeof(key), "%lu", (unsigned long)index);
	return (js_has_own(vm, array, key));
}

static void
js_array_put(js_vm *vm, js_value array, size_t index, js_value value)
{
	char key[32];

	snprintf(key, sizeof(key), "%lu", (unsigned long)index);
	js_set(vm, array, key, value);
}

static js_value
js_array_method(js_vm *vm, js_value self, int argc, const js_value *argv,
		void *userdata)
{
	js_value result, value, mapped, args[3];
	const char *separator, *part;
	char *buf;
	size_t length, i, used, sep_len, n, capacity;
	long start, end;
	int op, equal;

	op = (int)(intptr_t)userdata;
	if (self.type != JS_OBJECT || !self.u.object->array) {
		js_throw(vm, "TypeError: array method requires an array");
		return (js_undefined());
	}
	length = self.u.object->length;
	if (op == B_PUSH) {
		for (i = 0; i < (size_t)argc; i++)
			js_array_push(vm, self, argv[i]);
		return (js_number((double)self.u.object->length));
	}
	if (op == B_POP) {
		if (length == 0)
			return (js_undefined());
		value = js_array_at(vm, self, length - 1);
		js_set(vm, self, "length", js_number((double)(length - 1)));
		return (value);
	}
	if (op == B_JOIN) {
		separator = argc > 0 && argv[0].type != JS_UNDEFINED
				? js_to_string(vm, argv[0])
				: ",";
		if (separator == NULL)
			return (js_undefined());
		sep_len = argc ? js_text_length(argv[0], separator) : 1;
		/* Two passes bound the final allocation without reallocating. */
		used = 0;
		for (i = 0; i < length && js_step(vm); i++) {
			value = js_array_at(vm, self, i);
			part =
			    value.type == JS_NULL || value.type == JS_UNDEFINED
				? ""
				: js_to_string(vm, value);
			if (part == NULL)
				return (js_undefined());
			n = js_text_length(value, part) + (i > 0 ? sep_len : 0);
			if (n > JS_MAX_STRING - used) {
				js_throw(vm,
					 "RangeError: joined string too long");
				return (js_undefined());
			}
			used += n;
		}
		if (vm->error[0] != '\0')
			return (js_undefined());
		capacity = used;
		buf = js_alloc(vm, used + 1);
		if (buf == NULL)
			return (js_undefined());
		used = 0;
		for (i = 0; i < length && js_step(vm); i++) {
			value = js_array_at(vm, self, i);
			part =
			    value.type == JS_NULL || value.type == JS_UNDEFINED
				? ""
				: js_to_string(vm, value);
			if (part == NULL)
				return (js_undefined());
			n = js_text_length(value, part);
			if (n + (i > 0 ? sep_len : 0) > capacity - used) {
				js_throw(
				    vm,
				    "RangeError: array changed during join");
				return (js_undefined());
			}
			if (i > 0) {
				memcpy(buf + used, separator, sep_len);
				used += sep_len;
			}
			memcpy(buf + used, part, n);
			used += n;
		}
		buf[used] = '\0';
		result.type = JS_STRING;
		result.u.string = buf;
		result.length = used;
		return (result);
	}
	start = argc > 0 ? js_integer(vm, argv[0], (long)length) : 0;
	if (op == B_INDEXOF || op == B_INCLUDES) {
		start = argc > 1 ? js_integer(vm, argv[1], (long)length) : 0;
		if (start < 0)
			start += (long)length;
		for (i = (size_t)(start < 0 ? 0 : start);
		     i < length && js_step(vm); i++) {
			if (op == B_INDEXOF && !js_array_present(vm, self, i))
				continue;
			value = js_array_at(vm, self, i);
			mapped = js_arg(argc, argv, 0);
			equal = js_same(value, mapped);
			if (op == B_INCLUDES && value.type == JS_NUMBER &&
			    mapped.type == JS_NUMBER &&
			    value.u.number != value.u.number &&
			    mapped.u.number != mapped.u.number)
				equal = 1;
			if (equal)
				return (op == B_INCLUDES
					    ? js_bool(1)
					    : js_number((double)i));
		}
		return (op == B_INCLUDES ? js_bool(0) : js_number(-1));
	}
	result = op == B_FOREACH ? js_undefined() : js_new_array(vm);
	if (op == B_SLICE) {
		end = argc > 1 && argv[1].type != JS_UNDEFINED
			  ? js_integer(vm, argv[1], (long)length)
			  : (long)length;
		if (start < 0)
			start += (long)length;
		if (end < 0)
			end += (long)length;
		for (i = (size_t)start; i < (size_t)end && js_step(vm); i++) {
			if (js_array_present(vm, self, i)) {
				js_array_put(vm, result, i - (size_t)start,
					     js_array_at(vm, self, i));
			}
		}
		js_set(vm, result, "length",
		       js_number(end > start ? end - start : 0));
		return (result);
	}
	if (argc == 0 || !js_is_callable(argv[0])) {
		js_throw(vm, "TypeError: array callback is not callable");
		return (js_undefined());
	}
	for (i = 0; i < length && js_step(vm); i++) {
		if (!js_array_present(vm, self, i))
			continue;
		args[0] = js_array_at(vm, self, i);
		args[1] = js_number((double)i);
		args[2] = self;
		mapped = js_invoke(vm, argv[0], js_arg(argc, argv, 1), 3, args);
		if (op == B_MAP)
			js_array_put(vm, result, i, mapped);
		if (op == B_FILTER && js_truthy(mapped))
			js_array_push(vm, result, args[0]);
	}
	if (op == B_MAP)
		js_set(vm, result, "length", js_number((double)length));
	return (result);
}

static js_value
js_string_method(js_vm *vm, js_value self, int argc, const js_value *argv,
		 void *userdata)
{
	js_value result;
	const char *text, *needle, *found, *replacement, *p;
	char *buf;
	size_t length, n, i, before, after;
	long start, end, swap;
	int op;

	op = (int)(intptr_t)userdata;
	if ((op == B_REPLACE || op == B_SPLIT) &&
	    js_regex_string(vm, self, op == B_REPLACE ? "replace" : "split",
		argc, argv, &result))
		return (result);
	text = js_to_string(vm, self);
	if (text == NULL)
		return (js_undefined());
	length = js_text_length(self, text);
	start = argc > 0 ? js_integer(vm, argv[0], (long)length) : 0;
	if (op == B_SLICE || op == B_SUBSTRING || op == B_CHARAT) {
		end = argc > 1 && argv[1].type != JS_UNDEFINED
			  ? js_integer(vm, argv[1], (long)length)
			  : (long)length;
		if (op == B_SLICE) {
			if (start < 0)
				start += (long)length;
			if (end < 0)
				end += (long)length;
		} else {
			if (start < 0)
				start = 0;
			if (end < 0)
				end = 0;
			if (op == B_SUBSTRING && start > end) {
				swap = start;
				start = end;
				end = swap;
			}
		}
		if (op == B_CHARAT)
			end = start < (long)length ? start + 1 : start;
		if (end < start)
			end = start;
		return (js_string_n(vm, text + start, (size_t)(end - start)));
	}
	if (op == B_TRIM) {
		p = text;
		while (length && isspace((unsigned char)*p)) {
			p++;
			length--;
		}
		while (length && isspace((unsigned char)p[length - 1]))
			length--;
		return (js_string_n(vm, p, length));
	}
	if (op == B_UPPER || op == B_LOWER) {
		buf = js_copy(vm, text, length);
		if (buf == NULL)
			return (js_undefined());
		for (i = 0; i < length; i++) {
			buf[i] = (char)(op == B_UPPER
					    ? toupper((unsigned char)buf[i])
					    : tolower((unsigned char)buf[i]));
		}
		result.type = JS_STRING;
		result.u.string = buf;
		result.length = length;
		return (result);
	}
	needle = js_to_string(vm, js_arg(argc, argv, 0));
	if (needle == NULL)
		return (js_undefined());
	n = argc ? js_text_length(argv[0], needle) : strlen(needle);
	if (op == B_SPLIT) {
		result = js_new_array(vm);
		if (argc == 0 || argv[0].type == JS_UNDEFINED) {
			js_array_push(vm, result, self);
			return (result);
		}
		p = text;
		if (n == 0) {
			for (i = 0; i < length && js_step(vm); i++) {
				js_array_push(vm, result,
					      js_string_n(vm, text + i, 1));
			}
		} else {
			while ((found = js_text_find(p,
			    length - (size_t)(p - text), needle, n)) != NULL &&
			       js_step(vm)) {
				js_array_push(
				    vm, result,
				    js_string_n(vm, p, (size_t)(found - p)));
				p = found + n;
			}
			js_array_push(vm, result, js_string_n(vm, p,
			    length - (size_t)(p - text)));
		}
		return (result);
	}
	start = argc > 1 && op != B_REPLACE
		    ? js_integer(vm, argv[1], (long)length)
		    : 0;
	if (start < 0)
		start = 0;
	found = js_text_find(text + start, length - (size_t)start, needle, n);
	if (op == B_INCLUDES)
		return (js_bool(found != NULL));
	if (op == B_INDEXOF)
		return (js_number(found ? (double)(found - text) : -1));
	if (op == B_REPLACE && found != NULL) {
		replacement = js_to_string(vm, js_arg(argc, argv, 1));
		if (replacement == NULL)
			return (js_undefined());
		before = (size_t)(found - text);
		after = length - before - n;
		i = argc > 1 ? js_text_length(argv[1], replacement) :
		    strlen(replacement);
		if (before + i + after > JS_MAX_STRING) {
			js_throw(vm, "RangeError: replaced string too long");
			return (js_undefined());
		}
		buf = js_alloc(vm, before + i + after + 1);
		if (buf == NULL)
			return (js_undefined());
		memcpy(buf, text, before);
		memcpy(buf + before, replacement, i);
		memcpy(buf + before + i, found + n, after + 1);
		result.type = JS_STRING;
		result.u.string = buf;
		result.length = before + i + after;
		return (result);
	}
	return (self);
}

static js_value
js_standard(js_vm *vm, js_value self, int argc, const js_value *argv,
	    void *userdata)
{
	js_value value;
	const char *text, *number_end;
	char *end;
	double number, other, integral;
	long integer;
	int op, base, i;

	op = (int)(intptr_t)userdata;
	value = js_arg(argc, argv, 0);
	if (op == B_TOSTRING && self.type == JS_STRING)
		return (self);
	if (op == B_TOSTRING)
		return (js_string(vm, js_to_string(vm, self)));
	if (op == B_CALL) {
		return (js_invoke(vm, self, value, argc > 0 ? argc - 1 : 0,
				  argc > 0 ? argv + 1 : NULL));
	}
	if (op == B_STRING && value.type == JS_STRING)
		return (value);
	if (op == B_STRING)
		return (js_string(vm, argc ? js_to_string(vm, value) : ""));
	if (op == B_BOOLEAN)
		return (js_bool(js_truthy(value)));
	if (op == B_NUMBER)
		return (js_number(argc ? js_to_number(vm, value) : 0));
	if (op == B_ISNAN) {
		number = js_to_number(vm, value);
		return (js_bool(number != number));
	}
	if (op == B_PARSEINT || op == B_PARSEFLOAT) {
		text = js_to_string(vm, value);
		if (text == NULL)
			return (js_undefined());
		if (op == B_PARSEINT) {
			base = argc > 1 ? (int)js_integer(vm, argv[1], 36) : 0;
			if (base != 0 && (base < 2 || base > 36)) {
				return (js_number(__builtin_nan("")));
			}
			integer = strtol(text, &end, base == 0 ? 10 : base);
			number = (double)integer;
			return (js_number(end == text ? __builtin_nan("")
						      : number));
		}
		while (*text == ' ' || *text == '\t' || *text == '\n' ||
		       *text == '\r')
			text++;
		number = js_number_read(text, &number_end, 0);
		return (
		    js_number(number_end == text ? __builtin_nan("") : number));
	}
	if (op == B_ISARRAY)
		return (
		    js_bool(value.type == JS_OBJECT && value.u.object->array));
	if (op == B_KEYS) {
		return (js_keys(vm, value));
	}
	number = js_to_number(vm, value);
	if (op == B_MIN || op == B_MAX) {
		number = op == B_MIN ? __builtin_inf() : -__builtin_inf();
		for (i = 0; i < argc; i++) {
			other = js_to_number(vm, argv[i]);
			if (other != other)
				return (js_number(other));
			if ((op == B_MIN && other < number) ||
			    (op == B_MAX && other > number))
				number = other;
		}
	} else if (op == B_ABS) {
		if (number < 0)
			number = -number;
	} else if (number > -9e15 && number < 9e15) {
		integral = (double)(long long)number;
		if (op == B_FLOOR && integral > number)
			integral--;
		if (op == B_CEIL && integral < number)
			integral++;
		if (op == B_ROUND) {
			if (integral > number)
				integral--;
			if (number - integral >= 0.5)
				integral++;
		}
		number = integral;
	}
	return (js_number(number));
}

static void
js_method(js_vm *vm, js_value object, const char *name, js_native_fn fn, int op)
{
	js_set(vm, object, name, js_new_native(vm, fn, (void *)(intptr_t)op));
}

js_value
js_builtin_property(js_vm *vm, js_value value, const char *key)
{
	js_prop *prop;
	js_value proto;

	proto = value.type == JS_STRING ? vm->string_proto
		: value.type == JS_NUMBER ? vm->number_proto
		: value.type == JS_OBJECT && value.u.object->array
		    ? vm->array_proto
		    : vm->object_proto;
	if (proto.type != JS_OBJECT)
		return (js_undefined());
	for (prop = proto.u.object->props; prop; prop = prop->next) {
		if (strcmp(prop->key, key) == 0)
			return (prop->value);
	}
	if (strcmp(key, "toString") == 0 ||
	    (strcmp(key, "call") == 0 && js_is_callable(value))) {
		for (prop = vm->object_proto.u.object->props; prop;
		     prop = prop->next) {
			if (strcmp(prop->key, key) == 0)
				return (prop->value);
		}
	}
	return (js_undefined());
}

void
js_install_builtins(js_vm *vm)
{
	js_value array, object, math;

	vm->array_proto = js_new_object(vm);
	vm->string_proto = js_new_object(vm);
	vm->object_proto = js_new_object(vm);
	js_method(vm, vm->array_proto, "push", js_array_method, B_PUSH);
	js_method(vm, vm->array_proto, "pop", js_array_method, B_POP);
	js_method(vm, vm->array_proto, "join", js_array_method, B_JOIN);
	js_method(vm, vm->array_proto, "forEach", js_array_method, B_FOREACH);
	js_method(vm, vm->array_proto, "map", js_array_method, B_MAP);
	js_method(vm, vm->array_proto, "filter", js_array_method, B_FILTER);
	js_method(vm, vm->array_proto, "indexOf", js_array_method, B_INDEXOF);
	js_method(vm, vm->array_proto, "includes", js_array_method, B_INCLUDES);
	js_method(vm, vm->array_proto, "slice", js_array_method, B_SLICE);
	js_method(vm, vm->string_proto, "slice", js_string_method, B_SLICE);
	js_method(vm, vm->string_proto, "substring", js_string_method,
		  B_SUBSTRING);
	js_method(vm, vm->string_proto, "charAt", js_string_method, B_CHARAT);
	js_method(vm, vm->string_proto, "trim", js_string_method, B_TRIM);
	js_method(vm, vm->string_proto, "toLowerCase", js_string_method,
		  B_LOWER);
	js_method(vm, vm->string_proto, "toUpperCase", js_string_method,
		  B_UPPER);
	js_method(vm, vm->string_proto, "indexOf", js_string_method, B_INDEXOF);
	js_method(vm, vm->string_proto, "includes", js_string_method,
		  B_INCLUDES);
	js_method(vm, vm->string_proto, "split", js_string_method, B_SPLIT);
	js_method(vm, vm->string_proto, "replace", js_string_method, B_REPLACE);
	js_method(vm, vm->object_proto, "toString", js_standard, B_TOSTRING);
	js_method(vm, vm->object_proto, "call", js_standard, B_CALL);
	js_method(vm, vm->global, "String", js_standard, B_STRING);
	js_method(vm, vm->global, "Number", js_standard, B_NUMBER);
	js_method(vm, vm->global, "Boolean", js_standard, B_BOOLEAN);
	js_method(vm, vm->global, "parseInt", js_standard, B_PARSEINT);
	js_method(vm, vm->global, "parseFloat", js_standard, B_PARSEFLOAT);
	js_method(vm, vm->global, "isNaN", js_standard, B_ISNAN);
	js_set(vm, vm->global, "undefined", js_undefined());
	js_set(vm, vm->global, "NaN", js_number(__builtin_nan("")));
	js_set(vm, vm->global, "Infinity", js_number(__builtin_inf()));
	array = js_new_object(vm);
	object = js_new_object(vm);
	math = js_new_object(vm);
	js_method(vm, array, "isArray", js_standard, B_ISARRAY);
	js_method(vm, object, "keys", js_standard, B_KEYS);
	js_method(vm, math, "floor", js_standard, B_FLOOR);
	js_method(vm, math, "ceil", js_standard, B_CEIL);
	js_method(vm, math, "round", js_standard, B_ROUND);
	js_method(vm, math, "abs", js_standard, B_ABS);
	js_method(vm, math, "min", js_standard, B_MIN);
	js_method(vm, math, "max", js_standard, B_MAX);
	js_set(vm, math, "PI", js_number(3.141592653589793));
	js_set(vm, vm->global, "Array", array);
	js_set(vm, vm->global, "Object", object);
	js_set(vm, vm->global, "Math", math);
	js_install_extra(vm);
	js_install_json(vm);
	js_install_regex(vm);
	js_install_time(vm);
}
