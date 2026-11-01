/* !DEFINES!
$define %type desktop_file_dialog_t as owned modal common item window
$define %type desktop_file_options_t as open, save and folder selection options
$define %func desktopFileOptionsInit as procedure with args options, mode
$define %func desktopFileDialogOpen as function with args owner, options, out
$define %func desktopFileDialogEvent as function with args dialog, event
$define %func desktopFileDialogDraw as function with args dialog
$define %func desktopFileDialogNeedsPaint as function with args dialog
$define %func desktopFileDialogPoll as function with args dialog, path, capacity
$define %func desktopFileDialogClose as procedure with args dialog
*/
/* !SPACE!
$space %export desktop_file_dialog_t, desktop_file_options_t
$space %export desktopFileOptionsInit, desktopFileDialogOpen
$space %export desktopFileDialogEvent, desktopFileDialogDraw
$space %export desktopFileDialogNeedsPaint, desktopFileDialogPoll
$space %export desktopFileDialogClose
*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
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

#ifndef LIBDESKTOP_DIALOG_H
#define LIBDESKTOP_DIALOG_H

#include <stddef.h>
#include <stdint.h>
#include <sprot/client.h>

typedef struct desktop_file_dialog desktop_file_dialog_t;

#define DESKTOP_FILE_OPEN 1
#define DESKTOP_FILE_SAVE 2
#define DESKTOP_FILE_DIRECTORY 3
#define DESKTOP_FILE_CONFIRM_REPLACE 1u
#define DESKTOP_FILE_SHOW_HIDDEN 2u
#define DESKTOP_FILE_PENDING 0
#define DESKTOP_FILE_ACCEPTED 1
#define DESKTOP_FILE_CANCELLED 2
#define DESKTOP_FILE_PATH_MAX 512

typedef struct desktop_file_options {
	const char *title, *initial_path, *default_name;
	const char *patterns, *filter_name, *default_extension;
	uint32_t flags;
	uint32_t width, height;
	int mode;
} desktop_file_options_t;

/*
 * Options are copied at open. Patterns use semicolon-separated globs.
 * The dialog owns a window and context on the owner's Sprot connection.
 * Forward all connection events before application event handling. A return
 * of 1 means consumed; 0 belongs to another window. Keep processing owner
 * resize/close, drawing its content and performing background work. Draw the
 * dialog separately when it needs paint. Opening never changes the owner UI.
 * Poll with NULL, 0 to inspect status without copying a path. An accepted
 * result remains available if the destination buffer was too small.
 * Close before disconnecting the owner's connection. SWM restores activation
 * and enforces modality, ownership and lifetime for the window family.
 */
void
desktopFileOptionsInit(desktop_file_options_t *options, int mode);
int
desktopFileDialogOpen(sprot_surface_t *owner,
    const desktop_file_options_t *options, desktop_file_dialog_t **out);
int
desktopFileDialogEvent(
    desktop_file_dialog_t *dialog, const sprot_event_t *event);
int
desktopFileDialogDraw(desktop_file_dialog_t *dialog);
int
desktopFileDialogNeedsPaint(const desktop_file_dialog_t *dialog);
int
desktopFileDialogPoll(
    desktop_file_dialog_t *dialog, char *path, size_t capacity);
void
desktopFileDialogClose(desktop_file_dialog_t *dialog);

#endif
