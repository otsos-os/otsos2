/* !DEFINES!
$define %type js_vm as bounded allocation and execution context
*/
/* !SPACE!
$space %export js_create, js_destroy, js_eval, js_call
$space %internal js_alloc, js_binding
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
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static void *
js_default_alloc(void *userdata, size_t size)
{
	(void)userdata;
	return (malloc(size));
}

static void
js_default_free(void *userdata, void *ptr)
{
	(void)userdata;
	free(ptr);
}

void
js_throw(js_vm *vm, const char *message)
{
	if (vm != NULL && vm->error[0] == '\0') {
		snprintf(vm->error, sizeof(vm->error), "%s", message);
		vm->has_exception = 0;
	}
}

const char *
js_error(const js_vm *vm)
{
	return (vm != NULL ? vm->error : "No interpreter context");
}

size_t
js_memory_used(const js_vm *vm)
{
	return (vm != NULL ? vm->memory_used : 0);
}

void *
js_alloc(js_vm *vm, size_t size)
{
	js_alloc_block *block;
	size_t total;

	if (size > vm->options.memory_limit ||
	    size > SIZE_MAX - sizeof(*block)) {
		vm->fatal = 1;
		js_throw(vm, "RangeError: allocation limit exceeded");
		return (NULL);
	}
	total = size + sizeof(*block);
	if (total > vm->options.memory_limit - vm->memory_used) {
		vm->fatal = 1;
		js_throw(vm, "RangeError: interpreter memory limit exceeded");
		return (NULL);
	}
	block = vm->options.alloc(vm->options.userdata, total);
	if (block == NULL) {
		vm->fatal = 1;
		js_throw(vm, "Out of memory");
		return (NULL);
	}
	block->next = vm->allocations;
	block->size = total;
	vm->allocations = block;
	vm->memory_used += total;
	memset(block + 1, 0, size);
	return (block + 1);
}

char *
js_copy(js_vm *vm, const char *text, size_t length)
{
	char *copy;

	if (length > JS_MAX_STRING) {
		js_throw(vm, "RangeError: string limit exceeded");
		return (NULL);
	}
	copy = js_alloc(vm, length + 1);
	if (copy != NULL) {
		memcpy(copy, text, length);
		copy[length] = '\0';
	}
	return (copy);
}

int
js_step(js_vm *vm)
{
	if (vm->error[0] != '\0') {
		return (0);
	}
	if (vm->steps == 0) {
		vm->fatal = 1;
		js_throw(vm, "RangeError: execution step limit exceeded");
		return (0);
	}
	vm->steps--;
	return (1);
}

js_value
js_undefined(void)
{
	js_value v;

	memset(&v, 0, sizeof(v));
	return (v);
}

js_value
js_null(void)
{
	js_value v;

	v = js_undefined();
	v.type = JS_NULL;
	return (v);
}

js_value
js_bool(int value)
{
	js_value v;

	v = js_undefined();
	v.type = JS_BOOL;
	v.u.boolean = value != 0;
	return (v);
}

js_value
js_number(double value)
{
	js_value v;

	v = js_undefined();
	v.type = JS_NUMBER;
	v.u.number = value;
	return (v);
}

js_value
js_string_n(js_vm *vm, const char *text, size_t length)
{
	js_value v;

	v = js_undefined();
	v.u.string = js_copy(vm, text, length);
	if (v.u.string != NULL) {
		v.type = JS_STRING;
		v.length = length;
	}
	return (v);
}

size_t
js_text_length(js_value value, const char *text)
{
	return (value.type == JS_STRING ? value.length : strlen(text));
}

const char *
js_text_find(const char *text, size_t length, const char *needle, size_t n)
{
	size_t i;

	if (n > length)
		return (NULL);
	for (i = 0; i <= length - n; i++) {
		if (memcmp(text + i, needle, n) == 0)
			return (text + i);
	}
	return (NULL);
}

js_value
js_string(js_vm *vm, const char *text)
{
	return (js_string_n(vm, text != NULL ? text : "",
			    text != NULL ? strlen(text) : 0));
}

js_value
js_new_object(js_vm *vm)
{
	js_value v;

	v = js_undefined();
	v.u.object = js_alloc(vm, sizeof(js_object));
	if (v.u.object != NULL) {
		v.type = JS_OBJECT;
	}
	return (v);
}

int
js_set_prototype(js_vm *vm, js_value object, js_value prototype)
{
	js_object *scan;

	if (object.type != JS_OBJECT ||
	    (prototype.type != JS_OBJECT && prototype.type != JS_NULL)) {
		js_throw(vm, "TypeError: invalid prototype");
		return (-1);
	}
	if (prototype.type == JS_OBJECT) {
		for (scan = prototype.u.object; scan && js_step(vm);
		    scan = scan->prototype) {
			if (scan == object.u.object) {
				js_throw(vm, "TypeError: cyclic prototype");
				return (-1);
			}
		}
	}
	if (vm->error[0])
		return (-1);
	object.u.object->prototype = prototype.type == JS_OBJECT ?
	    prototype.u.object : NULL;
	return (0);
}

js_value
js_new_array(js_vm *vm)
{
	js_value v;

	v = js_new_object(vm);
	if (v.type == JS_OBJECT) {
		v.u.object->array = 1;
	}
	return (v);
}

js_value
js_new_native(js_vm *vm, js_native_fn fn, void *userdata)
{
	js_value v;

	v = js_new_object(vm);
	if (v.type == JS_OBJECT) {
		v.u.object->native = fn;
		v.u.object->userdata = userdata;
	}
	return (v);
}

js_value
js_new_host(js_vm *vm, const js_host_ops *ops, void *userdata)
{
	js_value v;

	v = js_new_object(vm);
	if (v.type == JS_OBJECT) {
		v.u.object->host = ops;
		v.u.object->userdata = userdata;
	}
	return (v);
}

void *
js_host_data(js_value value, const js_host_ops *ops)
{
	if (value.type != JS_OBJECT || value.u.object->host != ops) {
		return (NULL);
	}
	return (value.u.object->userdata);
}

int
js_is_callable(js_value value)
{
	return (value.type == JS_OBJECT && (value.u.object->native != NULL ||
					    value.u.object->function != NULL));
}

static js_prop *
js_prop_find(js_prop *props, const char *key)
{
	for (; props != NULL; props = props->next) {
		if (strcmp(props->key, key) == 0) {
			return (props);
		}
	}
	return (NULL);
}

static int
js_index(const char *key, size_t *index)
{
	size_t n;
	const char *p;

	if (*key == '\0' || (*key == '0' && key[1] != '\0')) {
		return (0);
	}
	n = 0;
	for (p = key; *p != '\0'; p++) {
		if (*p < '0' || *p > '9' || n > JS_MAX_STRING / 10) {
			return (0);
		}
		n = n * 10 + (size_t)(*p - '0');
	}
	if (n >= JS_MAX_STRING) {
		return (0);
	}
	*index = n;
	return (1);
}

js_value
js_get(js_vm *vm, js_value object, const char *key)
{
	js_value result;
	js_object *prototype;
	js_prop *prop;
	size_t index;
	int handled;

	if (object.type == JS_NULL || object.type == JS_UNDEFINED) {
		js_throw(vm, "TypeError: property access on null or undefined");
		return (js_undefined());
	}
	if (object.type == JS_STRING) {
		if (strcmp(key, "length") == 0) {
			return (js_number((double)object.length));
		}
		if (js_index(key, &index)) {
			return (
			    index < object.length
				? js_string_n(vm, object.u.string + index, 1)
				: js_undefined());
		}
	}
	if (object.type == JS_OBJECT) {
		if (object.u.object->host != NULL &&
		    object.u.object->host->get != NULL) {
			result = js_undefined();
			handled = object.u.object->host->get(
			    vm, object.u.object->userdata, key, &result);
			if (handled != 0) {
				return (result);
			}
		}
		if (object.u.object->array && strcmp(key, "length") == 0) {
			return (js_number((double)object.u.object->length));
		}
		prop = js_prop_find(object.u.object->props, key);
		if (prop != NULL) {
			return (prop->value);
		}
		for (prototype = object.u.object->prototype; prototype != NULL;
		     prototype = prototype->prototype) {
			prop = js_prop_find(prototype->props, key);
			if (prop != NULL)
				return (prop->value);
		}
	}
	return (js_builtin_property(vm, object, key));
}

int
js_set(js_vm *vm, js_value object, const char *key, js_value value)
{
	js_prop *prop, *next;
	size_t index;
	double length;
	int handled;

	if (object.type != JS_OBJECT) {
		js_throw(vm, "TypeError: assignment requires an object");
		return (-1);
	}
	if (object.u.object->host != NULL &&
	    object.u.object->host->set != NULL) {
		handled = object.u.object->host->set(
		    vm, object.u.object->userdata, key, value);
		if (handled != 0) {
			return (handled > 0 ? 0 : -1);
		}
	}
	if (object.u.object->array && strcmp(key, "length") == 0) {
		length = js_to_number(vm, value);
		if (!(length >= 0 && length <= JS_MAX_STRING) ||
		    length != (double)(size_t)length) {
			js_throw(vm, "RangeError: invalid array length");
			return (-1);
		}
		for (prop = object.u.object->props; prop; prop = next) {
			next = prop->next;
			if (js_index(prop->key, &index) &&
			    index >= (size_t)length) {
				js_delete(vm, object, prop->key);
			}
		}
		object.u.object->length = (size_t)length;
		return (0);
	}
	prop = js_prop_find(object.u.object->props, key);
	if (prop == NULL) {
		prop = js_alloc(vm, sizeof(*prop));
		if (prop == NULL) {
			return (-1);
		}
		prop->key = js_copy(vm, key, strlen(key));
		if (prop->key == NULL) {
			return (-1);
		}
		if (object.u.object->props_tail != NULL) {
			object.u.object->props_tail->next = prop;
		} else
			object.u.object->props = prop;
		object.u.object->props_tail = prop;
		if (object.u.object == vm->global.u.object &&
		    vm->global_object_env != NULL) {
			vm->global_object_env->bindings =
			    object.u.object->props;
		}
	}
	if (prop->readonly) {
		js_throw(vm, "TypeError: assignment to read-only property");
		return (-1);
	}
	prop->value = value;
	if (object.u.object->array && js_index(key, &index) &&
	    index >= object.u.object->length) {
		object.u.object->length = index + 1;
	}
	return (0);
}

int
js_array_push(js_vm *vm, js_value array, js_value value)
{
	char key[32];

	if (array.type != JS_OBJECT || !array.u.object->array ||
	    array.u.object->length >= JS_MAX_STRING) {
		js_throw(vm, "RangeError: invalid or full array");
		return (-1);
	}
	snprintf(key, sizeof(key), "%u", (unsigned)array.u.object->length);
	return (js_set(vm, array, key, value));
}

int
js_truthy(js_value value)
{
	switch (value.type) {
	case JS_UNDEFINED:
	case JS_NULL:
		return (0);
	case JS_BOOL:
		return (value.u.boolean);
	case JS_NUMBER:
		return (value.u.number != 0 &&
			value.u.number == value.u.number);
	case JS_STRING:
		return (value.length != 0);
	default:
		return (1);
	}
}

double
js_to_number(js_vm *vm, js_value value)
{
	const char *p, *end;
	double number;

	(void)vm;
	switch (value.type) {
	case JS_NUMBER:
		return (value.u.number);
	case JS_NULL:
		return (0);
	case JS_BOOL:
		return (value.u.boolean);
	case JS_STRING:
		if (memchr(value.u.string, '\0', value.length) != NULL)
			return (__builtin_nan(""));
		p = value.u.string;
		while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
			p++;
		}
		if (*p == '\0') {
			return (0);
		}
		number = js_number_read(p, &end, 1);
		if (p == end) {
			return (__builtin_nan(""));
		}
		while (*end == ' ' || *end == '\t' || *end == '\n' ||
		       *end == '\r') {
			end++;
		}
		return (*end == '\0' ? number : __builtin_nan(""));
	case JS_OBJECT:
		if (value.u.object->date)
			return (value.u.object->date_ms);
		return (__builtin_nan(""));
	default:
		return (__builtin_nan(""));
	}
}

const char *
js_to_string(js_vm *vm, js_value value)
{
	char buf[96], digits[64];
	size_t length;
	double number;
	int exponent;

	switch (value.type) {
	case JS_UNDEFINED:
		return ("undefined");
	case JS_NULL:
		return ("null");
	case JS_BOOL:
		return (value.u.boolean ? "true" : "false");
	case JS_STRING:
		return (value.u.string);
	case JS_NUMBER:
		number = value.u.number;
		if (number != number)
			return ("NaN");
		if (number == __builtin_inf())
			return ("Infinity");
		if (number == -__builtin_inf())
			return ("-Infinity");
		if (number == 0)
			return ("0");
		if (number >= -9e15 && number <= 9e15 &&
		    number == (double)(long long)number) {
			snprintf(buf, sizeof(buf), "%lld", (long long)number);
		} else {
			exponent = 0;
			if (number > 1e15 || number < -1e15 ||
			    (number < 1e-6 && number > -1e-6)) {
				while (number >= 10 || number <= -10) {
					number /= 10;
					exponent++;
				}
				while (number < 1 && number > -1) {
					number *= 10;
					exponent--;
				}
			}
			snprintf(digits, sizeof(digits), "%.12f", number);
			length = strlen(digits);
			while (length > 0 && digits[length - 1] == '0')
				length--;
			if (length > 0 && digits[length - 1] == '.')
				length--;
			digits[length] = '\0';
			if (exponent != 0) {
				snprintf(buf, sizeof(buf), "%se%+d", digits,
					 exponent);
			} else
				snprintf(buf, sizeof(buf), "%s", digits);
		}
		return (js_copy(vm, buf, strlen(buf)));
	default:
		return (js_is_callable(value) ? "function" : "[object Object]");
	}
}

js_prop *
js_binding(js_vm *vm, js_env *env, const char *key, int create, int readonly)
{
	js_prop *prop;
	js_env *scan;

	for (scan = env; scan != NULL; scan = create ? NULL : scan->parent) {
		prop = js_prop_find(scan->bindings, key);
		if (prop != NULL) {
			return (prop);
		}
	}
	if (!create)
		return (NULL);
	if (env == vm->global_object_env) {
		js_set(vm, vm->global, key, js_undefined());
		return (js_prop_find(vm->global.u.object->props, key));
	}
	prop = js_alloc(vm, sizeof(*prop));
	if (prop != NULL) {
		prop->key = key;
		prop->value = js_undefined();
		prop->readonly = readonly;
		prop->next = env->bindings;
		env->bindings = prop;
	}
	return (prop);
}

js_value
js_global(js_vm *vm)
{
	return (vm->global);
}

js_vm *
js_create(const js_options *options)
{
	js_options opts;
	js_vm *vm;

	memset(&opts, 0, sizeof(opts));
	if (options != NULL)
		opts = *options;
	if ((opts.alloc == NULL) != (opts.free == NULL))
		return (NULL);
	if (opts.alloc == NULL) {
		opts.alloc = js_default_alloc;
		opts.free = js_default_free;
	}
	if (opts.memory_limit == 0)
		opts.memory_limit = 16u * 1024u * 1024u;
	if (opts.step_limit == 0)
		opts.step_limit = 200000;
	if (opts.depth_limit == 0 || opts.depth_limit > 128) {
		opts.depth_limit = 128;
	}
	vm = opts.alloc(opts.userdata, sizeof(*vm));
	if (vm == NULL)
		return (NULL);
	memset(vm, 0, sizeof(*vm));
	vm->options = opts;
	vm->random_state = 0x6d2b79f5u;
	vm->global_env = js_alloc(vm, sizeof(js_env));
	vm->global_object_env = js_alloc(vm, sizeof(js_env));
	if (vm->global_env != NULL) {
		vm->global_env->parent = vm->global_object_env;
		vm->global_env->function_scope = 1;
	}
	vm->global = js_new_object(vm);
	js_install_builtins(vm);
	if (vm->error[0] != '\0') {
		js_destroy(vm);
		return (NULL);
	}
	return (vm);
}

void
js_destroy(js_vm *vm)
{
	js_alloc_block *block, *next;

	if (vm == NULL)
		return;
	for (block = vm->allocations; block != NULL; block = next) {
		next = block->next;
		vm->options.free(vm->options.userdata, block);
	}
	vm->options.free(vm->options.userdata, vm);
}

int
js_eval(js_vm *vm, const char *source, size_t length, const char *filename,
	js_value *result)
{
	js_value value;
	js_node *program;
	int flow;

	if (vm == NULL || source == NULL)
		return (-1);
	if (vm->active == 0) {
		vm->error[0] = '\0';
		vm->fatal = vm->has_exception = 0;
		vm->steps = vm->options.step_limit;
	}
	vm->active++;
	program = js_parse(vm, source, length, filename);
	flow = 0;
	value = js_execute(vm, program, vm->global_env, vm->global, &flow);
	vm->active--;
	if (result != NULL)
		*result = value;
	return (vm->error[0] == '\0' ? 0 : -1);
}

int
js_call(js_vm *vm, js_value fn, js_value this_value, int argc,
	const js_value *argv, js_value *result)
{
	js_value value;

	if (vm == NULL || argc < 0 || argc > JS_MAX_ARGS ||
	    (argc > 0 && argv == NULL))
		return (-1);
	if (vm->active == 0) {
		vm->error[0] = '\0';
		vm->fatal = vm->has_exception = 0;
		vm->steps = vm->options.step_limit;
	}
	vm->active++;
	value = js_invoke(vm, fn, this_value, argc, argv);
	vm->active--;
	if (result != NULL)
		*result = value;
	return (vm->error[0] == '\0' ? 0 : -1);
}

void
js_begin_task(js_vm *vm)
{
	if (vm->active++ == 0) {
		vm->error[0] = '\0';
		vm->fatal = vm->has_exception = 0;
		vm->steps = vm->options.step_limit;
	}
}

void
js_end_task(js_vm *vm)
{
	if (vm->active > 0)
		vm->active--;
}

int
js_clear_exception(js_vm *vm)
{
	if (vm == NULL || vm->fatal)
		return (-1);
	vm->error[0] = '\0';
	vm->has_exception = 0;
	return (0);
}

int
js_has_own(js_vm *vm, js_value object, const char *key)
{
	js_value value;
	size_t index;
	int handled;

	if (object.type == JS_STRING) {
		return (
		    strcmp(key, "length") == 0 ||
		    (js_index(key, &index) && index < object.length));
	}
	if (object.type != JS_OBJECT)
		return (0);
	if (object.u.object->host != NULL &&
	    object.u.object->host->get != NULL) {
		handled = object.u.object->host->get(
		    vm, object.u.object->userdata, key, &value);
		if (handled != 0)
			return (handled > 0);
	}
	return ((object.u.object->array && strcmp(key, "length") == 0) ||
		js_prop_find(object.u.object->props, key) != NULL);
}

int
js_delete(js_vm *vm, js_value object, const char *key)
{
	js_prop **link, *prop, *prev;
	int handled;

	if (object.type != JS_OBJECT)
		return (1);
	if (object.u.object->host && object.u.object->host->remove) {
		handled = object.u.object->host->remove(
		    vm, object.u.object->userdata, key);
		if (handled != 0)
			return (handled == 1);
	}
	if (object.u.object->array && strcmp(key, "length") == 0)
		return (0);
	prev = NULL;
	for (link = &object.u.object->props; *link; link = &(*link)->next) {
		prop = *link;
		if (strcmp(prop->key, key) != 0) {
			prev = prop;
			continue;
		}
		if (prop->readonly)
			return (0);
		*link = prop->next;
		if (object.u.object->props_tail == prop)
			object.u.object->props_tail = prev;
		if (object.u.object == vm->global.u.object) {
			vm->global_object_env->bindings =
			    object.u.object->props;
		}
		return (1);
	}
	return (1);
}

js_value
js_get_index(js_vm *vm, js_value object, size_t index)
{
	char key[32];

	snprintf(key, sizeof(key), "%lu", (unsigned long)index);
	return (js_get(vm, object, key));
}

int
js_iterable_length(js_vm *vm, js_value value, size_t *length)
{
	if (value.type == JS_STRING)
		*length = value.length;
	else if (value.type == JS_OBJECT && value.u.object->array) {
		*length = value.u.object->length;
	} else {
		js_throw(vm, "TypeError: value is not iterable");
		return (-1);
	}
	return (0);
}

js_value
js_keys(js_vm *vm, js_value object)
{
	js_value result;
	js_prop *prop;
	size_t index, i;
	char key[32];
	int handled;

	if (object.type == JS_OBJECT && object.u.object->host &&
	    object.u.object->host->keys) {
		result = js_undefined();
		handled = object.u.object->host->keys(
		    vm, object.u.object->userdata, &result);
		if (handled != 0)
			return (result);
	}
	result = js_new_array(vm);
	if (result.type != JS_OBJECT)
		return (result);
	if (object.type == JS_NULL || object.type == JS_UNDEFINED) {
		js_throw(vm, "TypeError: cannot enumerate null or undefined");
		return (result);
	}
	if (object.type == JS_STRING) {
		for (i = 0; i < object.length && js_step(vm); i++) {
			snprintf(key, sizeof(key), "%lu", (unsigned long)i);
			js_array_push(vm, result, js_string(vm, key));
		}
	} else if (object.type == JS_OBJECT) {
		/* Numeric keys precede other keys, as required by Object.keys. */
		for (prop = object.u.object->props; prop && js_step(vm);
		     prop = prop->next) {
			if (js_index(prop->key, &index))
				js_array_push(vm, result,
					      js_string(vm, prop->key));
		}
		for (i = 1; i < result.u.object->length && js_step(vm); i++) {
			js_value current, previous;
			size_t j;

			current = js_get_index(vm, result, i);
			j = i;
			while (j > 0) {
				previous = js_get_index(vm, result, j - 1);
				if (js_to_number(vm, previous) <=
				    js_to_number(vm, current))
					break;
				snprintf(key, sizeof(key), "%lu",
					 (unsigned long)j);
				js_set(vm, result, key, previous);
				j--;
			}
			snprintf(key, sizeof(key), "%lu", (unsigned long)j);
			js_set(vm, result, key, current);
		}
		for (prop = object.u.object->props; prop && js_step(vm);
		     prop = prop->next) {
			if (!js_index(prop->key, &index))
				js_array_push(vm, result,
					      js_string(vm, prop->key));
		}
	}
	return (result);
}

