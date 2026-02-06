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
;    jmp boot_code
;    nop
;
;ExFAT_headers:
;filesystem_name:
;    db "EXFAT   "
;zero_section:
;    times 53 db 0
;partition_offset:
;    dq 0
;volume_length:
;    dq 0x000000000103f0
;FAT_offset:
;    dd 0x00000018
;FAT_length:
;    dd 0x00000041
;cluster_heap_offset:
;    dd 0x00000059
;cluster_count:
;    dd 0x0000207e
;root_dir_cluster:
;    dd 0x00000002
;serial_number:
;    dd 0x12345678
;revision:
;    dw 0x0100
;flags:
;    dw 0b0000000000000000
;byte_to_sector_shift:
;    db 0x09
;sector_to_cluster_shift:
;    db 0x03
;num_FATs:
;    db 0x01
;drive_id:
;    db 0x80
;percent_full:
;    db 0
;reserved:
;    times 7 db 0


boot_code:
    mov cx, 8                       ; 8*128 == 1024 sectors == 524488 bytes
disk_read_loop:
    mov si, dapack                  ; Read sectors from disk; place directly after boot sector
    mov ax, 0x4200
    mov dl, 0x80
    int 0x13

    add word [loc_page], 0x1000
    add dword [sector], 0x80
    loop disk_read_loop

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
    dd 1
    dd 0
    dd 0
    dd 0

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
    
    ;mov ebp, 0x90000
    mov ebp, 0x3ffffff0
    mov esp, ebp
    mov ss, ax

    xor ecx, ecx                    ; Enable x87/SSE/AVX
    xgetbv
    or al, 7
    xsetbv

    ;mov rax, 0x0454044f044f0442     ; Display boot message to screen
    ;xor eax, eax
    ;mov edi, 0xb8000
    ;mov ecx, 0x1f4
    ;rep stosq

    jmp 0x7e00

    times 510 - ($-$$) db 0         ; Fill the rest of the boot sector with zeros
    dw 0xaa55                       ; Boot signature

    ; Extended boot sectors

;ext_boot_sectors:
;    times 508 db 0
;    dd 0xaa550000
;    times 508 db 0
;    dd 0xaa550000
;    times 508 db 0
;    dd 0xaa550000
;    times 508 db 0
;    dd 0xaa550000
;    times 508 db 0
;    dd 0xaa550000
;    times 508 db 0
;    dd 0xaa550000
;    times 508 db 0
;    dd 0xaa550000
;    times 508 db 0
;    dd 0xaa550000
;
;OEM_params:
;    times 512 db 0
;
;reserved_sector:
;    times 512 db 0
;
;boot_checksum:
;    times 512 db 0
