/* !DEFINES!

$define %func convert_text as function with args const char *from, const char
	*to, const void *input, size_t length, char **result, size_t *result_length
$define %func XSupportsLocale as function with args void
$define %func XSetLocaleModifiers as function with args const char *modifiers
$define %func list_to_property as function with args Display *display, const
	void *const *list, int count, const char *source_encoding, XICCEncodingStyle
	style, XTextProperty *property
$define %func XmbTextListToTextProperty as function with args Display
	*display, char **list, int count, XICCEncodingStyle style, XTextProperty
	*property
$define %func Xutf8TextListToTextProperty as function with args Display
	*display, char **list, int count, XICCEncodingStyle style, XTextProperty
	*property
$define %func XwcTextListToTextProperty as function with args Display
	*display, wchar_t **list, int count, XICCEncodingStyle style, XTextProperty
	*property
$define %func XStringListToTextProperty as function with args char **list, int
	count, XTextProperty *property
$define %func property_to_list as function with args Display *display, const
	XTextProperty *property, const char *destination, void ***list, int *count
$define %func XmbTextPropertyToTextList as function with args Display
	*display, const XTextProperty *property, char ***list, int *count
$define %func Xutf8TextPropertyToTextList as function with args Display
	*display, const XTextProperty *property, char ***list, int *count
$define %func XwcTextPropertyToTextList as function with args Display
	*display, const XTextProperty *property, wchar_t ***list, int *count
$define %func XTextPropertyToStringList as function with args XTextProperty
	*property, char ***list, int *count
$define %func XFreeStringList as procedure with args char **list
$define %func XwcFreeStringList as procedure with args wchar_t **list
$define %func XOpenIM as function with args Display *display, XrmDatabase
	database, char *name, char *class
$define %func XFilterEvent as function with args XEvent *event, Window window

*/

