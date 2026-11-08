/* !DEFINES!

$define %type x4_resource_t as typed resource path and value
$define %type x4_search_t as database-owned cached query prefix
$define %type x4_quark_t as globally interned stable identifier
$define %type _XrmHashBucketRec as resource database ownership
$define %type x4_resource_file_t as include ancestry and file identity
$define %func quark_hash as function with args const char *string
$define %func XrmStringToQuark as function with args const char *string
$define %func XrmPermStringToQuark as function with args const char *string
$define %func XrmQuarkToString as function with args XrmQuark quark
$define %func XrmUniqueQuark as function with args void
$define %func Xpermalloc as function with args unsigned int size
$define %func XrmInitialize as procedure with args void
$define %func XrmStringToBindingQuarkList as procedure with args const char
	*string, XrmBindingList bindings, XrmQuarkList quarks
$define %func XrmStringToQuarkList as procedure with args const char *string,
	XrmQuarkList quarks
$define %func database_create as function with args void
$define %func resource_free as function with args x4_resource_t *entry
$define %func XrmDestroyDatabase as procedure with args XrmDatabase database
$define %func XrmQPutResource as procedure with args XrmDatabase *database,
	XrmBindingList bindings, XrmQuarkList quarks, XrmRepresentation type,
	XrmValue *value
$define %func XrmPutResource as procedure with args XrmDatabase *database,
	const char *specifier, const char *type, XrmValue *value
$define %func XrmQPutStringResource as procedure with args XrmDatabase
	*database, XrmBindingList bindings, XrmQuarkList quarks, const char *string
$define %func XrmPutStringResource as procedure with args XrmDatabase
	*database, const char *specifier, const char *string
$define %func resource_match as function with args const x4_resource_t *entry,
	size_t component, size_t position, const XrmQuark *names, const XrmQuark
	*classes, size_t count, unsigned char *rank, int enumeration
$define %func XrmQGetResource as function with args XrmDatabase database,
	XrmNameList names, XrmClassList classes, XrmRepresentation *type, XrmValue
	*value
$define %func XrmGetResource as function with args XrmDatabase database, const
	char *name, const char *class, char **type, XrmValue *value
$define %func XrmQGetSearchList as function with args XrmDatabase database,
	XrmNameList names, XrmClassList classes, XrmSearchList list, int length
$define %func XrmQGetSearchResource as function with args XrmSearchList list,
	XrmName name, XrmClass class, XrmRepresentation *type, XrmValue *value
$define %func XrmPutLineResource as procedure with args XrmDatabase *database,
	const char *line
$define %func XrmGetStringDatabase as function with args const char *data
$define %func XrmGetFileDatabase as function with args const char *filename
$define %func XrmCombineDatabase as procedure with args XrmDatabase source,
	XrmDatabase *target, Bool override
$define %func XrmMergeDatabases as procedure with args XrmDatabase source,
	XrmDatabase *target
$define %func XrmCombineFileDatabase as function with args const char
	*filename, XrmDatabase *target, Bool override
$define %func XrmSetDatabase as procedure with args Display *display,
	XrmDatabase database
$define %func XrmGetDatabase as function with args Display *display
$define %func XrmLocaleOfDatabase as function with args XrmDatabase database
$define %func XrmPutFileDatabase as procedure with args XrmDatabase database,
	const char *filename
$define %func XrmEnumerateDatabase as function with args XrmDatabase database,
	XrmNameList names, XrmClassList classes, int mode, Bool
	(*callback)(XrmDatabase *, XrmBindingList, XrmQuarkList, XrmRepresentation *,
	XrmValue *, XPointer), XPointer closure
$define %func XrmParseCommand as procedure with args XrmDatabase *database,
	XrmOptionDescList options, int option_count, const char *name, int *argc,
	char **argv
$define %func XGetDefault as function with args Display *display, const char
	*program, const char *option
$define %func resource_file as function with args XrmDatabase *database, const
	char *filename, const x4_resource_file_t *parent); static int
	resource_parse(XrmDatabase *database, const char *data, const char *origin,
	const x4_resource_file_t *parent
$define %func resource_file as function with args XrmDatabase *database, const
	char *filename, const x4_resource_file_t *parent

*/

