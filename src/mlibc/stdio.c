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
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <kernel/cm/cm.h>
#include <kernel/drivers/uart/uart.h>
#include <mm/kmem.h>
#include <mlibc/stdio.h>

#define	STDIO_LOG_RING_SIZE	65536U

static int	log_enabled = 1;
static int	log_drivers = 1;
static int	log_initialized = 0;
static u8	stdio_log_early[STDIO_LOG_RING_SIZE];
static u8	*stdio_log_ring = stdio_log_early;
static u64	stdio_log_sequence;
static u32	stdio_log_dirty;
static u32	stdio_log_capacity = STDIO_LOG_RING_SIZE;
static u32	stdio_log_used, stdio_log_lock;

static u64
stdio_log_enter(void)
{
	u64 flags;

	__asm__ volatile("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
	while (__atomic_exchange_n(&stdio_log_lock, 1, __ATOMIC_ACQUIRE) != 0) {
		__asm__ volatile("pause");
	}
	return (flags);
}

static void
stdio_log_leave(u64 flags)
{
	__atomic_store_n(&stdio_log_lock, 0, __ATOMIC_RELEASE);
	if (flags & 0x200) {
		__asm__ volatile("sti" : : : "memory");
	}
}

static void
stdio_log_copy(u64 sequence, u8 *buffer, u32 length)
{
	u32 offset, first;

	offset = (u32)(sequence % stdio_log_capacity);
	first = stdio_log_capacity - offset;
	if (first > length) {
		first = length;
	}
	memcpy(buffer, stdio_log_ring + offset, first);
	memcpy(buffer + first, stdio_log_ring, length - first);
}

static int
stdio_log_configure(u32 size_kb)
{
	u8 *buffer, *old;
	u64 flags, start;
	u32 capacity, used, offset, first;

	if (size_kb == 0 || size_kb > 0xFFFFFFFFU / 1024) {
		return (-1);
	}
	capacity = size_kb * 1024;
	if (capacity == stdio_log_capacity) {
		return (0);
	}
	buffer = kmem_alloc(capacity);
	if (buffer == NULL) {
		return (-1);
	}
	flags = stdio_log_enter();
	used = stdio_log_used < capacity ? stdio_log_used : capacity;
	start = stdio_log_sequence - used;
	offset = (u32)(start % capacity);
	first = capacity - offset;
	if (first > used) {
		first = used;
	}
	stdio_log_copy(start, buffer + offset, first);
	stdio_log_copy(start + first, buffer, used - first);
	old = stdio_log_ring;
	stdio_log_ring = buffer;
	stdio_log_capacity = capacity;
	stdio_log_used = used;
	stdio_log_leave(flags);
	if (old != stdio_log_early) {
		kmem_free(old);
	}
	return (0);
}

void
stdio_log_write(const void *buffer, u32 length)
{
	const u8	*bytes;
	u64		flags, sequence, used;
	u32		index, count, offset, first;

	if (buffer == NULL || length == 0) {
		return;
	}
	bytes = buffer;
	flags = stdio_log_enter();
	sequence = stdio_log_sequence;
	count = length < stdio_log_capacity ? length : stdio_log_capacity;
	offset = (u32)((sequence + length - count) % stdio_log_capacity);
	first = stdio_log_capacity - offset;
	if (first > count) {
		first = count;
	}
	memcpy(stdio_log_ring + offset, bytes + length - count, first);
	memcpy(stdio_log_ring, bytes + length - count + first, count - first);
	used = (u64)stdio_log_used + length;
	stdio_log_used = used < stdio_log_capacity ? (u32)used :
	    stdio_log_capacity;
	__atomic_store_n(&stdio_log_sequence, sequence + length,
	    __ATOMIC_RELEASE);
	stdio_log_leave(flags);
	__atomic_store_n(&stdio_log_dirty, 1, __ATOMIC_RELEASE);
	for (index = 0; index < length; index++) {
		uart_write_byte(bytes[index]);
	}
}

u64
stdio_log_next_seq(void)
{
	return (__atomic_load_n(&stdio_log_sequence, __ATOMIC_ACQUIRE));
}

u32
stdio_log_read(u64 *cursor, void *buffer, u32 length)
{
	u8	*bytes;
	u64	flags, sequence, oldest;
	u32	count;

	if (cursor == NULL || buffer == NULL || length == 0) {
		return (0);
	}
	bytes = buffer;
	flags = stdio_log_enter();
	sequence = stdio_log_sequence;
	oldest = sequence - stdio_log_used;
	if (*cursor < oldest) {
		*cursor = oldest;
	}
	count = *cursor < sequence ? (u32)(sequence - *cursor) : 0;
	if (count > length) {
		count = length;
	}
	stdio_log_copy(*cursor, bytes, count);
	*cursor += count;
	stdio_log_leave(flags);
	return (count);
}

u32
stdio_log_pending(u64 cursor)
{
	u64	flags, sequence, oldest;
	u32	count;

	flags = stdio_log_enter();
	sequence = stdio_log_sequence;
	oldest = sequence - stdio_log_used;
	if (cursor < oldest) {
		cursor = oldest;
	}
	count = cursor < sequence ? (u32)(sequence - cursor) : 0;
	stdio_log_leave(flags);
	return (count);
}

void
stdio_log_bounds(u64 *first, u64 *end)
{
	u64 flags;

	flags = stdio_log_enter();
	*first = stdio_log_sequence - stdio_log_used;
	*end = stdio_log_sequence;
	stdio_log_leave(flags);
}

u32
stdio_log_buffer_read(u64 offset, void *buffer, u32 length)
{
	u64 flags;
	u32 count;

	if (buffer == NULL || length == 0) {
		return (0);
	}
	flags = stdio_log_enter();
	count = offset < stdio_log_used ?
	    (u32)(stdio_log_used - offset) : 0;
	if (count > length) {
		count = length;
	}
	stdio_log_copy(stdio_log_sequence - stdio_log_used + offset,
	    buffer, count);
	stdio_log_leave(flags);
	return (count);
}

int
stdio_log_take_dirty(void)
{
	return (__atomic_exchange_n(&stdio_log_dirty, 0,
	    __ATOMIC_ACQ_REL) != 0);
}

void
stdio_init(void)
{
	u32 size_kb;

	if (log_initialized) {
		return;
	}
	if (cm_is_initialized()) {
		log_enabled = cm_get_bool_default(0, "SYSTEM", "Log",
		    "Enabled", 1);
		log_drivers = cm_get_bool_default(0, "SYSTEM", "Log",
		    "Drivers", 1);
		size_kb = cm_get_u32_default(0, "SYSTEM", "Log", "BufferSize",
		    STDIO_LOG_RING_SIZE / 1024);
		if (stdio_log_configure(size_kb) != 0) {
			klog("[LOG] cannot use BufferSize=%u KiB; keeping "
			    "%u KiB\n", size_kb, stdio_log_capacity / 1024);
		}
		log_initialized = 1;
	}
}

static void
log_emit_format(const char *fmt, __builtin_va_list args)
{
	char	buffer[512];
	u32	length;

	vsnprintf(buffer, sizeof(buffer), fmt, args);
	length = 0;
	while (length < sizeof(buffer) && buffer[length] != '\0') {
		length++;
	}
	stdio_log_write(buffer, length);
}

void
printk(const char *fmt, ...)
{
	__builtin_va_list	args;

	if (!log_enabled) {
		return;
	}
	__builtin_va_start(args, fmt);
	log_emit_format(fmt, args);
	__builtin_va_end(args);
}

void
drivers_log(const char *fmt, ...)
{
	char			buffer[512];
	__builtin_va_list	args;

	if (!log_enabled || !log_drivers) {
		return;
	}
	__builtin_va_start(args, fmt);
	vsnprintf(buffer, sizeof(buffer), fmt, args);
	__builtin_va_end(args);
	printk("[driver] %s", buffer);
}

void
klog(const char *fmt, ...)
{
	__builtin_va_list	args;

	__builtin_va_start(args, fmt);
	log_emit_format(fmt, args);
	__builtin_va_end(args);
}

static int
format_uint(char *buf, size_t size, u64 value, int base, int upper)
{
	char		tmp[64];
	const char	*digits;
	int		i, n, written;

	digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
	if (value == 0) {
		tmp[0] = '0';
		n = 1;
	} else {
		n = 0;
		while (value > 0) {
			tmp[n++] = digits[value % (u64)base];
			value /= (u64)base;
		}
	}
	written = 0;
	for (i = n - 1; i >= 0; i--) {
		if (written < (int)size - 1 && size > 0) {
			buf[written] = tmp[i];
		}
		written++;
	}
	if (size > 0) {
		if (written < (int)size) {
			buf[written] = '\0';
		} else {
			buf[size - 1] = '\0';
		}
	}
	return (written);
}

static int
format_padded_uint(char *buf, size_t size, u64 value, int base,
    int upper, int width, int zero_pad)
{
	char		tmp[64];
	const char	*digits;
	int		i, n, padding, written;

	digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
	if (value == 0) {
		tmp[0] = '0';
		n = 1;
	} else {
		n = 0;
		while (value > 0) {
			tmp[n++] = digits[value % (u64)base];
			value /= (u64)base;
		}
	}
	padding = width > n ? width - n : 0;
	written = 0;
	for (i = 0; i < padding; i++) {
		if (written < (int)size - 1 && size > 0) {
			buf[written] = zero_pad ? '0' : ' ';
		}
		written++;
	}
	for (i = n - 1; i >= 0; i--) {
		if (written < (int)size - 1 && size > 0) {
			buf[written] = tmp[i];
		}
		written++;
	}
	if (size > 0) {
		if (written < (int)size) {
			buf[written] = '\0';
		} else {
			buf[size - 1] = '\0';
		}
	}
	return (written);
}

static int
format_int(char *buf, size_t size, s64 value, int base)
{
	u64	uval;
	int	written;

	written = 0;
	if (value < 0) {
		if (written < (int)size - 1 && size > 0) {
			buf[written] = '-';
		}
		written++;
		uval = (u64)(-value);
	} else {
		uval = (u64)value;
	}
	written += format_uint(buf + written, size > (size_t)written ?
	    size - written : 0, uval, base, 0);
	return (written);
}

int
vsnprintf(char *str, size_t size, const char *fmt,
    __builtin_va_list args)
{
	const char	*p;
	char		*out;
	int		written, total;
	int		out_size, width, zero_pad;

	written = 0;
	total = 0;
	p = fmt;

	while (*p) {
		if (*p != '%') {
			if ((size_t)written < size - 1 && size > 0) {
				str[written] = *p;
			}
			written++;
			total++;
			p++;
			continue;
		}

		p++;
		zero_pad = 0;
		width = 0;
		if (*p == '0') {
			zero_pad = 1;
			p++;
		}
		while (*p >= '0' && *p <= '9') {
			width = width * 10 + (*p - '0');
			p++;
		}

		out = str + written;
		out_size = (int)size - written;
		if (out_size < 0) {
			out_size = 0;
		}

		switch (*p) {
		case 's': {
			const char	*s;
			int		len, i;

			s = __builtin_va_arg(args, const char *);
			if (!s) {
				s = "(null)";
			}
			len = 0;
			while (s[len]) {
				len++;
			}
			for (i = 0; i < len; i++) {
				if ((size_t)written < size - 1 && size > 0) {
					str[written] = s[i];
				}
				written++;
			}
			total += len;
			break;
		}
		case 'c': {
			char	c;

			c = (char)__builtin_va_arg(args, int);
			if ((size_t)written < size - 1 && size > 0) {
				str[written] = c;
			}
			written++;
			total++;
			break;
		}
		case 'd':
		case 'i': {
			int	len;

			len = format_int(out, (size_t)out_size,
			    __builtin_va_arg(args, int), 10);
			written += len;
			total += len;
			break;
		}
		case 'u': {
			int	len;

			len = format_padded_uint(out, (size_t)out_size,
			    __builtin_va_arg(args, unsigned int), 10, 0,
			    width, zero_pad);
			written += len;
			total += len;
			break;
		}
		case 'x':
		case 'X': {
			int	len;

			len = format_padded_uint(out, (size_t)out_size,
			    __builtin_va_arg(args, unsigned int), 16,
			    *p == 'X', width, zero_pad);
			written += len;
			total += len;
			break;
		}
		case 'p': {
			void	*ptr;
			int	len, i;
			const char prefix[] = "0x";

			ptr = __builtin_va_arg(args, void *);
			for (i = 0; prefix[i]; i++) {
				if ((size_t)written < size - 1 && size > 0) {
					str[written] = prefix[i];
				}
				written++;
			}
			out = str + written;
			out_size = (int)size - written;
			if (out_size < 0) {
				out_size = 0;
			}
			len = format_uint(out, (size_t)out_size,
			    (u64)(unsigned long)ptr, 16, 0);
			written += len;
			total += 2 + len;
			break;
		}
		case 'l': {
			p++;
			if (*p == 'l') {
				p++;
				if (*p == 'd' || *p == 'i') {
					int	len;

					len = format_int(out, (size_t)out_size,
					    __builtin_va_arg(args, long long),
					    10);
					written += len;
					total += len;
				} else if (*p == 'u') {
					int	len;

					len = format_uint(out, (size_t)out_size,
					    __builtin_va_arg(args,
					    unsigned long long),
					    10, 0);
					written += len;
					total += len;
				} else if (*p == 'x' || *p == 'X') {
					int	len;

					len = format_uint(out, (size_t)out_size,
					    __builtin_va_arg(args,
					    unsigned long long),
					    16, *p == 'X');
					written += len;
					total += len;
				} else {
					goto literal;
				}
			} else if (*p == 'd' || *p == 'i') {
				int	len;

				len = format_int(out, (size_t)out_size,
				    __builtin_va_arg(args, long), 10);
				written += len;
				total += len;
			} else if (*p == 'u') {
				int	len;

				len = format_uint(out, (size_t)out_size,
				    __builtin_va_arg(args,
				    unsigned long), 10, 0);
				written += len;
				total += len;
			} else if (*p == 'x' || *p == 'X') {
				int	len;

				len = format_uint(out, (size_t)out_size,
				    __builtin_va_arg(args, unsigned long), 16,
				    *p == 'X');
				written += len;
				total += len;
			} else {
				goto literal;
			}
			break;
		}
		case 'z': {
			if (*(p + 1) == 'd' || *(p + 1) == 'i') {
				int	len;

				len = format_int(out, (size_t)out_size,
				    __builtin_va_arg(args, long long), 10);
				written += len;
				total += len;
			} else if (*(p + 1) == 'u') {
				int	len;

				len = format_uint(out, (size_t)out_size,
				    __builtin_va_arg(args,
					    unsigned long long),
				    10, 0);
				written += len;
				total += len;
			} else if (*(p + 1) == 'x' || *(p + 1) == 'X') {
				int	len;

				len = format_uint(out, (size_t)out_size,
				    __builtin_va_arg(args,
					    unsigned long long),
				    16, *(p + 1) == 'X');
				written += len;
				total += len;
			} else {
				goto literal;
			}
			p++;
			break;
		}
		case '%':
		literal:
		default:
			if ((size_t)written < size - 1 && size > 0) {
				str[written] = *p ? *p : '%';
			}
			written++;
			total++;
			break;
		}
		if (*p) {
			p++;
		}
	}

	if (size > 0) {
		if ((size_t)written < size) {
			str[written] = '\0';
		} else {
			str[size - 1] = '\0';
		}
	}
	return (total);
}

int
snprintf(char *str, size_t size, const char *fmt, ...)
{
	__builtin_va_list	args;
	int			ret;

	__builtin_va_start(args, fmt);
	ret = vsnprintf(str, size, fmt, args);
	__builtin_va_end(args);
	return (ret);
}
