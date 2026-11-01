/* !DEFINES!
$define %type js_bound as bound function arguments and receiver
*/
/* !SPACE!
$space %internal extra_array, extra_string, extra_object, extra_function
$space %export js_install_extra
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

enum {
	E_SOME,
	E_EVERY,
	E_FIND,
	E_FIND_INDEX,
	E_REDUCE,
	E_REDUCE_RIGHT,
	E_CONCAT,
	E_SHIFT,
	E_UNSHIFT,
	E_REVERSE,
	E_AT,
	E_FROM,
	E_OF,
	E_ARRAY,
	E_OBJECT,
	E_VALUES,
	E_ENTRIES,
	E_ASSIGN,
	E_HAS_OWN,
	E_STARTS,
	E_ENDS,
	E_REPEAT,
	E_PAD_START,
	E_PAD_END,
	E_REPLACE_ALL,
	E_APPLY,
	E_BIND,
	E_FINITE,
	E_NAN
};

typedef struct js_bound {
	js_value fn, receiver, args[JS_MAX_ARGS];
	int argc;
} js_bound;

static long
extra_integer(js_vm *vm, js_value value, long limit)
{
	double n;

	n = js_to_number(vm, value);
	if (n != n)
		return (0);
	if (n >= (double)limit)
		return (limit);
	if (n <= (double)-limit)
		return (-limit);
	return ((long)n);
}

static void
extra_put(js_vm *vm, js_value array, size_t index, js_value value)
{
	char key[32];

	snprintf(key, sizeof(key), "%lu", (unsigned long)index);
	js_set(vm, array, key, value);
}

static int
extra_present(js_vm *vm, js_value array, size_t index)
{
	char key[32];

	snprintf(key, sizeof(key), "%lu", (unsigned long)index);
	return (js_has_own(vm, array, key));
}

static void
extra_move(js_vm *vm, js_value array, size_t from, size_t to)
{
	char key[32];

	if (extra_present(vm, array, from)) {
		extra_put(vm, array, to, js_get_index(vm, array, from));
	} else {
		snprintf(key, sizeof(key), "%lu", (unsigned long)to);
		js_delete(vm, array, key);
	}
}

static js_value
extra_array(js_vm *vm, js_value self, int argc, const js_value *argv,
	    void *userdata)
{
	js_value result, current, answer, args[4], receiver;
	size_t length, i, j, count;
	long at;
	int op, reducing, initialized;

	op = (int)(intptr_t)userdata;
	result = js_undefined();
	if (op == E_FROM || op == E_OF || op == E_ARRAY) {
		result = js_new_array(vm);
		if (op == E_ARRAY && argc == 1 && argv[0].type == JS_NUMBER) {
			js_set(vm, result, "length", argv[0]);
			return (result);
		}
		if (op != E_FROM) {
			for (i = 0; i < (size_t)argc && js_step(vm); i++)
				js_array_push(vm, result, argv[i]);
			return (result);
		}
		if (argc == 0 || argv[0].type == JS_NULL ||
		    argv[0].type == JS_UNDEFINED) {
			js_throw(vm, "TypeError: Array.from requires a value");
			return (result);
		}
		if (argv[0].type == JS_OBJECT && !argv[0].u.object->array) {
			at = extra_integer(vm, js_get(vm, argv[0], "length"),
					   JS_MAX_STRING);
			length = at > 0 ? (size_t)at : 0;
		} else if (js_iterable_length(vm, argv[0], &length) != 0)
			return (result);
		if (argc > 1 && argv[1].type != JS_UNDEFINED &&
		    !js_is_callable(argv[1])) {
			js_throw(
			    vm, "TypeError: Array.from mapper is not callable");
			return (result);
		}
		for (i = 0; i < length && js_step(vm); i++) {
			current = js_get_index(vm, argv[0], i);
			if (argc > 1 && js_is_callable(argv[1])) {
				args[0] = current;
				args[1] = js_number((double)i);
				current = js_invoke(vm, argv[1],
						    argc > 2 ? argv[2]
							     : js_undefined(),
						    2, args);
			}
			js_array_push(vm, result, current);
		}
		return (result);
	}
	if (self.type != JS_OBJECT || !self.u.object->array) {
		js_throw(vm, "TypeError: array receiver required");
		return (result);
	}
	length = self.u.object->length;
	if (op == E_AT) {
		at = argc ? extra_integer(vm, argv[0], (long)length + 1) : 0;
		if (at < 0)
			at += (long)length;
		return (at >= 0 && (size_t)at < length
			    ? js_get_index(vm, self, (size_t)at)
			    : result);
	}
	if (op == E_CONCAT) {
		result = js_new_array(vm);
		for (i = 0; i <= (size_t)argc && js_step(vm); i++) {
			current = i == 0 ? self : argv[i - 1];
			if (current.type == JS_OBJECT &&
			    current.u.object->array) {
				count = current.u.object->length;
				for (j = 0; j < count && js_step(vm); j++)
					js_array_push(
					    vm, result,
					    js_get_index(vm, current, j));
			} else
				js_array_push(vm, result, current);
		}
		return (result);
	}
	if (op == E_SHIFT) {
		if (length == 0)
			return (result);
		result = js_get_index(vm, self, 0);
		for (i = 1; i < length && js_step(vm); i++)
			extra_move(vm, self, i, i - 1);
		js_set(vm, self, "length", js_number((double)(length - 1)));
		return (result);
	}
	if (op == E_UNSHIFT) {
		if ((size_t)argc > JS_MAX_STRING - length) {
			js_throw(vm, "RangeError: array size limit exceeded");
			return (result);
		}
		for (i = length; i > 0 && js_step(vm); i--)
			extra_move(vm, self, i - 1, i - 1 + (size_t)argc);
		for (i = 0; i < (size_t)argc; i++)
			extra_put(vm, self, i, argv[i]);
		return (js_number((double)self.u.object->length));
	}
	if (op == E_REVERSE) {
		for (i = 0; i < length / 2 && js_step(vm); i++) {
			j = length - i - 1;
			current = js_get_index(vm, self, i);
			initialized = extra_present(vm, self, i);
			extra_move(vm, self, j, i);
			if (initialized)
				extra_put(vm, self, j, current);
			else {
				char key[32];
				snprintf(key, sizeof(key), "%lu",
					 (unsigned long)j);
				js_delete(vm, self, key);
			}
		}
		return (self);
	}
	if (argc == 0 || !js_is_callable(argv[0])) {
		js_throw(vm, "TypeError: array callback is not callable");
		return (result);
	}
	reducing = op == E_REDUCE || op == E_REDUCE_RIGHT;
	initialized = argc > 1;
	if (reducing && initialized)
		result = argv[1];
	receiver = !reducing && argc > 1 ? argv[1] : js_undefined();
	for (i = 0; i < length && js_step(vm); i++) {
		j = op == E_REDUCE_RIGHT ? length - i - 1 : i;
		if (op != E_FIND && op != E_FIND_INDEX &&
		    !extra_present(vm, self, j))
			continue;
		current = js_get_index(vm, self, j);
		if (reducing && !initialized) {
			result = current;
			initialized = 1;
			continue;
		}
		args[0] = reducing ? result : current;
		args[1] = reducing ? current : js_number((double)j);
		args[2] = reducing ? js_number((double)j) : self;
		args[3] = self;
		answer =
		    js_invoke(vm, argv[0], receiver, reducing ? 4 : 3, args);
		if (reducing)
			result = answer;
		else if (js_truthy(answer)) {
			if (op == E_SOME)
				return (js_bool(1));
			if (op == E_FIND)
				return (current);
			if (op == E_FIND_INDEX)
				return (js_number((double)j));
		} else if (op == E_EVERY)
			return (js_bool(0));
	}
	if (reducing && !initialized)
		js_throw(vm, "TypeError: reduce of empty array");
	if (op == E_SOME)
		return (js_bool(0));
	if (op == E_EVERY)
		return (js_bool(1));
	if (op == E_FIND_INDEX)
		return (js_number(-1));
	return (result);
}

static js_value
extra_object(js_vm *vm, js_value self, int argc, const js_value *argv,
	     void *userdata)
{
	js_value result, keys, key, pair, object;
	const char *name;
	size_t i;
	int op, arg;

	op = (int)(intptr_t)userdata;
	object = argc ? argv[0] : js_undefined();
	if (op == E_OBJECT)
		return (object.type == JS_OBJECT ? object : js_new_object(vm));
	if (op == E_HAS_OWN) {
		if (argc > 1)
			name = js_to_string(vm, argv[1]);
		else
			name = js_to_string(vm, object);
		return (
		    js_bool(name != NULL &&
			    js_has_own(vm, argc > 1 ? object : self, name)));
	}
	if (op == E_ASSIGN) {
		if (object.type != JS_OBJECT) {
			js_throw(
			    vm,
			    "TypeError: Object.assign target is not an object");
			return (js_undefined());
		}
		for (arg = 1; arg < argc && js_step(vm); arg++)
			js_copy_properties(vm, object, argv[arg]);
		return (object);
	}
	keys = js_keys(vm, object);
	result = js_new_array(vm);
	if (keys.type != JS_OBJECT)
		return (result);
	for (i = 0; i < keys.u.object->length && js_step(vm); i++) {
		key = js_get_index(vm, keys, i);
		pair = js_get(vm, object, key.u.string);
		if (op == E_ENTRIES) {
			pair = js_new_array(vm);
			js_array_push(vm, pair, key);
			js_array_push(vm, pair,
				      js_get(vm, object, key.u.string));
		}
		js_array_push(vm, result, pair);
	}
	return (result);
}

static js_value
extra_string(js_vm *vm, js_value self, int argc, const js_value *argv,
	     void *userdata)
{
	js_value result;
	const char *text, *needle, *replacement, *p, *found;
	char *buf;
	size_t length, n, count, i, total, used, padding;
	long position;
	int op;

	op = (int)(intptr_t)userdata;
	text = js_to_string(vm, self);
	if (text == NULL)
		return (js_undefined());
	length = js_text_length(self, text);
	if (op == E_AT) {
		position =
		    argc ? extra_integer(vm, argv[0], (long)length + 1) : 0;
		if (position < 0)
			position += (long)length;
		return (position >= 0 && (size_t)position < length
			    ? js_string_n(vm, text + position, 1)
			    : js_undefined());
	}
	if (op == E_REPEAT) {
		position = argc ? extra_integer(vm, argv[0], JS_MAX_STRING) : 0;
		if (position < 0 ||
		    (length && (size_t)position > JS_MAX_STRING / length)) {
			js_throw(vm, "RangeError: invalid repeat count");
			return (js_undefined());
		}
		total = length * (size_t)position;
		buf = js_alloc(vm, total + 1);
		if (buf == NULL)
			return (js_undefined());
		for (i = 0; i < (size_t)position && js_step(vm); i++)
			memcpy(buf + i * length, text, length);
	} else if (op == E_PAD_START || op == E_PAD_END) {
		position = argc ? extra_integer(vm, argv[0], JS_MAX_STRING) : 0;
		if (position <= (long)length)
			return (self);
		needle = argc > 1 ? js_to_string(vm, argv[1]) : " ";
		if (needle == NULL || *needle == '\0')
			return (self);
		n = argc > 1 ? js_text_length(argv[1], needle) : 1;
		total = (size_t)position;
		padding = total - length;
		buf = js_alloc(vm, total + 1);
		if (buf == NULL)
			return (js_undefined());
		for (i = 0; i < padding && js_step(vm); i++)
			buf[(op == E_PAD_START ? 0 : length) + i] =
			    needle[i % n];
		memcpy(buf + (op == E_PAD_START ? padding : 0), text, length);
	} else {
		needle = argc ? js_to_string(vm, argv[0]) : "undefined";
		if (needle == NULL)
			return (js_undefined());
		n = argc ? js_text_length(argv[0], needle) : strlen(needle);
		if (op == E_STARTS || op == E_ENDS) {
			position =
			    argc > 1 ? extra_integer(vm, argv[1], (long)length)
			    : op == E_ENDS ? (long)length
					   : 0;
			if (position < 0)
				position = 0;
			return (js_bool(
			    op == E_STARTS
				? n <= length - (size_t)position &&
				      memcmp(text + position, needle, n) == 0
				: n <= (size_t)position &&
				      memcmp(text + position - n, needle, n) ==
					  0));
		}
		replacement =
		    argc > 1 ? js_to_string(vm, argv[1]) : "undefined";
		if (replacement == NULL)
			return (js_undefined());
		count = 0;
		if (n == 0)
			count = length + 1;
		else
			for (p = text;
			     (found = js_text_find(p,
			     length - (size_t)(p - text), needle, n)) != NULL &&
			     js_step(vm);
			     p = found + n)
				count++;
		if (vm->error[0] != '\0')
			return (js_undefined());
		if (count == 0)
			return (self);
		i = argc > 1 ? js_text_length(argv[1], replacement) :
		    strlen(replacement);
		if (i > n && count > (JS_MAX_STRING - length) / (i - n)) {
			js_throw(vm, "RangeError: replaced string too long");
			return (js_undefined());
		}
		total = length - count * n + count * i;
		buf = js_alloc(vm, total + 1);
		if (buf == NULL)
			return (js_undefined());
		used = 0;
		p = text;
		if (n == 0) {
			for (count = 0; count <= length && js_step(vm);
			     count++) {
				memcpy(buf + used, replacement, i);
				used += i;
				if (count < length)
					buf[used++] = text[count];
			}
		} else {
			while ((found = js_text_find(p,
			    length - (size_t)(p - text), needle, n)) != NULL &&
			       js_step(vm)) {
				padding = (size_t)(found - p);
				memcpy(buf + used, p, padding);
				used += padding;
				memcpy(buf + used, replacement, i);
				used += i;
				p = found + n;
			}
			if (vm->error[0] != '\0')
				return (js_undefined());
			memcpy(buf + used, p, length - (size_t)(p - text));
		}
	}
	buf[total] = '\0';
	result.type = JS_STRING;
	result.u.string = buf;
	result.length = total;
	return (result);
}

static js_value
extra_bound_call(js_vm *vm, js_value self, int argc, const js_value *argv,
		 void *userdata)
{
	js_value args[JS_MAX_ARGS];
	js_bound *bound;
	int i;

	(void)self;
	bound = userdata;
	if (argc > JS_MAX_ARGS - bound->argc) {
		js_throw(vm, "RangeError: bound argument limit");
		return (js_undefined());
	}
	for (i = 0; i < bound->argc; i++)
		args[i] = bound->args[i];
	for (i = 0; i < argc; i++)
		args[bound->argc + i] = argv[i];
	return (js_invoke(vm, bound->fn, bound->receiver, bound->argc + argc,
			  args));
}

static js_value
extra_function(js_vm *vm, js_value self, int argc, const js_value *argv,
	       void *userdata)
{
	js_value args[JS_MAX_ARGS], receiver;
	js_bound *bound;
	size_t length, i;

	if (!js_is_callable(self)) {
		js_throw(vm, "TypeError: function receiver required");
		return (js_undefined());
	}
	receiver = argc ? argv[0] : js_undefined();
	if ((int)(intptr_t)userdata == E_BIND) {
		bound = js_alloc(vm, sizeof(*bound));
		if (bound == NULL)
			return (js_undefined());
		bound->fn = self;
		bound->receiver = receiver;
		bound->argc = argc > 0 ? argc - 1 : 0;
		for (i = 0; i < (size_t)bound->argc; i++)
			bound->args[i] = argv[i + 1];
		return (js_new_native(vm, extra_bound_call, bound));
	}
	length = 0;
	if (argc > 1 && argv[1].type != JS_NULL &&
	    argv[1].type != JS_UNDEFINED) {
		if (js_iterable_length(vm, argv[1], &length) != 0)
			return (js_undefined());
		if (length > JS_MAX_ARGS) {
			js_throw(vm, "RangeError: apply argument limit");
			return (js_undefined());
		}
		for (i = 0; i < length; i++)
			args[i] = js_get_index(vm, argv[1], i);
	}
	return (js_invoke(vm, self, receiver, (int)length, args));
}

static js_value
extra_number(js_vm *vm, js_value self, int argc, const js_value *argv,
	     void *userdata)
{
	double n;

	(void)vm;
	(void)self;
	if (argc == 0 || argv[0].type != JS_NUMBER)
		return (js_bool(0));
	n = argv[0].u.number;
	return (js_bool((int)(intptr_t)userdata == E_NAN
			    ? n != n
			    : n == n && n != __builtin_inf() &&
				  n != -__builtin_inf()));
}

static void
extra_method(js_vm *vm, js_value target, const char *name, js_native_fn fn,
	     int op)
{
	js_set(vm, target, name, js_new_native(vm, fn, (void *)(intptr_t)op));
}

static js_value
extra_error(js_vm *vm, js_value self, int argc, const js_value *argv,
	    void *userdata)
{
	js_value error;
	const char *message;

	(void)self;
	error = js_new_object(vm);
	message = argc && argv[0].type != JS_UNDEFINED
		      ? js_to_string(vm, argv[0])
		      : "";
	if (message == NULL)
		return (js_undefined());
	js_set(vm, error, "name", js_string(vm, userdata));
	js_set(vm, error, "message", js_string(vm, message));
	return (error);
}

void
js_install_extra(js_vm *vm)
{
	js_value array, object, number;
	static const char *errors[] = {"Error", "TypeError", "RangeError",
				       "ReferenceError", "SyntaxError"};
	size_t i;

	extra_method(vm, vm->array_proto, "some", extra_array, E_SOME);
	extra_method(vm, vm->array_proto, "every", extra_array, E_EVERY);
	extra_method(vm, vm->array_proto, "find", extra_array, E_FIND);
	extra_method(vm, vm->array_proto, "findIndex", extra_array,
		     E_FIND_INDEX);
	extra_method(vm, vm->array_proto, "reduce", extra_array, E_REDUCE);
	extra_method(vm, vm->array_proto, "reduceRight", extra_array,
		     E_REDUCE_RIGHT);
	extra_method(vm, vm->array_proto, "concat", extra_array, E_CONCAT);
	extra_method(vm, vm->array_proto, "shift", extra_array, E_SHIFT);
	extra_method(vm, vm->array_proto, "unshift", extra_array, E_UNSHIFT);
	extra_method(vm, vm->array_proto, "reverse", extra_array, E_REVERSE);
	extra_method(vm, vm->array_proto, "at", extra_array, E_AT);
	array = js_new_native(vm, extra_array, (void *)(intptr_t)E_ARRAY);
	js_set(vm, array, "isArray",
	       js_get(vm, js_get(vm, vm->global, "Array"), "isArray"));
	extra_method(vm, array, "from", extra_array, E_FROM);
	extra_method(vm, array, "of", extra_array, E_OF);
	js_set(vm, array, "prototype", vm->array_proto);
	js_set(vm, vm->global, "Array", array);
	object = js_new_native(vm, extra_object, (void *)(intptr_t)E_OBJECT);
	js_set(vm, object, "keys",
	       js_get(vm, js_get(vm, vm->global, "Object"), "keys"));
	extra_method(vm, object, "values", extra_object, E_VALUES);
	extra_method(vm, object, "entries", extra_object, E_ENTRIES);
	extra_method(vm, object, "assign", extra_object, E_ASSIGN);
	extra_method(vm, object, "hasOwn", extra_object, E_HAS_OWN);
	js_set(vm, object, "prototype", vm->object_proto);
	js_set(vm, vm->global, "Object", object);
	extra_method(vm, vm->object_proto, "hasOwnProperty", extra_object,
		     E_HAS_OWN);
	extra_method(vm, vm->object_proto, "apply", extra_function, E_APPLY);
	extra_method(vm, vm->object_proto, "bind", extra_function, E_BIND);
	extra_method(vm, vm->string_proto, "startsWith", extra_string,
		     E_STARTS);
	extra_method(vm, vm->string_proto, "endsWith", extra_string, E_ENDS);
	extra_method(vm, vm->string_proto, "repeat", extra_string, E_REPEAT);
	extra_method(vm, vm->string_proto, "padStart", extra_string,
		     E_PAD_START);
	extra_method(vm, vm->string_proto, "padEnd", extra_string, E_PAD_END);
	extra_method(vm, vm->string_proto, "replaceAll", extra_string,
		     E_REPLACE_ALL);
	extra_method(vm, vm->string_proto, "at", extra_string, E_AT);
	number = js_get(vm, vm->global, "Number");
	extra_method(vm, number, "isNaN", extra_number, E_NAN);
	extra_method(vm, number, "isFinite", extra_number, E_FINITE);
	js_set(vm, number, "MAX_SAFE_INTEGER", js_number(9007199254740991.0));
	for (i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
		js_set(vm, vm->global, errors[i],
		       js_new_native(vm, extra_error, (void *)errors[i]));
	}
}
