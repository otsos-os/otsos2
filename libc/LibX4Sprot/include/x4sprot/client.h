/* !DEFINES!

$define %type x4_connection_t as POSIX mapping ownership and transport locks
$define %func x4Connect as function with args void
$define %func x4Disconnect as procedure with args x4_connection_t *
$define %func x4Shutdown as procedure with args x4_connection_t *
$define %func x4Send as function with args x4_connection_t *, const x4_packet_t
	*
$define %func x4Receive as function with args x4_connection_t *, x4_packet_t *,
	int
$define %func x4ServerAlive as function with args const x4_connection_t *
$define %func x4ConnectionNumber as function with args const x4_connection_t *
$define %func x4ResourceBase as function with args const x4_connection_t *
$define %func x4InputSequence as function with args const x4_connection_t *
$define %func x4WaitInput as function with args x4_connection_t *, uint32_t
$define %func x4SignalInput as procedure with args x4_connection_t *

*/

/* !SPACE!

$space %export x4Connect, x4Shutdown, x4Disconnect
$space %export x4Send, x4Receive, x4ServerAlive
$space %export x4ConnectionNumber
$space %export x4ResourceBase
$space %export x4InputSequence, x4WaitInput, x4SignalInput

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

#ifndef X4SPROT_CLIENT_H
#define X4SPROT_CLIENT_H

#include <x4sprot/protocol.h>

typedef struct x4_connection x4_connection_t;

x4_connection_t *
x4Connect(void);
void
x4Disconnect(x4_connection_t *connection);
/* Wake readers before joining them; mapping release follows in Disconnect. */
void
x4Shutdown(x4_connection_t *connection);
int
x4Send(x4_connection_t *connection, const x4_packet_t *packet);
int
x4Receive(x4_connection_t *connection, x4_packet_t *packet, int block);
int
x4ServerAlive(const x4_connection_t *connection);
/* Borrowed notification fd; packet data remains in the SHM channel. */
int
x4ConnectionNumber(const x4_connection_t *connection);
uint32_t
x4ResourceBase(const x4_connection_t *connection);
uint32_t
x4InputSequence(const x4_connection_t *connection);
int
x4WaitInput(x4_connection_t *connection, uint32_t sequence);
void
x4SignalInput(x4_connection_t *connection);

#endif
