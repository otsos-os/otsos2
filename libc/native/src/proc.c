/* !DEFINES!

$define %func procClone as function with args uint64_t flags, void *child_stack,
	uint64_t ptid
$define %func procCopy as function with args void
$define %func procSpawnAbi as function with args const char *path, char *const
	argv[], char *const envp[], uint32_t abi
$define %func procSpawn as function with args const char *path, char *const
	argv[], char *const envp[]
$define %func procSpawnNative as function with args const char *path, char
	*const argv[], char *const envp[]
$define %func procSpawnIo as function with args const char *path, char *const
	argv[], char *const envp[], const int standard_io[IO_STANDARD_COUNT],
	uint32_t abi
$define %func procWait as function with args int *status
$define %func procTryWait as function with args int *status
$define %func procOpen as function with args uint32_t pid
$define %func procClose as function with args int handle
$define %func procExitCode as function with args int handle, int *code
$define %func procWaitHandle as function with args int handle, int *code
$define %func procNotify as function with args int handle, int mode
$define %func procUpcall as function with args void (*handler)(uint64_t,
	uint64_t, int), int special
$define %func apcAlert as function with args uint64_t spins
$define %func apcQueue as function with args uint32_t tid, void
	(*handler)(uint64_t, uint64_t, int), uint64_t arg
$define %func apcReturn as procedure with args void
$define %func procRun as function with args const char *path, char *const
	argv[], char *const envp[], int *status
$define %func procExit as procedure with args int code
$define %func procKill as function with args uint32_t pid, int sig
$define %func procList as function with args struct api_proc_info *buf, uint32_t
	max_entries
$define %func procGetpid as function with args void
$define %func procGetppid as function with args void
$define %func procGettid as function with args void
$define %func procPerm as function with args uint32_t pid
$define %func threadExit as procedure with args int code
$define %func threadJoin as function with args uint32_t tid, int *status
$define %func procExitGroup as procedure with args int code
$define %func procSetTidAddress as function with args uint64_t tidptr
$define %func procSetsid as function with args void
$define %func procGetsid as function with args void
$define %func kusrAuth as function with args const char *password
$define %func personality as function with args long mode
$define %func procFreeArguments as procedure with args char **arguments
$define %func procParseArguments as function with args const char *input, char
	***arguments
$define %func procSpawnArguments as function with args const char *path, const
	char *arguments, const char *file, uint32_t abi
$define %func procShell as function with args const char *command

*/

/* !SPACE!

$space %export procClone
$space %export procCopy
$space %export procSpawnAbi
$space %export procSpawn
$space %export procSpawnNative
$space %export procSpawnIo
$space %export procWait
$space %export procTryWait
$space %export procOpen
$space %export procClose
$space %export procExitCode
$space %export procWaitHandle
$space %export procNotify
$space %export procUpcall
$space %export apcAlert
$space %export apcQueue
$space %export apcReturn
$space %export procRun
$space %export procExit
$space %export procKill
$space %export procList
$space %export procGetpid
$space %export procGetppid
$space %export procGettid
$space %export procPerm
$space %export threadExit
$space %export threadJoin
$space %export procExitGroup
$space %export procSetTidAddress
$space %export procSetsid
$space %export procGetsid
$space %export kusrAuth
$space %export personality
$space %export procFreeArguments
$space %export procParseArguments
$space %export procSpawnArguments
$space %export procShell

*/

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
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <native.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "private.h"

extern char **environ;

long
procClone(uint64_t flags, void *child_stack, uint64_t ptid)
{
	return (__sysret(__syscall3(CALL_PROC_CLONE, (long)flags,
	    (long)child_stack, (long)ptid)));
}

int
procCopy(void)
{
	return (__sysret_int(__syscall0(CALL_PROC_COPY)));
}

int
procSpawnAbi(const char *path, char *const argv[], char *const envp[],
    uint32_t abi)
{
	struct api_proc_spawn_args args;

	memset(&args, 0, sizeof(args));
	args.size = sizeof(args);
	args.flags = 0;
	args.abi = abi;
	args.standard_io[0] = -1;
	args.standard_io[1] = -1;
	args.standard_io[2] = -1;
	args.path = path;
	args.argv = (const char *const *)argv;
	args.envp = (const char *const *)envp;
	return (__sysret_int(__syscall1(CALL_PROC_SPAWN, (long)&args)));
}

int
procSpawn(const char *path, char *const argv[], char *const envp[])
{
	return (procSpawnAbi(path, argv, envp, API_PROC_SPAWN_ABI_POSIX));
}

