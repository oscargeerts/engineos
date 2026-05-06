[bits 64]
[default rel]
[global GDT_load_segments]

%define KERNEL_CS 0x8
%define KERNEL_DS 0x10

; void GDT_load_segments();
GDT_load_segments:
    lea rax, [reload_cs]

    push KERNEL_CS          ; Far return to new CS; more simple compared to far jump
    push rax

    retfq

reload_cs:
    mov ax, KERNEL_DS
    mov ss, ax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ret