/* !SPACE!

$space %internal quark_hash, database_create, resource_free, resource_match
$space %export XrmStringToQuark, XrmPermStringToQuark, XrmQuarkToString,
	XrmUniqueQuark, Xpermalloc, XrmInitialize, XrmStringToBindingQuarkList,
	XrmStringToQuarkList, XrmDestroyDatabase, XrmQPutResource, XrmPutResource,
	XrmQPutStringResource, XrmPutStringResource, XrmQGetResource, XrmGetResource,
	XrmQGetSearchList, XrmQGetSearchResource, XrmPutLineResource,
	XrmGetStringDatabase, XrmGetFileDatabase, XrmCombineDatabase,
	XrmMergeDatabases, XrmCombineFileDatabase, XrmSetDatabase, XrmGetDatabase,
	XrmLocaleOfDatabase, XrmPutFileDatabase, XrmEnumerateDatabase,
	XrmParseCommand, XGetDefault
$space %internal resource_file, resource_file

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

#include <X11/Xresource.h>
#include <sys/stat.h>
#include <ctype.h>
#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct x4_resource {
	struct x4_resource *next;
	XrmBinding *bindings;
	XrmQuark *quarks;
	XrmValue value;
	XrmRepresentation type;
	size_t count;
} x4_resource_t;

typedef struct x4_search {
	struct x4_search *next;
	XrmDatabase database;
	XrmQuark *names, *classes;
	size_t count;
} x4_search_t;

struct _XrmHashBucketRec {
	x4_resource_t *entries;
	x4_search_t *searches;
	char *locale;
};

typedef struct x4_quark {
	struct x4_quark *next;
	char *string;
	XrmQuark value;
	unsigned long hash;
} x4_quark_t;

static pthread_mutex_t quark_lock = PTHREAD_MUTEX_INITIALIZER;
static x4_quark_t **quark_buckets, **quark_ids;
static size_t quark_capacity, quark_count;
static int unique_quark = -1;

static unsigned long
quark_hash(const char *string)
{
	unsigned long hash;

	hash = 14695981039346656037ul;
	while (*string != 0) {
		hash = (hash ^ (unsigned char)*string++) * 1099511628211ul;
	}
	return (hash);
}

XrmQuark
XrmStringToQuark(const char *string)
{
	x4_quark_t **buckets, **ids, *entry;
	size_t capacity, index;
	unsigned long hash;

	if (string == NULL) {
		return (NULLQUARK);
	}
	hash = quark_hash(string);
	(void)pthread_mutex_lock(&quark_lock);
	if (quark_capacity != 0) {
		for (entry = quark_buckets[hash % quark_capacity];
		    entry != NULL; entry = entry->next) {
			if (entry->hash == hash && strcmp(entry->string, string) == 0) {
				(void)pthread_mutex_unlock(&quark_lock);
				return (entry->value);
			}
		}
	}
	if (quark_count >= INT_MAX - 1u) {
		(void)pthread_mutex_unlock(&quark_lock);
		return (NULLQUARK);
	}
	if (quark_count + 1 >= quark_capacity / 2) {
		capacity = quark_capacity != 0 ? quark_capacity * 2 : 128;
		buckets = calloc(capacity, sizeof(*buckets));
		ids = calloc(capacity, sizeof(*ids));
		if (buckets == NULL || ids == NULL) {
			free(buckets);
			free(ids);
			(void)pthread_mutex_unlock(&quark_lock);
			return (NULLQUARK);
		}
		for (index = 1; index <= quark_count; index++) {
			entry = quark_ids[index];
			ids[index] = entry;
			entry->next = buckets[entry->hash % capacity];
			buckets[entry->hash % capacity] = entry;
		}
		free(quark_buckets);
		free(quark_ids);
		quark_buckets = buckets;
		quark_ids = ids;
		quark_capacity = capacity;
	}
	entry = calloc(1, sizeof(*entry));
	if (entry != NULL) {
		entry->string = strdup(string);
		if (entry->string == NULL) {
			free(entry);
			entry = NULL;
		}
	}
	if (entry == NULL) {
		(void)pthread_mutex_unlock(&quark_lock);
		return (NULLQUARK);
	}
	entry->value = (XrmQuark)++quark_count;
	entry->hash = hash;
	entry->next = quark_buckets[hash % quark_capacity];
	quark_buckets[hash % quark_capacity] = entry;
	quark_ids[quark_count] = entry;
	(void)pthread_mutex_unlock(&quark_lock);
	return (entry->value);
}

XrmQuark
XrmPermStringToQuark(const char *string)
{
	return (XrmStringToQuark(string));
}

XrmString
XrmQuarkToString(XrmQuark quark)
{
	char *result;

	result = NULL;
	(void)pthread_mutex_lock(&quark_lock);
	if (quark > 0 && (size_t)quark <= quark_count) {
		result = quark_ids[quark]->string;
	}
	(void)pthread_mutex_unlock(&quark_lock);
	return (result);
}

XrmQuark
XrmUniqueQuark(void)
{
	XrmQuark result;

	(void)pthread_mutex_lock(&quark_lock);
	result = unique_quark > INT_MIN ? unique_quark-- : NULLQUARK;
	(void)pthread_mutex_unlock(&quark_lock);
	return (result);
}

char *
Xpermalloc(unsigned int size)
{
	return (malloc(size != 0 ? size : 1));
}

void
XrmInitialize(void)
{
	(void)XrmStringToQuark("String");
}

void
XrmStringToBindingQuarkList(const char *string, XrmBindingList bindings,
    XrmQuarkList quarks)
{
	char *component;
	const char *start;
	size_t length, index;
	XrmBinding binding;

	binding = XrmBindTightly;
	index = 0;
	while (*string != 0) {
		if (*string == '.' || *string == '*') {
			if (*string == '*') {
				binding = XrmBindLoosely;
			}
			string++;
			continue;
		}
		start = string;
		while (*string != 0 && *string != '.' && *string != '*') {
			string++;
		}
		length = (size_t)(string - start);
		component = strndup(start, length);
		if (component == NULL) {
			break;
		}
		quarks[index] = XrmStringToQuark(component);
		free(component);
		if (quarks[index] == NULLQUARK) {
			break;
		}
		if (bindings != NULL) {
			bindings[index] = binding;
		}
		index++;
		binding = XrmBindTightly;
	}
	quarks[index] = NULLQUARK;
}

void
XrmStringToQuarkList(const char *string, XrmQuarkList quarks)
{
	XrmStringToBindingQuarkList(string, NULL, quarks);
}

static XrmDatabase
database_create(void)
{
	XrmDatabase database;
	const char *locale;

	database = calloc(1, sizeof(*database));
	if (database == NULL) {
		return (NULL);
	}
	locale = setlocale(LC_CTYPE, NULL);
	database->locale = strdup(locale != NULL ? locale : "C");
	if (database->locale == NULL) {
		free(database);
		return (NULL);
	}
	return (database);
}

static void
resource_free(x4_resource_t *entry)
{
	free(entry->bindings);
	free(entry->quarks);
	free(entry->value.addr);
	free(entry);
}

void
XrmDestroyDatabase(XrmDatabase database)
{
	x4_resource_t *entry;
	x4_search_t *search;

	if (database == NULL) {
		return;
	}
	while (database->entries != NULL) {
		entry = database->entries;
		database->entries = entry->next;
		resource_free(entry);
	}
	while (database->searches != NULL) {
		search = database->searches;
		database->searches = search->next;
		free(search->names);
		free(search->classes);
		free(search);
	}
	free(database->locale);
	free(database);
}

void
XrmQPutResource(XrmDatabase *database, XrmBindingList bindings,
    XrmQuarkList quarks, XrmRepresentation type, XrmValue *value)
{
	x4_resource_t *entry, **link, *old;
	size_t count;

	if (value == NULL || (value->size != 0 && value->addr == NULL)) {
		return;
	}
	count = 0;
	while (quarks[count] != NULLQUARK) {
		count++;
	}
	if (count == 0) {
		return;
	}
	if (quarks[count - 1] == XrmStringToQuark("?")) {
		return;
	}
	if (*database == NULL) {
		*database = database_create();
		if (*database == NULL) {
			return;
		}
	}
	entry = calloc(1, sizeof(*entry));
	if (entry == NULL) {
		return;
	}
	entry->bindings = malloc(count * sizeof(*bindings));
	entry->quarks = calloc(count + 1, sizeof(*quarks));
	entry->value.addr = malloc(value->size != 0 ? value->size : 1);
	if (entry->bindings == NULL || entry->quarks == NULL ||
	    entry->value.addr == NULL) {
		resource_free(entry);
		return;
	}
	memcpy(entry->bindings, bindings, count * sizeof(*bindings));
	memcpy(entry->quarks, quarks, count * sizeof(*quarks));
	if (value->size != 0) {
		memcpy(entry->value.addr, value->addr, value->size);
	}
	entry->value.size = value->size;
	entry->type = type;
	entry->count = count;
	for (link = &(*database)->entries; *link != NULL; link = &(*link)->next) {
		old = *link;
		if (old->count == count &&
		    memcmp(old->bindings, bindings, count * sizeof(*bindings)) == 0 &&
		    memcmp(old->quarks, quarks, count * sizeof(*quarks)) == 0) {
			entry->next = old->next;
			*link = entry;
			resource_free(old);
			return;
		}
	}
	*link = entry;
}

void
XrmPutResource(XrmDatabase *database, const char *specifier, const char *type,
    XrmValue *value)
{
	XrmBinding *bindings;
	XrmQuark *quarks;
	size_t capacity;

	capacity = strlen(specifier) + 1;
	bindings = malloc(capacity * sizeof(*bindings));
	quarks = malloc(capacity * sizeof(*quarks));
	if (bindings != NULL && quarks != NULL) {
		XrmStringToBindingQuarkList(specifier, bindings, quarks);
		XrmQPutResource(database, bindings, quarks,
		    XrmStringToQuark(type), value);
	}
	free(bindings);
	free(quarks);
}

void
XrmQPutStringResource(XrmDatabase *database, XrmBindingList bindings,
    XrmQuarkList quarks, const char *string)
{
	XrmValue value;
	size_t length;

	length = strlen(string) + 1;
	if (length > UINT_MAX) {
		return;
	}
	value.size = (unsigned int)length;
	value.addr = (XPointer)string;
	XrmQPutResource(database, bindings, quarks, XrmStringToQuark("String"),
	    &value);
}

void
XrmPutStringResource(XrmDatabase *database, const char *specifier,
    const char *string)
{
	XrmValue value;
	size_t length;

	length = strlen(string) + 1;
	if (length > UINT_MAX) {
		return;
	}
	value.size = (unsigned int)length;
	value.addr = (XPointer)string;
	XrmPutResource(database, specifier, "String", &value);
}

static int
resource_match(const x4_resource_t *entry, size_t component, size_t position,
    const XrmQuark *names, const XrmQuark *classes, size_t count,
    unsigned char *rank, int enumeration)
{
	size_t current, end;
	unsigned char match;
	XrmQuark wildcard;

	if (position == count && enumeration >= 0) {
		return (component < entry->count &&
		    (enumeration == XrmEnumAllLevels || entry->count - component == 1));
	}
	if (component == entry->count) {
		return (position == count);
	}
	wildcard = XrmStringToQuark("?");
	end = entry->bindings[component] == XrmBindLoosely ?
	    count + (enumeration >= 0 ? 1 : 0) : position + 1;
	if (enumeration >= 0 && entry->bindings[component] == XrmBindLoosely &&
	    (enumeration == XrmEnumAllLevels || entry->count - component == 1)) {
		return (1);
	}
	for (current = position; current < count && current < end; current++) {
		match = entry->quarks[component] == names[current] ? 3 :
		    entry->quarks[component] == classes[current] ? 2 :
		    entry->quarks[component] == wildcard ? 1 : 0;
		if (match == 0) {
			continue;
		}
		if (rank != NULL) {
			rank[current] = match * 2 +
			    (entry->bindings[component] == XrmBindTightly ? 1 : 0);
		}
		if (resource_match(entry, component + 1, current + 1,
		    names, classes, count, rank, enumeration)) {
			return (1);
		}
		if (rank != NULL) {
			rank[current] = 0;
		}
	}
	return (0);
}

Bool
XrmQGetResource(XrmDatabase database, XrmNameList names, XrmClassList classes,
    XrmRepresentation *type, XrmValue *value)
{
	x4_resource_t *entry, *best;
	unsigned char *rank, *best_rank;
	size_t count, class_count;

	value->size = 0;
	value->addr = NULL;
	*type = NULLQUARK;
	if (database == NULL) {
		return (False);
	}
	count = class_count = 0;
	while (names[count] != NULLQUARK) {
		count++;
	}
	while (classes[class_count] != NULLQUARK) {
		class_count++;
	}
	if (count != class_count || count == 0) {
		return (False);
	}
	rank = calloc(count, 1);
	best_rank = calloc(count, 1);
	if (rank == NULL || best_rank == NULL) {
		free(rank);
		free(best_rank);
		return (False);
	}
	best = NULL;
	for (entry = database->entries; entry != NULL; entry = entry->next) {
		memset(rank, 0, count);
		if (resource_match(entry, 0, 0, names, classes, count, rank, -1) &&
		    (best == NULL || memcmp(rank, best_rank, count) > 0)) {
			best = entry;
			memcpy(best_rank, rank, count);
		}
	}
	free(rank);
	free(best_rank);
	if (best == NULL) {
		return (False);
	}
	*type = best->type;
	*value = best->value;
	return (True);
}

Bool
XrmGetResource(XrmDatabase database, const char *name, const char *class,
    char **type, XrmValue *value)
{
	XrmQuark *names, *classes;
	XrmRepresentation representation;
	size_t capacity;
	Bool found;

	capacity = strlen(name) + strlen(class) + 2;
	names = calloc(capacity, sizeof(*names));
	classes = calloc(capacity, sizeof(*classes));
	*type = NULL;
	if (names == NULL || classes == NULL) {
		free(names);
		free(classes);
		return (False);
	}
	XrmStringToQuarkList(name, names);
	XrmStringToQuarkList(class, classes);
	found = XrmQGetResource(database, names, classes, &representation, value);
	if (found) {
		*type = XrmQuarkToString(representation);
	}
	free(names);
	free(classes);
	return (found);
}

Bool
XrmQGetSearchList(XrmDatabase database, XrmNameList names,
    XrmClassList classes, XrmSearchList list, int length)
{
	x4_search_t *search;
	size_t count, class_count;

	if (length < 1) {
		return (False);
	}
	list[0] = NULL;
	if (database == NULL) {
		return (True);
	}
	if (length < 2) {
		return (False);
	}
	count = class_count = 0;
	while (names[count] != NULLQUARK) {
		count++;
	}
	while (classes[class_count] != NULLQUARK) {
		class_count++;
	}
	if (count != class_count) {
		return (False);
	}
	for (search = database->searches; search != NULL; search = search->next) {
		if (search->count == count &&
		    memcmp(search->names, names, count * sizeof(*names)) == 0 &&
		    memcmp(search->classes, classes, count * sizeof(*classes)) == 0) {
			list[0] = (XrmHashTable)search;
			list[1] = NULL;
			return (True);
		}
	}
	search = calloc(1, sizeof(*search));
	if (search == NULL) {
		return (False);
	}
	search->names = calloc(count + 2, sizeof(*names));
	search->classes = calloc(count + 2, sizeof(*classes));
	if (search->names == NULL || search->classes == NULL) {
		free(search->names);
		free(search->classes);
		free(search);
		return (False);
	}
	memcpy(search->names, names, count * sizeof(*names));
	memcpy(search->classes, classes, count * sizeof(*classes));
	search->count = count;
	search->database = database;
	search->next = database->searches;
	database->searches = search;
	list[0] = (XrmHashTable)search;
	list[1] = NULL;
	return (True);
}

Bool
XrmQGetSearchResource(XrmSearchList list, XrmName name, XrmClass class,
    XrmRepresentation *type, XrmValue *value)
{
	x4_search_t *search;
	XrmQuark *names, *classes;
	Bool found;

	if (list[0] == NULL) {
		return (False);
	}
	search = (x4_search_t *)list[0];
	names = malloc((search->count + 2) * sizeof(*names));
	classes = malloc((search->count + 2) * sizeof(*classes));
	if (names == NULL || classes == NULL) {
		free(names);
		free(classes);
		return (False);
	}
	memcpy(names, search->names, search->count * sizeof(*names));
	memcpy(classes, search->classes, search->count * sizeof(*classes));
	names[search->count] = name;
	classes[search->count] = class;
	names[search->count + 1] = classes[search->count + 1] = NULLQUARK;
	found = XrmQGetResource(search->database, names, classes, type, value);
	free(names);
	free(classes);
	return (found);
}

void
XrmPutLineResource(XrmDatabase *database, const char *line)
{
	XrmValue parsed;
	char *specifier, *value;
	const char *colon, *end, *source;
	size_t used;
	unsigned int octal, digits;

	while (*line == ' ' || *line == '\t') {
		line++;
	}
	if (*line == '!' || *line == '#' || *line == 0) {
		return;
	}
	colon = strchr(line, ':');
	if (colon == NULL) {
		return;
	}
	end = colon;
	while (end > line && isspace((unsigned char)end[-1])) {
		end--;
	}
	specifier = strndup(line, (size_t)(end - line));
	source = colon + 1;
	while (*source == ' ' || *source == '\t') {
		source++;
	}
	value = malloc(strlen(source) + 1);
	if (specifier == NULL || value == NULL) {
		free(specifier);
		free(value);
		return;
	}
	used = 0;
	while (*source != 0 && *source != '\n') {
		if (*source == '\\') {
			source++;
			if (*source == '\n') {
				source++;
				continue;
			}
			if (*source >= '0' && *source <= '7') {
				octal = digits = 0;
				while (digits++ < 3 && *source >= '0' && *source <= '7') {
					octal = octal * 8 + (unsigned)(*source++ - '0');
				}
				value[used++] = (char)octal;
				continue;
			}
			if (*source == 0) {
				break;
			}
			value[used++] = *source == 'n' ? '\n' :
			    *source == 't' ? '\t' : *source;
			source++;
		} else {
			value[used++] = *source++;
		}
	}
	value[used] = 0;
	if (used < UINT_MAX) {
		parsed.addr = value;
		parsed.size = (unsigned int)used + 1;
		XrmPutResource(database, specifier, "String", &parsed);
	}
	free(specifier);
	free(value);
}


typedef struct x4_resource_file {
	const struct x4_resource_file *parent;
	const char *canonical;
	dev_t device;
	ino_t inode;
} x4_resource_file_t;

static int
resource_file(XrmDatabase *database, const char *filename,
    const x4_resource_file_t *parent);

static int
resource_parse(XrmDatabase *database, const char *data, const char *origin,
    const x4_resource_file_t *parent)
{
	const char *start, *end, *argument, *directory;
	char *line, *path;
	size_t slashes, length, base;

	while (*data != 0) {
		start = data;
		for (;;) {
			end = strchr(data, '\n');
			if (end == NULL) {
				end = data + strlen(data);
				break;
			}
			slashes = 0;
			while ((size_t)(end - start) > slashes &&
			    end[-1 - (long)slashes] == '\\') {
				slashes++;
			}
			if (slashes % 2 == 0) {
				break;
			}
			data = end + 1;
		}
		line = strndup(start, (size_t)(end - start));
		if (line == NULL) {
			return (-1);
		}
		argument = line;
		while (*argument == ' ' || *argument == '\t') {
			argument++;
		}
		if (strncmp(argument, "#include", 8) == 0 &&
		    isspace((unsigned char)argument[8])) {
			argument += 8;
			while (isspace((unsigned char)*argument)) {
				argument++;
			}
			length = strlen(argument);
			while (length > 0 && isspace((unsigned char)argument[length - 1])) {
				length--;
			}
			if (length >= 2 && argument[0] == '"' &&
			    argument[length - 1] == '"') {
				argument++;
				length -= 2;
			}
			directory = origin != NULL ? strrchr(origin, '/') : NULL;
			base = argument[0] != '/' && directory != NULL ?
			    (size_t)(directory + 1 - origin) : 0;
			path = malloc(base + length + 1);
			if (path == NULL) {
				free(line);
				return (-1);
			}
			if (base != 0) {
				memcpy(path, origin, base);
			}
			memcpy(path + base, argument, length);
			path[base + length] = 0;
			/* A missing include does not discard other database entries. */
			(void)resource_file(database, path, parent);
			free(path);
		} else {
			XrmPutLineResource(database, line);
		}
		free(line);
		data = *end != 0 ? end + 1 : end;
	}
	return (0);
}

