/* !DEFINES!
$define %func shell_reset_snapshot as procedure with args swm_state_t *
$define %func client_app_id as procedure with args swm_client_t *
$define %func swm_protocol_surface_destroyed as procedure with args swm_state_t
	*, swm_client_t *, uint32_t
$define %func swm_protocol_flush_destroyed as procedure with args swm_state_t *
$define %func client_is_privileged as function with args const swm_client_t *
$define %func send_error as function with args swm_state_t *, uint64_t,
	uint32_t, const char *
$define %func swm_protocol_send_event as function with args swm_state_t *,
	uint64_t, uint16_t, uint32_t, uint32_t, const void *, size_t
$define %func swm_protocol_send_event_nb as function with args swm_state_t *,
	uint64_t, uint16_t, uint32_t, uint32_t, const void *, size_t
$define %func swm_protocol_clear_client_cursor as procedure with args
	swm_state_t *
$define %func swm_protocol_drop_client as procedure with args swm_state_t *,
	swm_client_t *, const char *
$define %func swm_protocol_drop_all_clients as procedure with args swm_state_t *
$define %func peer_list_has as function with args const uint64_t *, uint32_t,
	uint64_t
$define %func swm_protocol_reap_clients as procedure with args swm_state_t *
$define %func swm_protocol_alloc_client as function with args swm_state_t *,
	uint64_t
$define %func find_client as function with args swm_state_t *, uint64_t
$define %func swm_protocol_setup_service as function with args swm_state_t *
$define %func validate_buffer as function with args swm_state_t *, uint32_t,
	uint32_t, uint32_t, uint32_t
$define %func handle_hello as function with args swm_state_t *, swm_client_t *,
	const sprot_header_t *, const void *, size_t
$define %func handle_surface_create as function with args swm_state_t *,
	swm_client_t *, const sprot_header_t *, const void *, size_t
$define %func handle_surface_attach as function with args swm_state_t *,
	swm_client_t *, const sprot_header_t *, const void *, size_t, int
$define %func surface_owned as function with args swm_surface_t *, swm_client_t
	*
$define %func surface_damage_union as procedure with args swm_rect_t *, const
	swm_rect_t *
$define %func handle_surface_set_title as function with args swm_state_t *,
	swm_client_t *, const sprot_header_t *, const void *, size_t
$define %func handle_surface_set_role as function with args swm_state_t *,
	swm_client_t *, const sprot_header_t *, const void *, size_t
$define %func handle_cursor_image as function with args swm_state_t *,
	swm_client_t *, const sprot_header_t *, const void *, size_t, int
$define %func handle_surface_set_fullscreen as function with args swm_state_t *,
	swm_client_t *, const sprot_header_t *, const void *, size_t
$define %func shell_window_state as function with args swm_state_t *,
	swm_surface_t *, sprot_body_shell_window_t *
$define %func shell_send_snapshot as function with args swm_state_t *
$define %func swm_protocol_shell_changed as procedure with args swm_state_t *
$define %func swm_protocol_shell_removed as procedure with args swm_state_t *,
	uint32_t
$define %func swm_protocol_shell_flush as procedure with args swm_state_t *
$define %func shell_layout_window as function with args swm_surface_t *
$define %func shell_tile as procedure with args swm_state_t *
$define %func shell_cascade as procedure with args swm_state_t *
$define %func handle_shell_action as function with args swm_state_t *,
	swm_client_t *, const void *, size_t
$define %func dispatch_message as function with args swm_state_t *, swm_client_t
	*, const sprot_header_t *, const void *, size_t, int
$define %func swm_protocol_dispatch as function with args swm_state_t *
*/
/* !SPACE!
$space %internal shell_reset_snapshot
$space %internal client_app_id
$space %export swm_protocol_surface_destroyed
$space %export swm_protocol_flush_destroyed
$space %internal client_is_privileged
$space %internal send_error
$space %export swm_protocol_send_event
$space %export swm_protocol_send_event_nb
$space %export swm_protocol_clear_client_cursor
$space %export swm_protocol_drop_client
$space %export swm_protocol_drop_all_clients
$space %internal peer_list_has
$space %export swm_protocol_reap_clients
$space %export swm_protocol_alloc_client
$space %internal find_client
$space %export swm_protocol_setup_service
$space %internal validate_buffer
$space %internal handle_hello
$space %internal handle_surface_create
$space %internal handle_surface_attach
$space %internal surface_owned
$space %internal surface_damage_union
$space %internal handle_surface_set_title
$space %internal handle_surface_set_role
$space %internal handle_cursor_image
$space %internal handle_surface_set_fullscreen
$space %internal shell_window_state
$space %internal shell_send_snapshot
$space %export swm_protocol_shell_changed
$space %export swm_protocol_shell_removed
$space %export swm_protocol_shell_flush
$space %internal shell_layout_window
$space %internal shell_tile
$space %internal shell_cascade
$space %internal handle_shell_action
$space %internal dispatch_message
$space %export swm_protocol_dispatch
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
 * 3. Neither the name of the otsos team nor the names of its contributors may
 *    be used to endorse or promote products derived from this software without
 *    specific prior written permission.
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

#include "protocol.h"
#include "../render/render.h"

#include "../buffer/buffer.h"
#include "../interaction/interaction.h"
#include "../surface/surface.h"
#include "../window/window.h"
#include "../keyboard/keyboard.h"

#include <native.h>

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
shell_send_snapshot(swm_state_t *swm);

static void
shell_reset_snapshot(swm_state_t *swm)
{
	free(swm->shell_snapshot);
	swm->shell_snapshot = NULL;
	swm->shell_snapshot_count = swm->shell_snapshot_cursor = 0;
	swm->shell_snapshot_active = 0;
}

static void
client_app_id(swm_client_t *client)
{
	struct api_proc_info *processes, *grown;
	uint32_t capacity;
	int count, i;

	processes = NULL;
	capacity = 32;
	snprintf(
	    client->app_id, sizeof(client->app_id), "process-%u", client->pid);
	for (;;) {
		grown = realloc(processes, (size_t)capacity * sizeof(*grown));
		if (grown == NULL) {
			break;
		}
		processes = grown;
		count = procList(processes, capacity);
		if (count < 0) {
			break;
		}
		for (i = 0; i < count; i++) {
			if (processes[i].pid == client->pid) {
				processes[i]
				    .name[sizeof(processes[i].name) - 1] = '\0';
				snprintf(client->app_id, sizeof(client->app_id),
				    "%s", processes[i].name);
				free(processes);
				return;
			}
		}
		if ((uint32_t)count < capacity ||
		    capacity > UINT32_MAX / (2u * sizeof(*grown))) {
			break;
		}
		capacity *= 2;
	}
	free(processes);
}

void
swm_protocol_surface_destroyed(
    swm_state_t *swm, swm_client_t *client, uint32_t id)
{
	uint32_t *grown;
	size_t capacity;

	if (client == NULL || client->version_minor < 7) {
		return;
	}
	if (client->destroyed_count == 0 &&
	    swm_protocol_send_event_nb(swm, client->peer,
		SPROT_EVT_SURFACE_DESTROYED, id, 0, NULL, 0) == 0) {
		return;
	}
	if (client->destroyed_count >= SWM_MAX_CLIENT_SURFACES) {
		(void)ipcCtl(swm->ipc, IPC_CTL_DISCONNECT_PEER, &client->peer);
		return;
	}
	if (client->destroyed_count == client->destroyed_capacity) {
		capacity = client->destroyed_capacity == 0
		    ? 16
		    : client->destroyed_capacity * 2;
		grown =
		    realloc(client->destroyed_ids, capacity * sizeof(*grown));
		if (grown == NULL) {
			/* A disconnect invalidates all client surfaces reliably. */
			(void)ipcCtl(
			    swm->ipc, IPC_CTL_DISCONNECT_PEER, &client->peer);
			return;
		}
		client->destroyed_ids = grown;
		client->destroyed_capacity = capacity;
	}
	client->destroyed_ids[client->destroyed_count++] = id;
}

