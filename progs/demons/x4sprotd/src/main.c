/* !DEFINES!

$define %func watch as function with args x4_daemon_t *, uint64_t, int16_t,
	uint16_t, uint32_t, uint64_t
$define %func notify as procedure with args uint32_t *
$define %func peer_close as procedure with args x4_daemon_t *, uint32_t
$define %func peer_accept as function with args x4_daemon_t *, uint32_t
$define %func peer_flush as function with args x4_peer_t *
$define %func peer_service as function with args x4_daemon_t *, uint32_t
$define %func directory_open as function with args x4_daemon_t *
$define %func directory_close as procedure with args x4_daemon_t *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal watch, notify, peer_close, peer_accept, peer_flush
$space %internal peer_service, directory_open, directory_close
$space %export main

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

#include "daemon.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
watch(x4_daemon_t *daemon, uint64_t ident, int16_t filter, uint16_t flags,
    uint32_t fflags, uint64_t data)
{
	struct kevent change, receipt;
	int result;

	memset(&change, 0, sizeof(change));
	memset(&receipt, 0, sizeof(receipt));
	change.ident = ident;
	change.filter = filter;
	change.flags = flags | EV_RECEIPT;
	change.fflags = fflags;
	change.udata = data;
	result = eventWait(daemon->queue, &change, 1, &receipt, 1, 0);
	if (result < 0) {
		return (-1);
	}
	return ((receipt.flags & EV_ERROR) && receipt.data != 0 ? -1 : 0);
}

static void
notify(uint32_t *word)
{
	(void)futexWake((uint64_t)(uintptr_t)word, UINT32_MAX);
}

static void
peer_close(x4_daemon_t *daemon, uint32_t index)
{
	x4_peer_t *peer;
	x4_offer_t *offer;

	peer = &daemon->peers[index];
	offer = &daemon->directory->offers[index];
	x4X11Close(peer);
	x4FontsClose(peer);
	x4InputClose(peer);
	if (peer->sprot != NULL) {
		(void)watch(daemon,
		    (uint64_t)sprot_connection_endpoint(peer->sprot),
		    EVFILT_IPC, EV_DELETE, 0, 0);
		x4DrawablesClose(peer);
		sprot_disconnect(peer->sprot);
	}
	x4CursorsClose(peer);
	if (peer->channel != NULL) {
		__atomic_store_n(&offer->state, X4_SLOT_CLOSING,
		    __ATOMIC_RELEASE);
		__atomic_fetch_add(&peer->channel->responses.changed, 1,
		    __ATOMIC_RELEASE);
		notify(&peer->channel->responses.changed);
		notify(&peer->channel->requests.changed);
		(void)memUnmap(peer->channel, sizeof(*peer->channel));
	}
	if (peer->memory >= 0) {
		(void)shmCtl(peer->memory, SHM_CTL_RMID, NULL);
		(void)shmClose(peer->memory);
	}
	if (peer->process >= 0) {
		(void)watch(daemon, peer->pid, EVFILT_PROC, EV_DELETE, 0, 0);
		(void)procClose(peer->process);
	}
	memset(peer, 0, sizeof(*peer));
	peer->daemon = daemon;
	peer->memory = peer->process = -1;
	offer->key = offer->error = 0;
	offer->cookie = 0;
	/* Release both ownership fields together before the next claimant. */
	__atomic_store_n(&offer->owner, 0, __ATOMIC_RELEASE);
}

