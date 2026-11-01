/*
 * hello - simple userspace test program
 */

#include <native.h>
#include <string.h>

int
main(void)
{
	const char *msg;
	int output;

	msg = "Hello from hello.bin\n";
	output = ioGetStandard(IO_STANDARD_OUTPUT);
	return (entityWrite(output, msg, strlen(msg)) < 0 ? 1 : 0);
}