void
swm_protocol_flush_destroyed(swm_state_t *swm)
{
	sprot_body_welcome_t welcome;
	swm_client_t *client;
	size_t i, sent;

	for (i = 0; i < swm->client_count; i++) {
		client = swm->clients[i];
		if (client->welcome_pending) {
			welcome.display_width = swm->display_w;
			welcome.display_height = swm->display_h;
			welcome.version_major = SPROT_VERSION_MAJOR;
			welcome.version_minor = SPROT_VERSION_MINOR;
			if (swm_protocol_send_event_nb(swm, client->peer,
				SPROT_EVT_WELCOME, 0, 0, &welcome,
				sizeof(welcome)) == 0) {
				client->welcome_pending = 0;
			}
		}
		sent = 0;
		while (sent < client->destroyed_count &&
		    swm_protocol_send_event_nb(swm, client->peer,
			SPROT_EVT_SURFACE_DESTROYED,
			client->destroyed_ids[sent], 0, NULL, 0) == 0) {
			sent++;
		}
		if (sent != 0) {
			client->destroyed_count -= sent;
			memmove(client->destroyed_ids,
			    client->destroyed_ids + sent,
			    client->destroyed_count *
				sizeof(*client->destroyed_ids));
		}
	}
}

static int
client_is_privileged(const swm_client_t *client)
{
	return (client != NULL && client->has_cred && client->uid == 0);
}

static int
send_error(swm_state_t *swm, uint64_t peer, uint32_t code, const char *text)
{
	sprot_body_error_t body;
	uint8_t payload[sizeof(body) + 128];
	size_t length;
	sprot_header_t hdr;

	length = strlen(text);
	if (length > sizeof(payload) - sizeof(body)) {
		length = sizeof(payload) - sizeof(body);
	}
	body.code = code;
	body.length = (uint32_t)length;
	memcpy(payload, &body, sizeof(body));
	memcpy(payload + sizeof(body), text, length);
	memset(&hdr, 0, sizeof(hdr));
	hdr.type = SPROT_EVT_ERROR;
	return (swm_protocol_send_event(
	    swm, peer, hdr.type, 0, 0, payload, sizeof(body) + length));
}

int
swm_protocol_send_event(swm_state_t *swm, uint64_t peer, uint16_t type,
    uint32_t object_id, uint32_t serial, const void *body, size_t body_len)
{
	sprot_header_t hdr;

	if (swm == NULL || swm->ipc < 0 || peer == 0) {
		errno = EINVAL;
		return (-1);
	}
	memset(&hdr, 0, sizeof(hdr));
	hdr.type = type;
	hdr.object_id = object_id;
	hdr.serial = serial;
	return (
	    sprot_send_message_to(swm->ipc, peer, &hdr, body, body_len, -1));
}

int
swm_protocol_send_event_nb(swm_state_t *swm, uint64_t peer, uint16_t type,
    uint32_t object_id, uint32_t serial, const void *body, size_t body_len)
{
	return (swm_protocol_send_event(
	    swm, peer, type, object_id, serial, body, body_len));
}

void
swm_protocol_clear_client_cursor(swm_state_t *swm)
{
	if (swm == NULL) {
		return;
	}
	if (swm->cursor_buffer != NULL) {
		swm_buffer_destroy(swm->cursor_buffer);
		swm->cursor_buffer = NULL;
	}
	swm->cursor_visible = 0;
	swm->current_cursor = SPROT_CURSOR_ARROW;
	/*
	 * The shape is identified by a generation and not by the buffer's
	 * address: a buffer that was freed and replaced can land on the same
	 * address, and the pointer would then keep showing the old pixels.
	 */
	swm->cursor_generation++;
}

void
swm_protocol_drop_client(
    swm_state_t *swm, swm_client_t *client, const char *reason)
{
	size_t i;

	if (swm == NULL || client == NULL || !client->in_use) {
		return;
	}
	fprintf(stderr, "[swm] client peer=%llu dropped: %s\n",
	    (unsigned long long)client->peer, reason);
	(void)ipcCtl(swm->ipc, IPC_CTL_DISCONNECT_PEER, &client->peer);
	while (client->surface_count > 0) {
		swm_surface_free(
		    swm, client->surfaces[client->surface_count - 1]);
	}
	if (swm->hovered_surface != NULL &&
	    swm->hovered_surface->owner == client) {
		swm->hovered_surface = NULL;
	}
	if (swm->grab_surface != NULL && swm->grab_surface->owner == client) {
		swm->grab_surface = NULL;
	}
	if (swm->button_grab_surface != NULL &&
	    swm->button_grab_surface->owner == client) {
		swm->button_grab_surface = NULL;
	}
	if (swm->shell_client == client) {
		swm->shell_client = NULL;
		swm->shell_surface = NULL;
		shell_reset_snapshot(swm);
	}
	for (i = 0; i < swm->client_count; i++) {
		if (swm->clients[i] == client) {
			swm->client_count--;
			swm->clients[i] = swm->clients[swm->client_count];
			swm->clients[swm->client_count] = NULL;
			break;
		}
	}
	client->in_use = 0;
	free(client->surfaces);
	free(client->destroyed_ids);
	free(client);
}

void
swm_protocol_drop_all_clients(swm_state_t *swm)
{
	if (swm == NULL) {
		return;
	}
	while (swm->client_count > 0) {
		swm_protocol_drop_client(
		    swm, swm->clients[swm->client_count - 1], "shutdown");
	}
	free(swm->clients);
	swm->clients = NULL;
	swm->client_capacity = 0;
}

static int
peer_list_has(const uint64_t *peers, uint32_t count, uint64_t peer)
{
	uint32_t i;

	for (i = 0; i < count; i++) {
		if (peers[i] == peer) {
			return (1);
		}
	}
	return (0);
}

void
swm_protocol_reap_clients(swm_state_t *swm)
{
	struct api_ipc_peers query;
	uint64_t peers[IPC_MAX_SESSIONS];
	size_t i;

	if (swm == NULL || swm->ipc < 0 || swm->client_count == 0) {
		return;
	}
	memset(&query, 0, sizeof(query));
	memset(peers, 0, sizeof(peers));
	query.peers = peers;
	query.max_peers = IPC_MAX_SESSIONS;
	if (ipcCtl(swm->ipc, IPC_CTL_PEER_LIST, &query) < 0) {
		fprintf(
		    stderr, "[swm] peer list failed: %s\n", strerror(errno));
		return;
	}
	if (query.count > IPC_MAX_SESSIONS) {
		fprintf(stderr, "[swm] peer list truncated: %u sessions\n",
		    (unsigned)query.count);
		return;
	}

	for (i = swm->client_count; i > 0; i--) {
		if (peer_list_has(
			peers, query.count, swm->clients[i - 1]->peer)) {
			continue;
		}
		swm_protocol_drop_client(
		    swm, swm->clients[i - 1], "session closed");
	}
}

