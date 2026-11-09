; Constants
%define PT_SIZE 0x1000
%define PT_ENTRIES 0x200

[extern ap_start]

[bits 16]
[section .text_lowmem]
[global ap_trampoline:function]
ap_trampoline:
    mov eax, ap_pml4t               ; Set cr3 to identity and higher half mapped page table
    mov cr3, eax

    mov ecx, 0xc0000080             ; EFER.LME
    mov eax, 0x100
    xor edx, edx
    wrmsr

    mov eax, 0x400a0                ; PAE, PGE, OSXSAVE
    mov cr4, eax

    mov eax, 0x80000001             ; PE, PG
    mov cr0, eax

    CODE_SEG equ code_desc - ap_gdt
    DATA_SEG equ data_desc - ap_gdt

    cli
    lgdt [ap_gdtr]
    jmp CODE_SEG:start_long_mode

[bits 64]
start_long_mode:
    jmp ap_start

[section .data_lowmem]
alignb 0x1000

[global ap_pml4t:data PT_SIZE]
ap_pml4t:                           ; 0x1000
dq ap_pdpt_low + 0x3
times PT_ENTRIES - 2 dq 0
dq ap_pdpt_high + 0x3

[global ap_pdpt_low:data PT_SIZE]
ap_pdpt_low:                        ; 0x2000
dq 0x183
dq 0x40000183
times PT_ENTRIES - 2 dq 0

[global ap_pdpt_high:data PT_SIZE]
ap_pdpt_high:                       ; 0x3000
times PT_ENTRIES - 2 dq 0
dq 0x183
dq 0x40000183

[global ap_gdt:data (ap_gdtr - ap_gdt)]
ap_gdt:                             ; 0x4000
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
[global ap_gdtr:data (ap_gdtr_end - ap_gdtr)]
ap_gdtr:
dw ap_gdtr - ap_gdt - 1             ; sizeof(ap_gdt) - 1
dd ap_gdt
ap_gdtr_end:
