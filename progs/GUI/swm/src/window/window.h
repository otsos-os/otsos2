/* !DEFINES!
$define %func swm_window_parent as function with args swm_state_t *, const
	swm_surface_t *
$define %func swm_window_root as function with args swm_state_t *, swm_surface_t
	*
$define %func swm_window_contains as function with args swm_state_t *, const
	swm_surface_t *, swm_surface_t *
$define %func swm_window_blocked as function with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_target as function with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_focused as function with args swm_state_t *
$define %func swm_window_keyboard as function with args swm_state_t *
$define %func swm_window_activate as procedure with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_minimize as procedure with args swm_state_t *,
	swm_surface_t *, int
$define %func swm_window_close as procedure with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_sync as procedure with args swm_state_t *
$define %func swm_window_end_interaction as procedure with args swm_state_t *
$define %func swm_window_set_options as function with args swm_state_t *,
	swm_surface_t *, const sprot_window_options_t *
$define %func swm_window_validate_parent as function with args swm_state_t *,
	swm_surface_t *, swm_surface_t *
$define %func swm_window_keep_reachable as procedure with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_forget as procedure with args swm_state_t *,
	swm_surface_t *
$define %func swm_window_configure as procedure with args swm_state_t *,
	swm_surface_t *, uint32_t, uint32_t, uint32_t
*/
/* !SPACE!
$space %export swm_window_parent
$space %export swm_window_root
$space %export swm_window_contains
$space %export swm_window_blocked
$space %export swm_window_target
$space %export swm_window_focused
$space %export swm_window_keyboard
$space %export swm_window_activate
$space %export swm_window_minimize
$space %export swm_window_close
$space %export swm_window_sync
$space %export swm_window_end_interaction
$space %export swm_window_set_options
$space %export swm_window_validate_parent
$space %export swm_window_keep_reachable
$space %export swm_window_forget
$space %export swm_window_configure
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

#ifndef SWM_WINDOW_H
#define SWM_WINDOW_H

#include <swm/swm.h>

swm_surface_t *
swm_window_parent(swm_state_t *swm, const swm_surface_t *surface);
swm_surface_t *
swm_window_root(swm_state_t *swm, swm_surface_t *surface);
int
swm_window_contains(
    swm_state_t *swm, const swm_surface_t *ancestor, swm_surface_t *surface);
int
swm_window_blocked(swm_state_t *swm, swm_surface_t *surface);
swm_surface_t *
swm_window_target(swm_state_t *swm, swm_surface_t *surface);
swm_surface_t *
swm_window_focused(swm_state_t *swm);
swm_surface_t *
swm_window_keyboard(swm_state_t *swm);
void
swm_window_activate(swm_state_t *swm, swm_surface_t *surface);
void
swm_window_minimize(swm_state_t *swm, swm_surface_t *surface, int value);
void
swm_window_close(swm_state_t *swm, swm_surface_t *surface);
void
swm_window_sync(swm_state_t *swm);
void
swm_window_end_interaction(swm_state_t *swm);
int
swm_window_set_options(swm_state_t *swm, swm_surface_t *surface,
    const sprot_window_options_t *options);
int
swm_window_validate_parent(
    swm_state_t *swm, swm_surface_t *surface, swm_surface_t *parent);
void
swm_window_keep_reachable(swm_state_t *swm, swm_surface_t *surface);
void
swm_window_forget(swm_state_t *swm, swm_surface_t *surface);
void
swm_window_configure(swm_state_t *swm, swm_surface_t *surface, uint32_t width,
    uint32_t height, uint32_t state);

#endif