swm_client_t *
swm_protocol_alloc_client(swm_state_t *swm, uint64_t peer)
{
	swm_client_t **grown;
	swm_client_t *client;
	size_t capacity;

	if (swm == NULL || peer == 0) {
		return (NULL);
	}
	if (swm->client_count == swm->client_capacity) {
		capacity = swm->client_capacity == 0 ? SWM_CLIENT_CHUNK
						     : swm->client_capacity * 2;
		grown = realloc(swm->clients, capacity * sizeof(*grown));
		if (grown == NULL) {
			return (NULL);
		}
		swm->clients = grown;
		swm->client_capacity = capacity;
	}
	client = calloc(1, sizeof(*client));
	if (client == NULL) {
		return (NULL);
	}
	client->in_use = 1;
	client->peer = peer;
	swm->clients[swm->client_count++] = client;
	return (client);
}

static swm_client_t *
find_client(swm_state_t *swm, uint64_t peer)
{
	size_t i;

	for (i = 0; i < swm->client_count; i++) {
		if (swm->clients[i]->peer == peer) {
			return (swm->clients[i]);
		}
	}
	return (NULL);
}

int
swm_protocol_setup_service(swm_state_t *swm)
{
	struct kevent change;

	if (swm == NULL) {
		errno = EINVAL;
		return (-1);
	}
	swm->ipc = ipcCreate(SPROT_DEFAULT_SERVICE,
	    IPC_OPEN_EXCLUSIVE | IPC_OPEN_NONBLOCK, 0666);
	if (swm->ipc < 0) {
		return (-1);
	}
	swm->kq = eventKqueue();
	if (swm->kq < 0) {
		(void)entityClose(swm->ipc);
		swm->ipc = -1;
		return (-1);
	}
	memset(&change, 0, sizeof(change));
	change.ident = (uint64_t)swm->ipc;
	change.filter = EVFILT_IPC;
	change.flags = EV_ADD | EV_CLEAR;

	change.fflags = NOTE_IPC_READ | NOTE_IPC_HUP | NOTE_IPC_PEER;
	if (eventWait(swm->kq, &change, 1, NULL, 0, -1) < 0) {
		(void)eventClose(swm->kq);
		(void)entityClose(swm->ipc);
		swm->kq = -1;
		swm->ipc = -1;
		return (-1);
	}

	/*
	 * Display mode changes (SYSTEM\Drm.Screen, a driver switch or a
	 * privileged DRM_SET_MODE call) arrive here as EVFILT_DRM.  The
	 * knote starts at the current generation, so it only reports changes
	 * that happen while the compositor runs.
	 */
	memset(&change, 0, sizeof(change));
	change.ident = 0;
	change.filter = EVFILT_DRM;
	change.flags = EV_ADD;
	change.fflags = NOTE_DRM_MODE;
	if (eventWait(swm->kq, &change, 1, NULL, 0, -1) < 0) {
		(void)eventClose(swm->kq);
		(void)entityClose(swm->ipc);
		swm->kq = -1;
		swm->ipc = -1;
		return (-1);
	}
	return (0);
}

static int
validate_buffer(swm_state_t *swm, uint32_t width, uint32_t height,
    uint32_t stride, uint32_t size)
{
	uint64_t minimum;

	minimum = (uint64_t)stride * height;
	if (width == 0 || height == 0 || width > UINT32_MAX / 4u ||
	    stride < width * 4u || minimum > UINT32_MAX || size < minimum ||
	    width > swm->display_w * 2u || height > swm->display_h * 2u) {
		return (-1);
	}
	return (0);
}

static int
handle_hello(swm_state_t *swm, swm_client_t *client, const sprot_header_t *hdr,
    const void *data, size_t length)
{
	sprot_body_hello_t hello;
	sprot_body_welcome_t welcome;

	if (length < sizeof(hello)) {
		(void)send_error(
		    swm, client->peer, SPROT_ERROR_PROTOCOL, "short HELLO");
		return (-1);
	}
	memcpy(&hello, data, sizeof(hello));
	if (hello.version_major != SPROT_VERSION_MAJOR ||
	    hello.version_minor < 6) {
		(void)send_error(swm, client->peer, SPROT_ERROR_PROTOCOL,
		    "unsupported protocol version");
		return (-1);
	}
	welcome.display_width = swm->display_w;
	welcome.display_height = swm->display_h;
	welcome.version_major = SPROT_VERSION_MAJOR;
	welcome.version_minor = SPROT_VERSION_MINOR;
	if (swm_protocol_send_event(swm, client->peer, SPROT_EVT_WELCOME, 0,
		hdr->serial, &welcome, sizeof(welcome)) != 0) {
		return (-1);
	}
	client->has_hello = 1;
	client->version_minor = hello.version_minor;
	return (0);
}

static int
handle_surface_create(swm_state_t *swm, swm_client_t *client,
    const sprot_header_t *hdr, const void *data, size_t length)
{
	sprot_body_surface_create_t body;
	sprot_body_surface_created_t response;
	swm_surface_t **grown;
	swm_surface_t *surface;
	size_t capacity;
	int i;

	if (length < sizeof(body)) {
		(void)send_error(swm, client->peer, SPROT_ERROR_PROTOCOL,
		    "short SURFACE_CREATE");
		return (-1);
	}
	memcpy(&body, data, sizeof(body));
	if (body.client_handle == 0) {
		return (EINVAL);
	}
	for (i = 0; i < client->surface_count; i++) {
		if (client->surfaces[i]->client_handle == body.client_handle) {
			return (EEXIST);
		}
	}
	if (body.format != SPROT_PIXEL_FORMAT_BGRA8888 ||
	    validate_buffer(swm, body.width, body.height, body.width * 4u,
		body.width * body.height * 4u) != 0) {
		(void)send_error(swm, client->peer, SPROT_ERROR_INVALID_ARG,
		    "bad surface dimensions");
		return (-1);
	}
	if (client->surface_count >= SWM_MAX_CLIENT_SURFACES) {
		return (EMFILE);
	}
	if ((size_t)client->surface_count == client->surface_capacity) {
		capacity = client->surface_capacity == 0
		    ? 8
		    : client->surface_capacity * 2;
		grown = realloc(client->surfaces, capacity * sizeof(*grown));
		if (grown == NULL) {
			return (ENOMEM);
		}
		client->surfaces = grown;
		client->surface_capacity = capacity;
	}
	surface = swm_surface_alloc(swm);
	if (surface == NULL) {
		return (ENOMEM);
	}
	do {
		surface->id = ++swm->next_surface_id;
	} while (
	    surface->id == 0 || swm_surface_find(swm, surface->id) != surface);
	surface->client_handle = body.client_handle;
	surface->owner = client;
	surface->width = body.width;
	surface->height = body.height;
	surface->stride = body.width * 4u;
	surface->buffer_size = (size_t)surface->stride * body.height;
	surface->visible = 1;
	surface->pos_x = swm->next_cascade_x;
	surface->pos_y = swm->next_cascade_y;
	swm->next_cascade_x += 32;
	swm->next_cascade_y += 32;
	if (swm->next_cascade_x + 100 > (int32_t)swm->display_w) {
		swm->next_cascade_x = 32;
	}
	if (swm->next_cascade_y + 100 > (int32_t)swm->display_h) {
		swm->next_cascade_y = 32;
	}
	surface->z = ++swm->next_z;
	snprintf(surface->title, sizeof(surface->title), "client %llu",
	    (unsigned long long)client->peer);
	client->surfaces[client->surface_count++] = surface;
	response.surface_id = surface->id;
	response.client_handle = surface->client_handle;
	swm_protocol_shell_changed(swm);
	if (hdr->type == SPROT_REQ_SURFACE_CREATE_SYNC) {
		return (0);
	}
	return (swm_protocol_send_event(swm, client->peer,
	    SPROT_EVT_SURFACE_CREATED, surface->id, hdr->serial, &response,
	    sizeof(response)));
}

