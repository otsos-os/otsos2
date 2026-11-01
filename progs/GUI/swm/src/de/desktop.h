/* !DEFINES!

$define %type struct de_desktop as opaque record
$define %type de_desktop_t as struct de_desktop
$define %func de_desktop_create as function with args sprot_connection_t *,
	uint32_t, uint32_t
$define %func de_desktop_destroy as procedure with args de_desktop_t *
$define %func de_desktop_surface as function with args de_desktop_t *
$define %func de_desktop_dirty as function with args de_desktop_t *
$define %func de_desktop_handle_event as function with args de_desktop_t *,
	const sprot_event_t *
$define %func de_desktop_render as procedure with args de_desktop_t *
$define %func de_desktop_take_launch as function with args de_desktop_t *,
	desktop_record_t *
$define %func de_desktop_program as function with args de_desktop_t *, int
$define %func de_desktop_refresh as function with args de_desktop_t *
$define %func de_desktop_programs as function with args de_desktop_t *
$define %func de_desktop_program_name as function with args de_desktop_t *, int
$define %func de_desktop_program_path as function with args de_desktop_t *, int
$define %func de_desktop_program_icon as procedure with args de_desktop_t *,
	int, libg_context_t *, libg_rect_t

$define %func de_desktop_resize as function with args de_desktop_t *,
	uint32_t, uint32_t

*/

/* !SPACE!

$space %export de_desktop_create
$space %export de_desktop_destroy
$space %export de_desktop_surface
$space %export de_desktop_dirty
$space %export de_desktop_handle_event
$space %export de_desktop_render
$space %export de_desktop_take_launch
$space %export de_desktop_program
$space %export de_desktop_refresh
$space %export de_desktop_programs
$space %export de_desktop_program_name
$space %export de_desktop_program_path
$space %export de_desktop_program_icon

$space %export de_desktop_resize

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

#ifndef DE_DESKTOP_H
#define DE_DESKTOP_H

#include <libg.h>
#include <desktop_config.h>
#include <sprot/client.h>

#include <stddef.h>
#include <stdint.h>

typedef struct de_desktop de_desktop_t;

de_desktop_t *
de_desktop_create(
    sprot_connection_t *connection, uint32_t width, uint32_t height);
int
de_desktop_resize(de_desktop_t *desk, uint32_t width, uint32_t height);
void
de_desktop_destroy(de_desktop_t *desk);
sprot_surface_t *
de_desktop_surface(de_desktop_t *desk);
int
de_desktop_dirty(de_desktop_t *desk);
int
de_desktop_handle_event(de_desktop_t *desk, const sprot_event_t *event);
void
de_desktop_render(de_desktop_t *desk);
int
de_desktop_take_launch(de_desktop_t *desk, desktop_record_t *record);
const desktop_record_t *
de_desktop_program(de_desktop_t *desk, int index);
int
de_desktop_refresh(de_desktop_t *desk);

int
de_desktop_programs(de_desktop_t *desk);
const char *
de_desktop_program_name(de_desktop_t *desk, int idx);
const char *
de_desktop_program_path(de_desktop_t *desk, int idx);
void
de_desktop_program_icon(
    de_desktop_t *desk, int idx, libg_context_t *ui, libg_rect_t rect);

#endif
