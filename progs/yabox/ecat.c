/* !DEFINES!

$define %type api_entity_stat as native entity stat descriptor
$define %type uint64_t as 64 bit unsigned
$define %type ecat_report as bounded formatted entity report
$define %func ecat_report_add as procedure with args struct ecat_report *,
	const char *, ...
$define %func ecat_write as function with args const char *, size_t
$define %func ecat_resolve as function with args const char *, char *, size_t
$define %func ecat_path as function with args const char *
$define %func ecat_read_path as function with args const char *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal ecat_resolve, ecat_path
$space %internal ecat_report_add, ecat_write
$space %internal ecat_read_path
$space %export main

*/

#include <errno.h>
#include <native.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "yabox.h"

struct ecat_report {
	char bytes[YBX_IO_BUFSIZE];
	size_t length;
	int error;
};

static void
ecat_report_add(struct ecat_report *report, const char *format, ...)
{
	va_list args;
	size_t available;
	int length;

	if (report->error != 0) {
		return;
	}
	available = sizeof(report->bytes) - report->length;
	va_start(args, format);
	length = vsnprintf(report->bytes + report->length, available, format,
	    args);
	va_end(args);
	if (length < 0) {
		report->error = EIO;
	} else if ((size_t)length >= available) {
		report->error = EOVERFLOW;
	} else {
		report->length += (size_t)length;
	}
}

static int
ecat_write(const char *buffer, size_t length)
{
	size_t done;
	ssize_t written;

	done = 0;
	while (done < length) {
		written = ioWriteStandardFlags(IO_STANDARD_OUTPUT, buffer + done,
		    length - done, 0);
		if (written < 0 && errno == EINTR) {
			continue;
		}
		if (written <= 0) {
			if (written == 0) {
				errno = EIO;
			}
			ybx_error("ecat", "stdout", errno);
			return (1);
		}
		done += (size_t)written;
	}
	return (0);
}

static int
ecat_resolve(const char *path, char *out, size_t outsz)
{
	if (!path || !path[0]) {
		errno = EINVAL;
		return (-1);
	}
	if (strncmp(path, "/Entity", 7) == 0) {
		return (ybx_copy_path(out, outsz, path));
	}
	if (ybx_copy_path(out, outsz, "/Entity/") != 0) {
		return (-1);
	}
	if (strlen(out) + strlen(path) + 1 > outsz) {
		errno = E2BIG;
		return (-1);
	}
	strcat(out, path);
	return (0);
}

static int
ecat_path(const char *path)
{
	struct ecat_report	report;
	char			full[YBX_PATH_MAX];
	struct api_entity_stat	st;
	uint64_t		value;
	int32_t			ivalue;
	int			handle;
	int			i;
	int			ret;

	if (ecat_resolve(path, full, sizeof(full)) != 0) {
		ybx_error("ecat", path, errno);
		return (1);
	}
	handle = entityOpen(full, ENTITY_ACCESS_READ);
	if (handle < 0) {
		ybx_error("ecat", full, errno);
		return (1);
	}
	ret = entityStat(handle, &st);
	if (ret != 0) {
		ybx_error("ecat", full, errno);
		entityClose(handle);
		return (1);
	}

	report.length = 0;
	report.error = 0;
	ecat_report_add(&report, "name:      %s\n", st.name);
	ecat_report_add(&report, "id:        %llu\n",
	    (unsigned long long)st.id);
	ecat_report_add(&report, "archetype: %u\n", (unsigned int)st.archetype);
	ecat_report_add(&report, "state:     %u\n", (unsigned int)st.state);
	ecat_report_add(&report, "flags:     %u\n", (unsigned int)st.flags);
	ecat_report_add(&report, "refs:      %d\n", (int)st.refs);
	ecat_report_add(&report, "owner:     %u\n", (unsigned int)st.owner_pid);
	ecat_report_add(&report, "uid/gid:   %u/%u\n", (unsigned int)st.uid,
	    (unsigned int)st.gid);
	ecat_report_add(&report, "euid/egid: %u/%u\n", (unsigned int)st.euid,
	    (unsigned int)st.egid);
	ecat_report_add(&report, "size:      %llu\n",
	    (unsigned long long)st.size);
	ecat_report_add(&report, "created:   %llu\n",
	    (unsigned long long)st.created);

	ecat_report_add(&report, "data:\n");
	if (st.archetype == API_ENTITY_ARCH_GENERIC) {
		for (i = 0; i < 8; i++) {
			if (entityGetData(handle, (uint32_t)i, &value) == 0) {
				ecat_report_add(&report, "  [%d] = %llu\n", i,
				    (unsigned long long)value);
			}
		}
	}
	ecat_report_add(&report, "i32:\n");
	for (i = 0; i < 8; i++) {
		if (entityGetI32(handle, (uint32_t)i, &ivalue) == 0) {
			ecat_report_add(&report, "  [%d] = %d\n", i, (int)ivalue);
		}
	}

	entityClose(handle);
	if (report.error != 0) {
		ybx_error("ecat", full, report.error);
		return (1);
	}
	return (ecat_write(report.bytes, report.length));
}

static int
ecat_read_path(const char *path)
{
	char			buf[256];
	char			full[YBX_PATH_MAX];
	ssize_t			n;
	int			handle;

	if (ecat_resolve(path, full, sizeof(full)) != 0) {
		ybx_error("ecat", path, errno);
		return (1);
	}
	handle = entityOpen(full, ENTITY_ACCESS_READ);
	if (handle < 0) {
		ybx_error("ecat", full, errno);
		return (1);
	}
	for (;;) {
		n = entityRead(handle, buf, sizeof(buf));
		if (n < 0) {
			ybx_error("ecat", full, errno);
			entityClose(handle);
			return (1);
		}
		if (n == 0) {
			break;
		}
		if (ecat_write(buf, (size_t)n) != 0) {
			entityClose(handle);
			return (1);
		}
	}
	entityClose(handle);
	return (0);
}

int
main(int argc, char **argv, char **envp)
{
	int	i, read_mode, status;

	(void)envp;
	if (argc < 2) {
		fprintf(stderr, "usage: ecat [-r] <entity-path>\n");
		return (1);
	}
	read_mode = 0;
	i = 1;
	if (strcmp(argv[1], "-r") == 0 || strcmp(argv[1], "--read") == 0) {
		read_mode = 1;
		i = 2;
	}
	if (i >= argc) {
		fprintf(stderr, "usage: ecat [-r] <entity-path>\n");
		return (1);
	}
	status = 0;
	for (; i < argc; i++) {
		if (read_mode ? ecat_read_path(argv[i]) != 0 :
		    ecat_path(argv[i]) != 0) {
			status = 1;
		}
	}
	return (status);
}
