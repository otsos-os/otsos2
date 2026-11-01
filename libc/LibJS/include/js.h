/* !DEFINES!
$define %type js_vm as independent interpreter context
$define %type js_value as tagged JavaScript value
$define %type js_options as allocator and execution limits
*/
/* !SPACE!
$space %export js_vm, js_value, js_options, js_host_ops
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

#ifndef _LIBJS_H
#define _LIBJS_H

#include <stddef.h>
#include <stdint.h>

typedef struct js_vm js_vm;
typedef struct js_object js_object;

typedef enum js_type {
	JS_UNDEFINED,
	JS_NULL,
	JS_BOOL,
	JS_NUMBER,
	JS_STRING,
	JS_OBJECT
} js_type;

typedef struct js_value {
	/* Byte length for JS_STRING; data has an additional trailing NUL. */
	size_t length;
	js_type type;
	union {
		double number;
		const char *string;
		js_object *object;
		int boolean;
	} u;
} js_value;

typedef js_value (*js_native_fn)(js_vm *, js_value, int, const js_value *,
				 void *);

/* get/set return 1 when handled, 0 for ordinary properties, -1 on error. */
typedef struct js_host_ops {
	int (*get)(js_vm *, void *, const char *, js_value *);
	int (*set)(js_vm *, void *, const char *, js_value);
	/* remove: 1 deleted, 2 refused, 0 ordinary property, -1 error. */
	int (*remove)(js_vm *, void *, const char *);
	/* keys: 1 handled with an array of strings, 0 ordinary, -1 error. */
	int (*keys)(js_vm *, void *, js_value *);
} js_host_ops;

typedef struct js_options {
	void *(*alloc)(void *, size_t);
	void (*free)(void *, void *);
	void *userdata;
	/* Optional host wall clock; milliseconds since the Unix epoch. */
	double (*now_ms)(void *);
	size_t memory_limit;
	uint64_t step_limit;
	unsigned depth_limit;
} js_options;

js_vm *
js_create(const js_options *options);
void
js_destroy(js_vm *vm);
int
js_eval(js_vm *vm, const char *source, size_t length, const char *filename,
	js_value *result);
int
js_call(js_vm *vm, js_value fn, js_value this_value, int argc,
	const js_value *argv, js_value *result);
const char *
js_error(const js_vm *vm);
void
js_throw(js_vm *vm, const char *message);
size_t
js_memory_used(const js_vm *vm);
js_value
js_global(js_vm *vm);
js_value
js_undefined(void);
js_value
js_null(void);
js_value
js_bool(int value);
js_value
js_number(double value);
js_value
js_string(js_vm *vm, const char *text);
js_value
js_string_n(js_vm *vm, const char *text, size_t length);
js_value
js_new_object(js_vm *vm);
js_value
js_new_array(js_vm *vm);
js_value
js_new_native(js_vm *vm, js_native_fn fn, void *userdata);
js_value
js_new_host(js_vm *vm, const js_host_ops *ops, void *userdata);
void *
js_host_data(js_value value, const js_host_ops *ops);
int
js_is_callable(js_value value);
js_value
js_get(js_vm *vm, js_value object, const char *key);
int
js_set(js_vm *vm, js_value object, const char *key, js_value value);
int
js_set_prototype(js_vm *vm, js_value object, js_value prototype);
int
js_array_push(js_vm *vm, js_value array, js_value value);
int
js_has_own(js_vm *vm, js_value object, const char *key);
int
js_delete(js_vm *vm, js_value object, const char *key);
js_value
js_keys(js_vm *vm, js_value object);
js_value
js_get_index(js_vm *vm, js_value object, size_t index);
int
js_iterable_length(js_vm *vm, js_value value, size_t *length);
/* Group host callbacks into one execution budget. Calls may be nested. */
void
js_begin_task(js_vm *vm);
void
js_end_task(js_vm *vm);
/* Clear a reported exception without renewing a task's execution budget. */
int
js_clear_exception(js_vm *vm);
int
js_json_parse(js_vm *vm, const char *text, size_t length, js_value *result);
js_value
js_json_stringify(js_vm *vm, js_value value);
int
js_truthy(js_value value);
double
js_to_number(js_vm *vm, js_value value);
const char *
js_to_string(js_vm *vm, js_value value);

#endif