int
procSpawnNative(const char *path, char *const argv[], char *const envp[])
{
	return (procSpawnAbi(path, argv, envp, API_PROC_SPAWN_ABI_NATIVE));
}

int
procSpawnIo(const char *path, char *const argv[], char *const envp[],
    const int standard_io[IO_STANDARD_COUNT], uint32_t abi)
{
	struct api_proc_spawn_args args;

	if (standard_io == NULL) {
		errno = EINVAL;
		return (-1);
	}
	memset(&args, 0, sizeof(args));
	args.size = sizeof(args);
	args.flags = API_PROC_SPAWN_SET_STDIO;
	args.abi = abi;
	args.path = path;
	args.argv = (const char *const *)argv;
	args.envp = (const char *const *)envp;
	memcpy(args.standard_io, standard_io, sizeof(args.standard_io));
	return (__sysret_int(__syscall1(CALL_PROC_SPAWN, (long)&args)));
}

int
procWait(int *status)
{
	return (__sysret_int(__syscall1(CALL_PROC_WAIT, (long)status)));
}

int
procTryWait(int *status)
{
	return (__sysret_int(__syscall1(CALL_PROC_TRYWAIT, (long)status)));
}

int
procOpen(uint32_t pid)
{
	return (__sysret_int(__syscall1(CALL_PROC_OPEN, (long)pid)));
}

int
procClose(int handle)
{
	return (__sysret_int(__syscall1(CALL_PROC_CLOSE, (long)handle)));
}

int
procExitCode(int handle, int *code)
{
	return (__sysret_int(
	    __syscall2(CALL_PROC_EXITCODE, (long)handle, (long)code)));
}

int
procWaitHandle(int handle, int *code)
{
	return (__sysret_int(
	    __syscall2(CALL_PROC_WAITH, (long)handle, (long)code)));
}

int
procNotify(int handle, int mode)
{
	return (__sysret_int(
	    __syscall2(CALL_PROC_NOTIFY, (long)handle, (long)mode)));
}

int
procUpcall(void (*handler)(uint64_t, uint64_t, int), int special)
{
	return (__sysret_int(
	    __syscall2(CALL_PROC_UPCALL, (long)handler, (long)special)));
}

int
apcAlert(uint64_t spins)
{
	return (__sysret_int(__syscall1(CALL_APC_ALERT, (long)spins)));
}

int
apcQueue(uint32_t tid, void (*handler)(uint64_t, uint64_t, int), uint64_t arg)
{
	return (__sysret_int(__syscall3(CALL_APC_QUEUE, (long)tid,
	    (long)handler, (long)arg)));
}

void
apcReturn(void)
{
	(void)__syscall0(CALL_APC_RETURN);
}

int
procRun(const char *path, char *const argv[], char *const envp[], int *status)
{
	int pid, got;

	pid = procSpawn(path, argv, envp);
	if (pid < 0) {
		return (-1);
	}
	got = procWait(status);
	if (got < 0) {
		return (-1);
	}
	return (got);
}

void
procExit(int code)
{
	__syscall1(CALL_PROC_EXIT, (long)code);
	for (;;) {
	}
}

int
procKill(uint32_t pid, int sig)
{
	return (__sysret_int(__syscall2(CALL_PROC_KILL, (long)pid, (long)sig)));
}

int
procList(struct api_proc_info *buf, uint32_t max_entries)
{
	struct sysctl_io io;

	if (!buf || !max_entries) {
		errno = EINVAL;
		return (-1);
	}
	io = (struct sysctl_io){"kern.proc.all", buf,
	    max_entries * sizeof(*buf), SYSCTL_TABLE, SYSCTL_PREFIX};
	if (sysctlReadv(&io, 1) < 0) {
		return (-1);
	}
	return ((int)(io.length / sizeof(*buf)));
}

int
procGetpid(void)
{
	return (__sysret_int(__syscall0(CALL_PROC_GETPID)));
}

int
procGetppid(void)
{
	return (__sysret_int(__syscall0(CALL_PROC_GETPPID)));
}

int
procGettid(void)
{
	return (__sysret_int(__syscall0(CALL_PROC_GETTID)));
}
int
procPerm(uint32_t pid)
{
	return (__sysret_int(__syscall1(CALL_PROC_PERM, (long)pid)));
}

void
threadExit(int code)
{
	__syscall1(CALL_PROC_THREAD_EXIT, (long)code);
	for (;;) {
	}
}

