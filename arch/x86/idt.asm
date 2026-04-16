[bits 64]
[extern exception_err_handler]
[extern exception_no_err_handler]
[extern irq_placeholder_handler]
[extern double_fault_handler]
[extern pf_exception_handler]
[extern keyboard_isr_handler]
[extern PIT_isr_handler]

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

%macro isr_irq_placeholder_stub 1
isr_irq_stub_%+%1:
    mov rdi, %1
    call irq_placeholder_handler
    iretq
%endmacro

%macro pushall 0
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
%endmacro

%macro popall 0
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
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
    call pf_exception_handler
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

isr_PIT_stub: ; PIT
    push rax
    call PIT_isr_handler
    pop rax
    iretq

isr_keyboard_stub:          ; Keyboard Interupt
    pushall
    call keyboard_isr_handler
    popall
    iretq

isr_irq_placeholder_stub 2  ; Cascade line (never used)
isr_irq_placeholder_stub 3  ; COM2
isr_irq_placeholder_stub 4  ; COM1
isr_irq_placeholder_stub 5  ; LPT2
isr_irq_placeholder_stub 6  ; Floppy disk
isr_irq_placeholder_stub 7  ; LPT1 / Spurious IRQ
isr_irq_placeholder_stub 8  ; CMOS real-time clock
isr_irq_placeholder_stub 9  ; Free (Peripherals/Legacy SCSI/NIC)
isr_irq_placeholder_stub 10 ; Free (Peripherals/Legacy SCSI/NIC)
isr_irq_placeholder_stub 11 ; Free (Peripherals/Legacy SCSI/NIC)
isr_irq_placeholder_stub 12 ; PS2 mouse
isr_irq_placeholder_stub 13 ; FPU / Coprocessor / Inter-processor
isr_irq_placeholder_stub 14 ; Primary ATA Hard Disk
isr_irq_placeholder_stub 15 ; Secondary ATA Hard Disk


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
dq isr_PIT_stub ; PIT
dq isr_keyboard_stub ; Keyboard interupt
dq isr_irq_stub_2  ; Cascade line (never used)
dq isr_irq_stub_3  ; COM2
dq isr_irq_stub_4  ; COM1
dq isr_irq_stub_5  ; LPT2
dq isr_irq_stub_6  ; Floppy disk
dq isr_irq_stub_7  ; LPT1 / Spurious IRQ
dq isr_irq_stub_8  ; CMOS real-time clock
dq isr_irq_stub_9  ; Free (Peripherals/Legacy SCSI/NIC)
dq isr_irq_stub_10 ; Free (Peripherals/Legacy SCSI/NIC)
dq isr_irq_stub_11 ; Free (Peripherals/Legacy SCSI/NIC)
dq isr_irq_stub_12 ; PS2 mouse
dq isr_irq_stub_13 ; FPU / Coprocessor / Inter-processor
dq isr_irq_stub_14 ; Primary ATA Hard Disk
dq isr_irq_stub_15 ; Secondary ATA Hard Disk

