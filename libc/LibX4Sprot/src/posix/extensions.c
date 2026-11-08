/* !DEFINES!

$define %type _LockInfoRec as pthread-backed Xlib mutex
$define %func mutex_create as function with args LockInfoPtr lock
$define %func mutex_free as function with args LockInfoPtr lock
$define %func mutex_lock as function with args LockInfoPtr lock
$define %func mutex_unlock as function with args LockInfoPtr lock
$define %func extension_find as function with args Display *display, int
	number
$define %func XAddExtension as function with args Display *display
$define %func XInitExtension as function with args Display *display, const
	char *name
$define %func XESetCreateGC as function with args Display *, int, CreateGCType
$define %func XESetCopyGC as function with args Display *, int, CopyGCType
$define %func XESetFlushGC as function with args Display *, int, FlushGCType
$define %func XESetFreeGC as function with args Display *, int, FreeGCType
$define %func XESetCreateFont as function with args Display *, int,
	CreateFontType
$define %func XESetFreeFont as function with args Display *, int, FreeFontType
$define %func XESetCloseDisplay as function with args Display *, int,
	CloseDisplayType
$define %func XESetError as function with args Display *, int, ErrorType
$define %func XESetErrorString as function with args Display *, int,
	ErrorStringType
$define %func XESetPrintErrorValues as function with args Display *, int,
	PrintErrorType
$define %func XESetBeforeFlush as function with args Display *, int,
	BeforeFlushType
$define %func XESetWireToEvent as function with args Display *, int, event
	hook
$define %func XESetEventToWire as function with args Display *, int, wire hook
$define %func XESetWireToEventCookie as function with args Display *, int,
	cookie hook
$define %func XESetCopyEventCookie as function with args Display *, int,
	cookie copy hook
$define %func XESetWireToError as function with args Display *, int, error
	hook
$define %func XFindOnExtensionList as function with args XExtData **head, int
	number
$define %func XEHeadOfExtensionList as function with args XEDataObject object
$define %func XAddToExtensionList as function with args XExtData **head,
	XExtData *entry
$define %func _XFreeExtData as function with args XExtData *entry
$define %func _XFlushGCCache as procedure with args Display *display, GC gc
$define %func x4WireInit as function with args x4_display_t *display

*/