static int
peer_accept(x4_daemon_t *daemon, uint32_t index)
{
	struct api_entity_stat identity;
	x4_peer_t *peer;
	x4_offer_t *offer;
	uint32_t state, expected;
	int error;

	peer = &daemon->peers[index];
	offer = &daemon->directory->offers[index];
	state = __atomic_load_n(&offer->state, __ATOMIC_ACQUIRE);
	if (peer->process < 0) {
		peer->pid = offer->pid;
		peer->process = procOpen(peer->pid);
		memset(&identity, 0, sizeof(identity));
		if (peer->process < 0 || entityCtl(peer->process,
		    ENTITY_CTL_GET_INFO, &identity) != 0 ||
		    identity.euid != daemon->uid ||
		    watch(daemon, peer->pid, EVFILT_PROC,
		    EV_ADD | EV_ONESHOT, NOTE_EXIT, index + 1) != 0) {
			peer_close(daemon, index);
			return (-1);
		}
	}
	if (state != X4_SLOT_OFFERED) {
		return (0);
	}
	error = EPROTO;
	if (shmGet(offer->key, sizeof(*peer->channel), 0600,
	    &peer->memory) != 0) {
		goto failed;
	}
	peer->channel = shmMap(peer->memory, NULL, sizeof(*peer->channel),
	    API_MAP_READ | API_MAP_WRITE, API_MAP_SHARED);
	if (peer->channel == NULL ||
	    peer->channel->magic != X4_PROTOCOL_MAGIC ||
	    peer->channel->version != X4_PROTOCOL_VERSION ||
	    peer->channel->size != sizeof(*peer->channel) ||
	    peer->channel->cookie != offer->cookie) {
		goto failed;
	}
	peer->sprot = sprot_connect(NULL);
	if (peer->sprot == NULL) {
		error = EIO;
		goto failed;
	}
	if (watch(daemon, (uint64_t)sprot_connection_endpoint(peer->sprot),
	    EVFILT_IPC, EV_ADD | EV_CLEAR,
	    NOTE_IPC_READ | NOTE_IPC_HUP, index + 1) != 0) {
		error = EIO;
		goto failed;
	}
	(void)shmCtl(peer->memory, SHM_CTL_RMID, NULL);
	expected = X4_SLOT_OFFERED;
	if (!__atomic_compare_exchange_n(&offer->state, &expected,
	    X4_SLOT_CONNECTED, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
		peer_close(daemon, index);
		return (-1);
	}
	__atomic_fetch_add(&peer->channel->responses.changed, 1,
	    __ATOMIC_RELEASE);
	notify(&peer->channel->responses.changed);
	return (0);

failed:
	offer->error = (uint32_t)error;
	expected = X4_SLOT_OFFERED;
	if (!__atomic_compare_exchange_n(&offer->state, &expected,
	    X4_SLOT_FAILED, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
		peer_close(daemon, index);
		return (-1);
	}
	if (peer->channel != NULL) {
		__atomic_fetch_add(&peer->channel->responses.changed, 1,
		    __ATOMIC_RELEASE);
		notify(&peer->channel->responses.changed);
	}
	return (-1);
}

static int
peer_flush(x4_peer_t *peer)
{
	int result;

	if (!peer->has_pending) {
		return (1);
	}
	result = x4RingWrite(&peer->channel->responses, &peer->pending);
	if (result > 0) {
		peer->has_pending = 0;
		notify(&peer->channel->responses.changed);
	}
	return (result);
}

static int
peer_service(x4_daemon_t *daemon, uint32_t index)
{
	x4_packet_t request;
	sprot_event_t event;
	x4_peer_t *peer;
	x4_offer_t *offer;
	uint32_t state, budget;
	int result;

	peer = &daemon->peers[index];
	offer = &daemon->directory->offers[index];
	state = __atomic_load_n(&offer->state, __ATOMIC_ACQUIRE);
	if (state == X4_SLOT_CLOSING) {
		peer_close(daemon, index);
		return (0);
	}
	if (state == X4_SLOT_FREE || state == X4_SLOT_FAILED) {
		if (state == X4_SLOT_FAILED && peer->process >= 0) {
			peer_close(daemon, index);
		}
		return (0);
	}
	if (state == X4_SLOT_CLAIMED || state == X4_SLOT_OFFERED) {
		(void)peer_accept(daemon, index);
		return (0);
	}
	if (peer->channel == NULL || peer->sprot == NULL) {
		offer->error = EPROTO;
		__atomic_store_n(&offer->state, X4_SLOT_FAILED, __ATOMIC_RELEASE);
		return (0);
	}
	/* One ring-capacity share per pass gives other peers and input a turn. */
	budget = X4_RING_BYTES / sizeof(x4_packet_t);
	while (budget-- != 0) {
		result = peer_flush(peer);
		if (result == 0) {
			return (0);
		}
		if (result < 0) {
			goto failed;
		}
		result = x4RingRead(&peer->channel->requests, &request);
		if (result < 0) {
			goto failed;
		}
		if (result == 0) {
			break;
		}
		notify(&peer->channel->requests.changed);
		if (request.kind != X4_PACKET_REQUEST) {
			goto failed;
		}
		x4Dispatch(peer, &request, &peer->pending);
		peer->has_pending = 1;
	}
	result = peer_flush(peer);
	if (result < 0) {
		goto failed;
	}
	if (result == 0) {
		return (0);
	}
	budget = X4_RING_BYTES / sizeof(x4_packet_t);
	while (budget-- != 0 && x4X11NextEvent(peer, &peer->pending)) {
		peer->has_pending = 1;
		result = peer_flush(peer);
		if (result <= 0) {
			return (0);
		}
	}
	budget = X4_RING_BYTES / sizeof(x4_packet_t);
	while (budget-- != 0 &&
	    x4RingSpace(&peer->channel->responses) >= sizeof(x4_packet_t)) {
		result = sprot_poll_event(peer->sprot, &event, 0);
		if (result < 0 ||
		    (result > 0 && event.kind == SPROT_EVENT_DISCONNECT)) {
			goto failed;
		}
		if (result == 0) {
			break;
		}
		event.object_id = x4SurfaceObject(peer, event.object_id);
		if (event.kind == SPROT_EVENT_POINTER_ENTER) {
			peer->hover = event.object_id;
			x4CursorApply(peer, event.object_id);
		} else if (event.kind == SPROT_EVENT_POINTER_LEAVE) {
			peer->hover = 0;
		}
		if (event.kind == SPROT_EVENT_SURFACE_CONFIGURE) {
			x4_drawable_t *window;

			window = x4DrawableFind(peer, event.object_id);
			if (window == NULL || event.u.configure.width <= 2 * window->border ||
			    event.u.configure.height <= 2 * window->border) {
				goto failed;
			}
			event.u.configure.width -= 2 * window->border;
			event.u.configure.height -= 2 * window->border;
			if (x4WindowConfigure(peer, event.object_id,
			    event.u.configure.width, event.u.configure.height) != 0) {
				goto failed;
			}
		}
		memset(&peer->pending, 0, sizeof(peer->pending));
		peer->pending.length = X4_PACKET_HEADER + sizeof(event);
		peer->pending.kind = X4_PACKET_EVENT;
		peer->pending.opcode = X4_OP_EVENT;
		peer->pending.object = event.object_id;
		peer->pending.serial = event.serial;
		memcpy(peer->pending.data, &event, sizeof(event));
		peer->has_pending = 1;
		if (event.kind == SPROT_EVENT_SURFACE_DESTROYED) {
			x4DrawableRetire(peer, event.object_id);
		}
		result = peer_flush(peer);
		if (result <= 0) {
			return (0);
		}
	}
	return (x4RingSpace(&peer->channel->responses) >= sizeof(x4_packet_t) &&
	    (x4X11HasEvents(peer) ||
	    __atomic_load_n(&peer->channel->requests.read, __ATOMIC_ACQUIRE) !=
	    __atomic_load_n(&peer->channel->requests.write, __ATOMIC_ACQUIRE)));

failed:
	offer->error = EPROTO;
	__atomic_store_n(&offer->state, X4_SLOT_FAILED, __ATOMIC_RELEASE);
	__atomic_fetch_add(&peer->channel->responses.changed, 1,
	    __ATOMIC_RELEASE);
	notify(&peer->channel->responses.changed);
	notify(&peer->channel->requests.changed);
	return (0);
}

static int
directory_open(x4_daemon_t *daemon)
{
	struct api_entity_stat identity, old_identity;
	x4_directory_t *old;
	uint32_t key;
	int process, old_process, old_memory, result;

	process = procOpen((uint32_t)procGetpid());
	memset(&identity, 0, sizeof(identity));
	if (process < 0 ||
	    entityCtl(process, ENTITY_CTL_GET_INFO, &identity) != 0) {
		if (process >= 0) {
			(void)procClose(process);
		}
		return (-1);
	}
	(void)procClose(process);
	daemon->uid = identity.euid;
	key = x4DirectoryKey(daemon->uid);
	result = shmGet(key, sizeof(*daemon->directory),
	    SHM_CREAT | SHM_EXCL | 0600, &daemon->memory);
	if (result != 0) {
		old_memory = -1;
		if (shmGet(key, sizeof(*old), 0600, &old_memory) != 0) {
			return (-1);
		}
		old = shmMap(old_memory, NULL, sizeof(*old),
		    API_MAP_READ | API_MAP_WRITE, API_MAP_SHARED);
		if (old == NULL) {
			(void)shmClose(old_memory);
			return (-1);
		}
		if (old->magic != X4_PROTOCOL_MAGIC ||
		    old->version != X4_PROTOCOL_VERSION ||
		    old->size != sizeof(*old) || old->uid != daemon->uid) {
			(void)memUnmap(old, sizeof(*old));
			(void)shmClose(old_memory);
			errno = EEXIST;
			return (-1);
		}
		old_process = procOpen(old->server_pid);
		memset(&old_identity, 0, sizeof(old_identity));
		if (old_process >= 0 &&
		    entityCtl(old_process, ENTITY_CTL_GET_INFO,
		    &old_identity) == 0 &&
		    old_identity.id == old->server_entity) {
			(void)procClose(old_process);
			(void)memUnmap(old, sizeof(*old));
			(void)shmClose(old_memory);
			errno = EEXIST;
			return (-1);
		}
		if (old_process >= 0) {
			(void)procClose(old_process);
		}
		__atomic_store_n(&old->ready, 0, __ATOMIC_RELEASE);
		(void)shmCtl(old_memory, SHM_CTL_RMID, NULL);
		(void)memUnmap(old, sizeof(*old));
		(void)shmClose(old_memory);
		if (shmGet(key, sizeof(*daemon->directory),
		    SHM_CREAT | SHM_EXCL | 0600, &daemon->memory) != 0) {
			return (-1);
		}
	}
	daemon->directory = shmMap(daemon->memory, NULL,
	    sizeof(*daemon->directory), API_MAP_READ | API_MAP_WRITE,
	    API_MAP_SHARED);
	if (daemon->directory == NULL) {
		return (-1);
	}
	memset(daemon->directory, 0, sizeof(*daemon->directory));
	daemon->directory->magic = X4_PROTOCOL_MAGIC;
	daemon->directory->version = X4_PROTOCOL_VERSION;
	daemon->directory->size = sizeof(*daemon->directory);
	daemon->directory->uid = daemon->uid;
	daemon->directory->server_pid = (uint32_t)procGetpid();
	daemon->directory->server_entity = identity.id;
	return (0);
}

static void
directory_close(x4_daemon_t *daemon)
{
	uint32_t index;

	if (daemon->directory != NULL) {
		__atomic_store_n(&daemon->directory->ready, 0, __ATOMIC_RELEASE);
		for (index = 0; index < X4_CLIENT_SLOTS; index++) {
			peer_close(daemon, index);
		}
		(void)eventClose(daemon->queue);
		(void)memUnmap(daemon->directory, sizeof(*daemon->directory));
		daemon->directory = NULL;
	}
	if (daemon->memory >= 0) {
		(void)shmCtl(daemon->memory, SHM_CTL_RMID, NULL);
		(void)shmClose(daemon->memory);
	}
}

int
main(int argc, char **argv, char **envp)
{
	struct kevent events[32];
	x4_daemon_t *daemon;
	uint32_t index;
	int result, count, remaining;

	(void)argc;
	(void)argv;
	(void)envp;
	daemon = calloc(1, sizeof(*daemon));
	if (daemon == NULL) {
		return (1);
	}
	daemon->memory = daemon->queue = -1;
	for (index = 0; index < X4_CLIENT_SLOTS; index++) {
		daemon->peers[index].memory = daemon->peers[index].process = -1;
		daemon->peers[index].daemon = daemon;
	}
	result = 1;
	if (directory_open(daemon) != 0) {
		fprintf(stderr, "x4sprotd: discovery: %s\n", strerror(errno));
		goto done;
	}
	daemon->queue = eventKqueue();
	if (daemon->queue < 0 || watch(daemon,
	    (uint64_t)(uintptr_t)&daemon->directory->changed,
	    EVFILT_FUTEX, EV_ADD | EV_CLEAR, 0, 0) != 0) {
		fprintf(stderr, "x4sprotd: SHM notification setup failed\n");
		goto done;
	}
	__atomic_store_n(&daemon->directory->ready, 1, __ATOMIC_RELEASE);
	for (;;) {
		remaining = 0;
		for (index = 0; index < X4_CLIENT_SLOTS; index++) {
			remaining |= peer_service(daemon, index);
		}
		count = eventWait(daemon->queue, NULL, 0, events, 32,
		    remaining ? 0 : -1);
		if (count < 0) {
			break;
		}
		for (index = 0; index < (uint32_t)count; index++) {
			if (events[index].filter == EVFILT_PROC &&
			    events[index].udata > 0 &&
			    events[index].udata <= X4_CLIENT_SLOTS &&
			    events[index].ident == daemon->peers[
			    events[index].udata - 1].pid) {
				peer_close(daemon, (uint32_t)events[index].udata - 1);
			}
		}
	}

done:
	directory_close(daemon);
	x4AtomsClose();
	x4X11GlobalClose();
	free(daemon);
	return (result);
}
