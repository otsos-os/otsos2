/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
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

/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u16 as 16 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type int as 32 bit signed
$define %type char as 8 bit signed
$define %type kshell_help_ctx as command listing traversal state

$define %func kshell_set_boot_info as procedure with args int is_multiboot2
$define %func kshell_is_multiboot2 as function with args void
$define %func kshell_console_clear as procedure with args void
$define %func kshell_console_putc as procedure with args char c
$define %func kshell_console_write as procedure with args const char *s
$define %func kshell_console_write_int as procedure with args int value
$define %func kshell_console_write_ptr as procedure with args const void *ptr
$define %func kshell_request_open as procedure with args void
$define %func kshell_try_open_if_requested as function with args void
$define %func kshell_capture_begin as procedure with args char *buf, u32 cap
$define %func kshell_capture_end as function with args int *overflow
$define %func kshell_help_list_cb as function with args const char *cmd, void
*ctx
$define %func kshell_help_list as procedure with args void
$define %func kshell_help_command as procedure with args const char *cmd
$define %func kshell_execute_core as function with args int argc, char *argv[]
$define %func kshell_execute as function with args int argc, char *argv[]
$define %func kshell_run as procedure with args void

*/

/* !SPACE!

$space %export kshell_set_boot_info
$space %export kshell_is_multiboot2
$space %export kshell_console_clear
$space %export kshell_console_putc
$space %export kshell_console_write
$space %export kshell_console_write_int
$space %export kshell_console_write_ptr
$space %export kshell_request_open
$space %export kshell_try_open_if_requested
$space %internal kshell_capture_begin
$space %internal kshell_capture_end
$space %internal kshell_help_list_cb
$space %internal kshell_help_list
$space %internal kshell_help_command
$space %internal kshell_execute_core
$space %internal kshell_execute
$space %export kshell_run

*/

#include <kernel/cm/cm.h>
#include <kernel/drivers/fs/vfs/vfs.h>
#include <drm/rapi/kernel_ui.h>
#include <kernel/kshell/kshell.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

static volatile int	kshell_open_requested;
static int		kshell_is_active;
static char		*kshell_capture_buf;
static u32		kshell_capture_cap, kshell_capture_len;
static int		kshell_capture_overflow;
static int		g_kshell_is_multiboot2;

void
kshell_set_boot_info(int is_multiboot2)
{
	g_kshell_is_multiboot2 = is_multiboot2 ? 1 : 0;
}

int
kshell_is_multiboot2(void)
{
	return (g_kshell_is_multiboot2);
}

void
kshell_console_clear(void)
{
	kernel_gui_debug_clear();
}

void
kshell_console_putc(char c)
{
	if (kshell_capture_buf != NULL) {
		if (c == '\r') {
			return;
		}
		if (kshell_capture_len < kshell_capture_cap) {
			kshell_capture_buf[kshell_capture_len++] = c;
		} else {
			kshell_capture_overflow = 1;
		}
		return;
	}
	kernel_gui_debug_append(&c, 1);
}

void
kshell_console_write(const char *s)
{
	u32	index, length;

	if (s == NULL) {
		return;
	}
	length = (u32)strlen(s);
	if (kshell_capture_buf != NULL) {
		for (index = 0; index < length; index++) {
			kshell_console_putc(s[index]);
		}
	} else {
		kernel_gui_debug_append(s, length);
	}
}

void
kshell_console_write_int(int value)
{
	char	buf[32];

	itoa(value, buf, 10);
	kshell_console_write(buf);
}

void
kshell_console_write_ptr(const void *ptr)
{
	const char	*hex;
	u64		value;
	int		i;

	hex = "0123456789ABCDEF";
	value = (u64)ptr;
	kshell_console_write("0x");
	for (i = 15; i >= 0; i--) {
		u8	nibble;

		nibble = (u8)((value >> (i * 4)) & 0xF);
		kshell_console_putc(hex[nibble]);
	}
}

void
kshell_request_open(void)
{
	__atomic_store_n(&kshell_open_requested, 1, __ATOMIC_RELEASE);
	kernel_gui_request_debug();
}

