/* !DEFINES!

$define %type x4_connection as shared mappings, owner identity and queue locks
$define %func wake_word as procedure with args uint32_t *
$define %func wait_word as function with args x4_connection_t *, uint32_t *,
	uint32_t
$define %func x4ServerAlive as function with args const x4_connection_t *
$define %func x4ConnectionNumber as function with args const x4_connection_t *
$define %func x4ResourceBase as function with args const x4_connection_t *
$define %func x4InputSequence as function with args const x4_connection_t *
$define %func x4WaitInput as function with args x4_connection_t *, uint32_t
$define %func x4SignalInput as procedure with args x4_connection_t *
$define %func receive_ready as function with args x4_connection_t *,
	x4_packet_t *
$define %func x4Connect as function with args void
$define %func x4Disconnect as procedure with args x4_connection_t *
$define %func x4Shutdown as procedure with args x4_connection_t *
$define %func x4Send as function with args x4_connection_t *, const x4_packet_t
	*
$define %func x4Receive as function with args x4_connection_t *, x4_packet_t *,
	int

*/

/* !SPACE!

$space %internal wake_word, wait_word
$space %internal receive_ready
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

#include <x4sprot/client.h>

#include <sys/ipc.h>
#include <sys/random.h>
#include <sys/shm.h>
#include <sys/syscall.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

struct x4_connection {
	x4_directory_t *directory;
	x4_channel_t *channel;
	pthread_mutex_t send_lock, receive_lock;
	uint64_t server_entity;
	uint64_t cookie;
	uint32_t slot, pid;
	int shmid, descriptor;
};

static void
wake_word(uint32_t *word)
{
	__atomic_fetch_add(word, 1, __ATOMIC_RELEASE);
	(void)syscall(SYS_futex, word, 1, 0x7fffffff, NULL, NULL, 0);
}

int
x4ServerAlive(const x4_connection_t *connection)
{
	const x4_directory_t *directory;

	if (connection == NULL || connection->pid != (uint32_t)getpid()) {
		return (0);
	}
	directory = connection->directory;
	if (__atomic_load_n(&directory->ready, __ATOMIC_ACQUIRE) != 1 ||
	    __atomic_load_n(&directory->server_entity, __ATOMIC_ACQUIRE) !=
	    connection->server_entity) {
		return (0);
	}
	if (connection->slot < X4_CLIENT_SLOTS) {
		uint64_t owner;

		owner = __atomic_load_n(
		    &directory->offers[connection->slot].owner, __ATOMIC_ACQUIRE);
		if ((uint32_t)(owner >> 32) != connection->pid ||
		    ((uint32_t)owner != X4_SLOT_OFFERED &&
		    (uint32_t)owner != X4_SLOT_CONNECTED) ||
		    __atomic_load_n(&directory->offers[connection->slot].cookie,
		    __ATOMIC_ACQUIRE) != connection->cookie) {
			return (0);
		}
	}
	return (kill((pid_t)directory->server_pid, 0) == 0 || errno == EPERM);
}

static int
wait_word(x4_connection_t *connection, uint32_t *word, uint32_t expected)
{
	struct timespec interval;
	long result;

	if (!x4ServerAlive(connection)) {
		errno = EPIPE;
		return (-1);
	}
	interval.tv_sec = 1;
	interval.tv_nsec = 0;
	result = syscall(SYS_futex, word, 0, expected, &interval, NULL, 0);
	if (result >= 0 || errno == EAGAIN || errno == ETIMEDOUT ||
	    errno == EINTR) {
		return (0);
	}
	return (-1);
}

x4_connection_t *
x4Connect(void)
{
	x4_connection_t *connection;
	x4_directory_t *directory;
	x4_channel_t *channel;
	x4_offer_t *offer;
	uint64_t cookie, owner;
	uint32_t key, expected, sequence, index;
	int directory_id, channel_id, attempts, error, claimed;

	directory_id = shmget((key_t)x4DirectoryKey((uint32_t)geteuid()),
	    sizeof(*directory), 0600);
	if (directory_id < 0) {
		return (NULL);
	}
	directory = shmat(directory_id, NULL, 0);
	if (directory == (void *)-1) {
		return (NULL);
	}
	if (__atomic_load_n(&directory->ready, __ATOMIC_ACQUIRE) != 1 ||
	    directory->magic != X4_PROTOCOL_MAGIC ||
	    directory->version != X4_PROTOCOL_VERSION ||
	    directory->size != sizeof(*directory) ||
	    directory->uid != (uint32_t)geteuid()) {
		(void)shmdt(directory);
		errno = EPROTO;
		return (NULL);
	}
	connection = calloc(1, sizeof(*connection));
	if (connection == NULL) {
		(void)shmdt(directory);
		return (NULL);
	}
	connection->directory = directory;
	connection->pid = (uint32_t)getpid();
	connection->server_entity = directory->server_entity;
	connection->shmid = -1;
	connection->descriptor = -1;
	connection->slot = X4_CLIENT_SLOTS;
	error = pthread_mutex_init(&connection->send_lock, NULL);
	if (error == 0) {
		error = pthread_mutex_init(&connection->receive_lock, NULL);
		if (error != 0) {
			(void)pthread_mutex_destroy(&connection->send_lock);
		}
	}
	if (error != 0) {
		(void)shmdt(directory);
		free(connection);
		errno = error;
		return (NULL);
	}
	if (getrandom(&cookie, sizeof(cookie), 0) != sizeof(cookie)) {
		x4Disconnect(connection);
		return (NULL);
	}
	connection->cookie = cookie;
	channel_id = -1;
	for (attempts = 0; attempts < 64; attempts++) {
		if (getrandom(&key, sizeof(key), 0) != sizeof(key)) {
			break;
		}
		key &= 0x7fffffffu;
		if (key == 0) {
			continue;
		}
		channel_id = shmget((key_t)key, sizeof(*channel),
		    IPC_CREAT | IPC_EXCL | 0600);
		if (channel_id >= 0 || errno != EEXIST) {
			break;
		}
	}
	if (channel_id < 0) {
		x4Disconnect(connection);
		return (NULL);
	}
	connection->shmid = channel_id;
	channel = shmat(channel_id, NULL, 0);
	if (channel == (void *)-1) {
		x4Disconnect(connection);
		return (NULL);
	}
	connection->channel = channel;
	memset(channel, 0, sizeof(*channel));
	channel->magic = X4_PROTOCOL_MAGIC;
	channel->version = X4_PROTOCOL_VERSION;
	channel->size = sizeof(*channel);
	channel->cookie = cookie;
	connection->descriptor = (int)syscall(SYS_futex,
	    &channel->responses.changed, 2, 0, NULL, NULL, 0);
	if (connection->descriptor < 0 ||
	    fcntl(connection->descriptor, F_SETFD, FD_CLOEXEC) != 0 ||
	    fcntl(connection->descriptor, F_SETFL, O_NONBLOCK) != 0) {
		x4Disconnect(connection);
		return (NULL);
	}
	claimed = 0;
	for (index = 0; index < X4_CLIENT_SLOTS; index++) {
		owner = 0;
		offer = &directory->offers[index];
		if (__atomic_compare_exchange_n(&offer->owner, &owner,
		    ((uint64_t)connection->pid << 32) | X4_SLOT_CLAIMED,
		    0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
			connection->slot = index;
			claimed = 1;
			break;
		}
	}
	if (!claimed) {
		x4Disconnect(connection);
		errno = EMFILE;
		return (NULL);
	}
	offer->key = key;
	offer->cookie = cookie;
	offer->error = 0;
	__atomic_store_n(&offer->state, X4_SLOT_OFFERED, __ATOMIC_RELEASE);
	wake_word(&directory->changed);
	for (;;) {
		sequence = __atomic_load_n(&channel->responses.changed,
		    __ATOMIC_ACQUIRE);
		expected = __atomic_load_n(&offer->state, __ATOMIC_ACQUIRE);
		if (expected == X4_SLOT_CONNECTED) {
			break;
		}
		if (expected != X4_SLOT_OFFERED ||
		    wait_word(connection, &channel->responses.changed,
		    sequence) != 0) {
			error = expected == X4_SLOT_FAILED ?
			    (int)offer->error : EPIPE;
			x4Disconnect(connection);
			errno = error;
			return (NULL);
		}
	}
	/* Both mappings now retain the segment independently of its name. */
	(void)shmctl(channel_id, IPC_RMID, NULL);
	return (connection);
}