/* !SPACE!

$space %internal convert_text, list_to_property, property_to_list
$space %export XSupportsLocale, XSetLocaleModifiers,
	XmbTextListToTextProperty, Xutf8TextListToTextProperty,
	XwcTextListToTextProperty, XStringListToTextProperty,
	XmbTextPropertyToTextList, Xutf8TextPropertyToTextList,
	XwcTextPropertyToTextList, XTextPropertyToStringList, XFreeStringList,
	XwcFreeStringList, XOpenIM, XFilterEvent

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

#include "xlib_internal.h"

#include <X11/Xatom.h>
#include <errno.h>
#include <iconv.h>
#include <langinfo.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static int
convert_text(const char *from, const char *to, const void *input, size_t length,
    char **result, size_t *result_length)
{
	iconv_t converter;
	char *data, *grown, *source, *target;
	char replacement[4], *replacement_source;
	size_t capacity, used, remaining, available, status, skipped, replacement_len;
	int errors, flushing;

	converter = iconv_open(to, from);
	if (converter == (iconv_t)-1) {
		return (XConverterNotFound);
	}
	capacity = length <= (SIZE_MAX - 32) / 2 ? length * 2 + 32 : 0;
	data = capacity != 0 ? calloc(1, capacity) : NULL;
	if (data == NULL) {
		(void)iconv_close(converter);
		return (XNoMemory);
	}
	source = (char *)input;
	remaining = length;
	used = 0;
	errors = 0;
	flushing = length == 0;
	for (;;) {
		target = data + used;
		available = capacity - used - sizeof(wchar_t);
		status = iconv(converter, !flushing ? &source : NULL,
		    !flushing ? &remaining : NULL, &target, &available);
		used = (size_t)(target - data);
		if (status != (size_t)-1) {
			if (flushing) {
				break;
			}
			flushing = remaining == 0;
			continue;
		}
		if (errno == E2BIG) {
			if (capacity > SIZE_MAX / 2) {
				errors = XNoMemory;
				break;
			}
			grown = realloc(data, capacity * 2);
			if (grown == NULL) {
				errors = XNoMemory;
				break;
			}
			data = grown;
			capacity *= 2;
			continue;
		}
		if ((errno != EILSEQ && errno != EINVAL) || remaining == 0) {
			errors = XConverterNotFound;
			break;
		}
		skipped = 1;
		if (strcmp(from, "UTF-8") == 0) {
			skipped = (unsigned char)*source < 0xe0 ? 2 :
			    (unsigned char)*source < 0xf0 ? 3 : 4;
			if ((unsigned char)*source < 0xc2 ||
			    (unsigned char)*source > 0xf4 || skipped > remaining) {
				skipped = 1;
			} else {
				size_t index;

				for (index = 1; index < skipped; index++) {
					if (((unsigned char)source[index] & 0xc0) != 0x80) {
						skipped = 1;
						break;
					}
				}
			}
		} else if (strcmp(from, "WCHAR_T") == 0 && remaining >= sizeof(wchar_t)) {
			skipped = sizeof(wchar_t);
		}
		source += skipped;
		remaining -= skipped;
		flushing = remaining == 0;
		errors++;
		if (strcmp(to, "UTF-8") == 0) {
			if (capacity - used < 3 + sizeof(wchar_t)) {
				grown = realloc(data, capacity * 2);
				if (grown == NULL) {
					errors = XNoMemory;
					break;
				}
				data = grown;
				capacity *= 2;
			}
			data[used++] = (char)0xef;
			data[used++] = (char)0xbf;
			data[used++] = (char)0xbd;
		} else {
			replacement[0] = '?';
			replacement_source = replacement;
			replacement_len = 1;
			target = data + used;
			available = capacity - used - sizeof(wchar_t);
			status = iconv(converter, &replacement_source, &replacement_len,
			    &target, &available);
			if (status == (size_t)-1) {
				errors = XConverterNotFound;
				break;
			}
			used = (size_t)(target - data);
		}
	}
	(void)iconv_close(converter);
	if (errors < 0) {
		free(data);
		return (errors);
	}
	memset(data + used, 0, sizeof(wchar_t));
	*result = data;
	*result_length = used;
	return (errors);
}

Bool
XSupportsLocale(void)
{
	iconv_t converter;
	const char *encoding;

	encoding = nl_langinfo(CODESET);
	converter = iconv_open("UTF-8", encoding);
	if (converter == (iconv_t)-1) {
		return (False);
	}
	(void)iconv_close(converter);
	return (True);
}

char *
XSetLocaleModifiers(const char *modifiers)
{
	static char selected[] = "@im=none";

	(void)modifiers;
	/* Sprot delivers composed UTF-8; no external input-method server exists. */
	return (selected);
}

