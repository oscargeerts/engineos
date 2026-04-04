; Constants
%define PT_SIZE 0x1000
%define MMAP_MAGIC 0x534D4150
%define MMAP_INT_ID 0xe820

; Pointers to page table
%define PML4T_ADDR 0x1000
%define PDPT1_ADDR 0x2000
%define PDPT2_ADDR 0x3000

; Pointer to BIOS memory map dump location
%define MMAP_ADDR 0x4000

; Pointers to Kernel and Kernel ELF header fields
%define KERNEL_ELF_ADDR 0x7e00
%define KERNEL_MAIN_PTR KERNEL_ELF_ADDR + 0x18
%define PHDR_OFFSET_PTR KERNEL_ELF_ADDR + 0x20
%define NUM_PHDRS_PTR KERNEL_ELF_ADDR + 0x38
%define PHDR_SIZE 0x38

; ELF Program header offsets and constants
%define TYPE_OFFSET 0x0
%define FILE_OFFSET_OFFSET 0x8
%define LOAD_ADDR_OFFSET 0x10
%define SIZE_OFFSET 0x20
%define MEMSIZE_OFFSET 0x28
%define ELF_PHDR_TYPE_LOAD 1


[bits 16]
[org 0x7c00]
    xor eax, eax
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov sp, 0x7c00

    mov cx, 16                      ; 16*64 == 1024 sectors == 524488 bytes
disk_read_loop:
    mov si, dapack                  ; Read sectors from disk; place at 0x7e00
    mov ah, 0x42
    int 0x13

    add byte [loc_page + 1], 0x08
    add word [sector], 0x40
    loop disk_read_loop

    mov ax, PML4T_ADDR              ; Set cr3 to highest level page table
    mov cr3, eax

    mov word [PML4T_ADDR], 0x3003   ; Identity map low 1GB and higher-half map to negative 2GB
    mov word [PML4T_ADDR + 0xff8], 0x2003

    mov word [PDPT2_ADDR], 0x183
    mov word [PDPT1_ADDR + 0xff0], 0x183
    mov dword [PDPT1_ADDR + 0xff8], 0x40000183

    mov di, MMAP_ADDR               ; Retrieve memory map from BIOS
    xor ebx, ebx
    xor ecx, ecx
    mov edx, MMAP_MAGIC
detect_memory_loop:
    mov ax, MMAP_INT_ID
    mov cl, 20
    int 0x15
    add di, cx
    test ebx, ebx
    jnz detect_memory_loop

    mov eax, cr4                    ; Enable PSE, PAE, PGE, OSXSAVE, FXSAVE/FXRSTOR, and SSE/AVX exceptions
    or eax, 0x406b0
    mov cr4, eax

    mov ecx, 0xc0000080             ; Enable syscall/sysret, long mode, and NX-pages
    rdmsr
    or eax, 0x901
    wrmsr

    mov eax, cr0                    ; Enable paging, compatibility mode and SSE
    or eax, 0x80010013
    mov cr0, eax

    xor ecx, ecx                    ; Enable x87/SSE/AVX
    xgetbv
    or al, 7
    xsetbv

    CODE_SEG equ code_desc - gdt
    DATA_SEG equ data_desc - gdt

    cli                             ; Far jump to 64-bit code segment
    lgdt [gdtr]
    jmp CODE_SEG:start_long_mode

; DEBUG: Prints string pointed at by 'si' to TTY
;print:
;    pushad
;    mov ah, 0x0e
;    xor bx, bx
;print_loop:
;    lodsb
;
;    int 0x10
;
;    test al, al
;    jne print_loop
;print_done:
;    popad
;    ret

; DEBUG: Prints 'eax' in decimal to TTY
;print_decimal:
;    pushad
;    xor cx, cx
;    mov ebx, 10
;store_decimal_loop:
;    xor edx, edx
;    div ebx
;    push dx ; divide input number by 10, push remainder (i.e., digit) to stack
;
;    inc cx
;    test eax, eax
;    jne store_decimal_loop
;print_decimal_loop:
;    pop ax
;    add ax, 0x0e30 ; ah = 0x0e, al = int + '0'
;    int 0x10
;    loop print_decimal_loop
;print_decimal_done:
;    mov al, 0x0d
;    int 0x10
;    mov al, 0x0a
;    int 0x10
;    popad
;    ret

; DEBUG: Prints resolutiono of all available VESA video modes
;    mov ax, 0x4f00
;    mov di, 0x5000
;    int 0x10
;
;    mov bx, 0x5022
;    mov cx, [bx]
;mode_loop:
;    mov ax, 0x4f01
;    mov di, 0x6000
;    int 0x10
;    mov eax, ecx
;    call print_decimal
;    mov ax, [0x6012]
;    call print_decimal
;    mov ax, [0x6014]
;    call print_decimal
;    movzx ax, byte [0x6019]
;    call print_decimal
;    add bx, 2
;    mov cx, [bx]
;    test cx, cx
;    jnz mode_loop

; DEBUG: Prints hex values to VGA text-mode screen (0-f -> a-p)
;    mov rax, 0x0700070007000700
;    mov edi, 0xb8000
;    mov ecx, 0x1f4
;    rep stosq
;
;    mov r8, 0x7e00
;    mov edx, 0xb801e
;    mov ecx, 16
;oloop:
;    mov rax, [r8]
;    push rcx
;    mov ecx, 16
;iloop:
;    mov bl, al
;    and bl, 0xf
;    add bl, 0x61
;    mov [edx], bl
;    sub edx, 2
;    shr rax, 4
;    loop iloop
;    add r8, 0x8000
;    add edx, 0xc0
;    pop rcx
;    loop oloop

ALIGN 4
dapack:                             ; Data structure for disk reads
    db 0x10                         ; sizeof(dapack)
    db 0
    dw 0x40                         ; 64 sectors per read
loc_offset:
    dw 0x7e00                       ; Offset
loc_page:
    dw 0x0000                       ; Segment
sector:
    dq 0x1

gdt:                                ; Global descriptor table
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
gdtr:
dw gdtr-gdt - 1
dd gdt


[bits 64]
[default ABS]
start_long_mode:
    mov ax, DATA_SEG                ; Set up segment registers for data segment
    mov ss, ax

    mov eax, dword [PHDR_OFFSET_PTR]; Load Kernel via ELF
    add eax, KERNEL_ELF_ADDR        ; rax == kernel_addr + hdr->phdr_offset

    mov cx, word [NUM_PHDRS_PTR]
load_phdr:                          ; For each program header, copy data to load address
    push rcx
    cmp byte [rax + TYPE_OFFSET], ELF_PHDR_TYPE_LOAD
    jne skip_phdr

    mov rdi, qword [rax + LOAD_ADDR_OFFSET]

    push rax                        ; Zero 'memsz' bytes after load address
    push rdi
    mov ecx, dword [rax + MEMSIZE_OFFSET]
    xor eax, eax
    rep stosb
    pop rdi
    pop rax

    mov esi, dword [rax + FILE_OFFSET_OFFSET]
    add esi, KERNEL_ELF_ADDR        ; File address is an offset; add base address

    mov ecx, dword [rax + SIZE_OFFSET]

    rep movsb                       ; Copy data
skip_phdr:
    add ax, PHDR_SIZE
    pop rcx
    loop load_phdr

    mov rax, [KERNEL_MAIN_PTR]      ; Jump to kernel main(); we're alive.
    xor esp, esp
    call rax

    times 510 - ($-$$) db 0         ; Fill the rest of the boot sector with zeros
    dw 0xaa55                       ; Boot signature