static int
resource_file(XrmDatabase *database, const char *filename,
    const x4_resource_file_t *parent)
{
	struct stat metadata;
	x4_resource_file_t identity;
	const x4_resource_file_t *ancestor;
	FILE *file;
	char *data, *grown, *canonical;
	size_t used, capacity, count;
	int result;

	file = fopen(filename, "rb");
	if (file == NULL) {
		return (-1);
	}
	memset(&metadata, 0, sizeof(metadata));
	(void)fstat(fileno(file), &metadata);
	canonical = realpath(filename, NULL);
	if (canonical == NULL) {
		canonical = strdup(filename);
	}
	if (canonical == NULL) {
		(void)fclose(file);
		return (-1);
	}
	for (ancestor = parent; ancestor != NULL; ancestor = ancestor->parent) {
		if (strcmp(ancestor->canonical, canonical) == 0 ||
		    (metadata.st_ino != 0 && ancestor->inode == metadata.st_ino &&
		    ancestor->device == metadata.st_dev)) {
			free(canonical);
			(void)fclose(file);
			return (-1);
		}
	}
	capacity = 4096;
	used = 0;
	data = malloc(capacity);
	if (data == NULL) {
		free(canonical);
		(void)fclose(file);
		return (-1);
	}
	for (;;) {
		count = fread(data + used, 1, capacity - used - 1, file);
		used += count;
		if (feof(file) || ferror(file)) {
			break;
		}
		if (used == capacity - 1) {
			if (capacity > SIZE_MAX / 2) {
				break;
			}
			grown = realloc(data, capacity * 2);
			if (grown == NULL) {
				break;
			}
			data = grown;
			capacity *= 2;
		}
	}
	data[used] = 0;
	result = feof(file) && !ferror(file) ? 0 : -1;
	(void)fclose(file);
	identity.parent = parent;
	identity.canonical = canonical;
	identity.device = metadata.st_dev;
	identity.inode = metadata.st_ino;
	if (result == 0) {
		result = resource_parse(database, data, canonical, &identity);
	}
	free(canonical);
	free(data);
	return (result);
}

