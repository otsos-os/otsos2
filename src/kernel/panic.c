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
$define %type registers_t as struct with CPU register snapshot
$define %type rapi_emergency_t as prepared raw display lease
$define %type rapi_canvas_t as bounded emergency pixel drawing context

$define %func panic_emit as procedure with args const char *fmt, ...
$define %func panic_resolve as function with args u64 address, u64 *physical
$define %func panic_read_memory as function with args u64 address, void *buffer,
	u32 length
$define %func panic_screen_begin as procedure with args void
$define %func panic_screen_flush as procedure with args void
$define %func dump_memory as procedure with args u64 addr, int count
$define %func print_stack_trace as procedure with args u64 rbp
$define %func panic_emit_raw as procedure with args const char *s
$define %func kernel_panic as procedure with args registers_t *regs
$define %func panic as procedure with args const char *format, ...

*/

/* !SPACE!

$space %internal panic_emit
$space %internal panic_resolve
$space %internal panic_read_memory
$space %internal panic_screen_begin
$space %internal panic_screen_flush
$space %export dump_memory
$space %export print_stack_trace
$space %internal panic_emit_raw
$space %export kernel_panic
$space %export panic

*/

#include <kernel/interrupts/trap.h>
#include <kernel/panic.h>
#include <drm/rapi/rapi.h>
#include <kernel/smp/smp.h>
#include <mm/vm/pmap.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

#define PANIC_TEXT_SIZE 16384U

_Static_assert(__builtin_offsetof(registers_t, int_no) == 120,
	"IDT assembly saved interrupt offset");
_Static_assert(__builtin_offsetof(registers_t, cs) == 144,
	"IDT assembly saved CS offset");

static rapi_emergency_t panic_display;
static rapi_canvas_t panic_canvas;
static char panic_text[PANIC_TEXT_SIZE];
static u32 panic_text_length;
static int panic_display_ready;
static int panic_in_progress;
static const char panic_stop_warning[] =
	"[PANIC] CPU quiescence "
	"unavailable; emergency display not taken over.\n";
static const char panic_title[] = "Kernel panic";
static const char panic_intro[] = "An unrecoverable error stopped the system.";
static const char panic_footer[] = "The system is halted. Restart to continue.";

static void
panic_emit(const char *fmt, ...);

static int
panic_resolve(u64 address, u64 *physical)
{
	const u64 *table;
	u64 entry, table_address, mask;
	u32 level, index;

	if ((u64)((s64)(address << 16) >> 16) != address) {
		return (0);
	}
	table_address = pmap_get_cr3() & PTE_ADDR_MASK;
	for (level = 0; level < 4; level++) {
		table = pmap_direct_map(table_address, PAGE_SIZE);
		if (table == NULL) {
			return (0);
		}
		index = (u32)((address >> (39 - level * 9)) & 0x1FF);
		entry = __atomic_load_n(&table[index], __ATOMIC_ACQUIRE);
		if (!(entry & PTE_PRESENT)) {
			return (0);
		}
		if (level == 0 && (entry & PTE_HUGE)) {
			return (0);
		}
		if (level == 3 || (entry & PTE_HUGE)) {
			mask = level == 1   ? 0x3FFFFFFFULL
			       : level == 2 ? 0x1FFFFFULL
					    : 0xFFFULL;
			*physical = (entry & PTE_ADDR_MASK & ~mask) |
				    (address & mask);
			return (pmap_direct_map(*physical, 1) != NULL);
		}
		table_address = entry & PTE_ADDR_MASK;
	}
	return (0);
}

static int
panic_read_memory(u64 address, void *buffer, u32 length)
{
	const volatile u8 *source;
	u8 *bytes;
	u64 physical;
	u32 index;

	if (length != 0 && address > ~0ULL - (length - 1)) {
		return (0);
	}
	bytes = buffer;
	for (index = 0; index < length; index++) {
		if (!panic_resolve(address + index, &physical)) {
			return (0);
		}
		source = pmap_direct_map(physical, 1);
		if (source == NULL) {
			return (0);
		}
		bytes[index] = *source;
	}
	return (1);
}