static int
handle_surface_attach(swm_state_t *swm, swm_client_t *client,
    const sprot_header_t *hdr, const void *data, size_t length, int handle)
{
	sprot_body_surface_attach_t body;
	swm_surface_t *surface;
	swm_buffer_t *buffer;

	if (length < sizeof(body) || handle < 0) {
		if (handle >= 0) {
			(void)shmClose(handle);
		}
		(void)send_error(swm, client->peer, SPROT_ERROR_PROTOCOL,
		    "invalid SURFACE_ATTACH");
		return (-1);
	}
	memcpy(&body, data, sizeof(body));
	surface = swm_surface_find(swm, hdr->object_id);
	if (surface == NULL || surface->owner != client ||
	    body.format != SPROT_PIXEL_FORMAT_BGRA8888 ||
	    validate_buffer(swm, body.width, body.height, body.stride,
		body.buffer_size) != 0) {
		(void)shmClose(handle);
		(void)send_error(swm, client->peer, SPROT_ERROR_INVALID_ARG,
		    "bad SURFACE_ATTACH");
		return (-1);
	}
	buffer = swm_buffer_create(
	    handle, body.width, body.height, body.stride, body.buffer_size);
	if (buffer == NULL) {
		(void)send_error(swm, client->peer, SPROT_ERROR_OUT_OF_MEMORY,
		    "cannot map SHM buffer");
		return (-1);
	}
	swm_buffer_destroy(surface->pending_buffer);
	surface->pending_buffer = buffer;
	surface->has_pending = 1;
	return (0);
}

static int
surface_owned(swm_surface_t *surface, swm_client_t *client)
{
	return (surface != NULL && surface->owner == client);
}

static void
surface_damage_union(swm_rect_t *dst, const swm_rect_t *src)
{
	int32_t x2, y2, sx2, sy2;

	x2 = dst->x + dst->w;
	y2 = dst->y + dst->h;
	sx2 = src->x + src->w;
	sy2 = src->y + src->h;
	if (src->x < dst->x) {
		dst->x = src->x;
	}
	if (src->y < dst->y) {
		dst->y = src->y;
	}
	dst->w = (sx2 > x2 ? sx2 : x2) - dst->x;
	dst->h = (sy2 > y2 ? sy2 : y2) - dst->y;
}

static int
handle_surface_set_title(swm_state_t *swm, swm_client_t *client,
    const sprot_header_t *hdr, const void *data, size_t length)
{
	sprot_body_set_title_t body;
	swm_surface_t *surface;

	if (length < sizeof(body)) {
		return (-1);
	}
	memcpy(&body, data, sizeof(body));
	if (body.length > SPROT_MAX_TITLE ||
	    body.length > length - sizeof(body)) {
		return (-1);
	}
	surface = swm_surface_find(swm, hdr->object_id);
	if (!surface_owned(surface, client)) {
		return (0);
	}
	memcpy(
	    surface->title, (const uint8_t *)data + sizeof(body), body.length);
	surface->title[body.length] = '\0';
	swm_protocol_shell_changed(swm);
	return (0);
}

static int
handle_surface_set_role(swm_state_t *swm, swm_client_t *client,
    const sprot_header_t *hdr, const void *data, size_t length)
{
	sprot_body_surface_set_role_t body;
	swm_surface_t *surface, *parent;
	size_t i;
	int was_window, result;

	if (length < sizeof(body)) {
		return (-1);
	}
	memcpy(&body, data, sizeof(body));
	surface = swm_surface_find(swm, hdr->object_id);
	if (!surface_owned(surface, client)) {
		return (0);
	}
	if (body.role != SPROT_SURFACE_ROLE_TOPLEVEL &&
	    body.role != SPROT_SURFACE_ROLE_PANEL &&
	    body.role != SPROT_SURFACE_ROLE_DESKTOP &&
	    !swm_surface_role_is_child(body.role)) {
		return (-1);
	}
	if ((body.role == SPROT_SURFACE_ROLE_PANEL ||
		body.role == SPROT_SURFACE_ROLE_DESKTOP) &&
	    (!client_is_privileged(client) ||
		(swm->shell_client != NULL && swm->shell_client != client))) {
		return (-1);
	}
	if (!swm_surface_role_is_window(body.role)) {
		for (i = 0; i < swm->surface_count; i++) {
			if (swm->surfaces[i]->window.owner_id == surface->id) {
				return (EBUSY);
			}
		}
	}
	if (swm_surface_role_is_child(body.role)) {
		parent = swm_surface_find(swm, body.parent_id);
		if (!surface_owned(parent, client) || parent == surface) {
			return (-1);
		}
		result = swm_window_validate_parent(swm, surface, parent);
		if (result != 0) {
			return (result);
		}
		surface->parent_id = body.parent_id;
		surface->rel_x = body.x;
		surface->rel_y = body.y;
	} else {
		surface->parent_id = 0;
		surface->rel_x = 0;
		surface->rel_y = 0;
	}
	if (swm->shell_surface == surface &&
	    body.role != SPROT_SURFACE_ROLE_PANEL) {
		swm->shell_surface = NULL;
	}
	was_window = swm_surface_role_is_window(surface->role);
	if (surface->role != body.role) {
		swm_window_forget(swm, surface);
		surface->mapped = 0;
		surface->focus_state = UINT32_MAX;
		surface->maximized = surface->fullscreen = surface->minimized =
		    0;
		surface->geometry_width = surface->geometry_height = 0;
	}
	surface->role = body.role;
	if (!swm_surface_role_is_window(surface->role)) {
		memset(&surface->window, 0, sizeof(surface->window));
		surface->modal_order = 0;
	} else if (!was_window) {
		memset(&surface->window, 0, sizeof(surface->window));
		surface->window.min_width = 64;
		surface->window.min_height = 48;
	}
	if (swm_surface_role_is_window(surface->role)) {
		surface->pos_x = body.x;
		surface->pos_y = body.y;
		swm_window_keep_reachable(swm, surface);
	}
	/*
	 * A surface that stops being a toplevel window must leave the shell
	 * task list; shell_send_snapshot() only reports window roles, so
	 * without this removal the shell keeps a stale entry (named with the
	 * default "client N" title) forever.
	 */
	if (was_window && !swm_surface_role_is_window(surface->role)) {
		swm_protocol_shell_removed(swm, surface->id);
	}
	if (body.role == SPROT_SURFACE_ROLE_PANEL) {
		client->is_shell = 1;
		swm->shell_client = client;
		swm->shell_surface = surface;
		surface->pos_x = 0;
		surface->pos_y = body.y;
		surface->z = INT_MAX;
		swm_protocol_shell_changed(swm);
	} else if (body.role == SPROT_SURFACE_ROLE_DESKTOP) {
		client->is_shell = 1;
		if (swm->shell_client == NULL) {
			swm->shell_client = client;
		}
		surface->pos_x = 0;
		surface->pos_y = 0;
		surface->z = 0;
		swm_protocol_shell_changed(swm);
	} else {
		surface->z = ++swm->next_z;
	}
	return (0);
}

