
[bits 64]
extern isr_handler
extern irq_handler

%macro isr_no_err_stub 1
global isr_stub_%1
isr_stub_%1:
    push qword 0 ; Dummy error code
    push qword %1 ; Interrupt number
    jmp isr_common
%endmacro

%macro isr_err_stub 1
global isr_stub_%1
isr_stub_%1:
    push qword %1 ; Interrupt number
    jmp isr_common
%endmacro

global isr_stub_128
isr_stub_128:
    push qword 0
    push qword 128
    jmp isr_common

%macro irq_stub 1
global irq_stub_%1
irq_stub_%1:
    push qword 0 ; Dummy error code
    push qword %1 + 32 ; Interrupt number
    jmp irq_common
%endmacro

%macro irq_vector_stub 1
global irq_vector_stub_%1
irq_vector_stub_%1:
    push qword 0
    push qword %1
    jmp irq_common
%endmacro

global irq_stub_spurious
irq_stub_spurious:
    push qword 0
    push qword 255
    jmp irq_common

extern smp_lock
extern smp_unlock
extern scheduler_return_frame
extern scheduler_interrupt_enter
extern tlb_ipi_vector
extern tlb_ipi

; registers_t follows the 15 saved registers below (8 bytes each).
%define SAVED_INT_NO 120
%define SAVED_CS 144

%macro PREPARE_RETURN_STACK 0
    ; The scheduler may have published another current thread. Move its
    ; frame to CPU-owned storage while the outgoing stack is still locked.
    mov rdi, rsp
    call scheduler_return_frame
    mov rsp, rax
%endmacro

%macro SWAPGS_IF_USER_ENTRY 0
    test qword [rsp + 24], 3
    jz %%kernel
    swapgs
%%kernel:
%endmacro

%macro POP_SAVED_REGS 0
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
%endmacro


%macro RETURN_TO_INTERRUPTED 0
    cli
    POP_SAVED_REGS
    add rsp, 16
    ; Long mode IRET consumes RIP, CS, RFLAGS, RSP, SS at either CPL.
    ; The scheduler edits this frame; IRET performs the stack switch.
    test byte [rsp + 8], 3
    jz %%kernel
    swapgs
%%kernel:
    iretq
%endmacro

isr_common:
    SWAPGS_IF_USER_ENTRY
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    ; The CPU aligns the long-mode interrupt stack to 16 bytes. After
    ; the five-word frame, two stub words and 15 registers, RSP is aligned
    ; for a SysV call. Do not add another eight-byte push here.
    ; Fatal exceptions and NMI cannot wait on a BKL held by the faulted
    ; CPU. The C panic/stop paths never resume ordinary execution.
    cmp qword [rsp + SAVED_INT_NO], 2
    je .unlocked_exception
    cmp qword [rsp + SAVED_INT_NO], 128
    je .locked_exception
    test qword [rsp + SAVED_CS], 3
    jz .unlocked_exception
.locked_exception:
    call smp_lock

    mov rdi, rsp
    call isr_handler

    PREPARE_RETURN_STACK
    call smp_unlock

    RETURN_TO_INTERRUPTED

.unlocked_exception:
    mov rdi, rsp
    call isr_handler
    ; A defensive return must restore this frame without scheduler/BKL work.
    RETURN_TO_INTERRUPTED

irq_common:
    SWAPGS_IF_USER_ENTRY
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    mov eax, [rel tlb_ipi_vector]
    cmp [rsp + SAVED_INT_NO], rax
    je .tlb_interrupt
    call scheduler_interrupt_enter
    call smp_lock

    mov rdi, rsp
    call irq_handler

    PREPARE_RETURN_STACK
    call smp_unlock

    RETURN_TO_INTERRUPTED

.tlb_interrupt:
    call tlb_ipi
    call scheduler_interrupt_enter
    RETURN_TO_INTERRUPTED

; Exceptions 0-31
isr_no_err_stub 0
isr_no_err_stub 1
isr_no_err_stub 2
isr_no_err_stub 3
isr_no_err_stub 4
isr_no_err_stub 5
isr_no_err_stub 6
isr_no_err_stub 7
isr_err_stub    8
isr_no_err_stub 9
isr_err_stub    10
isr_err_stub    11
isr_err_stub    12
isr_err_stub    13
isr_err_stub    14
isr_no_err_stub 15
isr_no_err_stub 16
isr_err_stub    17
isr_no_err_stub 18
isr_no_err_stub 19
isr_no_err_stub 20
isr_err_stub    21
isr_no_err_stub 22
isr_no_err_stub 23
isr_no_err_stub 24
isr_no_err_stub 25
isr_no_err_stub 26
isr_no_err_stub 27
isr_no_err_stub 28
isr_no_err_stub 29
isr_err_stub    30
isr_no_err_stub 31

; IRQs 0-15
irq_stub 0
irq_stub 1
irq_stub 2
irq_stub 3
irq_stub 4
irq_stub 5
irq_stub 6
irq_stub 7
irq_stub 8
irq_stub 9
irq_stub 10
irq_stub 11
irq_stub 12
irq_stub 13
irq_stub 14
irq_stub 15
irq_stub 16

%assign vector 32
%rep 223
%if vector != 128 && vector != 255
irq_vector_stub vector
%endif
%assign vector vector + 1
%endrep

section .rodata
global irq_vector_stubs
irq_vector_stubs:
%assign vector 32
%rep 223
%if vector == 128
    dq 0
%else
    dq irq_vector_stub_%+vector
%endif
%assign vector vector + 1
%endrep

section .text

global load_idt
load_idt:
    lidt [rdi]
    ret
