[bits 64]
[extern exception_err_handler]
[extern exception_no_err_handler]
[extern double_fault_handler]
[extern page_fault_handler]
[extern keyboard_isr_handler]

%macro isr_err_stub 1
isr_stub_%+%1:
    mov rdi, %1
    pop rsi
    call exception_err_handler
    iretq
%endmacro

%macro isr_no_err_stub 1
isr_stub_%+%1:
    mov rdi, %1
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

isr_double_fault_stub: ; Double Fault
    pop rdi
    call double_fault_handler
    iretq

isr_no_err_stub 9  ; Coprocessor Segment Overrun
isr_err_stub    10 ; Invalid TSS
isr_err_stub    11 ; Segment Not Present
isr_err_stub    12 ; Stack-Segment Fault
isr_err_stub    13 ; General Protection Fault

isr_page_fault_stub: ; Page fault
    pop rdi
    call page_fault_handler
    iretq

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
isr_no_err_stub 32 ; PIT

isr_keyboard_stub: ; Keyboard Interupt
    call keyboard_isr_handler
    iretq

global isr_stub_table
isr_stub_table:
dq isr_stub_0 ; Division error
dq isr_stub_1 ; Debug
dq isr_stub_2 ; Non-maskable Interrupt
dq isr_stub_3 ; Breakpoint 
dq isr_stub_4 ; Overflow
dq isr_stub_5 ; Bound Range Exceeded
dq isr_stub_6 ; Invalid Opcode
dq isr_stub_7 ; Device Not Available
dq isr_double_fault_stub ; Double Fault
dq isr_stub_9  ; Coprocessor Segment Overrun
dq isr_stub_10 ; Invalid TSS
dq isr_stub_11 ; Segment Not Present
dq isr_stub_12 ; Stack-Segment Fault
dq isr_stub_13 ; General Protection Fault
dq isr_page_fault_stub ; Page fault
dq isr_stub_15 ; Reserved
dq isr_stub_16 ; x87 Floating-Point Exception
dq isr_stub_17 ; Alignment Check
dq isr_stub_18 ; Machine Check
dq isr_stub_19 ; SIMD Floating-Point Exception
dq isr_stub_20 ; Virtualization Exception
dq isr_stub_21 ; Control Protection Exception
dq isr_stub_22 ; Reserved
dq isr_stub_23 ; Reserved
dq isr_stub_24 ; Reserved
dq isr_stub_25 ; Reserved
dq isr_stub_26 ; Reserved
dq isr_stub_27 ; Reserved
dq isr_stub_28 ; Hypervisor Injection Exception
dq isr_stub_29 ; VMM Communication Exception
dq isr_stub_30 ; Security Exception
dq isr_stub_31 ; Reserved
dq isr_stub_32 ; PIT
dq isr_keyboard_stub ; Keyboard interupt
