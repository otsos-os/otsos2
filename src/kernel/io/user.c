/* !DEFINES!

$define %type io_control_reply_t as typed-control transport completion

$define %func io_user_buffer as function with args void *buffer, u64 count, int
	write
$define %func io_user_control as function with args struct process *proc,
	entity_id_t id, u32 access, u64 command, void *argument, u64 supplied,
	u32 flags, s64 timeout_ms, io_control_reply_t *reply
$define %func io_handle_control_body as function with args struct process *proc,
	int handle, u64 command, void *user_argument
$define %func io_user_transfer_body as function with args io_request_t *request,
	int handle, void *user_buffer, io_transfer_fn transfer, void *context
$define %func io_user_vector as function with args io_request_t *request, int
	handle, const struct api_io_vector *user_vectors, u32 vector_count,
	io_transfer_fn transfer, void *context
$define %func api_io_request_body as function with args struct api_io_request
	*user_request
$define %func api_io_standard_body as function with args struct api_io_standard
	*user_standard
$define %func io_handle_control as function with args struct process *proc, int
	handle, u64 command, void *user_argument
$define %func io_user_transfer as function with args struct process *proc, int
	handle, u32 operation, void *user_buffer, u32 count
$define %func io_user_entity_transfer as function with args entity_id_t id, u32
	access, void *user_buffer, u64 count, u32 operation, u32 flags, const
	volatile u32 *closed
$define %func io_user_callback_transfer as function with args io_request_t
	*request, void *user_buffer, io_transfer_fn transfer, void *context
$define %func io_user_callback_vector as function with args io_request_t
	*request, const struct api_io_vector *user_vectors, u32 vector_count,
	io_transfer_fn transfer, void *context
$define %func api_io_request as function with args struct api_io_request
	*user_request
$define %func api_io_standard as function with args struct api_io_standard
	*user_standard

*/

/* !SPACE!

$space %internal io_user_buffer
$space %internal io_user_control
$space %internal io_handle_control_body
$space %internal io_user_transfer_body
$space %internal io_user_vector
$space %internal api_io_request_body
$space %internal api_io_standard_body
$space %export io_handle_control
$space %export io_user_transfer
$space %export io_user_entity_transfer
$space %export io_user_callback_transfer
$space %export io_user_callback_vector
$space %export api_io_request
$space %export api_io_standard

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

#include <kernel/api/errno.h>
#include <kernel/io/io.h>
#include <kernel/process.h>
#include <kernel/useraddr.h>
#include <mlibc/mlibc.h>
#include <mm/kmem.h>

typedef struct io_control_reply {
	struct api_io_request *user;
	struct api_io_request *args;
	int status, done;
} io_control_reply_t;

static int
io_user_buffer(void *buffer, u64 count, int write)
{
	if (count == 0) {
		return (0);
	}
	/* copyin validates inputs; prefault outputs before provider effects. */
	if (buffer == NULL || !is_user_address(buffer, count) ||
	    (write && !user_range_fault_in(buffer, count, 1))) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
}