static int
handle_cursor_image(swm_state_t *swm, swm_client_t *client,
    const sprot_header_t *hdr, const void *data, size_t length, int handle)
{
	sprot_body_set_cursor_image_t body;
	swm_surface_t *surface;
	swm_buffer_t *buffer;

	if (length < sizeof(body)) {
		if (handle >= 0) {
			(void)shmClose(handle);
		}
		return (-1);
	}
	memcpy(&body, data, sizeof(body));
	surface = swm_surface_find(swm, hdr->object_id);
	if (!surface_owned(surface, client) ||
	    swm->hovered_surface != surface) {
		if (handle >= 0) {
			(void)shmClose(handle);
		}
		return (0);
	}
	if (body.visible == 0) {
		if (handle >= 0) {
			(void)shmClose(handle);
		}
		swm_protocol_clear_client_cursor(swm);
		return (0);
	}
	if (handle < 0 || body.format != SPROT_PIXEL_FORMAT_BGRA8888 ||
	    body.width == 0 || body.height == 0 || body.width > 256 ||
	    body.height > 256 ||
	    validate_buffer(swm, body.width, body.height, body.stride,
		body.buffer_size) != 0) {
		if (handle >= 0) {
			(void)shmClose(handle);
		}
		return (-1);
	}
	buffer = swm_buffer_create(
	    handle, body.width, body.height, body.stride, body.buffer_size);
	if (buffer == NULL) {
		return (-1);
	}
	swm_protocol_clear_client_cursor(swm);
	swm->cursor_buffer = buffer;
	swm_buffer_snapshot(buffer);
	swm->cursor_visible = 1;
	swm->cursor_hotspot_x = body.hotspot_x;
	swm->cursor_hotspot_y = body.hotspot_y;
	swm->cursor_generation++;
	return (0);
}

static int
handle_surface_set_fullscreen(swm_state_t *swm, swm_client_t *client,
    const sprot_header_t *hdr, const void *data, size_t length)
{
	sprot_body_surface_set_fullscreen_t body;
	swm_surface_t *surface;

	if (length < sizeof(body)) {
		return (-1);
	}
	memcpy(&body, data, sizeof(body));
	surface = swm_surface_find(swm, hdr->object_id);
	if (!surface_owned(surface, client) ||
	    !swm_surface_role_is_window(surface->role)) {
		return (0);
	}
	if ((body.fullscreen != 0) != surface->fullscreen) {
		swm_surface_toggle_fullscreen(swm, surface);
	}
	return (0);
}

static int
shell_window_state(
    swm_state_t *swm, swm_surface_t *surface, sprot_body_shell_window_t *body)
{
	swm_surface_t *parent, *root;
	const char *app_id;
	size_t length;
	int depth;

	if (!swm_surface_role_is_window(surface->role)) {
		return (0);
	}
	parent = surface;
	for (depth = 0; parent != NULL && depth < SWM_MAX_TREE_DEPTH; depth++) {
		if (!parent->visible || !parent->committed) {
			return (0);
		}
		parent = swm_window_parent(swm, parent);
	}
	root = swm_window_root(swm, surface);
	if (root == NULL || surface->owner == NULL) {
		return (0);
	}
	memset(body, 0, sizeof(*body));
	body->id = surface->id;
	body->state = root->minimized ? SPROT_SURFACE_STATE_MINIMIZED
				      : SPROT_SURFACE_STATE_NORMAL;
	if (surface->maximized) {
		body->state |= SPROT_SURFACE_STATE_MAXIMIZED;
	}
	if (surface->fullscreen) {
		body->state |= SPROT_SURFACE_STATE_FULLSCREEN;
	}
	if (surface == swm_window_focused(swm)) {
		body->state |= SPROT_SURFACE_STATE_FOCUSED;
	}
	if (swm_window_blocked(swm, surface)) {
		body->state |= SPROT_SURFACE_STATE_BLOCKED;
	}
	body->pid = surface->owner->pid;
	body->owner_id = surface->window.owner_id;
	body->flags = surface->window.flags;
	app_id = surface->window.app_id;
	if (app_id[0] == '\0') {
		app_id = root->window.app_id;
	}
	if (app_id[0] == '\0') {
		app_id = surface->owner->app_id;
	}
	memcpy(body->app_id, app_id, sizeof(body->app_id));
	body->x = surface->pos_x;
	body->y = surface->pos_y;
	body->width = surface->width;
	body->height = surface->height;
	length = strlen(surface->title);
	if (length >= sizeof(body->title)) {
		length = sizeof(body->title) - 1;
		while (length > 0 &&
		    ((unsigned char)surface->title[length] & 0xc0u) == 0x80u) {
			length--;
		}
	}
	memcpy(body->title, surface->title, length);
	return (1);
}

static int
shell_send_snapshot(swm_state_t *swm)
{
	sprot_body_shell_workarea_t workarea;
	sprot_body_shell_window_t body;
	sprot_body_shell_sync_t sync;
	sprot_body_shell_window_t *snapshot;
	size_t i, count;

	if (swm->shell_client == NULL) {
		return (0);
	}
	if (!swm->shell_snapshot_active) {
		count = 0;
		for (i = 0; i < swm->surface_count; i++) {
			if (shell_window_state(swm, swm->surfaces[i], &body)) {
				count++;
			}
		}
		snapshot = NULL;
		if (count != 0) {
			snapshot = calloc(count, sizeof(*snapshot));
			if (snapshot == NULL) {
				return (-1);
			}
		}
		count = 0;
		for (i = 0; i < swm->surface_count; i++) {
			if (shell_window_state(swm, swm->surfaces[i], &body)) {
				snapshot[count++] = body;
			}
		}
		swm->shell_snapshot = snapshot;
		swm->shell_snapshot_count = count;
		swm->shell_snapshot_cursor = 0;
		swm->shell_snapshot_active = 1;
		swm->shell_generation++;
		swm->shell_dirty = 0;
	}
	memset(&sync, 0, sizeof(sync));
	sync.generation = swm->shell_generation;
	if (swm->shell_snapshot_active == 1) {
		if (swm->shell_client->version_minor >= 7 &&
		    swm_protocol_send_event_nb(swm, swm->shell_client->peer,
			SPROT_EVT_SHELL_SYNC, 0, 0, &sync, sizeof(sync)) != 0) {
			return (-1);
		}
		swm->shell_snapshot_active = 2;
	}
	while (swm->shell_snapshot_cursor < swm->shell_snapshot_count) {
		body = swm->shell_snapshot[swm->shell_snapshot_cursor];
		if (swm_protocol_send_event_nb(swm, swm->shell_client->peer,
			SPROT_EVT_SHELL_WINDOW, body.id, 0, &body,
			sizeof(body)) != 0) {
			return (-1);
		}
		swm->shell_snapshot_cursor++;
	}
	if (swm->shell_snapshot_active == 2) {
		memset(&workarea, 0, sizeof(workarea));
		workarea.width = swm->display_w;
		workarea.height = swm->display_h;
		if (swm->shell_surface != NULL) {
			workarea.height -= swm->shell_surface->height;
		}
		if (swm_protocol_send_event_nb(swm, swm->shell_client->peer,
			SPROT_EVT_SHELL_WORKAREA, 0, 0, &workarea,
			sizeof(workarea)) != 0) {
			return (-1);
		}
		swm->shell_snapshot_active = 3;
	}
	sync.complete = 1;
	if (swm->shell_client->version_minor >= 7 &&
	    swm_protocol_send_event_nb(swm, swm->shell_client->peer,
		SPROT_EVT_SHELL_SYNC, 0, 0, &sync, sizeof(sync)) != 0) {
		return (-1);
	}
	free(swm->shell_snapshot);
	swm->shell_snapshot = NULL;
	swm->shell_snapshot_count = swm->shell_snapshot_cursor = 0;
	swm->shell_snapshot_active = 0;
	return (0);
}

