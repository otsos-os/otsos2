/* !DEFINES!
$define %type json_reader as bounded JSON parser state
$define %type json_writer as bounded JSON serialization state
*/
/* !SPACE!
$space %internal json_value, json_write_value
$space %export js_json_parse, js_json_stringify, js_install_json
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
#include <stdlib.h>
#include <string.h>

typedef struct json_reader {
	js_vm *vm;
	const char *p, *end;
	unsigned depth;
} json_reader;

typedef struct json_writer {
	js_vm *vm;
	js_object *path[128];
	char *data;
	size_t length, capacity;
	unsigned depth;
} json_writer;

static js_value
json_value(json_reader *reader);
static void
json_write_value(json_writer *writer, js_value value);

static void
json_blank(json_reader *reader)
{
	while (reader->p < reader->end &&
	       (*reader->p == ' ' || *reader->p == '\t' || *reader->p == '\r' ||
		*reader->p == '\n'))
		reader->p++;
}

static void
json_error(json_reader *reader)
{
	js_throw(reader->vm, "SyntaxError: invalid JSON");
}

static unsigned
json_hex(json_reader *reader)
{
	unsigned code;
	int i, digit;

	code = 0;
	for (i = 0; i < 4; i++) {
		if (reader->p == reader->end ||
		    (digit = js_hex_digit(*reader->p++)) < 0) {
			json_error(reader);
			return (0);
		}
		code = code * 16 + (unsigned)digit;
	}
	return (code);
}

static js_value
json_string(json_reader *reader)
{
	js_value result;
	const char *start, *end;
	char *buffer;
	size_t used;
	unsigned code, low;
	int c;

	start = ++reader->p;
	end = start;
	while (end < reader->end && *end != '"') {
		if (*end == '\\' && end + 1 < reader->end)
			end++;
		end++;
	}
	if (end == reader->end) {
		json_error(reader);
		return (js_undefined());
	}
	buffer = js_alloc(reader->vm, (size_t)(end - start) + 1);
	if (buffer == NULL)
		return (js_undefined());
	used = 0;
	while (reader->p < end && js_step(reader->vm)) {
		c = (unsigned char)*reader->p++;
		if (c < 32) {
			json_error(reader);
			return (js_undefined());
		}
		if (c == '\\') {
			if (reader->p == end) {
				json_error(reader);
				return (js_undefined());
			}
			c = (unsigned char)*reader->p++;
			switch (c) {
			case 'n':
				c = '\n';
				break;
			case 'r':
				c = '\r';
				break;
			case 't':
				c = '\t';
				break;
			case 'b':
				c = '\b';
				break;
			case 'f':
				c = '\f';
				break;
			case '"':
			case '\\':
			case '/':
				break;
			case 'u':
				code = json_hex(reader);
				if (reader->p > end || reader->vm->error[0]) {
					json_error(reader);
					return (js_undefined());
				}
				if (code >= 0xd800 && code <= 0xdbff &&
				    end - reader->p >= 6 &&
				    reader->p[0] == '\\' &&
				    reader->p[1] == 'u') {
					reader->p += 2;
					low = json_hex(reader);
					if (low < 0xdc00 || low > 0xdfff) {
						json_error(reader);
						return (js_undefined());
					}
					code = 0x10000 +
					       (code - 0xd800) * 1024 + low -
					       0xdc00;
				}
				if (code >= 0xd800 && code <= 0xdfff)
					code = 0xfffd;
				used +=
				    (size_t)js_utf8_write(buffer + used, code);
				continue;
			default:
				json_error(reader);
				return (js_undefined());
			}
		}
		buffer[used++] = (char)c;
	}
	reader->p = end + 1;
	buffer[used] = '\0';
	result.type = JS_STRING;
	result.u.string = buffer;
	result.length = used;
	return (result);
}

static js_value
json_number(json_reader *reader)
{
	const char *start;
	char *end;
	double number;

	start = reader->p;
	if (*reader->p == '-')
		reader->p++;
	if (reader->p == reader->end) {
		json_error(reader);
		return (js_undefined());
	}
	if (*reader->p == '0')
		reader->p++;
	else if (*reader->p >= '1' && *reader->p <= '9') {
		while (reader->p < reader->end && *reader->p >= '0' &&
		       *reader->p <= '9')
			reader->p++;
	} else {
		json_error(reader);
		return (js_undefined());
	}
	if (reader->p < reader->end && *reader->p == '.') {
		reader->p++;
		if (reader->p == reader->end || *reader->p < '0' ||
		    *reader->p > '9') {
			json_error(reader);
			return (js_undefined());
		}
		while (reader->p < reader->end && *reader->p >= '0' &&
		       *reader->p <= '9')
			reader->p++;
	}
	if (reader->p < reader->end &&
	    (*reader->p == 'e' || *reader->p == 'E')) {
		reader->p++;
		if (reader->p < reader->end &&
		    (*reader->p == '+' || *reader->p == '-'))
			reader->p++;
		if (reader->p == reader->end || *reader->p < '0' ||
		    *reader->p > '9') {
			json_error(reader);
			return (js_undefined());
		}
		while (reader->p < reader->end && *reader->p >= '0' &&
		       *reader->p <= '9')
			reader->p++;
	}
	/* A copied token also bounds libc implementations' exponent parsing. */
	if (reader->p - start > 128) {
		json_error(reader);
		return (js_undefined());
	}
	end = js_copy(reader->vm, start, (size_t)(reader->p - start));
	if (end == NULL)
		return (js_undefined());
	number = js_number_read(end, &start, 0);
	return (js_number(number));
}

