/* !DEFINES!

$define %type FILE as buffered C stream over an entity I/O handle
$define %type fmt_out as formatted output sink with write error tracking

$define %func stream_init as procedure with args FILE *stream, int fd, int
	flags, unsigned char *buf, size_t cap
$define %func stream_handle as function with args FILE *stream
$define %func raw_read as function with args FILE *stream, void *buf, size_t len
$define %func raw_write as function with args FILE *stream, const void *buf,
	size_t len
$define %func flush_write as function with args FILE *stream
$define %func fill_read as function with args FILE *stream
$define %func put_byte as function with args FILE *stream, unsigned char c
$define %func out_char as procedure with args struct fmt_out *out, char c
$define %func out_string as procedure with args struct fmt_out *out, const char
	*s, int width, int prec, int left
$define %func print_number as procedure with args struct fmt_out *out, unsigned
	long long value, int is_signed, long long svalue, int base, int upper,
	int width, int prec, int left, int zero, int plus, int space, int alt
$define %func print_float as procedure with args struct fmt_out *out, double
	val, int width, int prec, int left, int zero, int plus, int space
$define %func format_core as function with args struct fmt_out *out, const char
	*fmt, va_list ap
$define %func vfprintf as function with args FILE *stream, const char *fmt,
	va_list ap
$define %func fprintf as function with args FILE *stream, const char *fmt, ...
$define %func vprintf as function with args const char *fmt, va_list ap
$define %func printf as function with args const char *fmt, ...
$define %func vsnprintf as function with args char *buf, size_t size, const char
	*fmt, va_list ap
$define %func snprintf as function with args char *buf, size_t size, const char
	*fmt, ...
$define %func putchar as function with args int c
$define %func puts as function with args const char *s
$define %func mode_flags as function with args const char *mode
$define %func fputs as function with args const char *text, FILE *stream
$define %func fopen as function with args const char *path, const char *mode
$define %func fclose as function with args FILE *stream
$define %func fflush as function with args FILE *stream
$define %func fread as function with args void *ptr, size_t size, size_t nmemb,
	FILE *stream
$define %func fwrite as function with args const void *ptr, size_t size, size_t
	nmemb, FILE *stream
$define %func fgetc as function with args FILE *stream
$define %func fputc as function with args int c, FILE *stream
$define %func fgets as function with args char *s, int size, FILE *stream
$define %func fseek as function with args FILE *stream, long offset, int whence
$define %func ftell as function with args FILE *stream
$define %func feof as function with args FILE *stream
$define %func ferror as function with args FILE *stream
$define %func clearerr as procedure with args FILE *stream
$define %func remove as function with args const char *pathname
$define %func rename as function with args const char *oldpath, const char
	*newpath
$define %func vsscanf as function with args const char *str, const char *fmt,
	va_list ap
$define %func sscanf as function with args const char *str, const char *fmt, ...

*/

/* !SPACE!

$space %internal stream_init
$space %internal stream_handle
$space %internal raw_read
$space %internal raw_write
$space %internal flush_write
$space %internal fill_read
$space %internal put_byte
$space %internal out_char
$space %internal out_string
$space %internal print_number
$space %internal print_float
$space %internal format_core
$space %export vfprintf
$space %export fprintf
$space %export vprintf
$space %export printf
$space %export vsnprintf
$space %export snprintf
$space %export putchar
$space %export puts
$space %internal mode_flags
$space %export fputs
$space %export fopen
$space %export fclose
$space %export fflush
$space %export fread
$space %export fwrite
$space %export fgetc
$space %export fputc
$space %export fgets
$space %export fseek
$space %export ftell
$space %export feof
$space %export ferror
$space %export clearerr
$space %export remove
$space %export rename
$space %export vsscanf
$space %export sscanf
$space %export stdin
$space %export stdout
$space %export stderr

*/

#include <ctype.h>
#include <errno.h>
#include <native.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_READ	0x0001
#define FILE_WRITE	0x0002
#define FILE_STANDARD 0x0004
#define FILE_OWNBUF	0x0008
#define FILE_LINEBUF	0x0010
#define FILE_UNBUF	0x0020

struct FILE {
	int		fd;
	int		flags;
	int		eof;
	int		err;
	unsigned char	*buf;
	size_t		cap;
	size_t		rpos;
	size_t		rlen;
	size_t		wpos;
};

struct fmt_out {
	FILE	*stream;
	char	*buf;
	size_t	size;
	size_t	pos;
	size_t	total;
	int	string;
	int	error;
};

static unsigned char	stdin_buf[BUFSIZ];
static unsigned char	stdout_buf[BUFSIZ];

static FILE stdin_obj = {IO_STANDARD_INPUT, FILE_READ | FILE_STANDARD, 0, 0,
	stdin_buf, BUFSIZ, 0, 0, 0};