void
swm_protocol_shell_changed(swm_state_t *swm)
{
	if (swm != NULL) {
		swm->shell_dirty = 1;
	}
}

void
swm_protocol_shell_removed(swm_state_t *swm, uint32_t surface_id)
{
	if (swm == NULL || swm->shell_client == NULL || surface_id == 0) {
		return;
	}
	(void)swm_protocol_send_event_nb(swm, swm->shell_client->peer,
	    SPROT_EVT_SHELL_REMOVE, surface_id, 0, NULL, 0);
}

void
swm_protocol_shell_flush(swm_state_t *swm)
{
	if (swm == NULL || (!swm->shell_dirty && !swm->shell_snapshot_active)) {
		return;
	}
	(void)shell_send_snapshot(swm);
}

static int
shell_layout_window(swm_surface_t *surface)
{
	return (swm_surface_role_is_window(surface->role) &&
	    surface->window.owner_id == 0 && surface->visible &&
	    surface->committed);
}

static void
shell_tile(swm_state_t *swm)
{
	swm_surface_t *surface;
	size_t i;
	int32_t width, height, cell_width, cell_height;
	uint32_t content_width, content_height;
	int count, cols, rows, index;

	count = 0;
	for (i = 0; i < swm->surface_count; i++) {
		if (shell_layout_window(swm->surfaces[i]) &&
		    !swm->surfaces[i]->minimized) {
			count++;
		}
	}
	if (count == 0) {
		return;
	}
	cols = rows = 1;
	while (cols * rows < count) {
		if (cols <= rows) {
			cols++;
		} else {
			rows++;
		}
	}
	width = (int32_t)swm->display_w;
	height = (int32_t)swm->display_h;
	if (swm->shell_surface != NULL &&
	    swm->shell_surface->height < swm->display_h) {
		height -= (int32_t)swm->shell_surface->height;
	}
	cell_width = width / cols;
	cell_height = height / rows;
	index = 0;
	for (i = 0; i < swm->surface_count; i++) {
		surface = swm->surfaces[i];
		if (!shell_layout_window(surface) || surface->minimized) {
			continue;
		}
		swm_damage_surface(swm, surface);
		surface->maximized = surface->fullscreen = 0;
		surface->pos_x = (index % cols) * cell_width + SWM_BORDER;
		surface->pos_y =
		    (index / cols) * cell_height + SWM_TITLEBAR_H + SWM_BORDER;
		content_width = cell_width > 2 * SWM_BORDER
		    ? (uint32_t)(cell_width - 2 * SWM_BORDER)
		    : 1;
		content_height = cell_height > SWM_TITLEBAR_H + 2 * SWM_BORDER
		    ? (uint32_t)(cell_height - SWM_TITLEBAR_H - 2 * SWM_BORDER)
		    : 1;
		if (content_width < surface->window.min_width) {
			content_width = surface->window.min_width;
		}
		if (content_height < surface->window.min_height) {
			content_height = surface->window.min_height;
		}
		if (surface->window.max_width != 0 &&
		    content_width > surface->window.max_width) {
			content_width = surface->window.max_width;
		}
		if (surface->window.max_height != 0 &&
		    content_height > surface->window.max_height) {
			content_height = surface->window.max_height;
		}
		swm_window_configure(swm, surface, content_width,
		    content_height,
		    surface == swm_window_focused(swm)
			? SPROT_SURFACE_STATE_FOCUSED
			: SPROT_SURFACE_STATE_NORMAL);
		swm_window_keep_reachable(swm, surface);
		index++;
	}
}

static void
shell_cascade(swm_state_t *swm)
{
	swm_surface_t *surface;
	size_t i;
	uint32_t width, height;
	int32_t x, y;

	x = 48;
	y = 56;
	for (i = 0; i < swm->surface_count; i++) {
		surface = swm->surfaces[i];
		if (!shell_layout_window(surface)) {
			continue;
		}
		swm_damage_surface(swm, surface);
		width = surface->width;
		height = surface->height;
		if ((surface->maximized || surface->fullscreen) &&
		    surface->saved_width != 0 && surface->saved_height != 0) {
			width = surface->saved_width;
			height = surface->saved_height;
		}
		surface->maximized = surface->fullscreen = 0;
		surface->minimized = 0;
		surface->pos_x = x;
		surface->pos_y = y;
		swm_window_configure(swm, surface, width, height,
		    surface == swm_window_focused(swm)
			? SPROT_SURFACE_STATE_FOCUSED
			: SPROT_SURFACE_STATE_NORMAL);
		swm_window_keep_reachable(swm, surface);
		x += 28;
		y += 28;
		if (x > (int32_t)swm->display_w - 160) {
			x = 48;
		}
		if (y > (int32_t)swm->display_h - 100) {
			y = 56;
		}
	}
}

static int
handle_shell_action(
    swm_state_t *swm, swm_client_t *client, const void *data, size_t length)
{
	sprot_body_shell_action_t body;
	swm_surface_t *surface;
	int i;

	if (client != swm->shell_client || length < sizeof(body)) {
		return (-1);
	}
	memcpy(&body, data, sizeof(body));
	surface = swm_surface_find(swm, body.target_id);
	switch (body.action) {
	case SPROT_SHELL_ACTION_FOCUS:
		if (surface != NULL &&
		    swm_surface_role_is_window(surface->role)) {
			swm_window_activate(swm, surface);
		}
		break;
	case SPROT_SHELL_ACTION_MINIMIZE:
		if (surface != NULL &&
		    swm_surface_role_is_window(surface->role)) {
			swm_window_minimize(swm, surface, 1);
		}
		break;
	case SPROT_SHELL_ACTION_TILE:
		shell_tile(swm);
		break;
	case SPROT_SHELL_ACTION_CASCADE:
		shell_cascade(swm);
		break;
	case SPROT_SHELL_ACTION_MINIMIZE_ALL:
		for (i = 0; i < (int)swm->surface_count; i++) {
			if (swm_surface_role_is_window(
				swm->surfaces[i]->role)) {
				swm_window_minimize(swm, swm->surfaces[i], 1);
			}
		}
		break;
	case SPROT_SHELL_ACTION_CLOSE:
		swm_window_close(swm, surface);
		break;
	case SPROT_SHELL_ACTION_QUIT:
		swm->should_quit = 1;
		break;
	default:
		return (-1);
	}
	swm_protocol_shell_changed(swm);
	return (0);
}

