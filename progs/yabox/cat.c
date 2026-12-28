/* !DEFINES!

$define %type ssize_t as signed I/O result
$define %func cat_file as function with args const char *
$define %func main as start with args int, char **, char **

*/

/* !SPACE!

$space %internal cat_file
$space %export main

*/

#include <errno.h>
#include <string.h>
#include <native.h>
#include "yabox.h"

static int
cat_file(const char *path)
{
	char	buf[YBX_IO_BUFSIZE];
	ssize_t got;
	int input, output, code;

	input = path ? dataOpen(path, API_OPEN_READ) :
	    ioGetStandard(IO_STANDARD_INPUT);
	output = ioGetStandard(IO_STANDARD_OUTPUT);
	if (input < 0) {
		ybx_error("cat", path, errno);
		return (1);
	}
	code = 0;
	for (;;) {
		got = dataRead(input, buf, sizeof(buf));
		if (got < 0 && errno == EINTR) {
			continue;
		}
		if (got < 0) {
			ybx_error("cat", path, errno);
			code = 1;
			break;
		}
		if (!got) {
			break;
		}
		if (dataWriteFull(output, buf, got) < 0) {
			ybx_error("cat", "stdout", errno);
			code = 1;
			break;
		}
	}
	if (path && dataClose(input) < 0) {
		ybx_error("cat", path, errno);
		return (1);
	}
	return (code);
}

int
main(int argc, char **argv, char **envp)
{
	int	i, status;

	(void)envp;
	if (argc < 2) {
		return (cat_file(NULL));
	}
	status = 0;
	for (i = 1; i < argc; i++) {
		if (cat_file(strcmp(argv[i], "-") ? argv[i] : NULL) != 0) {
			status = 1;
		}
	}
	return (status);
}