XrmDatabase
XrmGetStringDatabase(const char *data)
{
	XrmDatabase database;

	database = database_create();
	if (database == NULL) {
		return (NULL);
	}
	if (resource_parse(&database, data, NULL, NULL) != 0) {
		XrmDestroyDatabase(database);
		return (NULL);
	}
	return (database);
}

XrmDatabase
XrmGetFileDatabase(const char *filename)
{
	XrmDatabase database;

	database = database_create();
	if (database == NULL) {
		return (NULL);
	}
	if (resource_file(&database, filename, NULL) != 0) {
		XrmDestroyDatabase(database);
		return (NULL);
	}
	return (database);
}

void
XrmCombineDatabase(XrmDatabase source, XrmDatabase *target, Bool override)
{
	x4_resource_t *entry, *existing;
	int found;

	if (source == NULL || source == *target) {
		return;
	}
	if (*target == NULL) {
		*target = source;
		return;
	}
	for (entry = source->entries; entry != NULL; entry = entry->next) {
		found = 0;
		if (!override) {
			for (existing = (*target)->entries; existing != NULL;
			    existing = existing->next) {
				if (existing->count == entry->count &&
				    memcmp(existing->quarks, entry->quarks,
				    entry->count * sizeof(*entry->quarks)) == 0 &&
				    memcmp(existing->bindings, entry->bindings,
				    entry->count * sizeof(*entry->bindings)) == 0) {
					found = 1;
					break;
				}
			}
		}
		if (!found) {
			XrmQPutResource(target, entry->bindings, entry->quarks,
			    entry->type, &entry->value);
		}
	}
	XrmDestroyDatabase(source);
}