static int
dispatch_message(swm_state_t *swm, swm_client_t *client,
    const sprot_header_t *hdr, const void *data, size_t length, int handle)
{
	if (hdr->type != SPROT_REQ_HELLO && !client->has_hello) {
		return (-1);
	}
	switch (hdr->type) {
	case SPROT_REQ_HELLO:
		return (handle_hello(swm, client, hdr, data, length));
	case SPROT_REQ_SURFACE_CREATE:
	case SPROT_REQ_SURFACE_CREATE_SYNC:
		return (handle_surface_create(swm, client, hdr, data, length));
	case SPROT_REQ_SURFACE_CANCEL: {
		sprot_body_surface_cancel_t body;
		int i;

		if (length < sizeof(body)) {
			return (-1);
		}
		memcpy(&body, data, sizeof(body));
		for (i = 0; i < client->surface_count; i++) {
			if (client->surfaces[i]->client_handle ==
			    body.client_handle) {
				swm_surface_free(swm, client->surfaces[i]);
				break;
			}
		}
		return (0);
	}
	case SPROT_REQ_SURFACE_SET_WINDOW: {
		sprot_window_options_t options;
		swm_surface_t *surface;

		if (length < sizeof(options)) {
			return (EINVAL);
		}
		memcpy(&options, data, sizeof(options));
		surface = swm_surface_find(swm, hdr->object_id);
		if (!surface_owned(surface, client)) {
			return (EACCES);
		}
		return (swm_window_set_options(swm, surface, &options));
	}
	case SPROT_REQ_SURFACE_ACTIVATE: {
		swm_surface_t *surface;

		surface = swm_surface_find(swm, hdr->object_id);
		if (surface_owned(surface, client)) {
			swm_window_activate(swm, surface);
		}
		return (0);
	}
	case SPROT_REQ_SURFACE_ATTACH:
		return (handle_surface_attach(
		    swm, client, hdr, data, length, handle));
	case SPROT_REQ_SURFACE_COMMIT: {
		swm_surface_t *surface = swm_surface_find(swm, hdr->object_id);
		if (!surface_owned(surface, client) ||
		    (surface->buffer == NULL &&
			surface->pending_buffer == NULL)) {
			return (-1);
		}
		if (surface->pending_buffer != NULL) {
			swm_damage_surface(swm, surface);
			swm_buffer_destroy(surface->buffer);
			surface->buffer = surface->pending_buffer;
			surface->pending_buffer = NULL;
			surface->width = swm_buffer_width(surface->buffer);
			surface->height = swm_buffer_height(surface->buffer);
			surface->stride = swm_buffer_stride(surface->buffer);
			surface->buffer_size = swm_buffer_size(surface->buffer);
			surface->buffer_has_alpha = 1;
			surface->pending_damage_full = 1;
		}
		if (surface->pending_damage_full ||
		    !surface->pending_damage_valid) {
			swm_buffer_snapshot(surface->buffer);
			surface->damage_valid = 0;
		} else {
			swm_buffer_snapshot_rect(surface->buffer,
			    (uint32_t)surface->pending_damage.x,
			    (uint32_t)surface->pending_damage.y,
			    (uint32_t)surface->pending_damage.w,
			    (uint32_t)surface->pending_damage.h);
			if (surface->content_serial ==
			    surface->paint.content_serial) {
				surface->damage = surface->pending_damage;
				surface->damage_valid = 1;
			} else if (surface->damage_valid) {
				surface_damage_union(
				    &surface->damage, &surface->pending_damage);
			}
		}
		surface->pending_damage_valid = 0;
		surface->pending_damage_full = 0;
		surface->committed = 1;
		surface->has_pending = 0;
		surface->content_serial++;
		if (surface->width == surface->geometry_width &&
		    surface->height == surface->geometry_height) {
			surface->geometry_width = surface->geometry_height = 0;
		}
		return (0);
	}
	case SPROT_REQ_SURFACE_DAMAGE: {
		swm_surface_t *surface = swm_surface_find(swm, hdr->object_id);
		sprot_body_surface_damage_t body;
		swm_rect_t rect;

		if (!surface_owned(surface, client)) {
			return (-1);
		}
		if (data == NULL || length < sizeof(body)) {
			surface->pending_damage_full = 1;
			return (0);
		}
		memcpy(&body, data, sizeof(body));
		if (body.width == 0 || body.height == 0) {
			return (0);
		}
		if (body.width > (uint32_t)INT32_MAX ||
		    body.height > (uint32_t)INT32_MAX) {
			surface->pending_damage_full = 1;
			return (0);
		}
		if (body.x < 0 || body.y < 0 ||
		    body.width > (uint32_t)(INT32_MAX - body.x) ||
		    body.height > (uint32_t)(INT32_MAX - body.y)) {
			surface->pending_damage_full = 1;
			return (0);
		}
		rect.x = body.x;
		rect.y = body.y;
		rect.w = (int32_t)body.width;
		rect.h = (int32_t)body.height;
		if (surface->pending_damage_valid) {
			surface_damage_union(&surface->pending_damage, &rect);
		} else {
			surface->pending_damage = rect;
			surface->pending_damage_valid = 1;
		}
		return (0);
	}
	case SPROT_REQ_SURFACE_DESTROY: {
		swm_surface_t *surface = swm_surface_find(swm, hdr->object_id);
		if (surface_owned(surface, client)) {
			swm_surface_free(swm, surface);
		}
		return (0);
	}
	case SPROT_REQ_SURFACE_FRAME: {
		swm_surface_t *surface = swm_surface_find(swm, hdr->object_id);
		if (surface_owned(surface, client)) {
			surface->wants_frame = 1;
			surface->frame_serial = hdr->serial;
		}
		return (0);
	}
	case SPROT_REQ_SURFACE_SET_TITLE:
		return (
		    handle_surface_set_title(swm, client, hdr, data, length));
	case SPROT_REQ_SURFACE_SET_ROLE:
		return (
		    handle_surface_set_role(swm, client, hdr, data, length));
	case SPROT_REQ_SURFACE_SET_VISIBLE: {
		sprot_body_surface_set_visible_t body;
		swm_surface_t *surface;

		if (length < sizeof(body)) {
			return (-1);
		}
		memcpy(&body, data, sizeof(body));
		surface = swm_surface_find(swm, hdr->object_id);
		if (surface_owned(surface, client)) {
			surface->visible = body.visible != 0;
			swm_protocol_shell_changed(swm);
		}
		return (0);
	}
	case SPROT_REQ_SURFACE_INHIBIT_SHORTCUTS: {
		sprot_body_shortcuts_t body;
		swm_surface_t *surface;

		if (length != sizeof(body)) {
			return (-1);
		}
		memcpy(&body, data, sizeof(body));
		surface = swm_surface_find(swm, hdr->object_id);
		if (!surface_owned(surface, client)) {
			return (-1);
		}
		surface->shortcuts_inhibited = body.inhibited != 0;
		return (0);
	}
	case SPROT_REQ_SURFACE_SET_FULLSCREEN:
		return (handle_surface_set_fullscreen(
		    swm, client, hdr, data, length));
	case SPROT_REQ_SET_CURSOR: {
		swm_surface_t *surface = swm_surface_find(swm, hdr->object_id);
		if (surface_owned(surface, client) &&
		    length >= sizeof(sprot_body_set_cursor_t)) {
			sprot_body_set_cursor_t body;
			memcpy(&body, data, sizeof(body));
			swm_protocol_clear_client_cursor(swm);
			swm->current_cursor = body.cursor_type;
		}
		return (0);
	}
	case SPROT_REQ_SET_CURSOR_IMAGE:
		return (handle_cursor_image(
		    swm, client, hdr, data, length, handle));
	case SPROT_REQ_SHELL_SUBSCRIBE:
		if (!client_is_privileged(client)) {
			(void)send_error(swm, client->peer, SPROT_ERROR_ACCESS,
			    "shell access denied");
			return (-1);
		}
		if (swm->shell_client != NULL && swm->shell_client != client) {
			return (-1);
		}
		client->is_shell = 1;
		swm->shell_client = client;
		shell_reset_snapshot(swm);
		swm_protocol_shell_changed(swm);
		return (0);
	case SPROT_REQ_SHELL_ACTION:
		if (!client_is_privileged(client)) {
			return (-1);
		}
		return (handle_shell_action(swm, client, data, length));
	case SPROT_REQ_PING:
		return (swm_protocol_send_event(swm, client->peer,
		    SPROT_EVT_PONG, 0, hdr->serial, NULL, 0));
	case SPROT_REQ_KEYMAP_QUERY:
		return (length == sizeof(sprot_keymap_query_t) ? 0 : -1);
	default:
		return (-1);
	}
}

