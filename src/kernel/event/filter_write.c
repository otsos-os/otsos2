/* !DEFINES!

$define %type filter_ops_t as native kqueue write operation table

*/

/* !SPACE!

$space %export filter_write_ops

*/

#include <kernel/event/event.h>

const filter_ops_t filter_write_ops = {
	.filter = EVFILT_WRITE,
	.name = "write",
	.attach = filter_io_attach,
	.detach = filter_io_detach,
	.event = filter_io_event,
};
