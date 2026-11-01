# Epoll over kqueue

The Linux syscall adapter owns fd lookup, errno translation, the packed
12-byte event ABI, interest identity, signal masks and nesting policy.
`kernel/event` owns subscriptions, ready queues and sleeping. It contains
no POSIX filter registration, Linux syscall calls or boot-time POSIX hook.

An epoll fd uses the existing open-file entity and a vnode operation table.
The file owns an `ENTITY_ARCH_KQUEUE` reference created without allocating
a native userspace handle. Each interest owns one target-file pin and one
bound `EVFILT_POLL` knote. This generic filter accepts a vnode and a readiness
mask; it has no Linux fd lookup or epoll-specific state. Linux ERR/HUP policy
is added by the adapter. `EV_CLEAR`, `EV_DISPATCH` and `EV_EXCLUSIVE` implement
edge, one-shot and exclusive delivery respectively.

## Publication

Pipe, INET endpoint, UNIX socket and terminal resources own subscription
lists in `event_source_t`. PTY master and slave have separate sources.
Vnode `poll_fn` operations query readiness and attach consumer-owned,
intrusive `event_watch_t` records. DevFS forwards the operation supplied by
the device owner; it does not identify devices by callback comparison.

Notification masks are wake hints, not assertions of ERR/HUP. The filter
queries readiness again before queuing and collecting an event. Producers
notify readers and consumption notifies writers. In particular, an ET
subscription can receive a fresh write while old data remains unread,
without its own partial read creating a new incoming edge.

Native read/write filters use the same sources and bind the entity identity
at registration. Numeric handle reuse and the process running an interrupt
do not change the selected target. `poll` and `select` allocate temporary
kqueues using `api/posix/readiness.c`; they share the persistent epoll
filter and wait core. There is no global POSIX wake channel or process-table
readiness scan.

Every kqueue also owns a source. Queue readability propagates through nested
subscriptions. LT collection rotates an active entry without transiently
emptying the queue and returns each entry at most once in a batch.

## Ownership and locking

Entity refs pin backing memory. `POSIX_FILE_FDS` separately counts actual
descriptors: registration and in-flight syscall pins do not keep a target
logically open. All descriptor creation, dup/fork and close paths maintain
this count. `POSIX_FILE_INTERESTS` is the intrusive reverse interest list on
that same entity. The final close removes its registrations directly, without
searching other processes. Interest identity is `(fd, entity generation)`;
an old open file retained by dup and a reused fd can coexist in an epoll.

`event_lock` protects queue state, source lists, descriptor metadata and
interest-graph changes. Resource I/O follows the kernel's existing BKL
serialization; this change does not make unlocked resource buffers safe
after removing the BKL. The sleep interlock publishes the waiter before
releasing the event lock. Signal publication uses that same interlock.
Deadlines are installed before sleeping and cleared afterwards.

Source callbacks may query readiness and queue events, but must not sleep,
allocate, release ownership or mutate the traversed source list. A source
is destroyed before its owner's memory or reusable slot is cleared.
Interests are unlinked under the event lock and backing refs are released
after unlocking, so recursive file destruction cannot invalidate traversal.

Nested epoll forms a DAG. ADD checks cycles and the longest path through
both descendants and ancestors; the maximum chain is five epoll queues.
Interest lookup is linear in one instance's interests; unlink is constant
time through intrusive links. Notification cost depends on that resource's
subscribers, not on the total process or descriptor count.

## ABI and validation

Syscalls 213, 232, 233, 281, 291 and 441 provide create, wait, ctl, pwait,
create1 and pwait2. Timed waits use the kernel timer's tick granularity.
EPOLLWAKEUP is accepted without suspend inhibition: the personality does
not grant Linux CAP_BLOCK_SUSPEND. Devices without a poll operation and
regular files are rejected by epoll with EPERM. File poll operations must
be supplied by the owning backend as its driver support is added.

Temporary masks exclude SIGKILL/SIGSTOP. On EINTR, delivery uses the temporary
mask and the signal frame records the pre-wait mask for sigreturn.

Build from `src` with `make ../bin/kernel.bin`. The code and architecture
were inspected statically; the guest runtime remains to be checked by the
user with Xorg. No test program or QEMU run is part of this change. After
building the boot image with the new kernel, run:

```text
/usr/lib/xorg/Xorg :0 -config /dev/null -verbose 3
```

Do not pass a literal `&` to Xorg in the guest shell. Successful epoll setup
does not establish support for all of Xorg's remaining Linux syscalls or
hardware backends; its next log establishes the next missing requirement.