static js_value
json_value(json_reader *reader)
{
	js_value value, key, child;
	int closing;

	json_blank(reader);
	value = js_undefined();
	if (!js_step(reader->vm))
		return (value);
	if (++reader->depth > reader->vm->options.depth_limit) {
		js_throw(reader->vm, "RangeError: JSON nesting limit exceeded");
		reader->depth--;
		return (value);
	}
	if (reader->p == reader->end)
		json_error(reader);
	else if (*reader->p == '"')
		value = json_string(reader);
	else if (*reader->p == '-' || (*reader->p >= '0' && *reader->p <= '9'))
		value = json_number(reader);
	else if (reader->end - reader->p >= 4 &&
		 memcmp(reader->p, "null", 4) == 0) {
		reader->p += 4;
		value = js_null();
	} else if (reader->end - reader->p >= 4 &&
		   memcmp(reader->p, "true", 4) == 0) {
		reader->p += 4;
		value = js_bool(1);
	} else if (reader->end - reader->p >= 5 &&
		   memcmp(reader->p, "false", 5) == 0) {
		reader->p += 5;
		value = js_bool(0);
	} else if (*reader->p == '[' || *reader->p == '{') {
		closing = *reader->p++ == '[' ? ']' : '}';
		value = closing == ']' ? js_new_array(reader->vm)
				       : js_new_object(reader->vm);
		json_blank(reader);
		if (reader->p < reader->end && *reader->p == closing)
			reader->p++;
		else
			while (reader->vm->error[0] == '\0') {
				key = js_undefined();
				if (closing == '}') {
					if (reader->p == reader->end ||
					    *reader->p != '"') {
						json_error(reader);
						break;
					}
					key = json_string(reader);
					json_blank(reader);
					if (reader->p == reader->end ||
					    *reader->p++ != ':') {
						json_error(reader);
						break;
					}
				}
				child = json_value(reader);
				if (closing == ']')
					js_array_push(reader->vm, value, child);
				else if (key.type == JS_STRING)
					js_set(reader->vm, value, key.u.string,
					       child);
				json_blank(reader);
				if (reader->p == reader->end) {
					json_error(reader);
					break;
				}
				if (*reader->p == closing) {
					reader->p++;
					break;
				}
				if (*reader->p++ != ',') {
					json_error(reader);
					break;
				}
				json_blank(reader);
				if (reader->p == reader->end ||
				    *reader->p == closing) {
					json_error(reader);
					break;
				}
			}
	} else
		json_error(reader);
	reader->depth--;
	return (value);
}

int
js_json_parse(js_vm *vm, const char *text, size_t length, js_value *result)
{
	json_reader reader;
	js_value value;
	char *copy;

	if (vm == NULL || text == NULL)
		return (-1);
	js_begin_task(vm);
	copy = js_copy(vm, text, length);
	value = js_undefined();
	if (copy != NULL) {
		memset(&reader, 0, sizeof(reader));
		reader.vm = vm;
		reader.p = copy;
		reader.end = copy + length;
		value = json_value(&reader);
		json_blank(&reader);
		if (reader.p != reader.end)
			json_error(&reader);
	}
	if (result != NULL)
		*result = value;
	js_end_task(vm);
	return (vm->error[0] == '\0' ? 0 : -1);
}

static void
json_write(json_writer *writer, const char *text, size_t length)
{
	if (writer->vm->error[0])
		return;
	if (length > writer->capacity - writer->length) {
		js_throw(writer->vm, "RangeError: JSON string limit exceeded");
		return;
	}
	if (writer->data != NULL)
		memcpy(writer->data + writer->length, text, length);
	writer->length += length;
}

