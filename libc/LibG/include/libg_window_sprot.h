/* !DEFINES!
$define %type libg_window_event_fn as optional Sprot input handler
$define %type libg_window_draw_fn as optional window content renderer
$define %func libgWindowSetHandlers as procedure with args window, event,
    draw, userdata
$define %func libgWindowSetTick as procedure with args window, tick, userdata
$define %func libgWindowOpenPeer as function with args peer, title, xml,
    width, height, out
$define %func libgWindowOpenOwned as function with args owner, title, xml,
    width, height, flags, out
$define %func libgWindowSurface as function with args window
$define %func libgWindowConnection as function with args window
*/
/* !SPACE!
$space %export libg_window_event_fn, libg_window_draw_fn
$space %export libgWindowSetHandlers, libgWindowSetTick
$space %export libgWindowOpenPeer, libgWindowOpenOwned
$space %export libgWindowSurface, libgWindowConnection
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

#ifndef LIBG_WINDOW_SPROT_H
#define LIBG_WINDOW_SPROT_H

#include <libg.h>
#include <sprot/client.h>

/*
 * Event handlers observe connection events before surface filtering, to route
 * external dialogs. Return 1 to consume, 0 to use default handling, or a
 * negative LibG error. Close, resize, focus and frame events for registered
 * windows are always managed by LibG. Draw handlers return 1 after presenting
 * their content, 0 to use the retained host, or a negative LibG error.
 */
typedef int (*libg_window_event_fn)(const sprot_event_t *, void *);
typedef int (*libg_window_draw_fn)(void *);

void
libgWindowSetHandlers(libg_window_t *window, libg_window_event_fn event,
    libg_window_draw_fn draw, void *userdata);

/*
 * Peer windows share the connection and remain alive independently. Owned
 * windows close with their owner; flags use SPROT_WINDOW_*. A NULL XML path
 * creates an empty host for an immediate renderer or a programmatic tree.
 * Run pumps every live window on the connection until all are stopped.
 * The Run callback belongs to its initiating window; peers can set their own
 * ticks. Callbacks may stop or close any window; cleanup follows dispatch.
 * Stop releases rendering resources. Close also releases the caller's handle.
 * Close each handle once, including stopped windows, before process exit.
 */
int
libgWindowOpenPeer(libg_window_t *peer, const char *title, const char *xml_path,
    uint32_t width, uint32_t height, libg_window_t **out);
int
libgWindowOpenOwned(libg_window_t *owner, const char *title,
    const char *xml_path, uint32_t width, uint32_t height, uint32_t flags,
    libg_window_t **out);
sprot_surface_t *
libgWindowSurface(const libg_window_t *window);
sprot_connection_t *
libgWindowConnection(const libg_window_t *window);
void
libgWindowSetTick(
    libg_window_t *window, libg_window_tick_fn tick, void *userdata);

#endif
