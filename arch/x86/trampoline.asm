; Constants
%define PT_SIZE 0x1000
%define PT_ENTRIES 0x200

[bits 16]
[section .text_lowmem]
[global ap_trampoline:function]
ap_trampoline:
    xor eax, eax
    mov ds, ax
    mov ss, ax
    mov es, ax

    mov ax, ap_pml4t                ; Set cr3 to highest level page table
    mov cr3, eax

    mov eax, cr4                    ; DE, PAE, MSE, PGE, OSFXSR, OSXMMEXCPT, FSGSBASE, OSXSAVE
    or eax, 0x506e8
    mov cr4, eax

    mov ecx, 0xc0000080             ; EFER.SCE, EFER.LME, EFER.LMA, EFER.NXE
    rdmsr
    mov ax, 0xd01
    wrmsr

    mov eax, cr0                    ; PE, MP, ET, NE, WP, PG
    or eax, 0x80010033
    mov cr0, eax

    mov ecx, 0x277                  ; Set PAT[6] to specify write combining
    rdmsr
    and edx, 0xff00ffff
    or edx, 0x00010000
    wrmsr

    xor ecx, ecx                    ; XCR0.X87, XCR0.SSE, XCR0.AVX
    xgetbv
    or al, 7
    xsetbv

    CODE_SEG equ code_desc - ap_gdt
    DATA_SEG equ data_desc - ap_gdt

    cli
    lgdt [ap_gdtr]
    jmp CODE_SEG:start_long_mode

[bits 64]
[extern ap_start]
[global start_long_mode:function]
start_long_mode:
    mov ax, DATA_SEG
    mov ss, ax

    mov rax, cr4                    ; PCID - triple fault if enabled before
    bts rax, 17
    mov cr4, rax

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
dq 0x80000183
dq 0xc0000183
times PT_ENTRIES - 4 dq 0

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