static void
json_quote(json_writer *writer, const char *text, size_t length)
{
	char escaped[8];
	unsigned char c;

	json_write(writer, "\"", 1);
	while (length-- && js_step(writer->vm)) {
		c = (unsigned char)*text++;
		if (c == '"' || c == '\\') {
			escaped[0] = '\\';
			escaped[1] = (char)c;
			json_write(writer, escaped, 2);
		} else if (c < 32) {
			snprintf(escaped, sizeof(escaped), "\\u%04x", c);
			json_write(writer, escaped, 6);
		} else {
			escaped[0] = (char)c;
			json_write(writer, escaped, 1);
		}
	}
	json_write(writer, "\"", 1);
}

static void
json_write_value(json_writer *writer, js_value value)
{
	js_value keys, key, child;
	const char *text;
	size_t i, length;
	unsigned depth;
	int first;

	if (!js_step(writer->vm))
		return;
	if (value.type == JS_STRING) {
		json_quote(writer, value.u.string, value.length);
		return;
	}
	if (value.type == JS_NUMBER && (value.u.number != value.u.number ||
					value.u.number == __builtin_inf() ||
					value.u.number == -__builtin_inf())) {
		json_write(writer, "null", 4);
		return;
	}
	if (value.type != JS_OBJECT || js_is_callable(value)) {
		text = value.type == JS_UNDEFINED || js_is_callable(value)
			   ? "null"
			   : js_to_string(writer->vm, value);
		if (text != NULL)
			json_write(writer, text, strlen(text));
		return;
	}
	if (writer->depth >= writer->vm->options.depth_limit ||
	    writer->depth >= 128) {
		js_throw(writer->vm,
			 "RangeError: JSON serialization depth exceeded");
		return;
	}
	for (depth = 0; depth < writer->depth; depth++) {
		if (writer->path[depth] == value.u.object) {
			js_throw(writer->vm,
				 "TypeError: cyclic object in JSON.stringify");
			return;
		}
	}
	writer->path[writer->depth++] = value.u.object;
	if (value.u.object->array) {
		json_write(writer, "[", 1);
		length = value.u.object->length;
		for (i = 0; i < length && js_step(writer->vm); i++) {
			if (i)
				json_write(writer, ",", 1);
			json_write_value(writer,
					 js_get_index(writer->vm, value, i));
		}
		json_write(writer, "]", 1);
	} else {
		json_write(writer, "{", 1);
		keys = js_keys(writer->vm, value);
		first = 1;
		if (keys.type == JS_OBJECT) {
			for (i = 0;
			     i < keys.u.object->length && js_step(writer->vm);
			     i++) {
				key = js_get_index(writer->vm, keys, i);
				child = js_get(writer->vm, value, key.u.string);
				if (child.type == JS_UNDEFINED ||
				    js_is_callable(child))
					continue;
				if (!first)
					json_write(writer, ",", 1);
				first = 0;
				json_quote(writer, key.u.string, key.length);
				json_write(writer, ":", 1);
				json_write_value(writer, child);
			}
		}
		json_write(writer, "}", 1);
	}
	writer->depth--;
}

js_value
js_json_stringify(js_vm *vm, js_value value)
{
	json_writer writer;
	js_value result;
	size_t length;

	js_begin_task(vm);
	result = js_undefined();
	if (value.type != JS_UNDEFINED && !js_is_callable(value)) {
		memset(&writer, 0, sizeof(writer));
		writer.vm = vm;
		writer.capacity = JS_MAX_STRING;
		json_write_value(&writer, value);
		length = writer.length;
		if (vm->error[0] == '\0') {
			writer.data = js_alloc(vm, length + 1);
			writer.length = 0;
			writer.capacity = length;
			if (writer.data != NULL) {
				json_write_value(&writer, value);
				writer.data[writer.length] = '\0';
				result.type = JS_STRING;
				result.u.string = writer.data;
				result.length = writer.length;
			}
		}
	}
	js_end_task(vm);
	return (result);
}

static js_value
json_native(js_vm *vm, js_value self, int argc, const js_value *argv,
	    void *userdata)
{
	js_value result;
	const char *text;

	(void)self;
	if (argc > 1 && argv[1].type != JS_UNDEFINED) {
		js_throw(vm,
			 "NotSupportedError: JSON reviver/replacer options");
		return (js_undefined());
	}
	if (userdata != NULL)
		return (js_json_stringify(vm, argc ? argv[0] : js_undefined()));
	text = argc ? js_to_string(vm, argv[0]) : "undefined";
	if (text == NULL)
		return (js_undefined());
	result = js_undefined();
	js_json_parse(vm, text, argc ? js_text_length(argv[0], text) :
	    strlen(text), &result);
	return (result);
}

void
js_install_json(js_vm *vm)
{
	js_value json;

	json = js_new_object(vm);
	js_set(vm, json, "parse", js_new_native(vm, json_native, NULL));
	js_set(vm, json, "stringify",
	       js_new_native(vm, json_native, (void *)1));
	js_set(vm, vm->global, "JSON", json);
}