/* The caller pins id for the entire control, including commit callbacks. */
static s64
io_user_control(struct process *proc, entity_id_t id, u32 access, u64 command,
	void *argument, u64 supplied, u32 flags, s64 timeout_ms,
	io_control_reply_t *reply)
{
	io_request_t request;
	const io_provider_t *provider;
	void *buffer;
	s64 result;
	u32 bytes, direction;
	int error, active, committed;

	provider = io_provider_get(entity_arch(id));
	if (provider == NULL || provider->control_size == NULL) {
		return (-API_ERR_NOT_SUPPORTED);
	}
	direction = 0;
	bytes = provider->control_size(id, command, &direction);
	if (bytes == IO_CONTROL_UNSUPPORTED || supplied != bytes ||
		(direction & ~(IO_CONTROL_IN | IO_CONTROL_OUT)) != 0) {
		return (bytes == IO_CONTROL_UNSUPPORTED ? -API_ERR_NOT_SUPPORTED
							: -API_ERR_BAD_VALUE);
	}
	error = io_user_buffer(argument, bytes,
		(direction & IO_CONTROL_OUT) != 0);
	if (error != 0) {
		return (error);
	}
	buffer = bytes != 0 ? kmem_alloc(bytes) : NULL;
	if (bytes != 0 && buffer == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	if (bytes != 0) {
		if ((direction & IO_CONTROL_IN) != 0) {
			if (copyin(argument, buffer, bytes) != 0) {
				kmem_free(buffer);
				return (-API_ERR_BAD_ADDR);
			}
		} else {
			memset(buffer, 0, bytes);
		}
	}
	error = io_request_init(&request, IO_OP_CONTROL, buffer, bytes, flags,
		timeout_ms);
	active = 0;
	if (error == 0) {
		request.owner = proc;
		request.access = access;
		request.command = command;
		error = io_request_begin(&request);
		if (error == 0) {
			active = 1;
			result = io_entity_request(id, &request);
			if (result >= 0) {
				committed = 1;
				if ((direction & IO_CONTROL_OUT) != 0) {
					error = io_request_check(&request);
					if (error == 0) {
						error = io_user_buffer(argument,
							bytes, 1);
					}
					if (error == 0 && bytes != 0) {
						if (copyout(buffer, argument, bytes) != 0) {
							error = -API_ERR_BAD_ADDR;
						}
					}
					if (error != 0) {
						result = error;
						committed = 0;
					}
				}
				if (reply != NULL) {
					reply->args->result = result;
					error = io_user_buffer(reply->user,
						sizeof(*reply->args), 1);
					if (error == 0 && copyout(reply->args,
					    reply->user, sizeof(*reply->args)) != 0) {
						error = -API_ERR_BAD_ADDR;
					}
					reply->status = error;
					reply->done = 1;
					if (error != 0) {
						result = error;
						committed = 0;
					}
				}
				if (provider->control_complete != NULL) {
					provider->control_complete(id, &request,
						committed);
				}
			}
		} else {
			result = error;
		}
	} else {
		result = error;
	}
	kmem_free(buffer);
	if (active) {
		request.buffer = NULL;
		io_request_end(&request);
	}
	return (result);
}

static int
io_handle_control_body(struct process *proc, int handle, u64 command,
	void *user_argument)
{
	const io_provider_t *provider;
	const entity_io_ops_t *legacy;
	entity_id_t id;
	u32 access, bytes, direction;
	int error;

	error = entity_handle_pin(proc, handle, &id, &access);
	if (error != 0) {
		return (error);
	}
	provider = io_provider_get(entity_arch(id));
	if (provider != NULL && provider->control_size != NULL) {
		direction = 0;
		bytes = provider->control_size(id, command, &direction);
		if (bytes == IO_CONTROL_UNSUPPORTED) {
			entity_release(id);
			return (-API_ERR_NOT_SUPPORTED);
		}
		error = (int)io_user_control(proc, id, access, command,
		    user_argument, bytes, 0, -1, NULL);
		entity_release(id);
		return (error);
	}
	/* Legacy ioctl adapters retain their existing user-pointer ABI. */
	legacy = entity_arch_io_get(entity_arch(id));
	error = legacy != NULL && legacy->ioctl != NULL
			? legacy->ioctl(id, command, user_argument)
			: -API_ERR_NOT_SUPPORTED;
	entity_release(id);
	return (error);
}

static s64
io_user_transfer_body(io_request_t *request, int handle, void *user_buffer,
	io_transfer_fn transfer, void *context)
{
	void *buffer;
	u64 bytes;
	s64 result;
	int error, reading;

	if (request->operation != IO_OP_READ &&
		request->operation != IO_OP_WRITE) {
		return (-API_ERR_BAD_VALUE);
	}
	if (request->count > 0x7FFFFFFFU) {
		return (-API_ERR_TOO_BIG);
	}
	bytes = request->count;
	reading = request->operation == IO_OP_READ;
	error = io_user_buffer(user_buffer, bytes, reading);
	if (error != 0) {
		return (error);
	}
	buffer = bytes != 0 ? kmem_alloc(bytes) : NULL;
	if (bytes != 0 && buffer == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	if (bytes != 0 && !reading) {
		if (copyin(user_buffer, buffer, bytes) != 0) {
			kmem_free(buffer);
			return (-API_ERR_BAD_ADDR);
		}
	}
	request->buffer = buffer;
	error = io_request_check(request);
	if (error != 0) {
		result = error;
	} else if (transfer != NULL) {
		result = transfer(context, request);
	} else {
		result = request->entity != 0
				 ? io_entity_request(request->entity, request)
				 : io_handle_request(request->owner, handle,
					   request);
	}
	if (result > 0 && (u64)result > bytes) {
		result = -API_ERR_IO;
	}
	if (result > 0 && reading) {
		error = io_user_buffer(user_buffer, (u64)result, 1);
		if (error == 0) {
			if (copyout(buffer, user_buffer, (u64)result) != 0) {
				result = -API_ERR_BAD_ADDR;
			}
		} else {
			result = error;
		}
	}
	kmem_free(buffer);
	request->buffer = NULL;
	return (result);
}

static s64
io_user_vector(io_request_t *request, int handle,
	const struct api_io_vector *user_vectors, u32 vector_count,
	io_transfer_fn transfer, void *context)
{
	struct api_io_vector *vectors;
	void *user, *buffer;
	u64 bytes, total, offset, copy;
	s64 result;
	u32 i;
	int error, reading;

	if (request->operation != IO_OP_READ &&
		request->operation != IO_OP_WRITE &&
		request->operation != IO_OP_READV &&
		request->operation != IO_OP_WRITEV) {
		return (-API_ERR_BAD_VALUE);
	}
	if (vector_count == 0) {
		return (0);
	}
	bytes = (u64)vector_count * sizeof(*vectors);
	if (bytes > 0x7FFFFFFFU) {
		return (-API_ERR_TOO_BIG);
	}
	user = (void *)user_vectors;
	error = io_user_buffer(user, bytes, 0);
	if (error != 0) {
		return (error);
	}
	vectors = kmem_alloc(bytes);
	if (vectors == NULL) {
		return (-API_ERR_NO_MEMORY);
	}
	if (copyin(user, vectors, bytes) != 0) {
		kmem_free(vectors);
		return (-API_ERR_BAD_ADDR);
	}
	total = 0;
	reading = request->operation == IO_OP_READ ||
		  request->operation == IO_OP_READV;
	for (i = 0; i < vector_count; i++) {
		if (vectors[i].length > 0x7FFFFFFFU - total) {
			error = -API_ERR_TOO_BIG;
			break;
		}
		error = io_user_buffer((void *)vectors[i].buffer,
			vectors[i].length, reading);
		if (error != 0) {
			break;
		}
		total += vectors[i].length;
	}
	if (error != 0) {
		kmem_free(vectors);
		return (error);
	}
	buffer = total != 0 ? kmem_alloc(total) : NULL;
	if (total != 0 && buffer == NULL) {
		kmem_free(vectors);
		return (-API_ERR_NO_MEMORY);
	}
	offset = 0;
	if (!reading && total != 0) {
		for (i = 0; i < vector_count; i++) {
			if (vectors[i].length != 0) {
				if (copyin((void *)vectors[i].buffer,
				    (u8 *)buffer + offset,
				    vectors[i].length) != 0) {
					kmem_free(buffer);
					kmem_free(vectors);
					return (-API_ERR_BAD_ADDR);
				}
			}
			offset += vectors[i].length;
		}
	}
	request->operation = reading ? IO_OP_READ : IO_OP_WRITE;
	request->buffer = buffer;
	request->count = total;
	error = io_request_check(request);
	if (error != 0) {
		result = error;
	} else if (transfer != NULL) {
		result = transfer(context, request);
	} else {
		result = request->entity != 0
				 ? io_entity_request(request->entity, request)
				 : io_handle_request(request->owner, handle,
					   request);
	}
	if (result > 0 && (u64)result > total) {
		result = -API_ERR_IO;
	}
	if (reading && result > 0) {
		offset = 0;
		for (i = 0; i < vector_count && offset < (u64)result; i++) {
			copy = vectors[i].length;
			if (copy > (u64)result - offset) {
				copy = (u64)result - offset;
			}
			if (copy != 0) {
				user = (void *)vectors[i].buffer;
				error = io_user_buffer(user, copy, 1);
				if (error != 0) {
					result = error;
					break;
				}
				if (copyout((u8 *)buffer + offset, user, copy) != 0) {
					result = -API_ERR_BAD_ADDR;
					break;
				}
			}
			offset += copy;
		}
	}
	kmem_free(buffer);
	kmem_free(vectors);
	request->buffer = NULL;
	return (result);
}

static int
api_io_request_body(struct api_io_request *user_request)
{
	io_request_t request;
	struct api_io_request args;
	io_control_reply_t reply;
	struct process *proc;
	void *buffer, *user;
	entity_id_t id;
	u64 bytes;
	s64 result;
	u32 access, required;
	int error, reading;

	error = io_user_buffer(user_request, sizeof(args), 1);
	if (error != 0) {
		return (error);
	}
	if (copyin(user_request, &args, sizeof(args)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (args.size != sizeof(args) ||
		(args.target_kind != IO_TARGET_HANDLE &&
		    args.target_kind != IO_TARGET_STANDARD) ||
		(args.target_kind == IO_TARGET_STANDARD &&
		    args.standard >= IO_STANDARD_COUNT) ||
		args.operation < IO_OP_READ || args.operation > IO_OP_SEEK ||
		(args.flags & ~IO_F_ALL) != 0 ||
		((args.flags & IO_F_OFFSET) != 0 && args.offset < 0)) {
		return (-API_ERR_BAD_VALUE);
	}
	if (args.operation == IO_OP_READV || args.operation == IO_OP_WRITEV) {
		if (args.vector_count == 0) {
			return (-API_ERR_BAD_VALUE);
		}
	} else if (args.operation != IO_OP_CONTROL &&
	    args.operation != IO_OP_SEEK) {
		if (args.vector_count != 0 || args.length > 0x7FFFFFFFU ||
		    (args.operation == IO_OP_QUERY &&
			args.length < sizeof(struct api_io_info))) {
			return (-API_ERR_BAD_VALUE);
		}
	}
	error = io_request_init(&request, args.operation, NULL, args.length,
		args.flags, args.timeout_ms);
	if (error != 0) {
		return (error);
	}
	request.offset = (u64)args.offset;
	request.command = args.command;
	proc = process_current();
	request.owner = proc;
	user = (void *)args.buffer;
	id = 0;
	if (args.target_kind == IO_TARGET_STANDARD) {
		error = io_standard_pin(proc, args.standard, &id, &access);
	} else {
		error = entity_handle_pin(proc, args.handle, &id, &access);
	}
	if (error != 0) {
		result = error;
		goto finish;
	}
	required = 0;
	if (args.operation == IO_OP_READ || args.operation == IO_OP_READV) {
		required = ENTITY_ACCESS_READ;
	} else if (args.operation == IO_OP_WRITE ||
	    args.operation == IO_OP_WRITEV) {
		required = ENTITY_ACCESS_WRITE;
	}
	if ((required & ~access) != 0) {
		result = -API_ERR_ACCESS;
		goto finish;
	}
	request.entity = id;
	request.access = access;
	if (args.operation == IO_OP_CONTROL) {
		reply.user = user_request;
		reply.args = &args;
		reply.status = reply.done = 0;
		result = io_user_control(proc, id, access, args.command, user,
		    args.length, args.flags, args.timeout_ms, &reply);
		if (reply.done) {
			entity_release(id);
			return (reply.status);
		}
	} else if (args.operation == IO_OP_READV ||
		   args.operation == IO_OP_WRITEV) {
		result = io_user_vector(&request, args.handle,
			(const struct api_io_vector *)args.buffer,
			args.vector_count, NULL, NULL);
	} else if (args.operation == IO_OP_SEEK) {
		result = io_entity_request(id, &request);
	} else {
		bytes = args.operation == IO_OP_QUERY
				? sizeof(struct api_io_info)
				: args.length;
		reading = args.operation != IO_OP_WRITE;
		error = io_user_buffer(user, bytes, reading);
		if (error != 0) {
			goto out;
		}
		buffer = bytes != 0 ? kmem_alloc(bytes) : NULL;
		if (bytes != 0 && buffer == NULL) {
			error = -API_ERR_NO_MEMORY;
			goto out;
		}
		if (bytes != 0 && !reading) {
			if (copyin(user, buffer, bytes) != 0) {
				kmem_free(buffer);
				error = -API_ERR_BAD_ADDR;
				goto out;
			}
		}
		request.buffer = buffer;
		request.count = bytes;
		result = io_entity_request(id, &request);
		if ((args.operation == IO_OP_READ ||
			    args.operation == IO_OP_WRITE) &&
			result > 0 && (u64)result > bytes) {
			result = -API_ERR_IO;
		}
		if (reading && result >= 0) {
			bytes = args.operation == IO_OP_QUERY ? bytes
							      : (u64)result;
			if (bytes != 0) {
				error = io_user_buffer(user, bytes, 1);
				if (error == 0) {
					if (copyout(buffer, user, bytes) != 0) {
						result = -API_ERR_BAD_ADDR;
					}
				} else {
					result = error;
				}
			}
		}
		kmem_free(buffer);
	}
finish:
	if (id != 0) {
		entity_release(id);
	}
	args.result = result;
	error = io_user_buffer(user_request, sizeof(args), 1);
	if (error != 0) {
		return (error);
	}
	if (copyout(&args, user_request, sizeof(args)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	return (0);
out:
	entity_release(id);
	return (error);
}

static int
api_io_standard_body(struct api_io_standard *user_standard)
{
	struct api_io_standard args;
	int error;

	error = io_user_buffer(user_standard, sizeof(args), 1);
	if (error != 0) {
		return (error);
	}
	if (copyin(user_standard, &args, sizeof(args)) != 0) {
		return (-API_ERR_BAD_ADDR);
	}
	if (args.size != sizeof(args) || args.reserved != 0) {
		return (-API_ERR_BAD_VALUE);
	}
	if (args.operation == API_IO_STD_GET) {
		error = io_standard_get(process_current(), args.handles);
	} else if (args.operation == API_IO_STD_SET) {
		error = io_standard_set(process_current(), args.handles);
	} else {
		return (-API_ERR_BAD_VALUE);
	}
	if (error == 0) {
		error = io_user_buffer(user_standard, sizeof(args), 1);
		if (error == 0) {
			if (copyout(&args, user_standard, sizeof(args)) != 0) {
				error = -API_ERR_BAD_ADDR;
			}
		}
	}
	return (error);
}

int
io_handle_control(struct process *proc, int handle, u64 command,
	void *user_argument)
{
	io_request_t frame;
	int error;

	(void)io_request_init(&frame, IO_OP_CONTROL, NULL, 0, 0, -1);
	error = io_request_begin(&frame);
	if (error != 0) {
		return (error);
	}
	error = io_handle_control_body(proc, handle, command, user_argument);
	io_request_end(&frame);
	return (error);
}

int
io_user_transfer(struct process *proc, int handle, u32 operation,
	void *user_buffer, u32 count)
{
	io_request_t request;
	s64 result;
	int error;

	error = io_request_init(&request, operation, NULL, count, 0, -1);
	if (error != 0) {
		return (error);
	}
	request.owner = proc;
	error = io_request_begin(&request);
	if (error != 0) {
		return (error);
	}
	result = io_user_transfer_body(&request, handle, user_buffer, NULL,
		NULL);
	io_request_end(&request);
	return ((int)result);
}

s64
io_user_entity_transfer(entity_id_t id, u32 access, void *user_buffer,
	u64 count, u32 operation, u32 flags, const volatile u32 *closed)
{
	io_request_t request;
	s64 result;
	u32 required;
	int error;

	if (id == 0 || (flags & IO_F_OFFSET) != 0 ||
		(operation != IO_OP_READ && operation != IO_OP_WRITE)) {
		return (-API_ERR_BAD_VALUE);
	}
	required = operation == IO_OP_READ ? ENTITY_ACCESS_READ
					   : ENTITY_ACCESS_WRITE;
	if ((required & ~access) != 0) {
		return (-API_ERR_ACCESS);
	}
	error = io_request_init(&request, operation, NULL, count, flags, -1);
	if (error != 0) {
		return (error);
	}
	request.entity = id;
	request.access = access;
	request.closed = closed;
	error = io_request_begin(&request);
	if (error != 0) {
		return (error);
	}
	error = entity_pin(id);
	if (error == 0) {
		result = io_user_transfer_body(&request, IO_HANDLE_CLOSED,
			user_buffer, NULL, NULL);
		entity_release(id);
	} else {
		result = error;
	}
	io_request_end(&request);
	return (result);
}

s64
io_user_callback_transfer(io_request_t *request, void *user_buffer,
	io_transfer_fn transfer, void *context)
{
	s64 result;
	int error;

	if (request == NULL || transfer == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	error = io_request_begin(request);
	if (error != 0) {
		return (error);
	}
	result = io_user_transfer_body(request, IO_HANDLE_CLOSED, user_buffer,
		transfer, context);
	io_request_end(request);
	return (result);
}

s64
io_user_callback_vector(io_request_t *request,
	const struct api_io_vector *user_vectors, u32 vector_count,
	io_transfer_fn transfer, void *context)
{
	s64 result;
	int error;

	if (request == NULL || transfer == NULL) {
		return (-API_ERR_BAD_VALUE);
	}
	error = io_request_begin(request);
	if (error != 0) {
		return (error);
	}
	result = io_user_vector(request, IO_HANDLE_CLOSED, user_vectors,
		vector_count, transfer, context);
	io_request_end(request);
	return (result);
}

int
api_io_request(struct api_io_request *user_request)
{
	io_request_t frame;
	int error;

	(void)io_request_init(&frame, IO_OP_QUERY, NULL, 0, 0, -1);
	error = io_request_begin(&frame);
	if (error != 0) {
		return (error);
	}
	error = api_io_request_body(user_request);
	io_request_end(&frame);
	return (error);
}

int
api_io_standard(struct api_io_standard *user_standard)
{
	io_request_t frame;
	int error;

	(void)io_request_init(&frame, IO_OP_QUERY, NULL, 0, 0, -1);
	error = io_request_begin(&frame);
	if (error != 0) {
		return (error);
	}
	error = api_io_standard_body(user_standard);
	io_request_end(&frame);
	return (error);
}