int
js_copy_properties(js_vm *vm, js_value target, js_value source)
{
	js_value keys, key;
	size_t i;

	if (source.type == JS_NULL || source.type == JS_UNDEFINED)
		return (0);
	keys = js_keys(vm, source);
	if (keys.type != JS_OBJECT)
		return (-1);
	for (i = 0; i < keys.u.object->length && js_step(vm); i++) {
		key = js_get_index(vm, keys, i);
		js_set(vm, target, key.u.string,
		       js_get(vm, source, key.u.string));
	}
	return (vm->error[0] == '\0' ? 0 : -1);
}

int
js_hex_digit(int c)
{
	if (c >= '0' && c <= '9')
		return (c - '0');
	if (c >= 'a' && c <= 'f')
		return (c - 'a' + 10);
	if (c >= 'A' && c <= 'F')
		return (c - 'A' + 10);
	return (-1);
}

/* Bounded decimal conversion, independent of the native libc's strtod. */
double
js_number_read(const char *text, const char **end, int radix)
{
	const char *p, *digits, *exponent_start;
	double number;
	int negative, digit, base, kept, fraction, dropped;
	int exponent, exponent_negative, adjusted;

	p = text;
	negative = *p == '-';
	if (*p == '+' || *p == '-')
		p++;
	if (strncmp(p, "Infinity", 8) == 0) {
		*end = p + 8;
		return (negative ? -__builtin_inf() : __builtin_inf());
	}
	if (radix && p[0] == '0' && p[1] != '\0' &&
	    (p[1] == 'x' || p[1] == 'X' || p[1] == 'b' || p[1] == 'B' ||
	     p[1] == 'o' || p[1] == 'O')) {
		base = p[1] == 'x' || p[1] == 'X'   ? 16
		       : p[1] == 'b' || p[1] == 'B' ? 2
						    : 8;
		p += 2;
		digits = p;
		number = 0;
		while ((digit = js_hex_digit((unsigned char)*p)) >= 0 &&
		       digit < base) {
			number = number * base + digit;
			p++;
		}
		*end = p == digits ? text : p;
		return (negative ? -number : number);
	}
	number = 0;
	kept = fraction = dropped = 0;
	digits = p;
	while (*p >= '0' && *p <= '9') {
		digit = *p++ - '0';
		if (kept == 0 && digit == 0)
			continue;
		if (kept < 18) {
			number = number * 10 + digit;
			kept++;
		} else
			dropped++;
	}
	if (*p == '.') {
		p++;
		while (*p >= '0' && *p <= '9') {
			digit = *p++ - '0';
			fraction++;
			if (kept == 0 && digit == 0)
				continue;
			if (kept < 18) {
				number = number * 10 + digit;
				kept++;
			} else
				dropped++;
		}
	}
	if (p == digits || (p == digits + 1 && *digits == '.')) {
		*end = text;
		return (__builtin_nan(""));
	}
	exponent = exponent_negative = 0;
	if (*p == 'e' || *p == 'E') {
		exponent_start = p++;
		exponent_negative = *p == '-';
		if (*p == '+' || *p == '-')
			p++;
		if (*p < '0' || *p > '9')
			p = exponent_start;
		else {
			while (*p >= '0' && *p <= '9') {
				if (exponent < 2000000) {
					exponent = exponent * 10 + (*p - '0');
				}
				p++;
			}
		}
	}
	*end = p;
	adjusted =
	    (exponent_negative ? -exponent : exponent) - fraction + dropped;
	if (number != 0) {
		if (adjusted > 400)
			number = __builtin_inf();
		else if (adjusted < -400)
			number = 0;
		else {
			while (adjusted > 0) {
				number *= 10;
				adjusted--;
			}
			while (adjusted < 0) {
				number /= 10;
				adjusted++;
			}
		}
	}
	return (negative ? -number : number);
}

int
js_utf8_write(char *buffer, unsigned code)
{
	if (code <= 0x7f) {
		buffer[0] = (char)code;
		return (1);
	}
	if (code <= 0x7ff) {
		buffer[0] = (char)(0xc0 | (code >> 6));
		buffer[1] = (char)(0x80 | (code & 0x3f));
		return (2);
	}
	if (code <= 0xffff) {
		buffer[0] = (char)(0xe0 | (code >> 12));
		buffer[1] = (char)(0x80 | ((code >> 6) & 0x3f));
		buffer[2] = (char)(0x80 | (code & 0x3f));
		return (3);
	}
	buffer[0] = (char)(0xf0 | (code >> 18));
	buffer[1] = (char)(0x80 | ((code >> 12) & 0x3f));
	buffer[2] = (char)(0x80 | ((code >> 6) & 0x3f));
	buffer[3] = (char)(0x80 | (code & 0x3f));
	return (4);
}
