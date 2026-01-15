[bits 64]
[extern exception_err_handler]
[extern exception_no_err_handler]

%macro isr_err_stub 1
isr_stub_%+%1:
    pop rax
    call exception_err_handler
    iretq
%endmacro

%macro isr_no_err_stub 1
isr_stub_%+%1:
    call exception_no_err_handler
    iretq
%endmacro

isr_no_err_stub 0  ; Division error
isr_no_err_stub 1  ; Debug
isr_no_err_stub 2  ; Non-maskable Interrupt
isr_no_err_stub 3  ; Breakpoint 
isr_no_err_stub 4  ; Overflow
isr_no_err_stub 5  ; Bound Range Exceeded
isr_no_err_stub 6  ; Invalid Opcode
isr_no_err_stub 7  ; Device Not Available
isr_err_stub    8  ; Double Fault
isr_no_err_stub 9  ; Coprocessor Segment Overrun
isr_err_stub    10 ; Invalid TSS
isr_err_stub    11 ; Segment Not Present
isr_err_stub    12 ; Stack-Segment Fault
isr_err_stub    13 ; General Protection Fault
isr_err_stub    14 ; Page fault
isr_no_err_stub 15 ; Reserved
isr_no_err_stub 16 ; x87 Floating-Point Exception
isr_err_stub    17 ; Alignment Check
isr_no_err_stub 18 ; Machine Check
isr_no_err_stub 19 ; SIMD Floating-Point Exception
isr_no_err_stub 20 ; Virtualization Exception
isr_no_err_stub 21 ; Control Protection Exception
isr_no_err_stub 22 ; Reserved
isr_no_err_stub 23 ; Reserved
isr_no_err_stub 24 ; Reserved
isr_no_err_stub 25 ; Reserved
isr_no_err_stub 26 ; Reserved
isr_no_err_stub 27 ; Reserved
isr_no_err_stub 28 ; Hypervisor Injection Exception
isr_no_err_stub 29 ; VMM Communication Exception
isr_err_stub    30 ; Security Exception
isr_no_err_stub 31 ; Reserved

global isr_stub_table
isr_stub_table:
%assign i 0 
%rep    32 
    dq isr_stub_%+i 
%assign i i+1 
%endrep
