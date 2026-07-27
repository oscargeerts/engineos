; Constants
%define PT_SIZE 0x1000
%define PT_ENTRIES 0x200

; Pointers
%define PML4T_ADDR 0x1000
%define PDPT1_ADDR 0x2000
%define PDPT2_ADDR 0x3000
%define GDT_ADDR 0x4000

[bits 16]
[section .text_lowmem]
[global ap_trampoline]
ap_trampoline:
    xor eax, eax
    mov ds, ax
    mov ss, ax
    mov es, ax

    mov ax, PML4T_ADDR              ; Set cr3 to highest level page table
    mov cr3, eax

    ;mov eax, cr4                    ; DE, PAE, MSE, PGE, OSFXSR, OSXMMEXCPT, PCIDE, OSXSAVE
    ;or eax, 0x606e8
    ;mov cr4, eax

    mov ecx, 0xc0000080             ; EFER.SCE, EFER.LME, EFER.LMA, EFER.NXE
    rdmsr
    mov ax, 0xd01
    wrmsr

    cli
    hlt

    mov ecx, 0x277                  ; Set PAT[6] to specify write combining
    rdmsr
    and edx, 0xff00ffff
    or edx, 0x00010000
    wrmsr

    xor ecx, ecx                    ; XCR0.X87, XCR0.SSE, XCR0.AVX
    xgetbv
    or al, 7
    xsetbv

    jmp $
    times 0x1000 - ($-$$) db 0

[section .data_lowmem]
ap_pml4t:                           ; 0x1000
dq 0x2003
times PT_ENTRIES - 2 dq 0
dq 0x3003

ap_pdpt_low:                        ; 0x2000
dq 0x183
times PT_ENTRIES - 1 dq 0

ap_pdpt_high:                       ; 0x3000
times PT_ENTRIES - 2 dq 0
dq 0x183
dq 0x40000183

ap_gdt:                             ; 0x4000 Global descriptor table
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