static FILE stdout_obj = {IO_STANDARD_OUTPUT,
	FILE_WRITE | FILE_STANDARD | FILE_LINEBUF, 0, 0, stdout_buf, BUFSIZ, 0,
	0, 0};
static FILE stderr_obj = {IO_STANDARD_ERROR,
	FILE_WRITE | FILE_STANDARD | FILE_UNBUF, 0, 0, 0, 0, 0, 0, 0};

FILE	*stdin = &stdin_obj;
FILE	*stdout = &stdout_obj;
FILE	*stderr = &stderr_obj;

static void
stream_init(FILE *stream, int fd, int flags, unsigned char *buf, size_t cap)
{
	stream->fd = fd;
	stream->flags = flags;
	stream->eof = 0;
	stream->err = 0;
	stream->buf = buf;
	stream->cap = cap;
	stream->rpos = 0;
	stream->rlen = 0;
	stream->wpos = 0;
}

/* FILE_STANDARD stores a standard-slot index. Resolve its actual entity
 * handle through the generic process I/O contract, including redirected files.
 */
static int
stream_handle(FILE *stream)
{
	if (stream->flags & FILE_STANDARD) {
		return (ioGetStandard((uint32_t)stream->fd));
	}
	return (stream->fd);
}

static ssize_t
raw_read(FILE *stream, void *buf, size_t len)
{
	if (stream->flags & FILE_STANDARD) {
		return (ioReadStandardFlags((uint32_t)stream->fd, buf, len,
		    0));
	}
	return (entityRead(stream->fd, buf, len));
}

static int
raw_write(FILE *stream, const void *buf, size_t len)
{
	const char	*p;
	size_t		done;
	ssize_t		n;

	p = (const char *)buf;
	done = 0;
	while (done < len) {
		if (stream->flags & FILE_STANDARD) {
			n = ioWriteStandardFlags((uint32_t)stream->fd, p + done,
			    len - done, 0);
		} else {
			n = entityWrite(stream->fd, p + done, len - done);
		}
		if (n <= 0) {
			stream->err = 1;
			return (EOF);
		}
		done += (size_t)n;
	}
	return (0);
}

static int
flush_write(FILE *stream)
{
	if (!stream || !(stream->flags & FILE_WRITE)) {
		errno = EINVAL;
		return (EOF);
	}
	if (stream->wpos == 0) {
		return (0);
	}
	if (raw_write(stream, stream->buf, stream->wpos) != 0) {
		return (EOF);
	}
	stream->wpos = 0;
	return (0);
}

static int
fill_read(FILE *stream)
{
	ssize_t	n;

	if (!stream || !(stream->flags & FILE_READ)) {
		errno = EBADF;
		return (EOF);
	}
	if (!stream->buf || stream->cap == 0) {
		errno = EINVAL;
		return (EOF);
	}
	n = raw_read(stream, stream->buf, stream->cap);
	if (n < 0) {
		stream->err = 1;
		return (EOF);
	}
	if (n == 0) {
		stream->eof = 1;
		return (EOF);
	}
	stream->rpos = 0;
	stream->rlen = (size_t)n;
	return (0);
}

static int
put_byte(FILE *stream, unsigned char c)
{
	if (!stream || !(stream->flags & FILE_WRITE)) {
		errno = EBADF;
		return (EOF);
	}
	if ((stream->flags & FILE_UNBUF) || !stream->buf || stream->cap == 0) {
		return (raw_write(stream, &c, 1) == 0 ? c : EOF);
	}
	stream->buf[stream->wpos++] = c;
	if (stream->wpos == stream->cap ||
		((stream->flags & FILE_LINEBUF) && c == '\n')) {
		if (flush_write(stream) != 0) {
			return (EOF);
		}
	}
	return (c);
}

static void
out_char(struct fmt_out *out, char c)
{
	if (out->error) {
		return;
	}
	if (out->string) {
		if (out->buf && out->pos + 1 < out->size) {
			out->buf[out->pos] = c;
		}
		out->pos++;
	} else if (fputc((unsigned char)c, out->stream) == EOF) {
		out->error = 1;
		return;
	}
	out->total++;
}

static void
out_string(struct fmt_out *out, const char *s, int width, int prec, int left)
{
	int	len, pad, i;

	if (!s) {
		s = "(null)";
	}
	len = (int)strlen(s);
	if (prec >= 0 && prec < len) {
		len = prec;
	}
	pad = width - len;
	if (!left) {
		while (pad-- > 0) {
			out_char(out, ' ');
		}
	}
	for (i = 0; i < len; i++) {
		out_char(out, s[i]);
	}
	if (left) {
		while (pad-- > 0) {
			out_char(out, ' ');
		}
	}
}