int
threadJoin(uint32_t tid, int *status)
{
	return (__sysret_int(
	    __syscall2(CALL_PROC_THREAD_JOIN, (long)tid, (long)status)));
}

void
procExitGroup(int code)
{
	__syscall1(CALL_PROC_EXIT_GROUP, (long)code);
	for (;;) {
	}
}

int
procSetTidAddress(uint64_t tidptr)
{
	return (__sysret_int(__syscall1(CALL_PROC_SET_TID_ADDR, (long)tidptr)));
}

int
procSetsid(void)
{
	return (__sysret_int(__syscall0(CALL_PROC_SETSID)));
}

int
procGetsid(void)
{
	return (__sysret_int(__syscall0(CALL_PROC_GETSID)));
}

int
kusrAuth(const char *password)
{
	return (__sysret_int(__syscall1(CALL_KUSR_AUTH, (long)password)));
}

long
personality(long mode)
{
	return (__sysret(__syscall1(CALL_PERSONALITY, mode)));
}

void
procFreeArguments(char **arguments)
{
	size_t i;

	if (arguments == NULL) {
		return;
	}
	for (i = 0; arguments[i] != NULL; i++) {
		free(arguments[i]);
	}
	free(arguments);
}

int
procParseArguments(const char *input, char ***arguments)
{
	char **list;
	char *word;
	const char *cursor;
	size_t length, pos, count;
	char quote;

	if (input == NULL || arguments == NULL) {
		errno = EINVAL;
		return (-1);
	}
	*arguments = NULL;
	length = strlen(input);
	if (length > 65536) {
		errno = E2BIG;
		return (-1);
	}
	list = calloc(length + 2, sizeof(*list));
	word = malloc(length + 1);
	if (list == NULL || word == NULL) {
		free(list);
		free(word);
		errno = ENOMEM;
		return (-1);
	}
	count = 0;
	cursor = input;
	while (*cursor != '\0') {
		while (*cursor == ' ' || *cursor == '\t') {
			cursor++;
		}
		if (*cursor == '\0') {
			break;
		}
		pos = 0;
		quote = 0;
		while (*cursor != '\0') {
			if (quote == 0 && (*cursor == ' ' || *cursor == '\t')) {
				break;
			}
			if (*cursor == '\\' && quote != '\'') {
				cursor++;
				if (*cursor == '\0') {
					quote = '\\';
					break;
				}
				word[pos++] = *cursor++;
			} else if (*cursor == '\'' || *cursor == '"') {
				if (quote == *cursor) {
					quote = 0;
					cursor++;
				} else if (quote == 0) {
					quote = *cursor++;
				} else {
					word[pos++] = *cursor++;
				}
			} else {
				word[pos++] = *cursor++;
			}
		}
		if (quote != 0) {
			procFreeArguments(list);
			free(word);
			errno = EINVAL;
			return (-1);
		}
		word[pos] = '\0';
		list[count] = malloc(pos + 1);
		if (list[count] == NULL) {
			procFreeArguments(list);
			free(word);
			errno = ENOMEM;
			return (-1);
		}
		memcpy(list[count++], word, pos + 1);
	}
	free(word);
	*arguments = list;
	return ((int)count);
}

int
procSpawnArguments(const char *path, const char *arguments, const char *file,
    uint32_t abi)
{
	char **parsed, **argv;
	int count, i, pid, saved_errno;

	if (path == NULL || path[0] == '\0') {
		errno = EINVAL;
		return (-1);
	}
	count = procParseArguments(arguments != NULL ? arguments : "", &parsed);
	if (count < 0) {
		return (-1);
	}
	argv = calloc((size_t)count + 3, sizeof(*argv));
	if (argv == NULL) {
		procFreeArguments(parsed);
		errno = ENOMEM;
		return (-1);
	}
	argv[0] = (char *)path;
	for (i = 0; i < count; i++) {
		argv[i + 1] = parsed[i];
	}
	if (file != NULL) {
		argv[count + 1] = (char *)file;
	}
	pid = procSpawnAbi(path, argv, environ, abi);
	saved_errno = errno;
	free(argv);
	procFreeArguments(parsed);
	errno = saved_errno;
	return (pid);
}

int
procShell(const char *command)
{
	char *argv[4];

	if (command == NULL) {
		errno = EINVAL;
		return (-1);
	}
	argv[0] = "sh";
	argv[1] = "-c";
	argv[2] = (char *)command;
	argv[3] = NULL;
	return (procSpawnNative("/usr/bin/sh", argv, environ));
}
