/* !DEFINES!

$define %type filter_ops_t as native kqueue read operation table

*/

/* !SPACE!

$space %export filter_read_ops

*/

#include <kernel/event/event.h>

const filter_ops_t filter_read_ops = {
	.filter = EVFILT_READ,
	.name = "read",
	.attach = filter_io_attach,
	.detach = filter_io_detach,
	.event = filter_io_event,
};