static void
print_number(struct fmt_out *out, unsigned long long value, int is_signed,
    long long svalue, int base, int upper, int width, int prec, int left,
    int zero, int plus, int space, int alt)
{
	char		buf[64];
	const char	*digits, *prefix;
	int		num_digits, zero_pad, prefix_len, total_digits, pad;
	char		sign_char;

	digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
	num_digits = 0;
	zero_pad = 0;
	prefix_len = 0;
	total_digits = 0;
	pad = 0;
	sign_char = 0;
	prefix = "";

	if (is_signed) {
		if (svalue < 0) {
			sign_char = '-';
			value = (unsigned long long)(-svalue);
		} else {
			value = (unsigned long long)svalue;
			if (plus) {
				sign_char = '+';
			} else if (space) {
				sign_char = ' ';
			}
		}
	}

	if (alt) {
		if (base == 16 && value != 0) {
			prefix = upper ? "0X" : "0x";
		} else if (base == 8 && value != 0) {
			prefix = "0";
		}
	}

	if (value == 0) {
		if (prec != 0) {
			buf[num_digits++] = '0';
		}
	} else {
		while (value != 0) {
			buf[num_digits++] = digits[value % (unsigned)base];
			value /= (unsigned)base;
		}
	}

	if (prec >= 0) {
		zero = 0;
		if (prec > num_digits) {
			zero_pad = prec - num_digits;
		}
	}

	prefix_len = (sign_char ? 1 : 0) + (int)strlen(prefix);
	total_digits = num_digits + zero_pad;
	pad = width - (prefix_len + total_digits);

	if (zero && pad > 0 && !left) {
		zero_pad += pad;
		pad = 0;
	}

	if (!left) {
		while (pad-- > 0) {
			out_char(out, ' ');
		}
	}

	if (sign_char) {
		out_char(out, sign_char);
	}
	while (*prefix) {
		out_char(out, *prefix++);
	}

	while (zero_pad-- > 0) {
		out_char(out, '0');
	}
	while (num_digits-- > 0) {
		out_char(out, buf[num_digits]);
	}

	if (left) {
		while (pad-- > 0) {
			out_char(out, ' ');
		}
	}
}

static void
print_float(struct fmt_out *out, double val, int width, int prec, int left,
    int zero, int plus, int space)
{
	char			buf[128];
	char			int_buf[32];
	unsigned long long	int_part;
	double			frac_part;
	int			len, pad, int_digits, idx, i;
	char			sign_char;

	sign_char = 0;

	if (prec < 0) {
		prec = 6;
	}

	if (val < 0.0) {
		sign_char = '-';
		val = -val;
	} else if (plus) {
		sign_char = '+';
	} else if (space) {
		sign_char = ' ';
	}

	int_part = (unsigned long long)val;
	frac_part = val - (double)int_part;

	int_digits = 0;
	if (int_part == 0) {
		int_buf[int_digits++] = '0';
	} else {
		while (int_part != 0) {
			int_buf[int_digits++] = (char)('0' + (int_part % 10));
			int_part /= 10;
		}
	}

	idx = 0;
	while (int_digits-- > 0) {
		buf[idx++] = int_buf[int_digits];
	}

	if (prec > 0) {
		buf[idx++] = '.';
		for (i = 0; i < prec; i++) {
			int	digit;

			frac_part *= 10.0;
			digit = (int)frac_part;
			if (digit > 9) {
				digit = 9;
			}
			buf[idx++] = (char)('0' + digit);
			frac_part -= (double)digit;
		}
	}
	buf[idx] = '\0';
	len = idx + (sign_char ? 1 : 0);
	pad = width - len;

	if (zero && pad > 0 && !left) {
		if (sign_char) {
			out_char(out, sign_char);
			sign_char = 0;
		}
		while (pad-- > 0) {
			out_char(out, '0');
		}
	} else if (!left) {
		while (pad-- > 0) {
			out_char(out, ' ');
		}
	}

	if (sign_char) {
		out_char(out, sign_char);
	}
	for (i = 0; i < idx; i++) {
		out_char(out, buf[i]);
	}

	if (left) {
		while (pad-- > 0) {
			out_char(out, ' ');
		}
	}
}

