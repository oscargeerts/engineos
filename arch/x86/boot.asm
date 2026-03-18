; Constants
%define PT_SIZE 0x1000
%define PT_ENTRIES 0x200
%define PT_ENTRY_SIZE 0x8
%define PAGE_SIZE 0x200000

%define MMAP_MAGIC 0x534D4150
%define MMAP_INT_ID 0xe820

; Pointers to page table
%define PML4T_ADDR 0x1000
%define PDPT_ADDR 0x2000
%define PDT_ADDR 0x3000             ; Two PDTs stored contiguously here

; Pointer to BIOS memory map dump location
%define MMAP_ADDR 0x6000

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
%define ELF_PHDR_TYPE_LOAD 1


[org 0x7c00] 
    mov cl, 8                       ; 8*128 == 1024 sectors == 524488 bytes
disk_read_loop:
    mov si, dapack                  ; Read sectors from disk; place at 0x7e00
    mov ah, 0x42
    mov dl, 0x80
    int 0x13
    add byte [loc_page + 1], 0x10
    add word [sector], 0x80
    loop disk_read_loop

    xor al, al                      ; Clear page tables and set cr3
    mov edi, PML4T_ADDR
    mov cr3, edi
    mov cx, 4*PT_SIZE
    rep stosb

    mov word [PML4T_ADDR], 0x2007   ; Identity map low 2GB and higher-half map to negative 2GB
    mov word [PML4T_ADDR + 0xff8], 0x2007

    mov word [PDPT_ADDR], 0x3007
    mov word [PDPT_ADDR + 0x8], 0x4007
    mov word [PDPT_ADDR + 0xff0], 0x3007
    mov word [PDPT_ADDR + 0xff8], 0x4007

    mov edi, PDT_ADDR               ; Populate page tables
    mov bl, 0x87
    mov cx, 2*PT_ENTRIES
setloop:
    mov dword [edi], ebx
    add ebx, PAGE_SIZE
    add edi, PT_ENTRY_SIZE
    loop setloop

    mov di, MMAP_ADDR               ; Retrieve memory map from BIOS
    xor ebx, ebx
    mov edx, MMAP_MAGIC
detect_memory_loop:
    mov ax, MMAP_INT_ID
    mov cl, 24
    int 0x15
    add di, cx
    test ebx, ebx
    jnz detect_memory_loop

    mov eax, cr4                    ; Enable PAE, PGE, OSXSAVE, FXSAVE/FXRSTOR, and SSE/AVX exceptions
    or eax, 0x406a0
    mov cr4, eax

    mov ecx, 0xc0000080             ; Enable syscall/sysret and long mode
    rdmsr
    or ax, 0x101
    wrmsr

    mov eax, cr0                    ; Enable paging, compatibility mode and SSE
    or eax, 0x80000003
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

ALIGN 4
dapack:                             ; Data structure for disk reads
    db 0x18                         ; sizeof(dapack)
    db 0
    dw 0x80                         ; 128 sectors per read
loc_offset:
    dw 0x7e00                       ; Offset
loc_page:
    dw 0x0000                       ; Segment
sector:
    dw 1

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

    mov esi, dword [rax + FILE_OFFSET_OFFSET]
    add esi, KERNEL_ELF_ADDR        ; File address is an offset; add base address

    mov ecx, dword [rax + SIZE_OFFSET]

    rep movsb                       ; Copy data
skip_phdr:
    add ax, PHDR_SIZE
    pop rcx
    loop load_phdr

    xor esp, esp                    ; Set rsp to 0xffffffffffffff8 in three bytes
    push rax

    mov rax, [KERNEL_MAIN_PTR]      ; Jump to kernel main(); we're alive.
    jmp rax

    times 510 - ($-$$) db 0         ; Fill the rest of the boot sector with zeros
    dw 0xaa55                       ; Boot signature
