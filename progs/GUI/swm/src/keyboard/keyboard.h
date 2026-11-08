/* !DEFINES!
$define %func swm_keyboard_init as function with args swm_state_t *
$define %func swm_keyboard_close as procedure with args swm_state_t *
$define %func swm_keyboard_snapshot as procedure with args swm_state_t *,
	const sprot_keymap_query_t *, sprot_keymap_reply_t *
$define %func swm_keyboard_refresh as procedure with args swm_state_t *
$define %func swm_keyboard_event as function with args swm_state_t *, const
	struct srapi_input_event *
$define %func swm_keyboard_text as procedure with args swm_state_t *,
	swm_surface_t *, const struct srapi_input_event *
*/
/* !SPACE!
$space %export swm_keyboard_init, swm_keyboard_close, swm_keyboard_refresh
$space %export swm_keyboard_snapshot
$space %export swm_keyboard_event, swm_keyboard_text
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

#ifndef SWM_KEYBOARD_H
#define SWM_KEYBOARD_H

#include <swm/swm.h>

int
swm_keyboard_init(swm_state_t *swm);
void
swm_keyboard_close(swm_state_t *swm);
void
swm_keyboard_snapshot(swm_state_t *swm, const sprot_keymap_query_t *query,
    sprot_keymap_reply_t *reply);
void
swm_keyboard_refresh(swm_state_t *swm);
/* Returns nonzero for a consumed shortcut, including its release/repeats. */
int
swm_keyboard_event(swm_state_t *swm, const struct srapi_input_event *event);
void
swm_keyboard_text(swm_state_t *swm, swm_surface_t *surface,
    const struct srapi_input_event *event);

#endif