static int
format_core(struct fmt_out *out, const char *fmt, va_list ap)
{
	const char	*p = fmt;

	while (*p && !out->error) {
		int	left, plus, space, zero, alt;
		int	width, prec, len_mod, spec;

		if (*p != '%') {
			out_char(out, *p++);
			continue;
		}
		p++;
		if (*p == '%') {
			out_char(out, *p++);
			continue;
		}

		left = 0;
		plus = 0;
		space = 0;
		zero = 0;
		alt = 0;
		for (;;) {
			if (*p == '-')
				left = 1;
			else if (*p == '+')
				plus = 1;
			else if (*p == ' ')
				space = 1;
			else if (*p == '0')
				zero = 1;
			else if (*p == '#')
				alt = 1;
			else
				break;
			p++;
		}

		width = 0;
		if (*p == '*') {
			width = va_arg(ap, int);
			if (width < 0) {
				left = 1;
				width = -width;
			}
			p++;
		} else {
			while (isdigit((unsigned char)*p)) {
				width = width * 10 + (*p - '0');
				p++;
			}
		}

		prec = -1;
		if (*p == '.') {
			p++;
			prec = 0;
			if (*p == '*') {
				prec = va_arg(ap, int);
				p++;
			} else {
				while (isdigit((unsigned char)*p)) {
					prec = prec * 10 + (*p - '0');
					p++;
				}
			}
		}

		len_mod = 0;
		if (*p == 'h') {
			p++;
			if (*p == 'h') {
				len_mod = 2;
				p++;
			} else {
				len_mod = 1;
			}
		} else if (*p == 'l') {
			p++;
			if (*p == 'l') {
				len_mod = 4;
				p++;
			} else {
				len_mod = 3;
			}
		} else if (*p == 'z') {
			len_mod = 5;
			p++;
		} else if (*p == 'j') {
			len_mod = 6;
			p++;
		}

		spec = (unsigned char)*p++;
		switch (spec) {
		case 'c': {
			int	pad;
			char	c;

			c = (char)va_arg(ap, int);
			pad = width - 1;
			if (!left) {
				while (pad-- > 0)
					out_char(out, ' ');
			}
			out_char(out, c);
			if (left) {
				while (pad-- > 0)
					out_char(out, ' ');
			}
			break;
		}
		case 's': {
			const char	*s;

			s = va_arg(ap, const char *);
			out_string(out, s, width, prec, left);
			break;
		}
		case 'd':
		case 'i': {
			long long	sval;

			if (len_mod == 4 || len_mod == 6) {
				sval = va_arg(ap, long long);
			} else if (len_mod == 3 || len_mod == 5) {
				sval = va_arg(ap, long);
			} else if (len_mod == 1) {
				sval = (short)va_arg(ap, int);
			} else if (len_mod == 2) {
				sval = (signed char)va_arg(ap, int);
			} else {
				sval = va_arg(ap, int);
			}

			print_number(out, 0, 1, sval, 10, 0, width, prec, left,
				zero, plus, space, 0);
			break;
		}
		case 'u':
		case 'o':
		case 'x':
		case 'X': {
			unsigned long long	uval;
			int			base;

			if (len_mod == 4 || len_mod == 6) {
				uval = va_arg(ap, unsigned long long);
			} else if (len_mod == 3 || len_mod == 5) {
				uval = va_arg(ap, unsigned long);
			} else if (len_mod == 1) {
				uval = (unsigned short)va_arg(ap, unsigned int);
			} else if (len_mod == 2) {
				uval = (unsigned char)va_arg(ap, unsigned int);
			} else {
				uval = va_arg(ap, unsigned int);
			}

			base = (spec == 'u') ? 10 : (spec == 'o' ? 8 : 16);
			print_number(out, uval, 0, 0, base, spec == 'X', width,
				prec, left, zero, 0, 0, alt);
			break;
		}
		case 'p': {
			void	*ptr;

			ptr = va_arg(ap, void *);
			if (ptr == NULL) {
				out_string(out, "(nil)", width, prec, left);
			} else {
				print_number(out, (uintptr_t)ptr, 0, 0, 16, 0,
					width, prec, left, 0, 0, 0, 1);
			}
			break;
		}
		case 'f':
		case 'F': {
			double	fval;

			fval = va_arg(ap, double);
			print_float(out, fval, width, prec, left, zero, plus,
				space);
			break;
		}
		case 'n': {
			int	*nptr;

			nptr = va_arg(ap, int *);
			if (nptr)
				*nptr = (int)out->total;
			break;
		}
		default:
			out_char(out, '%');
			if (spec)
				out_char(out, (char)spec);
			break;
		}
	}
	return (out->error ? -1 : (int)out->total);
}

int
vfprintf(FILE *stream, const char *fmt, va_list ap)
{
	unsigned char	buffer[BUFSIZ];
	FILE		buffered;
	struct fmt_out	out;
	int		ret;

	if (!stream || !fmt) {
		errno = EINVAL;
		return (-1);
	}
	if (!(stream->flags & FILE_WRITE)) {
		stream->err = 1;
		errno = EBADF;
		return (-1);
	}
	memset(&out, 0, sizeof(out));
	out.stream = stream;
	if (!(stream->flags & FILE_UNBUF) && stream->buf &&
	    stream->cap != 0) {
		return (format_core(&out, fmt, ap));
	}
	buffered = *stream;
	buffered.flags &= ~(FILE_UNBUF | FILE_LINEBUF | FILE_OWNBUF);
	buffered.err = 0;
	buffered.buf = buffer;
	buffered.cap = sizeof(buffer);
	buffered.wpos = 0;
	out.stream = &buffered;
	ret = format_core(&out, fmt, ap);
	if (ret >= 0 && flush_write(&buffered) != 0) {
		ret = -1;
	}
	if (buffered.err) {
		stream->err = 1;
	}
	return (ret);
}

