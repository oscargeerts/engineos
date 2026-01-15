; Constants
%define PT_SIZE 0x1000
%define PT_ADDR_MASK 0xffffffffff000
%define PT_ENTRIES 0x200
%define PT_ENTRY_SIZE 0x8
%define PAGE_SIZE 0x200000

; Pointers to page table
%define PML4T_ADDR 0x1000
%define PDPT_ADDR 0x2000
%define PDT_ADDR 0x3000
;%define PT_ADDR 0x4000

[org 0x7c00] 
    pusha                           ; Read sectors from disk; place directly after boot sector
    mov ax, 0x0280                  ; ah = 0x02 "Read sectors from drive", al = 128 sectors to read
    inc cx
    inc cx                          ; cl = Sector 2
    xor dh, dh                      ; dl = drive 0, dh = head 0
    mov bx, 0x7e00                  ; bx = 0x7e00 (location directly proceeding boot sector)
    int 0x13
    popa

    ;mov ax, 0x4f00                  ; Collect list of video modes
    ;mov di, 0x5000
    ;int 0x10

    ;mov ax, 0x4f01                  ; Collect video mode info
    ;mov cx, 0x411f
    ;mov di, 0x6000
    ;int 0x10

    ;mov ax, 0x4f02                  ; Set 1600x1200x24 video mode
    ;mov bx, 0x411f
    ;int 0x10



    xor ax, ax
    ;mov es, ax
    mov edi, PML4T_ADDR             ; Clear page table
    mov cr3, edi
    mov ecx, PT_SIZE
    rep stosd
    mov edi, cr3

    mov dword [PML4T_ADDR], 0x2003  ; Link first entries of each table
    mov dword [PDPT_ADDR], 0x3003
    ;mov dword [PDT_ADDR], 0x4003

    mov edi, PDT_ADDR                ; Populate page table
    mov ebx, 0x83
    mov ecx, PT_ENTRIES
setloop:
    mov dword [edi], ebx
    add ebx, PAGE_SIZE
    add edi, PT_ENTRY_SIZE
    loop setloop

    mov eax, cr4                    ; Enable paging with PAE
    or eax, 0x20
    mov cr4, eax

    mov ecx, 0xc0000080             ; Set long mode bit in MSR
    rdmsr
    or eax, 0x100
    wrmsr
    
    mov eax, cr0                    ; Enable paging, compatibility mode and SSE
    and eax, 0xfffffffb
    or eax, 0x80000003
    mov cr0, eax

    mov eax, cr4                    ; Enable OSXSAVE, FXSAVE/FXRSTOR, and SSE/AVX exceptions
    or eax, 0x40600
    mov cr4, eax

    CODE_SEG equ code_desc - gdt
    DATA_SEG equ data_desc - gdt

    cli                             ; Enable long mode and far jump to 64-bit code
    lgdt [gdt_desc]
    jmp CODE_SEG:start_long_mode

gdt:
null_desc: 
    dq 0 
code_desc: 
    dw 0xffff      ; First 16 bits of limit
    dw 0x0000      ; First 24 bits of base
    db 0x00        ; ^ 
    db 0b10011010  ; Present, Privilege, Type, Type flags
    db 0b10101111  ; Other, final 4 bits of limit
    db 0
data_desc: 
    dw 0xffff      ; First 16 bits of limit
    dw 0x0000      ; First 24 bits of base
    db 0x00        ; ^ 
    db 0b10010010  ; Present, Privilege, Type, Type flags
    db 0b11001111  ; Other, final 4 bits of limit
    db 0
gdt_desc:
dw gdt_desc-gdt - 1
dd gdt


[bits 64]
start_long_mode:
    mov ax, DATA_SEG                ; Set up segment registers for data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    xor ecx, ecx                    ; Enable x87/SSE/AVX
    xgetbv
    or eax, 7
    xsetbv

    mov rax, 0x0454044f044f0442
    mov edi, 0xb8000
    mov ecx, 0x1f4
    rep stosq

    mov ebp, 0x90000
    mov esp, ebp

    ;mov eax, 0x80000000
    ;mov dx, 0x0cf8
    ;out dx, eax
    ;mov dx, 0x0cfc
    ;in eax, dx
    ;mov dword [0x6000], eax

    jmp 0x7e00

    times 510 - ($-$$) db 0         ; Fill the rest of the boot sector with zeros
    dw 0xaa55                       ; Boot signature