int
swm_protocol_dispatch(swm_state_t *swm)
{
	struct {
		int32_t status;
		uint32_t surface_id;
	} created;
	struct api_ipc_message reply;
	struct api_ipc_cred cred;
	sprot_header_t hdr;
	swm_client_t *client;
	sprot_body_surface_create_t create;
	sprot_keymap_query_t keymap_query;
	sprot_keymap_reply_t keymap_reply;
	uint8_t body[SPROT_MAX_MESSAGE - sizeof(sprot_header_t)];
	uint64_t peer, request_id;
	int32_t status;
	int handle, ret, i;

	if (swm == NULL) {
		errno = EINVAL;
		return (-1);
	}
	handle = -1;
	peer = 0;
	request_id = 0;
	memset(&cred, 0, sizeof(cred));
	ret = sprot_recv_request(swm->ipc, &peer, &request_id, &cred, &hdr,
	    body, sizeof(body), &handle, IPC_MSG_NONBLOCK);
	if (ret < 0) {
		if (peer != 0) {
			(void)ipcCtl(swm->ipc, IPC_CTL_DISCONNECT_PEER, &peer);
		}
		return (errno == EAGAIN ? 0 : -1);
	}
	client = find_client(swm, peer);
	if (client == NULL) {
		client = swm_protocol_alloc_client(swm, peer);
	}
	if (client == NULL) {
		if (handle >= 0) {
			(void)shmClose(handle);
		}
		(void)send_error(swm, peer, SPROT_ERROR_LIMIT, "client limit");
		(void)ipcCtl(swm->ipc, IPC_CTL_DISCONNECT_PEER, &peer);
		return (1);
	}
	if (!client->has_cred) {
		client->pid = cred.pid;
		client->uid = cred.uid;
		client->gid = cred.gid;
		client->has_cred = 1;
		client_app_id(client);
	} else if (client->pid != cred.pid || client->uid != cred.uid ||
	    client->gid != cred.gid) {
		if (handle >= 0) {
			(void)shmClose(handle);
		}
		(void)send_error(
		    swm, peer, SPROT_ERROR_ACCESS, "IPC credentials changed");
		swm_protocol_drop_client(
		    swm, client, "IPC credentials changed");
		return (1);
	}
	ret = dispatch_message(swm, client, &hdr, body, (size_t)ret, handle);
	swm_window_sync(swm);
	if (hdr.type == SPROT_REQ_KEYMAP_QUERY && ret == 0) {
		memcpy(&keymap_query, body, sizeof(keymap_query));
		swm_keyboard_snapshot(swm, &keymap_query, &keymap_reply);
		memset(&reply, 0, sizeof(reply));
		reply.peer = peer;
		reply.reply_to = request_id;
		reply.flags = IPC_MSG_REPLY | IPC_MSG_NONBLOCK;
		reply.data = &keymap_reply;
		reply.length = sizeof(keymap_reply);
		ret = ipcSend(swm->ipc, &reply) < 0 ? -1 : 0;
	}
	if (hdr.type == SPROT_REQ_SURFACE_CREATE_SYNC) {
		memset(&created, 0, sizeof(created));
		created.status = ret == 0 ? 0 : (ret > 0 ? ret : EPROTO);
		if (ret == 0) {
			memcpy(&create, body, sizeof(create));
			for (i = 0; i < client->surface_count; i++) {
				if (client->surfaces[i]->client_handle ==
				    create.client_handle) {
					created.surface_id =
					    client->surfaces[i]->id;
					break;
				}
			}
		}
		memset(&reply, 0, sizeof(reply));
		reply.peer = peer;
		reply.reply_to = request_id;
		reply.flags = IPC_MSG_REPLY | IPC_MSG_NONBLOCK;
		reply.data = &created;
		reply.length = sizeof(created);
		if (ipcSend(swm->ipc, &reply) < 0) {
			ret = -1;
		} else {
			ret = 0;
		}
	}
	if (hdr.type == SPROT_REQ_SURFACE_COMMIT ||
	    hdr.type == SPROT_REQ_SET_CURSOR_IMAGE ||
	    hdr.type == SPROT_REQ_SURFACE_SET_WINDOW ||
	    (hdr.type == SPROT_REQ_SURFACE_SET_ROLE &&
		client->version_minor >= 7)) {
		status = ret == 0 ? 0 : (ret > 0 ? ret : EPROTO);
		memset(&reply, 0, sizeof(reply));
		reply.peer = peer;
		reply.reply_to = request_id;
		reply.flags = IPC_MSG_REPLY | IPC_MSG_NONBLOCK;
		reply.data = &status;
		reply.length = sizeof(status);
		if (ipcSend(swm->ipc, &reply) < 0) {
			ret = -1;
		} else if (hdr.type == SPROT_REQ_SURFACE_SET_WINDOW ||
		    hdr.type == SPROT_REQ_SURFACE_SET_ROLE) {
			ret = 0;
		}
	}
	if (handle >= 0 && hdr.type != SPROT_REQ_SURFACE_ATTACH &&
	    hdr.type != SPROT_REQ_SET_CURSOR_IMAGE) {
		(void)shmClose(handle);
	}
	if (ret != 0) {
		(void)send_error(swm, peer, SPROT_ERROR_PROTOCOL,
		    "invalid protocol message");
		swm_protocol_drop_client(swm, client, "protocol error");
		return (1);
	}
	return (1);
}
