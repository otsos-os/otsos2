/* !DEFINES!
$define %func swm_protocol_send_event as function with args swm_state_t *,
	uint64_t, uint16_t, uint32_t, uint32_t, const void *, size_t
$define %func swm_protocol_send_event_nb as function with args swm_state_t *,
	uint64_t, uint16_t, uint32_t, uint32_t, const void *, size_t
$define %func swm_protocol_surface_destroyed as procedure with args swm_state_t
	*, swm_client_t *, uint32_t
$define %func swm_protocol_flush_destroyed as procedure with args swm_state_t *
$define %func swm_protocol_clear_client_cursor as procedure with args
	swm_state_t *
$define %func swm_protocol_shell_changed as procedure with args swm_state_t *
$define %func swm_protocol_shell_removed as procedure with args swm_state_t *,
	uint32_t
$define %func swm_protocol_shell_flush as procedure with args swm_state_t *
$define %func swm_protocol_drop_client as procedure with args swm_state_t *,
	swm_client_t *, const char *
$define %func swm_protocol_drop_all_clients as procedure with args swm_state_t *
$define %func swm_protocol_reap_clients as procedure with args swm_state_t *
$define %func swm_protocol_alloc_client as function with args swm_state_t *,
	uint64_t
$define %func swm_protocol_setup_service as function with args swm_state_t *
$define %func swm_protocol_dispatch as function with args swm_state_t *
*/
/* !SPACE!
$space %export swm_protocol_send_event
$space %export swm_protocol_send_event_nb
$space %export swm_protocol_surface_destroyed
$space %export swm_protocol_flush_destroyed
$space %export swm_protocol_clear_client_cursor
$space %export swm_protocol_shell_changed
$space %export swm_protocol_shell_removed
$space %export swm_protocol_shell_flush
$space %export swm_protocol_drop_client
$space %export swm_protocol_drop_all_clients
$space %export swm_protocol_reap_clients
$space %export swm_protocol_alloc_client
$space %export swm_protocol_setup_service
$space %export swm_protocol_dispatch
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

#ifndef SWM_PROTOCOL_H
#define SWM_PROTOCOL_H

#include <swm/swm.h>

int
swm_protocol_send_event(swm_state_t *swm, uint64_t peer, uint16_t type,
    uint32_t object_id, uint32_t serial, const void *body, size_t body_len);
int
swm_protocol_send_event_nb(swm_state_t *swm, uint64_t peer, uint16_t type,
    uint32_t object_id, uint32_t serial, const void *body, size_t body_len);
void
swm_protocol_surface_destroyed(
    swm_state_t *swm, swm_client_t *client, uint32_t id);
void
swm_protocol_flush_destroyed(swm_state_t *swm);
void
swm_protocol_clear_client_cursor(swm_state_t *swm);
void
swm_protocol_shell_changed(swm_state_t *swm);
void
swm_protocol_shell_removed(swm_state_t *swm, uint32_t surface_id);
void
swm_protocol_shell_flush(swm_state_t *swm);
void
swm_protocol_drop_client(
    swm_state_t *swm, swm_client_t *client, const char *reason);
void
swm_protocol_drop_all_clients(swm_state_t *swm);
void
swm_protocol_reap_clients(swm_state_t *swm);
swm_client_t *
swm_protocol_alloc_client(swm_state_t *swm, uint64_t peer);
int
swm_protocol_setup_service(swm_state_t *swm);
int
swm_protocol_dispatch(swm_state_t *swm);

#endif