static int
list_to_property(Display *display, const void *const *list, int count,
    const char *source_encoding, XICCEncodingStyle style,
    XTextProperty *property)
{
	char **normalized, **converted;
	char *buffer, *text;
	const char *encoding;
	size_t *lengths, input_length, length, total, offset;
	int index, status, errors, latin_errors, result;
	Atom atom;

	memset(property, 0, sizeof(*property));
	if (count < 0 || (count != 0 && list == NULL)) {
		return (XLocaleNotSupported);
	}
	normalized = calloc(count != 0 ? (size_t)count : 1, sizeof(*normalized));
	converted = calloc(count != 0 ? (size_t)count : 1, sizeof(*converted));
	lengths = calloc(count != 0 ? (size_t)count : 1, sizeof(*lengths));
	if (normalized == NULL || converted == NULL || lengths == NULL) {
		free(normalized);
		free(converted);
		free(lengths);
		return (XNoMemory);
	}
	result = XNoMemory;
	errors = latin_errors = 0;
	for (index = 0; index < count; index++) {
		if (list[index] == NULL) {
			result = XLocaleNotSupported;
			goto done;
		}
		input_length = strcmp(source_encoding, "WCHAR_T") == 0 ?
		    wcslen((const wchar_t *)list[index]) * sizeof(wchar_t) :
		    strlen((const char *)list[index]);
		status = convert_text(source_encoding, "UTF-8", list[index],
		    input_length, &normalized[index], &length);
		if (status < 0) {
			result = status;
			goto done;
		}
		errors += status;
		status = convert_text("UTF-8", "ISO-8859-1", normalized[index],
		    length, &converted[index], &lengths[index]);
		if (status < 0) {
			result = status;
			goto done;
		}
		latin_errors += status;
	}
	encoding = "ISO-8859-1";
	atom = XA_STRING;
	switch (style) {
	case XStringStyle:
		errors += latin_errors;
		break;
	case XStdICCTextStyle:
		if (latin_errors == 0) {
			break;
		}
		encoding = "COMPOUND_TEXT";
		atom = XInternAtom(display, "COMPOUND_TEXT", False);
		break;
	case XCompoundTextStyle:
		encoding = "COMPOUND_TEXT";
		atom = XInternAtom(display, "COMPOUND_TEXT", False);
		break;
	case XUTF8StringStyle:
		encoding = "UTF-8";
		atom = XInternAtom(display, "UTF8_STRING", False);
		break;
	case XTextStyle:
		encoding = nl_langinfo(CODESET);
		atom = XInternAtom(display, "TEXT", False);
		break;
	default:
		result = XConverterNotFound;
		goto done;
	}
	total = 0;
	for (index = 0; index < count; index++) {
		if (strcmp(encoding, "ISO-8859-1") != 0) {
			free(converted[index]);
			converted[index] = NULL;
			status = convert_text("UTF-8", encoding, normalized[index],
			    strlen(normalized[index]), &converted[index], &lengths[index]);
			if (status < 0) {
				result = status;
				goto done;
			}
			errors += status;
		}
		if (lengths[index] > SIZE_MAX - total - 1) {
			goto done;
		}
		total += lengths[index] + 1;
	}
	buffer = calloc(total != 0 ? total : 1, 1);
	if (buffer == NULL) {
		goto done;
	}
	offset = 0;
	for (index = 0; index < count; index++) {
		text = converted[index];
		memcpy(buffer + offset, text, lengths[index]);
		offset += lengths[index] + 1;
	}
	property->value = (unsigned char *)buffer;
	property->encoding = atom;
	property->format = 8;
	property->nitems = total != 0 ? total - 1 : 0;
	result = errors;

done:
	for (index = 0; index < count; index++) {
		free(normalized[index]);
		free(converted[index]);
	}
	free(normalized);
	free(converted);
	free(lengths);
	return (result);
}

int
XmbTextListToTextProperty(Display *display, char **list, int count,
    XICCEncodingStyle style, XTextProperty *property)
{
	return (list_to_property(display, (const void *const *)list, count,
	    nl_langinfo(CODESET), style, property));
}

int
Xutf8TextListToTextProperty(Display *display, char **list, int count,
    XICCEncodingStyle style, XTextProperty *property)
{
	return (list_to_property(display, (const void *const *)list, count,
	    "UTF-8", style, property));
}

int
XwcTextListToTextProperty(Display *display, wchar_t **list, int count,
    XICCEncodingStyle style, XTextProperty *property)
{
	return (list_to_property(display, (const void *const *)list, count,
	    "WCHAR_T", style, property));
}

Status
XStringListToTextProperty(char **list, int count, XTextProperty *property)
{
	return (list_to_property(NULL, (const void *const *)list, count,
	    "ISO-8859-1", XStringStyle, property) >= 0);
}