int
fprintf(FILE *stream, const char *fmt, ...)
{
	va_list	ap;
	int	ret;

	va_start(ap, fmt);
	ret = vfprintf(stream, fmt, ap);
	va_end(ap);
	return (ret);
}

int
vprintf(const char *fmt, va_list ap)
{
	return (vfprintf(stdout, fmt, ap));
}

int
printf(const char *fmt, ...)
{
	va_list	ap;
	int	ret;

	va_start(ap, fmt);
	ret = vprintf(fmt, ap);
	va_end(ap);
	return (ret);
}

int
vsnprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
	struct fmt_out	out;
	int		ret;

	if (!fmt) {
		errno = EINVAL;
		return (-1);
	}
	memset(&out, 0, sizeof(out));
	out.buf = buf;
	out.size = size;
	out.string = 1;
	ret = format_core(&out, fmt, ap);
	if (buf && size > 0) {
		if (out.pos >= size) {
			buf[size - 1] = '\0';
		} else {
			buf[out.pos] = '\0';
		}
	}
	return (ret);
}

int
snprintf(char *buf, size_t size, const char *fmt, ...)
{
	va_list	ap;
	int	ret;

	va_start(ap, fmt);
	ret = vsnprintf(buf, size, fmt, ap);
	va_end(ap);
	return (ret);
}

int
putchar(int c)
{
	return (fputc(c, stdout));
}

int
puts(const char *s)
{
	if (fwrite(s, 1, strlen(s), stdout) != strlen(s)) {
		return (EOF);
	}
	if (fputc('\n', stdout) == EOF) {
		return (EOF);
	}
	return (0);
}

static int
mode_flags(const char *mode)
{
	int	flags;
	int	plus;

	if (!mode || !mode[0]) {
		errno = EINVAL;
		return (-1);
	}

	plus = strchr(mode, '+') != 0;
	switch (mode[0]) {
	case 'r':
		flags = plus ? API_OPEN_RW : API_OPEN_READ;
		break;
	case 'w':
		flags = plus ? API_OPEN_RW : API_OPEN_WRITE;
		flags |= API_OPEN_CREATE | API_OPEN_TRUNC;
		break;
	case 'a':
		flags = plus ? API_OPEN_RW : API_OPEN_WRITE;
		flags |= API_OPEN_CREATE | API_OPEN_APPEND;
		break;
	default:
		errno = EINVAL;
		return (-1);
	}
	return (flags);
}

int
fputs(const char *text, FILE *stream)
{
	size_t	length;

	if (text == NULL || stream == NULL) {
		errno = EINVAL;
		return (EOF);
	}
	length = strlen(text);
	return (fwrite(text, 1, length, stream) == length ? 0 : EOF);
}

FILE *
fopen(const char *path, const char *mode)
{
	unsigned char	*buf;
	FILE		*stream;
	int		flags, fd;

	flags = mode_flags(mode);
	if (flags < 0) {
		return (0);
	}
	fd = dataOpen(path, flags);
	if (fd < 0) {
		return (0);
	}
	stream = malloc(sizeof(*stream));
	if (!stream) {
		dataClose(fd);
		return (0);
	}
	buf = malloc(BUFSIZ);
	if (!buf) {
		free(stream);
		dataClose(fd);
		return (0);
	}
	stream_init(stream, fd, FILE_OWNBUF, buf, BUFSIZ);
	if (flags & API_OPEN_READ) {
		stream->flags |= FILE_READ;
	}
	if (flags & API_OPEN_WRITE) {
		stream->flags |= FILE_WRITE;
	}
	return (stream);
}

int
fclose(FILE *stream)
{
	int	handles[IO_STANDARD_COUNT];
	int	ret;

	if (!stream) {
		errno = EINVAL;
		return (EOF);
	}
	ret = fflush(stream);
	if (stream->flags & FILE_STANDARD) {
		if (ioGetStandards(handles) < 0) {
			return (EOF);
		}
		handles[stream->fd] = IO_HANDLE_CLOSED;
		if (ioSetStandards(handles) < 0) {
			ret = EOF;
		}
		stream->eof = 1;
		stream->rpos = stream->rlen = stream->wpos = 0;
	} else {
		if (dataClose(stream->fd) < 0) {
			ret = EOF;
		}
		if (stream->flags & FILE_OWNBUF) {
			free(stream->buf);
		}
		free(stream);
	}
	return (ret);
}

int
fflush(FILE *stream)
{
	int	ret;

	if (!stream) {
		ret = 0;
		if (flush_write(stdout) != 0) {
			ret = EOF;
		}
		if (flush_write(stderr) != 0) {
			ret = EOF;
		}
		return (ret);
	}
	if (stream->flags & FILE_WRITE) {
		return (flush_write(stream));
	}
	stream->rpos = 0;
	stream->rlen = 0;
	return (0);
}