int
kshell_try_open_if_requested(void)
{
	if (!__atomic_exchange_n(&kshell_open_requested, 0,
	    __ATOMIC_ACQ_REL)) {
		return (0);
	}
	if (!__atomic_load_n(&kshell_is_active, __ATOMIC_ACQUIRE)) {
		kshell_run();
	}
	return (1);
}

static void
kshell_capture_begin(char *buf, u32 cap)
{
	kshell_capture_buf = buf;
	kshell_capture_cap = cap;
	kshell_capture_len = 0;
	kshell_capture_overflow = 0;
}

static u32
kshell_capture_end(int *overflow)
{
	if (overflow) {
		*overflow = kshell_capture_overflow;
	}
	kshell_capture_buf = NULL;
	kshell_capture_cap = 0;
	return (kshell_capture_len);
}

struct kshell_help_ctx {
	int	first;
};

static int
kshell_help_list_cb(const char *cmd, void *ctx)
{
	char			key[128];
	struct kshell_help_ctx	*hc;

	hc = (struct kshell_help_ctx *)ctx;
	if (!cmd) {
		return (0);
	}
	if (strlen("Kshell.Commands.") + strlen(cmd) >= sizeof(key)) {
		return (0);
	}
	strcpy(key, "Kshell.Commands.");
	strcat(key, cmd);
	if (!cm_get_bool_default(0, "SYSTEM", key, "Enabled", 1)) {
		return (0);
	}
	if (hc->first) {
		kshell_console_write("commands:\n");
		hc->first = 0;
	}
	kshell_console_write("  ");
	kshell_console_write(cmd);
	kshell_console_write("\n");
	return (0);
}

static void
kshell_help_list(void)
{
	struct kshell_help_ctx	hc;

	hc.first = 1;
	cm_foreach_key(0, "SYSTEM", "Kshell.Commands", kshell_help_list_cb,
	    &hc);
	if (hc.first) {
		kshell_console_write("commands: <none>\n");
	}
	kshell_console_write("redirection:\n");
	kshell_console_write("  <command> > /absolute/path\n");
	kshell_console_write("use: help <command>\n");
}

static void
kshell_help_command(const char *cmd)
{
	char		desc[256];
	char		section[128], usage[128];
	int		desc_ok, usage_ok;

	if (strlen("Kshell.Commands.") + strlen(cmd) >= sizeof(section)) {
		kshell_console_write("help: unknown command: ");
		kshell_console_write(cmd);
		kshell_console_write("\n");
		return;
	}

	strcpy(section, "Kshell.Commands.");
	strcat(section, cmd);

	if (!cm_get_bool_default(0, "SYSTEM", section, "Enabled", 1)) {
		kshell_console_write("help: command disabled: ");
		kshell_console_write(cmd);
		kshell_console_write("\n");
		return;
	}

	desc_ok = (cm_get_string(0, "SYSTEM", section, "Description",
	    desc, sizeof(desc)) == 0);
	usage_ok = (cm_get_string(0, "SYSTEM", section, "Usage",
	    usage, sizeof(usage)) == 0);

	if (!desc_ok && !usage_ok) {
		kshell_console_write("help: unknown command: ");
		kshell_console_write(cmd);
		kshell_console_write("\n");
		return;
	}

	kshell_console_write(cmd);
	kshell_console_write("\n");
	if (usage_ok) {
		kshell_console_write("  usage: ");
		kshell_console_write(usage);
		kshell_console_write("\n");
	}
	if (desc_ok) {
		kshell_console_write("  ");
		kshell_console_write(desc);
		kshell_console_write("\n");
	}
}

static int
kshell_execute_core(int argc, char *argv[])
{
	if (argc == 0) {
		return (0);
	}

#ifdef CONFIG_KSHELL_CMD_HELP
	if (strcmp(argv[0], "help") == 0) {
		if (argc == 1) {
			kshell_help_list();
		} else {
			kshell_help_command(argv[1]);
		}
		return (0);
	}
#endif

#ifdef CONFIG_KSHELL_CMD_CLEAR
	if (strcmp(argv[0], "clear") == 0) {
		kshell_console_clear();
		return (0);
	}
#endif

#ifdef CONFIG_KSHELL_CMD_ECHO
	if (strcmp(argv[0], "echo") == 0) {
		return (kshell_echo_command(argc, argv));
	}
#endif

#ifdef CONFIG_KSHELL_CMD_DRM_SWITCH
	if (strcmp(argv[0], "drm_switch") == 0) {
		return (kshell_drm_switch_command(argc,
		    argv));
	}
#endif

#ifdef CONFIG_KSHELL_CMD_EXIT
	if (strcmp(argv[0], "exit") == 0) {
		return (1);
	}
#endif

	kshell_console_write("kshell: unknown command: ");
	kshell_console_write(argv[0]);
	kshell_console_write("\n");
	return (-1);
}