static void
panic_screen_begin(void)
{
	rapi_text_style_t style;
	rapi_box_t bounds;

	panic_text_length = 0;
	panic_display_ready = 0;
	if (!smp_panic_stop_others()) {
		stdio_log_write(panic_stop_warning,
			sizeof(panic_stop_warning) - 1);
		return;
	}
	if (rapi_emergency_begin(&panic_display) < 0 ||
		rapi_canvas_init(&panic_canvas, &panic_display.surface,
			&panic_display.damage) < 0) {
		return;
	}
	panic_display_ready = 1;
	bounds.x = 0;
	bounds.y = 0;
	bounds.width = panic_display.surface.width;
	bounds.height = panic_display.surface.height;
	rapi_draw_fill(&panic_canvas, bounds, RAPI_RGB(0, 0, 0));
	rapi_draw_frame(&panic_canvas, bounds, 2, RAPI_RGB(160, 40, 40));
	style.font = rapi_font_default();
	style.foreground = RAPI_RGB(255, 255, 255);
	style.background = RAPI_RGB(0, 0, 0);
	style.scale = 2;
	style.flags = RAPI_TEXT_WRAP;
	bounds.x = 24;
	bounds.y = 20;
	bounds.width = bounds.width > 48 ? bounds.width - 48 : 0;
	bounds.height = 40;
	rapi_draw_text(&panic_canvas, bounds, panic_title,
		sizeof(panic_title) - 1, &style);
	style.scale = 1;
	bounds.y = 68;
	bounds.height = 32;
	rapi_draw_text(&panic_canvas, bounds, panic_intro,
		sizeof(panic_intro) - 1, &style);
	/* Present before inspecting damaged code and stack mappings. */
	if (rapi_emergency_end(&panic_display) < 0) {
		panic_display_ready = 0;
	}
}

static void
panic_screen_flush(void)
{
	rapi_text_style_t style;
	rapi_box_t bounds;

	if (!panic_display_ready) {
		return;
	}
	style.font = rapi_font_default();
	style.foreground = RAPI_RGB(232, 232, 232);
	style.background = RAPI_RGB(0, 0, 0);
	style.scale = 1;
	style.flags = RAPI_TEXT_WRAP;
	bounds.x = 24;
	bounds.y = 112;
	bounds.width = panic_display.surface.width > 48
			       ? panic_display.surface.width - 48
			       : 0;
	bounds.height = panic_display.surface.height > 160
				? panic_display.surface.height - 160
				: 0;
	rapi_draw_fill(&panic_canvas, bounds, RAPI_RGB(0, 0, 0));
	rapi_draw_text(&panic_canvas, bounds, panic_text, panic_text_length,
		&style);
	bounds.y = panic_display.surface.height > 32
			   ? (s32)panic_display.surface.height - 32
			   : 0;
	bounds.height = 24;
	rapi_draw_text(&panic_canvas, bounds, panic_footer,
		sizeof(panic_footer) - 1, &style);
	(void)rapi_emergency_end(&panic_display);
}

static const char *exception_messages[] = {"Division By Zero", "Debug",
	"Non Maskable Interrupt", "Breakpoint", "Into Detected Overflow",
	"Out of Bounds", "Invalid Opcode", "No Coprocessor", "Double Fault",
	"Coprocessor Segment Overrun", "Bad TSS", "Segment Not Present",
	"Stack Fault", "General Protection Fault", "Page Fault",
	"Unknown Interrupt", "Coprocessor Fault", "Alignment Check",
	"Machine Check", "SIMD Floating-Point", "Virtualization",
	"Control Protection", "Reserved", "Reserved", "Reserved", "Reserved",
	"Reserved", "Reserved", "Reserved", "Reserved", "Reserved", "Security",
	"Reserved"};

void
dump_memory(u64 addr, int count)
{
	int index;
	char buf[3];
	u8 byte;

	for (index = 0; index < count; index++) {
		if (index > 0 && index % 16 == 0) {
			panic_emit("\n");
		}
		if (addr > ~0ULL - (u64)index ||
			!panic_read_memory(addr + (u64)index, &byte, 1)) {
			panic_emit("?? ");
			continue;
		}
		itoa(byte, buf, 16);
		if (byte < 16) {
			panic_emit("0");
		}
		panic_emit("%s ", buf);
	}
	panic_emit("\n");
}

void
print_stack_trace(u64 rbp)
{
	u64 frame[2], next;
	int index;

	panic_emit("\nStack Trace:\n");
	next = rbp;
	for (index = 0; index < 8 && next != 0; index++) {
		if ((next & (sizeof(u64) - 1)) != 0 ||
			!panic_read_memory(next, frame, sizeof(frame))) {
			panic_emit("  [unavailable frame at %p]\n",
				(void *)next);
			break;
		}
		panic_emit("  [%d] %p\n", index, (void *)frame[1]);
		if (frame[0] <= next) {
			break;
		}
		next = frame[0];
	}
}

static void
panic_emit_raw(const char *s)
{
	u32 length, copy;

	length = (u32)strlen(s);
	stdio_log_write(s, length);
	copy = length;
	if (copy > PANIC_TEXT_SIZE - panic_text_length) {
		copy = PANIC_TEXT_SIZE - panic_text_length;
	}
	memcpy(panic_text + panic_text_length, s, copy);
	panic_text_length += copy;
}

