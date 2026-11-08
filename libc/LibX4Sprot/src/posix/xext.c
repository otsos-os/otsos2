/* !DEFINES!

$define %func XextCreateExtension as function with args void
$define %func XextDestroyExtension as procedure with args XExtensionInfo *info
$define %func XextFindDisplay as function with args XExtensionInfo *info,
	Display *display
$define %func XextAddDisplay as function with args XExtensionInfo *info,
	Display *display, const char *name, XExtensionHooks *hooks, int events,
	XPointer data
$define %func XextRemoveDisplay as function with args XExtensionInfo *info,
	Display *display
$define %func XSetExtensionErrorHandler as function with args XextErrorHandler
	handler
$define %func XMissingExtension as function with args Display *display, const
	char *name
$define %func XGetErrorDatabaseText as function with args Display *display,
	const char *name, const char *message, const char *fallback, char *buffer,
	int length
$define %func XGetErrorText as function with args Display *display, int code,
	char *buffer, int length

*/

/* !SPACE!

$space %export XextCreateExtension, XextDestroyExtension, XextFindDisplay,
	XextAddDisplay, XextRemoveDisplay, XSetExtensionErrorHandler,
	XMissingExtension, XGetErrorDatabaseText, XGetErrorText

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

#include <X11/extensions/extutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static pthread_mutex_t extension_lock = PTHREAD_MUTEX_INITIALIZER;
static XextErrorHandler extension_error;

XExtensionInfo *
XextCreateExtension(void)
{
	return (calloc(1, sizeof(XExtensionInfo)));
}

void
XextDestroyExtension(XExtensionInfo *info)
{
	XExtDisplayInfo *entry;

	(void)pthread_mutex_lock(&extension_lock);
	while (info->head != NULL) {
		entry = info->head;
		info->head = entry->next;
		free(entry);
	}
	(void)pthread_mutex_unlock(&extension_lock);
	free(info);
}

XExtDisplayInfo *
XextFindDisplay(XExtensionInfo *info, Display *display)
{
	XExtDisplayInfo *entry;

	(void)pthread_mutex_lock(&extension_lock);
	for (entry = info->head; entry != NULL; entry = entry->next) {
		if (entry->display == display) {
			info->cur = entry;
			break;
		}
	}
	(void)pthread_mutex_unlock(&extension_lock);
	return (entry);
}

XExtDisplayInfo *
XextAddDisplay(XExtensionInfo *info, Display *display, const char *name,
    XExtensionHooks *hooks, int events, XPointer data)
{
	XExtDisplayInfo *entry, *existing;
	XExtCodes *codes;
	int index;

	entry = calloc(1, sizeof(*entry));
	if (entry == NULL) {
		return (NULL);
	}
	XLockDisplay(display);
	existing = XextFindDisplay(info, display);
	if (existing != NULL) {
		XUnlockDisplay(display);
		free(entry);
		return (existing);
	}
	codes = XInitExtension(display, name);
	entry->display = display;
	entry->codes = codes;
	entry->data = data;
	if (codes != NULL && hooks != NULL) {
		(void)XESetCreateGC(display, codes->extension, hooks->create_gc);
		(void)XESetCopyGC(display, codes->extension, hooks->copy_gc);
		(void)XESetFlushGC(display, codes->extension, hooks->flush_gc);
		(void)XESetFreeGC(display, codes->extension, hooks->free_gc);
		(void)XESetCreateFont(display, codes->extension, hooks->create_font);
		(void)XESetFreeFont(display, codes->extension, hooks->free_font);
		(void)XESetCloseDisplay(display, codes->extension, hooks->close_display);
		(void)XESetError(display, codes->extension, hooks->error);
		(void)XESetErrorString(display, codes->extension, hooks->error_string);
		for (index = 0; index < events && codes->first_event + index < 128;
		    index++) {
			(void)XESetWireToEvent(display, codes->first_event + index,
			    hooks->wire_to_event);
			(void)XESetEventToWire(display, codes->first_event + index,
			    hooks->event_to_wire);
		}
	}
	(void)pthread_mutex_lock(&extension_lock);
	entry->next = info->head;
	info->head = info->cur = entry;
	info->ndisplays++;
	(void)pthread_mutex_unlock(&extension_lock);
	XUnlockDisplay(display);
	return (entry);
}

int
XextRemoveDisplay(XExtensionInfo *info, Display *display)
{
	XExtDisplayInfo *entry, **link;

	(void)pthread_mutex_lock(&extension_lock);
	for (link = &info->head; *link != NULL; link = &(*link)->next) {
		entry = *link;
		if (entry->display == display) {
			*link = entry->next;
			if (info->cur == entry) {
				info->cur = NULL;
			}
			info->ndisplays--;
			free(entry);
			(void)pthread_mutex_unlock(&extension_lock);
			return (1);
		}
	}
	(void)pthread_mutex_unlock(&extension_lock);
	return (0);
}

XextErrorHandler
XSetExtensionErrorHandler(XextErrorHandler handler)
{
	return (__atomic_exchange_n(&extension_error, handler, __ATOMIC_ACQ_REL));
}

int
XMissingExtension(Display *display, const char *name)
{
	XextErrorHandler handler;

	handler = __atomic_load_n(&extension_error, __ATOMIC_ACQUIRE);
	if (handler != NULL) {
		return (handler(display, name, X_EXTENSION_MISSING));
	}
	(void)fprintf(stderr, "LibX4Sprot: extension '%s' is unavailable\n", name);
	return (0);
}

int
XGetErrorDatabaseText(Display *display, const char *name, const char *message,
    const char *fallback, char *buffer, int length)
{
	XrmDatabase database;
	XrmValue value;
	char *specifier, *type;
	size_t size;

	(void)display;
	if (length <= 0) {
		return (0);
	}
	database = XrmGetFileDatabase("/usr/share/X11/XErrorDB");
	size = strlen(name) + strlen(message) + 2;
	specifier = malloc(size);
	if (specifier != NULL) {
		(void)snprintf(specifier, size, "%s.%s", name, message);
		if (XrmGetResource(database, specifier, specifier, &type, &value) &&
		    strcmp(type, "String") == 0) {
			fallback = value.addr;
		}
	}
	(void)snprintf(buffer, (size_t)length, "%s", fallback);
	free(specifier);
	XrmDestroyDatabase(database);
	return (0);
}

int
XGetErrorText(Display *display, int code, char *buffer, int length)
{
	static const char *errors[] = {
		"Success", "Invalid request", "Invalid value", "Unknown window",
		"Unknown pixmap", "Unknown atom", "Unknown cursor", "Unknown font",
		"Incompatible resource", "Unknown drawable", "Access denied",
		"Allocation failed", "Unknown colormap", "Unknown graphics context",
		"Invalid resource identifier", "Invalid server name",
		"Invalid request length", "Operation unavailable"
	};
	_XExtension *extension;
	char number[32], fallback[64];

	if (length <= 0) {
		return (0);
	}
	for (extension = display->ext_procs; extension != NULL;
	    extension = extension->next) {
		if (extension->error_string != NULL &&
		    extension->error_string(display, code, &extension->codes,
		    buffer, length) != NULL) {
			return (0);
		}
	}
	(void)snprintf(number, sizeof(number), "%d", code);
	(void)snprintf(fallback, sizeof(fallback), "X protocol error %d", code);
	return (XGetErrorDatabaseText(display, "XProtoError", number,
	    code >= 0 && (size_t)code < sizeof(errors) / sizeof(*errors) ?
	    errors[code] : fallback, buffer, length));
}