static int
kshell_execute(int argc, char *argv[])
{
	char		capture_buf[4096];
	const char	*redir_path;
	u32		out_size;
	int		cmd_argc, redir_index, i, rc, overflow;

	cmd_argc = argc;
	redir_index = -1;
	redir_path = NULL;

	for (i = 0; i < argc; i++) {
		if (argv[i][0] != '>') {
			continue;
		}

		redir_index = i;
		if (argv[i][1] != '\0') {
			redir_path = &argv[i][1];
			if (i + 1 != argc) {
				kshell_console_write("kshell: "
				    "unexpected tokens after "
				    "redirection\n");
				return (-1);
			}
		} else {
			if (i + 1 >= argc) {
				kshell_console_write("kshell: "
				    "missing file path after "
				    "'>'\n");
				return (-1);
			}
			redir_path = argv[i + 1];
			if (i + 2 != argc) {
				kshell_console_write("kshell: "
				    "unexpected tokens after "
				    "redirection\n");
				return (-1);
			}
		}
		cmd_argc = redir_index;
		break;
	}

	if (!redir_path) {
		return (kshell_execute_core(cmd_argc, argv));
	}

	if (cmd_argc == 0) {
		kshell_console_write("kshell: empty command "
		    "before redirection\n");
		return (-1);
	}

	if (redir_path[0] != '/') {
		kshell_console_write("kshell: redirection path "
		    "must be absolute\n");
		return (-1);
	}

	kshell_capture_begin(capture_buf, sizeof(capture_buf));
	rc = kshell_execute_core(cmd_argc, argv);
	overflow = 0;
	out_size = kshell_capture_end(&overflow);

	if (vfs_write_file(redir_path,
	    (const u8 *)capture_buf, out_size) != 0) {
		kshell_console_write("kshell: failed to write "
		    "redirection file: ");
		kshell_console_write(redir_path);
		kshell_console_write("\n");
		return (-1);
	}

	if (overflow) {
		kshell_console_write("kshell: output truncated "
		    "while redirecting\n");
	}

	return (rc);
}

void
kshell_run(void)
{
	char	line[KSHELL_MAX_LINE];
	char	*argv[KSHELL_MAX_ARGS];
	char	prompt[64];
	int	length, result, expected;

	expected = 0;
	if (!__atomic_compare_exchange_n(&kshell_is_active, &expected, 1,
	    0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
		return;
	}
	result = kernel_gui_debug_begin("Kernel diagnostics");
	if (result != 0) {
		klog("[KSHELL] graphical diagnostics unavailable: %d\n",
		    result);
		kernel_gui_release();
		__atomic_store_n(&kshell_is_active, 0, __ATOMIC_RELEASE);
		return;
	}
	cm_get_string_default(0, "SYSTEM", "Kshell", "Prompt",
	    prompt, sizeof(prompt), "Command");
	kshell_console_write("Use help to inspect available commands.\n");
	for (;;) {
		memset(line, 0, sizeof(line));
		length = kernel_gui_read_command(line, sizeof(line), prompt);
		if (length < 0) {
			break;
		}
		kshell_console_write(prompt);
		kshell_console_write(" ");
		kshell_console_write(line);
		kshell_console_write("\n");
		result = kshell_execute(kshell_parse_line(line, argv,
		    KSHELL_MAX_ARGS), argv);
		(void)kernel_gui_poll();
		if (result == 1) {
			break;
		}
	}
	memset(line, 0, sizeof(line));
	__atomic_store_n(&kshell_open_requested, 0, __ATOMIC_RELEASE);
	kernel_gui_release();
	__atomic_store_n(&kshell_is_active, 0, __ATOMIC_RELEASE);
}