size_t
fread(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
	unsigned char	*p;
	size_t		available, chunk, total, done;
	ssize_t		n;

	if (!stream || !(stream->flags & FILE_READ)) {
		errno = EBADF;
		return (0);
	}
	if (size == 0 || nmemb == 0) {
		return (0);
	}
	if (nmemb > SIZE_MAX / size) {
		errno = EOVERFLOW;
		return (0);
	}
	total = size * nmemb;
	p = (unsigned char *)ptr;
	done = 0;
	while (done < total) {
		if (stream->rpos < stream->rlen) {
			available = stream->rlen - stream->rpos;
			chunk = total - done;
			if (chunk > available) {
				chunk = available;
			}
			memcpy(p + done, stream->buf + stream->rpos, chunk);
			stream->rpos += chunk;
			done += chunk;
			continue;
		}
		if (stream->buf != NULL && stream->cap != 0 &&
			total - done < stream->cap) {
			if (fill_read(stream) != 0) {
				break;
			}
			continue;
		}
		n = raw_read(stream, p + done, total - done);
		if (n < 0) {
			stream->err = 1;
			break;
		}
		if (n == 0) {
			stream->eof = 1;
			break;
		}
		done += (size_t)n;
	}
	return (done / size);
}

size_t
fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream)
{
	const unsigned char	*p;
	const unsigned char	*newline;
	size_t			available, chunk, total, done;

	if (!stream || !(stream->flags & FILE_WRITE)) {
		errno = EBADF;
		return (0);
	}
	if (size == 0 || nmemb == 0) {
		return (0);
	}
	if (nmemb > SIZE_MAX / size) {
		errno = EOVERFLOW;
		return (0);
	}
	total = size * nmemb;
	p = (const unsigned char *)ptr;
	if ((stream->flags & FILE_UNBUF) || !stream->buf || stream->cap == 0) {
		return (raw_write(stream, p, total) == 0 ? nmemb : 0);
	}
	done = 0;
	while (done < total) {
		if (stream->wpos == 0 && !(stream->flags & FILE_LINEBUF) &&
			total - done >= stream->cap) {
			if (raw_write(stream, p + done, total - done) != 0) {
				break;
			}
			done = total;
			continue;
		}
		available = stream->cap - stream->wpos;
		chunk = total - done;
		if (chunk > available) {
			chunk = available;
		}
		newline = NULL;
		if (stream->flags & FILE_LINEBUF) {
			newline = memchr(p + done, '\n', chunk);
			if (newline != NULL) {
				chunk = (size_t)(newline - (p + done)) + 1;
			}
		}
		memcpy(stream->buf + stream->wpos, p + done, chunk);
		stream->wpos += chunk;
		done += chunk;
		if ((stream->wpos == stream->cap || newline != NULL) &&
			flush_write(stream) != 0) {
			break;
		}
	}
	return (done / size);
}

int
fgetc(FILE *stream)
{
	unsigned char	c;

	if (fread(&c, 1, 1, stream) != 1) {
		return (EOF);
	}
	return (c);
}

int
fputc(int c, FILE *stream)
{
	return (put_byte(stream, (unsigned char)c));
}

char *
fgets(char *s, int size, FILE *stream)
{
	int	i, c;

	if (!s || size <= 0) {
		errno = EINVAL;
		return (0);
	}
	i = 0;
	while (i + 1 < size) {
		c = fgetc(stream);
		if (c == EOF) {
			break;
		}
		s[i++] = (char)c;
		if (c == '\n') {
			break;
		}
	}
	s[i] = '\0';
	if (i == 0) {
		return (0);
	}
	return (s);
}

int
fseek(FILE *stream, long offset, int whence)
{
	size_t	unread;

	if (!stream) {
		errno = ESPIPE;
		return (-1);
	}
	if (stream->flags & FILE_WRITE) {
		if (fflush(stream) != 0) {
			return (-1);
		}
	}
	unread = stream->rlen - stream->rpos;
	if ((stream->flags & FILE_READ) && whence == SEEK_CUR) {
		if (unread > INT64_MAX || offset < INT64_MIN + (long)unread) {
			errno = EINVAL;
			return (-1);
		}
		offset -= (long)unread;
	}
	if (dataSeek(stream_handle(stream), offset, whence) < 0) {
		stream->err = 1;
		return (-1);
	}
	stream->rpos = 0;
	stream->rlen = 0;
	stream->eof = 0;
	return (0);
}

long
ftell(FILE *stream)
{
	long	pos;

	if (!stream) {
		errno = ESPIPE;
		return (-1);
	}
	if (stream->flags & FILE_WRITE) {
		if (fflush(stream) != 0) {
			return (-1);
		}
	}
	pos = dataSeek(stream_handle(stream), 0, SEEK_CUR);
	if (pos < 0) {
		stream->err = 1;
		return (-1);
	}
	if (stream->flags & FILE_READ) {
		pos -= (long)(stream->rlen - stream->rpos);
	}
	return (pos);
}