static int
property_to_list(Display *display, const XTextProperty *property,
    const char *destination, void ***list, int *count)
{
	char **strings, *name, *converted, *pool, *grown;
	const char *source;
	size_t position, length, produced, total, capacity;
	int status, errors, index;

	*list = NULL;
	*count = 0;
	if (property->format != 8 ||
	    (property->nitems != 0 && property->value == NULL)) {
		return (XConverterNotFound);
	}
	name = property->encoding == XA_STRING ? strdup("STRING") :
	    XGetAtomName(display, property->encoding);
	if (name == NULL) {
		return (XConverterNotFound);
	}
	source = strcmp(name, "STRING") == 0 ? "ISO-8859-1" :
	    strcmp(name, "UTF8_STRING") == 0 ? "UTF-8" :
	    strcmp(name, "COMPOUND_TEXT") == 0 ? "COMPOUND_TEXT" :
	    strcmp(name, "TEXT") == 0 ? nl_langinfo(CODESET) : NULL;
	if (source == NULL) {
		free(name);
		return (XConverterNotFound);
	}
	strings = NULL;
	pool = NULL;
	total = 0;
	position = 0;
	errors = 0;
	while (position < property->nitems) {
		length = 0;
		while (length < property->nitems - position &&
		    property->value[position + length] != 0) {
			length++;
		}
		status = convert_text(source, destination, property->value + position,
		    length, &converted, &produced);
		if (status < 0) {
			errors = status;
			goto failed;
		}
		errors += status;
		capacity = strcmp(destination, "WCHAR_T") == 0 ? sizeof(wchar_t) : 1;
		if (produced > SIZE_MAX - total - capacity || *count == INT_MAX) {
			free(converted);
			errors = XNoMemory;
			goto failed;
		}
		grown = realloc(pool, total + produced + capacity);
		if (grown == NULL) {
			free(converted);
			errors = XNoMemory;
			goto failed;
		}
		pool = grown;
		memcpy(pool + total, converted, produced);
		memset(pool + total + produced, 0, capacity);
		total += produced + capacity;
		free(converted);
		(*count)++;
		position += length + (length < property->nitems - position ? 1 : 0);
	}
	strings = calloc((size_t)*count + 1, sizeof(*strings));
	if (strings == NULL) {
		errors = XNoMemory;
		goto failed;
	}
	position = 0;
	for (index = 0; index < *count; index++) {
		strings[index] = pool + position;
		position += strcmp(destination, "WCHAR_T") == 0 ?
		    (wcslen((const wchar_t *)(pool + position)) + 1) * sizeof(wchar_t) :
		    strlen(pool + position) + 1;
	}
	free(name);
	*list = (void **)strings;
	return (errors);

failed:
	free(name);
	free(strings);
	free(pool);
	*count = 0;
	return (errors);
}

int
XmbTextPropertyToTextList(Display *display, const XTextProperty *property,
    char ***list, int *count)
{
	return (property_to_list(display, property, nl_langinfo(CODESET),
	    (void ***)list, count));
}

int
Xutf8TextPropertyToTextList(Display *display, const XTextProperty *property,
    char ***list, int *count)
{
	return (property_to_list(display, property, "UTF-8", (void ***)list, count));
}

int
XwcTextPropertyToTextList(Display *display, const XTextProperty *property,
    wchar_t ***list, int *count)
{
	return (property_to_list(display, property, "WCHAR_T", (void ***)list, count));
}

Status
XTextPropertyToStringList(XTextProperty *property, char ***list, int *count)
{
	if (property->encoding != XA_STRING || property->format != 8) {
		*list = NULL;
		*count = 0;
		return (False);
	}
	return (property_to_list(NULL, property, "ISO-8859-1",
	    (void ***)list, count) >= 0);
}

void
XFreeStringList(char **list)
{
	if (list != NULL) {
		free(list[0]);
		free(list);
	}
}

void
XwcFreeStringList(wchar_t **list)
{
	if (list != NULL) {
		free(list[0]);
		free(list);
	}
}

XIM
XOpenIM(Display *display, XrmDatabase database, char *name, char *class)
{
	(void)display;
	(void)database;
	(void)name;
	(void)class;
	/* No native IME service; callers use ordinary composed key events. */
	return (NULL);
}

Bool
XFilterEvent(XEvent *event, Window window)
{
	(void)event;
	(void)window;
	return (False);
}