static void
panic_emit(const char *fmt, ...)
{
	char			buffer[512];
	__builtin_va_list	args;

	__builtin_va_start(args, fmt);
	vsnprintf(buffer, sizeof(buffer), fmt, args);
	__builtin_va_end(args);
	panic_emit_raw(buffer);
}

void
kernel_panic(registers_t *regs)
{
	struct {
		u16	limit;
		u64	base;
	} __attribute__((packed)) gdtr, idtr;
	const char *msg;
	u64 cr0, cr2, cr3, cr4;

	if (__atomic_exchange_n(&panic_in_progress, 1, __ATOMIC_ACQUIRE) != 0) {
		__asm__ volatile("cli");
		(void)smp_panic_handle_nmi();
		while (1) {
			__asm__ volatile("hlt");
		}
	}

	__asm__ volatile("cli");

	panic_screen_begin();

	msg = (regs->int_no < 32) ? exception_messages[regs->int_no]
				  : "Unexpected Interrupt";

	panic_emit("\n:::::::::::::::::::::::: KERNEL "
		   "PANIC ::::::::::::::::::::::::\n");

	panic_emit("Exception: %s\n", msg);

	panic_emit("RIP: %p  CS: %x  RFLAGS: %p  ERR: %x\n", (void *)regs->rip,
		(int)regs->cs, (void *)regs->rflags, (int)regs->err_code);

	panic_emit("RAX: %p RBX: %p RCX: %p RDX: %p\n", (void *)regs->rax,
		(void *)regs->rbx, (void *)regs->rcx, (void *)regs->rdx);

	panic_emit("RSI: %p RDI: %p RBP: %p RSP: %p\n", (void *)regs->rsi,
		(void *)regs->rdi, (void *)regs->rbp, (void *)regs->rsp);
	panic_emit("R8:  %p R9:  %p R10: %p R11: %p\n", (void *)regs->r8,
		(void *)regs->r9, (void *)regs->r10, (void *)regs->r11);
	panic_emit("R12: %p R13: %p R14: %p R15: %p\n", (void *)regs->r12,
		(void *)regs->r13, (void *)regs->r14, (void *)regs->r15);

	__asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
	__asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
	__asm__ volatile("mov %%cr3, %0" : "=r"(cr3));
	__asm__ volatile("mov %%cr4, %0" : "=r"(cr4));

	panic_emit("CR0: %p  CR2: %p  CR3: %p  CR4: %p\n", (void *)cr0,
		(void *)cr2, (void *)cr3, (void *)cr4);

	if (regs->int_no == 14) {
		panic_emit("PF Details: ");
		if (!(regs->err_code & 1)) {
			panic_emit("Not-Present ");
		} else {
			panic_emit("Protection-Violation ");
		}
		if (regs->err_code & 2) {
			panic_emit("Write ");
		}
		if (regs->err_code & 16) {
			panic_emit("Instruction-Fetch ");
		}
		panic_emit("\n");
	}

	__asm__ volatile("sgdt %0" : "=m"(gdtr));
	__asm__ volatile("sidt %0" : "=m"(idtr));
	panic_emit("GDTR: %p (Limit: %x)  IDTR: %p "
		   "(Limit: %x)\n",
		(void *)gdtr.base, gdtr.limit, (void *)idtr.base, idtr.limit);

	panic_emit("\nCode dump at RIP:\n");
	dump_memory(regs->rip, 16);

	panic_emit("\nStack dump at RSP:\n");
	dump_memory(regs->rsp, 32);

	print_stack_trace(regs->rbp);

	panic_emit("\nSystem Halted.\n");

	panic_screen_flush();

	while (1) {
		__asm__ volatile("hlt");
	}
}

void
panic(const char *format, ...)
{
	char			buffer[512];
	__builtin_va_list	args;

	if (__atomic_exchange_n(&panic_in_progress, 1, __ATOMIC_ACQUIRE) != 0) {
		__asm__ volatile("cli");
		(void)smp_panic_handle_nmi();
		while (1) {
			__asm__ volatile("hlt");
		}
	}

	__asm__ volatile("cli");

	panic_screen_begin();

	panic_emit("\n:::::::::::::::::::::::: KERNEL "
		   "PANIC ::::::::::::::::::::::::\n");

	panic_emit("Message: ");

	__builtin_va_start(args, format);
	(void)vsnprintf(buffer, sizeof(buffer), format, args);
	__builtin_va_end(args);

	panic_emit("%s\n", buffer);

	panic_emit("\nSystem Halted.\n");

	panic_screen_flush();

	while (1) {
		__asm__ volatile("hlt");
	}
}