int
feof(FILE *stream)
{
	return (stream ? stream->eof : 0);
}

int
ferror(FILE *stream)
{
	return (stream ? stream->err : 1);
}

void
clearerr(FILE *stream)
{
	if (stream) {
		stream->eof = 0;
		stream->err = 0;
	}
}

int
remove(const char *pathname)
{
	return (fsUnlink(pathname));
}

int
rename(const char *oldpath, const char *newpath)
{
	return (fsRename(oldpath, newpath));
}

int
vsscanf(const char *str, const char *fmt, va_list ap)
{
	const char	*s;
	const char	*f;
	int		count;
	int		nconv;

	if (str == NULL || fmt == NULL) {
		return (EOF);
	}

	count = 0;
	nconv = 0;
	s = str;
	f = fmt;

	while (*f != '\0') {
		int	suppress, width, len_mod;

		if (isspace((unsigned char)*f)) {
			while (isspace((unsigned char)*f)) {
				f++;
			}
			while (isspace((unsigned char)*s)) {
				s++;
			}
			continue;
		}

		if (*f != '%') {
			if (*s != *f) {
				break;
			}
			s++;
			f++;
			continue;
		}

		f++;
		if (*f == '%') {
			if (*s != '%') {
				break;
			}
			s++;
			f++;
			continue;
		}

		suppress = 0;
		if (*f == '*') {
			suppress = 1;
			f++;
		}

		width = 0;
		while (isdigit((unsigned char)*f)) {
			width = width * 10 + (*f - '0');
			f++;
		}
		if (width <= 0) {
			width = -1;
		}

		len_mod = 0;
		if (*f == 'h') {
			f++;
			if (*f == 'h') {
				len_mod = 2;
				f++;
			} else {
				len_mod = 1;
			}
		} else if (*f == 'l') {
			f++;
			if (*f == 'l') {
				len_mod = 4;
				f++;
			} else {
				len_mod = 3;
			}
		} else if (*f == 'z') {
			len_mod = 5;
			f++;
		}

		if (*f == 'n') {
			f++;
			if (!suppress) {
				int *p = va_arg(ap, int *);
				if (p != NULL) {
					*p = (int)(s - str);
				}
			}
			continue;
		}

		if (*f != 'c' && *f != '[') {
			while (isspace((unsigned char)*s)) {
				s++;
			}
		}

		if (*s == '\0') {
			break;
		}

		nconv++;

		if (*f == 'd' || *f == 'i') {
			char		buf[64];
			const char	*start;
			char		*end;
			long long	val;
			int		base;

			base = (*f == 'd') ? 10 : 0;
			start = s;

			if (width > 0 && width < (int)sizeof(buf) - 1) {
				int i = 0;
				if (*s == '+' || *s == '-') {
					buf[i++] = *s++;
				}
				while (*s && i < width &&
				    (isdigit((unsigned char)*s) ||
				    (base != 10 &&
				    isxdigit((unsigned char)*s)))) {
					buf[i++] = *s++;
				}
				buf[i] = '\0';
				val = strtol(buf, &end, base);
				if (end == buf) {
					s = start;
					break;
				}
			} else {
				val = strtol(s, &end, base);
				if (end == s) {
					break;
				}
				s = end;
			}

			if (!suppress) {
				if (len_mod == 2) {
					char *p = va_arg(ap, char *);
					if (p)
						*p = (char)val;
				} else if (len_mod == 1) {
					short *p = va_arg(ap, short *);
					if (p)
						*p = (short)val;
				} else if (len_mod == 4) {
					long long *p = va_arg(ap, long long *);
					if (p)
						*p = (long long)val;
				} else if (len_mod == 3 || len_mod == 5) {
					long *p = va_arg(ap, long *);
					if (p)
						*p = (long)val;
				} else {
					int *p = va_arg(ap, int *);
					if (p)
						*p = (int)val;
				}
				count++;
			}
			f++;
		} else if (*f == 'u' || *f == 'x' || *f == 'X' || *f == 'o' ||
			   *f == 'p') {
			char			buf[64];
			const char		*start;
			char			*end;
			unsigned long long	val;
			int			base;

			base = 10;
			if (*f == 'x' || *f == 'X' || *f == 'p') {
				base = 16;
			} else if (*f == 'o') {
				base = 8;
			}

			start = s;

			if (width > 0 && width < (int)sizeof(buf) - 1) {
				int i = 0;
				if (*s == '+' || *s == '-') {
					buf[i++] = *s++;
				}
				if (base == 16 && s[0] == '0' &&
					(s[1] == 'x' || s[1] == 'X') &&
					i + 2 <= width) {
					buf[i++] = *s++;
					buf[i++] = *s++;
				}
				while (*s && i < width &&
				    (isdigit((unsigned char)*s) ||
				    (base == 16 &&
				    isxdigit((unsigned char)*s)))) {
					buf[i++] = *s++;
				}
				buf[i] = '\0';
				val = strtoul(buf, &end, base);
				if (end == buf) {
					s = start;
					break;
				}
			} else {
				val = strtoul(s, &end, base);
				if (end == s) {
					break;
				}
				s = end;
			}

			if (!suppress) {
				if (*f == 'p') {
					void **p = va_arg(ap, void **);
					if (p)
						*p = (void *)(uintptr_t)val;
				} else if (len_mod == 2) {
					unsigned char *p =
						va_arg(ap, unsigned char *);
					if (p)
						*p = (unsigned char)val;
				} else if (len_mod == 1) {
					unsigned short *p =
						va_arg(ap, unsigned short *);
					if (p)
						*p = (unsigned short)val;
				} else if (len_mod == 4) {
					unsigned long long *p = va_arg(ap,
						unsigned long long *);
					if (p)
						*p = (unsigned long long)val;
				} else if (len_mod == 3 || len_mod == 5) {
					unsigned long *p =
						va_arg(ap, unsigned long *);
					if (p)
						*p = (unsigned long)val;
				} else {
					unsigned int *p =
						va_arg(ap, unsigned int *);
					if (p)
						*p = (unsigned int)val;
				}
				count++;
			}
			f++;
		} else if (*f == 'f' || *f == 'e' || *f == 'E' || *f == 'g' ||
			   *f == 'G') {
			char buf[128];
			const char *start = s;
			char *end;
			double val;

			if (width > 0 && width < (int)sizeof(buf) - 1) {
				int i = 0;
				while (*s && i < width &&
					!isspace((unsigned char)*s)) {
					buf[i++] = *s++;
				}
				buf[i] = '\0';
				val = strtod(buf, &end);
				if (end == buf) {
					s = start;
					break;
				}
			} else {
				val = strtod(s, &end);
				if (end == s) {
					break;
				}
				s = end;
			}

			if (!suppress) {
				if (len_mod == 3) {
					double *p = va_arg(ap, double *);
					if (p)
						*p = val;
				} else {
					float *p = va_arg(ap, float *);
					if (p)
						*p = (float)val;
				}
				count++;
			}
			f++;
		} else if (*f == 's') {
			char *dst = suppress ? NULL : va_arg(ap, char *);
			int len = 0;

			while (*s != '\0' && !isspace((unsigned char)*s) &&
				(width < 0 || len < width)) {
				if (dst != NULL) {
					dst[len] = *s;
				}
				len++;
				s++;
			}
			if (len == 0) {
				break;
			}
			if (dst != NULL) {
				dst[len] = '\0';
				count++;
			}
			f++;
		} else if (*f == 'c') {
			char *dst = suppress ? NULL : va_arg(ap, char *);
			int w = (width > 0) ? width : 1;
			int len = 0;

			while (*s != '\0' && len < w) {
				if (dst != NULL) {
					dst[len] = *s;
				}
				len++;
				s++;
			}
			if (len < w) {
				break;
			}
			if (dst != NULL) {
				count++;
			}
			f++;
		} else if (*f == '[') {
			char	set[256];
			char	*dst;
			int	invert, len;

			f++;
			invert = 0;
			if (*f == '^') {
				invert = 1;
				f++;
			}
			memset(set, 0, sizeof(set));
			if (*f == ']') {
				set[(unsigned char)']'] = 1;
				f++;
			}
			while (*f != '\0' && *f != ']') {
				if (*(f + 1) == '-' && *(f + 2) != '\0' &&
					*(f + 2) != ']') {
					unsigned int	c;
					unsigned char	c1, c2;

					c1 = (unsigned char)*f;
					c2 = (unsigned char)*(f + 2);
					if (c1 > c2) {
						unsigned char tmp = c1;
						c1 = c2;
						c2 = tmp;
					}
					for (c = c1; c <= c2; c++) {
						set[c] = 1;
					}
					f += 3;
				} else {
					set[(unsigned char)*f] = 1;
					f++;
				}
			}
			if (*f == ']') {
				f++;
			}

			dst = suppress ? NULL : va_arg(ap, char *);
			len = 0;

			while (*s != '\0' && (width < 0 || len < width)) {
				int match = set[(unsigned char)*s];
				if (invert)
					match = !match;
				if (!match)
					break;
				if (dst != NULL) {
					dst[len] = *s;
				}
				len++;
				s++;
			}
			if (len == 0)
				break;
			if (dst != NULL) {
				dst[len] = '\0';
				count++;
			}
		} else {
			break;
		}
	}

	if (nconv == 0 && *s == '\0') {
		return (EOF);
	}
	return (count);
}

int
sscanf(const char *str, const char *fmt, ...)
{
	va_list ap;
	int ret;

	va_start(ap, fmt);
	ret = vsscanf(str, fmt, ap);
	va_end(ap);
	return (ret);
}