void
x4Shutdown(x4_connection_t *connection)
{
	x4_offer_t *offer;
	uint64_t owner, closing;

	if (connection == NULL || connection->pid != (uint32_t)getpid()) {
		return;
	}
	if (connection->slot < X4_CLIENT_SLOTS) {
		offer = &connection->directory->offers[connection->slot];
		owner = __atomic_load_n(&offer->owner, __ATOMIC_ACQUIRE);
		closing = ((uint64_t)connection->pid << 32) | X4_SLOT_CLOSING;
		if ((uint32_t)(owner >> 32) == connection->pid &&
		    (uint32_t)owner != X4_SLOT_FREE &&
		    offer->cookie == connection->cookie &&
		    __atomic_compare_exchange_n(&offer->owner, &owner, closing,
		    0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
			wake_word(&connection->directory->changed);
		}
	}
	if (connection->channel != NULL) {
		wake_word(&connection->channel->responses.changed);
		wake_word(&connection->channel->requests.changed);
	}
}

void
x4Disconnect(x4_connection_t *connection)
{
	int saved_error;

	if (connection == NULL) {
		return;
	}
	saved_error = errno;
	/* A forked child releases only its inherited mapping, not the session. */
	x4Shutdown(connection);
	if (connection->descriptor >= 0) {
		(void)close(connection->descriptor);
	}
	if (connection->channel != NULL) {
		(void)shmdt(connection->channel);
	}
	if (connection->shmid >= 0 && connection->pid == (uint32_t)getpid()) {
		(void)shmctl(connection->shmid, IPC_RMID, NULL);
	}
	(void)shmdt(connection->directory);
	(void)pthread_mutex_destroy(&connection->receive_lock);
	(void)pthread_mutex_destroy(&connection->send_lock);
	free(connection);
	errno = saved_error;
}

int
x4Send(x4_connection_t *connection, const x4_packet_t *packet)
{
	uint32_t sequence;
	int result, error;

	if (packet == NULL || !x4ServerAlive(connection) ||
	    packet->kind != X4_PACKET_REQUEST) {
		errno = EINVAL;
		return (-1);
	}
	error = pthread_mutex_lock(&connection->send_lock);
	if (error != 0) {
		errno = error;
		return (-1);
	}
	for (;;) {
		sequence = __atomic_load_n(
		    &connection->channel->requests.changed, __ATOMIC_ACQUIRE);
		result = x4RingWrite(&connection->channel->requests, packet);
		if (result != 0) {
			break;
		}
		wake_word(&connection->directory->changed);
		if (wait_word(connection, &connection->channel->requests.changed,
		    sequence) != 0) {
			result = -1;
			break;
		}
	}
	if (result > 0) {
		wake_word(&connection->directory->changed);
	} else if (result < 0) {
		errno = EPROTO;
	}
	(void)pthread_mutex_unlock(&connection->send_lock);
	return (result > 0 ? 0 : -1);
}

int
x4ConnectionNumber(const x4_connection_t *connection)
{
	return (connection != NULL ? connection->descriptor : -1);
}

uint32_t
x4ResourceBase(const x4_connection_t *connection)
{
	return (0x80000000u | (connection->slot << 24));
}

uint32_t
x4InputSequence(const x4_connection_t *connection)
{
	return (__atomic_load_n(&connection->channel->responses.changed,
	    __ATOMIC_ACQUIRE));
}

int
x4WaitInput(x4_connection_t *connection, uint32_t sequence)
{
	if (__atomic_load_n(&connection->channel->responses.read,
	    __ATOMIC_ACQUIRE) !=
	    __atomic_load_n(&connection->channel->responses.write,
	    __ATOMIC_ACQUIRE)) {
		return (0);
	}
	return (wait_word(connection, &connection->channel->responses.changed,
	    sequence));
}

void
x4SignalInput(x4_connection_t *connection)
{
	wake_word(&connection->channel->responses.changed);
}

static int
receive_ready(x4_connection_t *connection, x4_packet_t *packet)
{
	uint64_t notification;
	ssize_t count;
	int result;

	result = x4RingRead(&connection->channel->responses, packet);
	if (result != 0) {
		if (result < 0) {
			errno = EPROTO;
		}
		return (result);
	}
	for (;;) {
		count = read(connection->descriptor, &notification,
		    sizeof(notification));
		if (count == sizeof(notification) || (count < 0 && errno == EINTR)) {
			continue;
		}
		if (count < 0 && errno == EAGAIN) {
			break;
		}
		return (-1);
	}
	result = x4RingRead(&connection->channel->responses, packet);
	if (result > 0) {
		notification = 1;
		do {
			count = write(connection->descriptor, &notification,
			    sizeof(notification));
		} while (count < 0 && errno == EINTR);
		if (count != sizeof(notification)) {
			return (-1);
		}
	} else if (result < 0) {
		errno = EPROTO;
	}
	return (result);
}

int
x4Receive(x4_connection_t *connection, x4_packet_t *packet, int block)
{
	struct pollfd ready;
	int result, error;

	if (packet == NULL || !x4ServerAlive(connection)) {
		errno = EPIPE;
		return (-1);
	}
	error = pthread_mutex_lock(&connection->receive_lock);
	if (error != 0) {
		errno = error;
		return (-1);
	}
	memset(&ready, 0, sizeof(ready));
	ready.fd = connection->descriptor;
	ready.events = POLLIN;
	for (;;) {
		if (!x4ServerAlive(connection)) {
			errno = EPIPE;
			result = -1;
			break;
		}
		result = receive_ready(connection, packet);
		if (result != 0 || !block) {
			break;
		}
		result = poll(&ready, 1, 1000);
		if (result < 0 && errno != EINTR) {
			result = -1;
			break;
		}
	}
	if (result > 0) {
		wake_word(&connection->directory->changed);
	}
	(void)pthread_mutex_unlock(&connection->receive_lock);
	return (result);
}