void
XrmMergeDatabases(XrmDatabase source, XrmDatabase *target)
{
	XrmCombineDatabase(source, target, True);
}

Status
XrmCombineFileDatabase(const char *filename, XrmDatabase *target, Bool override)
{
	XrmDatabase source;

	source = XrmGetFileDatabase(filename);
	if (source == NULL) {
		return (0);
	}
	XrmCombineDatabase(source, target, override);
	return (1);
}

void
XrmSetDatabase(Display *display, XrmDatabase database)
{
	display->db = database;
}

XrmDatabase
XrmGetDatabase(Display *display)
{
	return (display->db);
}

const char *
XrmLocaleOfDatabase(XrmDatabase database)
{
	return (database != NULL ? database->locale : NULL);
}

void
XrmPutFileDatabase(XrmDatabase database, const char *filename)
{
	FILE *file;
	x4_resource_t *entry;
	const char *value;
	size_t index, byte;

	if (database == NULL) {
		return;
	}
	file = fopen(filename, "w");
	if (file == NULL) {
		return;
	}
	for (entry = database->entries; entry != NULL; entry = entry->next) {
		if (entry->type != XrmStringToQuark("String")) {
			continue;
		}
		for (index = 0; index < entry->count; index++) {
			if (index != 0 || entry->bindings[index] == XrmBindLoosely) {
				(void)fputc(entry->bindings[index] == XrmBindLoosely ?
				    '*' : '.', file);
			}
			(void)fputs(XrmQuarkToString(entry->quarks[index]), file);
		}
		(void)fputs(":\t", file);
		value = entry->value.addr;
		for (byte = 0; byte < entry->value.size && value[byte] != 0; byte++) {
			if (value[byte] == '\n') {
				(void)fputs("\\n", file);
			} else if (value[byte] == '\\') {
				(void)fputs("\\\\", file);
			} else if ((unsigned char)value[byte] < 32) {
				(void)fprintf(file, "\\%03o", (unsigned char)value[byte]);
			} else {
				(void)fputc(value[byte], file);
			}
		}
		(void)fputc('\n', file);
	}
	(void)fclose(file);
}

