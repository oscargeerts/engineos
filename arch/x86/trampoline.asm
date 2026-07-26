%define PT_ENTRIES 0x200

[bits 16]
[section .text_lowmem]
[global ap_trampoline]
ap_trampoline:
    xor eax, eax
    mov ds, ax
    mov ss, ax
    mov es, ax

    jmp ap_trampoline

[section .data_lowmem]
ap_pml4t:
times PT_ENTRIES dq 0
ap_pdpt_low:
times PT_ENTRIES dq 0
ap_pdpt_high:
times PT_ENTRIES dq 0

ap_gdt:                             ; Global descriptor table
null_desc:
    dq 0
code_desc:
    dw 0xffff                       ; First 16 bits of limit
    dw 0x0000                       ; First 24 bits of base
    db 0x00                         ; ^
    db 0b10011011                   ; Present, Privilege, Type, Type flags
    db 0b10101111                   ; Other, final 4 bits of limit
    db 0
data_desc:
    dw 0xffff                       ; First 16 bits of limit
    dw 0x0000                       ; First 24 bits of base
    db 0x00                         ; ^ 
    db 0b10010011                   ; Present, Privilege, Type, Type flags
    db 0b11001111                   ; Other, final 4 bits of limit
    db 0