/* !SPACE!

$space %internal mutex_create, mutex_free, mutex_lock, mutex_unlock
$space %internal extension_find
$space %export XAddExtension, XInitExtension, XESetCreateGC, XESetCopyGC
$space %export XESetFlushGC, XESetFreeGC, XESetCreateFont, XESetFreeFont
$space %export XESetCloseDisplay, XESetError, XESetErrorString
$space %export XESetPrintErrorValues, XESetBeforeFlush, XESetWireToEvent
$space %export XESetEventToWire, XESetWireToEventCookie, XESetCopyEventCookie
$space %export XESetWireToError, XFindOnExtensionList, XEHeadOfExtensionList
$space %export XAddToExtensionList, _XFreeExtData, _XFlushGCCache
$space %internal x4WireInit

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

#include <stdlib.h>
#include <string.h>

struct _LockInfoRec {
	pthread_mutex_t mutex;
};

static struct _LockInfoRec global_mutex = { PTHREAD_MUTEX_INITIALIZER };
static struct _XLockPtrs display_locks = { XLockDisplay, XUnlockDisplay };

static void
mutex_create(LockInfoPtr lock)
{
	(void)pthread_mutex_init(&lock->mutex, NULL);
}

static void
mutex_free(LockInfoPtr lock)
{
	(void)pthread_mutex_destroy(&lock->mutex);
}

static void
mutex_lock(LockInfoPtr lock)
{
	(void)pthread_mutex_lock(&lock->mutex);
}

static void
mutex_unlock(LockInfoPtr lock)
{
	(void)pthread_mutex_unlock(&lock->mutex);
}

void (*_XCreateMutex_fn)(LockInfoPtr) = mutex_create;
void (*_XFreeMutex_fn)(LockInfoPtr) = mutex_free;
void (*_XLockMutex_fn)(LockInfoPtr) = mutex_lock;
void (*_XUnlockMutex_fn)(LockInfoPtr) = mutex_unlock;
LockInfoPtr _Xglobal_lock = &global_mutex;

static _XExtension *
extension_find(Display *display, int number)
{
	_XExtension *extension;

	for (extension = display->ext_procs; extension != NULL;
	    extension = extension->next) {
		if (extension->codes.extension == number) {
			return (extension);
		}
	}
	return (NULL);
}

XExtCodes *
XAddExtension(Display *display)
{
	_XExtension *extension;

	extension = calloc(1, sizeof(*extension));
	if (extension == NULL) {
		return (NULL);
	}
	XLockDisplay(display);
	extension->codes.extension = display->ext_number++;
	extension->next = display->ext_procs;
	display->ext_procs = extension;
	XUnlockDisplay(display);
	return (&extension->codes);
}

XExtCodes *
XInitExtension(Display *display, const char *name)
{
	_XExtension *extension;
	XExtCodes *codes;
	char *copy;
	int opcode, event, error;

	if (name == NULL) {
		return (NULL);
	}
	XLockDisplay(display);
	for (extension = display->ext_procs; extension != NULL;
	    extension = extension->next) {
		if (extension->name != NULL &&
		    strcmp(extension->name, name) == 0) {
			XUnlockDisplay(display);
			return (&extension->codes);
		}
	}
	if (!XQueryExtension(display, name, &opcode, &event, &error)) {
		XUnlockDisplay(display);
		return (NULL);
	}
	copy = strdup(name);
	codes = copy != NULL ? XAddExtension(display) : NULL;
	if (codes == NULL) {
		free(copy);
		XUnlockDisplay(display);
		return (NULL);
	}
	codes->major_opcode = opcode;
	codes->first_event = event;
	codes->first_error = error;
	display->ext_procs->name = copy;
	XUnlockDisplay(display);
	return (codes);
}

#define EXTENSION_HOOK(name, member, type) \
type \
name(Display *display, int number, type hook) \
{ \
	_XExtension *extension; \
	type previous; \
	XLockDisplay(display); \
	extension = extension_find(display, number); \
	previous = extension != NULL ? extension->member : NULL; \
	if (extension != NULL) { \
		extension->member = hook; \
	} \
	XUnlockDisplay(display); \
	return (previous); \
}

EXTENSION_HOOK(XESetCreateGC, create_GC, CreateGCType)
EXTENSION_HOOK(XESetCopyGC, copy_GC, CopyGCType)
EXTENSION_HOOK(XESetFlushGC, flush_GC, FlushGCType)
EXTENSION_HOOK(XESetFreeGC, free_GC, FreeGCType)
EXTENSION_HOOK(XESetCreateFont, create_Font, CreateFontType)
EXTENSION_HOOK(XESetFreeFont, free_Font, FreeFontType)
EXTENSION_HOOK(XESetCloseDisplay, close_display, CloseDisplayType)
EXTENSION_HOOK(XESetError, error, ErrorType)
EXTENSION_HOOK(XESetErrorString, error_string, ErrorStringType)
EXTENSION_HOOK(XESetPrintErrorValues, error_values, PrintErrorType)

BeforeFlushType
XESetBeforeFlush(Display *display, int number, BeforeFlushType hook)
{
	_XExtension *extension, **link;
	BeforeFlushType previous;

	XLockDisplay(display);
	extension = extension_find(display, number);
	if (extension == NULL) {
		XUnlockDisplay(display);
		return (NULL);
	}
	previous = extension->before_flush;
	if (previous == NULL && hook != NULL) {
		extension->next_flush = display->flushes;
		display->flushes = extension;
	} else if (previous != NULL && hook == NULL) {
		for (link = &display->flushes; *link != NULL;
		    link = &(*link)->next_flush) {
			if (*link == extension) {
				*link = extension->next_flush;
				extension->next_flush = NULL;
				break;
			}
		}
	}
	extension->before_flush = hook;
	XUnlockDisplay(display);
	return (previous);
}

typedef Bool (*event_hook_t)(Display *, XEvent *, xEvent *);
typedef Status (*wire_hook_t)(Display *, XEvent *, xEvent *);
typedef Bool (*cookie_hook_t)(Display *, XGenericEventCookie *, xEvent *);
typedef Bool (*cookie_copy_t)(Display *, XGenericEventCookie *,
    XGenericEventCookie *);
typedef Bool (*error_hook_t)(Display *, XErrorEvent *, xError *);

#define VECTOR_HOOK(name, member, type, minimum, maximum) \
type \
name(Display *display, int number, type hook) \
{ \
	type previous; \
	if (number < minimum || number >= maximum) { \
		return (NULL); \
	} \
	XLockDisplay(display); \
	previous = display->member[number - minimum]; \
	display->member[number - minimum] = hook; \
	XUnlockDisplay(display); \
	return (previous); \
}

VECTOR_HOOK(XESetWireToEvent, event_vec, event_hook_t, 0, 128)
VECTOR_HOOK(XESetEventToWire, wire_vec, wire_hook_t, 0, 128)
VECTOR_HOOK(XESetWireToEventCookie, generic_event_vec, cookie_hook_t, 128, 256)
VECTOR_HOOK(XESetCopyEventCookie, generic_event_copy_vec,
    cookie_copy_t, 128, 256)

error_hook_t
XESetWireToError(Display *display, int number, error_hook_t hook)
{
	error_hook_t previous;

	if (number < 0 || number >= 256) {
		return (NULL);
	}
	XLockDisplay(display);
	if (display->error_vec == NULL) {
		display->error_vec = calloc(256, sizeof(*display->error_vec));
		if (display->error_vec == NULL) {
			XUnlockDisplay(display);
			return (NULL);
		}
	}
	previous = display->error_vec[number];
	display->error_vec[number] = hook;
	XUnlockDisplay(display);
	return (previous);
}

XExtData *
XFindOnExtensionList(XExtData **head, int number)
{
	XExtData *entry;

	for (entry = *head; entry != NULL; entry = entry->next) {
		if (entry->number == number) {
			return (entry);
		}
	}
	return (NULL);
}

XExtData **
XEHeadOfExtensionList(XEDataObject object)
{
	return ((XExtData **)object.display);
}

int
XAddToExtensionList(XExtData **head, XExtData *entry)
{
	entry->next = *head;
	*head = entry;
	return (1);
}

int
_XFreeExtData(XExtData *entry)
{
	XExtData *next;

	while (entry != NULL) {
		next = entry->next;
		if (entry->free_private != NULL) {
			(void)entry->free_private(entry);
		} else {
			free(entry->private_data);
		}
		free(entry);
		entry = next;
	}
	return (1);
}

void
_XFlushGCCache(Display *display, GC gc)
{
	_XExtension *extension;

	XLockDisplay(display);
	if (gc != NULL && gc->dirty != 0) {
		for (extension = display->ext_procs; extension != NULL;
		    extension = extension->next) {
			if (extension->flush_GC != NULL) {
				(void)extension->flush_GC(display, gc,
				    &extension->codes);
			}
		}
		gc->dirty = 0;
	}
	XUnlockDisplay(display);
}

int
x4WireInit(x4_display_t *display)
{
	Display *public;

	public = &display->public;
	public->buffer = calloc(1, 65535u * 4u);
	if (public->buffer == NULL) {
		return (-1);
	}
	public->bufptr = public->buffer;
	public->bufmax = public->buffer + 65535u * 4u;
	public->last_req = public->buffer;
	public->lock_fns = &display_locks;
	public->resource_base = x4ResourceBase(display->connection);
	public->resource_mask = 0x00ffffffu;
	public->resource_max = public->resource_mask;
	public->resource_alloc = _XAllocID;
	public->idlist_alloc = _XAllocIDs;
	return (0);
}