Bool
XrmEnumerateDatabase(XrmDatabase database, XrmNameList names,
    XrmClassList classes, int mode,
    Bool (*callback)(XrmDatabase *, XrmBindingList, XrmQuarkList,
    XrmRepresentation *, XrmValue *, XPointer), XPointer closure)
{
	x4_resource_t *entry;
	size_t prefix, class_count;
	int match;

	if (database == NULL || callback == NULL ||
	    (mode != XrmEnumAllLevels && mode != XrmEnumOneLevel)) {
		return (False);
	}
	prefix = class_count = 0;
	while (names[prefix] != NULLQUARK) {
		prefix++;
	}
	while (classes[class_count] != NULLQUARK) {
		class_count++;
	}
	if (class_count != prefix) {
		return (False);
	}
	for (entry = database->entries; entry != NULL; entry = entry->next) {
		match = resource_match(entry, 0, 0, names, classes, prefix, NULL, mode);
		if (match) {
			if (callback(&database, entry->bindings, entry->quarks,
			    &entry->type, &entry->value, closure)) {
				return (True);
			}
		}
	}
	return (False);
}

void
XrmParseCommand(XrmDatabase *database, XrmOptionDescList options,
    int option_count, const char *name, int *argc, char **argv)
{
	XrmOptionDescRec *option;
	const char *argument, *value;
	char *specifier;
	size_t length, prefix;
	int read_index, write_index, index, matched, ambiguous, consume, skip;

	write_index = 1;
	for (read_index = 1; read_index < *argc; read_index++) {
		argument = argv[read_index];
		if (argument == NULL) {
			break;
		}
		option = NULL;
		matched = -1;
		ambiguous = 0;
		for (index = 0; index < option_count; index++) {
			length = strlen(options[index].option);
			if (strcmp(argument, options[index].option) == 0 ||
			    (options[index].argKind == XrmoptionStickyArg &&
			    strncmp(argument, options[index].option, length) == 0)) {
				matched = index;
				ambiguous = 0;
				break;
			}
			prefix = strlen(argument);
			if (prefix != 0 && prefix < length &&
			    strncmp(argument, options[index].option, prefix) == 0) {
				ambiguous = matched >= 0;
				matched = index;
			}
		}
		if (matched < 0 || ambiguous) {
			argv[write_index++] = argv[read_index];
			continue;
		}
		option = &options[matched];
		value = NULL;
		consume = 0;
		skip = 0;
		switch (option->argKind) {
		case XrmoptionNoArg:
			value = option->value;
			break;
		case XrmoptionIsArg:
			value = argument;
			break;
		case XrmoptionStickyArg:
			value = argument + strlen(option->option);
			break;
		case XrmoptionSepArg:
		case XrmoptionResArg:
			if (read_index + 1 < *argc) {
				value = argv[read_index + 1];
				consume = 1;
			}
			break;
		case XrmoptionSkipArg:
			skip = 1;
			break;
		case XrmoptionSkipLine:
			skip = *argc - read_index - 1;
			break;
		case XrmoptionSkipNArgs:
			skip = (int)(intptr_t)option->value;
			break;
		}
		if (skip > 0 || value == NULL) {
			argv[write_index++] = argv[read_index];
			while (skip-- > 0 && read_index + 1 < *argc) {
				argv[write_index++] = argv[++read_index];
			}
			continue;
		}
		if (option->argKind == XrmoptionResArg) {
			XrmPutLineResource(database, value);
		} else {
			length = strlen(name) + strlen(option->specifier) + 1;
			specifier = malloc(length);
			if (specifier != NULL) {
				(void)snprintf(specifier, length, "%s%s", name,
				    option->specifier);
				XrmPutStringResource(database, specifier, value);
				free(specifier);
			}
		}
		read_index += consume;
	}
	*argc = write_index;
	argv[write_index] = NULL;
}

char *
XGetDefault(Display *display, const char *program, const char *option)
{
	XrmDatabase database;
	XrmValue value;
	char *name, *class, *type;
	const char *base;
	size_t length;
	Bool found;

	database = XrmGetDatabase(display);
	if (database == NULL) {
		database = XrmGetStringDatabase(XResourceManagerString(display) != NULL ?
		    display->xdefaults : "");
		XrmSetDatabase(display, database);
	}
	base = strrchr(program, '/');
	base = base != NULL ? base + 1 : program;
	length = strlen(base) + strlen(option) + 2;
	name = malloc(length);
	class = malloc(length);
	if (name == NULL || class == NULL) {
		free(name);
		free(class);
		return (NULL);
	}
	(void)snprintf(name, length, "%s.%s", base, option);
	(void)snprintf(class, length, "%s.%s", base, option);
	if (class[0] != 0) {
		class[0] = (char)toupper((unsigned char)class[0]);
	}
	found = XrmGetResource(database, name, class, &type, &value);
	free(name);
	free(class);
	return (found && strcmp(type, "String") == 0 ? value.addr : NULL);
}
