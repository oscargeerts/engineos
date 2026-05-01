[bits 64]
[extern placeholder_handler]
[extern placeholder_handler_no_error_code]
[extern IRQ_placeholder_handler]

[extern DF_handler]
[extern PF_handler]

[extern PIT_ISR]
[extern keyboard_ISR]

%macro ISR_stub 1
ISR_stub_%+%1:
    mov rdi, %1
    pop rsi
    call placeholder_handler
    iretq
%endmacro

%macro ISR_stub_no_error_code 1
ISR_stub_%+%1:
    mov rdi, %1
    call placeholder_handler_no_error_code
    iretq
%endmacro

%macro IRQ_ISR_stub 1
IRQ_ISR_stub_%+%1:
    mov rdi, %1
    call IRQ_placeholder_handler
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

ISR_stub_no_error_code 0    ; Division error
ISR_stub_no_error_code 1    ; Debug
ISR_stub_no_error_code 2    ; Non-maskable Interrupt
ISR_stub_no_error_code 3    ; Breakpoint
ISR_stub_no_error_code 4    ; Overflow
ISR_stub_no_error_code 5    ; Bound Range Exceeded
ISR_stub_no_error_code 6    ; Invalid Opcode
ISR_stub_no_error_code 7    ; Device Not Available

ISR_DF_stub:                ; Double Fault
    pop rdi
    call DF_handler
    iretq

ISR_stub_no_error_code 9    ; Coprocessor Segment Overrun
ISR_stub 10                 ; Invalid TSS
ISR_stub 11                 ; Segment Not Present
ISR_stub 12                 ; Stack-Segment Fault
ISR_stub 13                 ; General Protection Fault

ISR_PF_stub:                ; Page fault
    pop rdi
    call PF_handler
    iretq

ISR_stub_no_error_code 15   ; Reserved
ISR_stub_no_error_code 16   ; x87 Floating-Point Exception
ISR_stub 17                 ; Alignment Check
ISR_stub_no_error_code 18   ; Machine Check
ISR_stub_no_error_code 19   ; SIMD Floating-Point Exception
ISR_stub_no_error_code 20   ; Virtualization Exception
ISR_stub_no_error_code 21   ; Control Protection Exception
ISR_stub_no_error_code 22   ; Reserved
ISR_stub_no_error_code 23   ; Reserved
ISR_stub_no_error_code 24   ; Reserved
ISR_stub_no_error_code 25   ; Reserved
ISR_stub_no_error_code 26   ; Reserved
ISR_stub_no_error_code 27   ; Reserved
ISR_stub_no_error_code 28   ; Hypervisor Injection Exception
ISR_stub_no_error_code 29   ; VMM Communication Exception
ISR_stub 30                 ; Security Exception
ISR_stub_no_error_code 31   ; Reserved

IRQ_ISR_stub 0              ; PIT
ISR_keyboard_stub:          ; Keyboard Interupt
    pushall
    call keyboard_ISR
    popall
    iretq
IRQ_ISR_stub 2              ; Cascade line (never used)
IRQ_ISR_stub 3              ; COM2
IRQ_ISR_stub 4              ; COM1
IRQ_ISR_stub 5              ; LPT2
IRQ_ISR_stub 6              ; Floppy disk
IRQ_ISR_stub 7              ; LPT1 / Spurious IRQ
IRQ_ISR_stub 8              ; CMOS real-time clock
IRQ_ISR_stub 9              ; Free (Peripherals/Legacy SCSI/NIC)
IRQ_ISR_stub 10             ; Free (Peripherals/Legacy SCSI/NIC)
IRQ_ISR_stub 11             ; Free (Peripherals/Legacy SCSI/NIC)
IRQ_ISR_stub 12             ; PS2 mouse
IRQ_ISR_stub 13             ; FPU / Coprocessor / Inter-processor
IRQ_ISR_stub 14             ; Primary ATA Hard Disk
IRQ_ISR_stub 15             ; Secondary ATA Hard Disk


global ISR_table
ISR_table:
dq ISR_stub_0               ; Division error
dq ISR_stub_1               ; Debug
dq ISR_stub_2               ; Non-maskable Interrupt
dq ISR_stub_3               ; Breakpoint 
dq ISR_stub_4               ; Overflow
dq ISR_stub_5               ; Bound Range Exceeded
dq ISR_stub_6               ; Invalid Opcode
dq ISR_stub_7               ; Device Not Available
dq ISR_DF_stub              ; Double Fault
dq ISR_stub_9               ; Coprocessor Segment Overrun
dq ISR_stub_10              ; Invalid TSS
dq ISR_stub_11              ; Segment Not Present
dq ISR_stub_12              ; Stack-Segment Fault
dq ISR_stub_13              ; General Protection Fault
dq ISR_PF_stub              ; Page fault
dq ISR_stub_15              ; Reserved
dq ISR_stub_16              ; x87 Floating-Point Exception
dq ISR_stub_17              ; Alignment Check
dq ISR_stub_18              ; Machine Check
dq ISR_stub_19              ; SIMD Floating-Point Exception
dq ISR_stub_20              ; Virtualization Exception
dq ISR_stub_21              ; Control Protection Exception
dq ISR_stub_22              ; Reserved
dq ISR_stub_23              ; Reserved
dq ISR_stub_24              ; Reserved
dq ISR_stub_25              ; Reserved
dq ISR_stub_26              ; Reserved
dq ISR_stub_27              ; Reserved
dq ISR_stub_28              ; Hypervisor Injection Exception
dq ISR_stub_29              ; VMM Communication Exception
dq ISR_stub_30              ; Security Exception
dq ISR_stub_31              ; Reserved
dq PIT_ISR                  ; PIT
dq ISR_keyboard_stub        ; Keyboard interupt
dq IRQ_ISR_stub_2           ; Cascade line (never used)
dq IRQ_ISR_stub_3           ; COM2
dq IRQ_ISR_stub_4           ; COM1
dq IRQ_ISR_stub_5           ; LPT2
dq IRQ_ISR_stub_6           ; Floppy disk
dq IRQ_ISR_stub_7           ; LPT1 / Spurious IRQ
dq IRQ_ISR_stub_8           ; CMOS real-time clock
dq IRQ_ISR_stub_9           ; Free (Peripherals/Legacy SCSI/NIC)
dq IRQ_ISR_stub_10          ; Free (Peripherals/Legacy SCSI/NIC)
dq IRQ_ISR_stub_11          ; Free (Peripherals/Legacy SCSI/NIC)
dq IRQ_ISR_stub_12          ; PS2 mouse
dq IRQ_ISR_stub_13          ; FPU / Coprocessor / Inter-processor
dq IRQ_ISR_stub_14          ; Primary ATA Hard Disk
dq IRQ_ISR_stub_15          ; Secondary ATA Hard Disk

