#pragma once

#include <stdint.h>

#include "macros.h"
#include "proc.h"

#define ELF_MAGIC 0x464c457f

#define ELF_WS_32 1
#define ELF_WS_64 2

#define ELF_LITTLE_ENDIAN 1
#define ELF_BIG_ENDIAN 2

#define ELF_VERSION_1 1

#define ELF_TYPE_RELOCATABLE 1
#define ELF_TYPE_EXECUTABLE 2
#define ELF_TYPE_SHARED 3
#define ELF_TYPE_CORE 4

#define ELF_X86_64 0x3e

#define ELF_PHDR_TYPE_NULL 0
#define ELF_PHDR_TYPE_LOAD 1
#define ELF_PHDR_TYPE_DYNAMIC 2
#define ELF_PHDR_TYPE_INTERP 3
#define ELF_PHDR_TYPE_NOTE 4
#define ELF_PHDR_TYPE_TLS 7

#define ELF_EXECUTABLE (1<<0)
#define ELF_WRITEABLE (1<<1)
#define ELF_READABLE (1<<2)

typedef struct {
    uint32_t magic;
    uint8_t word_size;
    uint8_t endian;
    uint8_t header_version;
    uint8_t abi;

    pad_bytes(8);

    uint16_t type;
    uint16_t instruction_set;
    uint32_t elf_version;
    void* pentry_offset;
    uint64_t phdr_offset;
    uint64_t shdr_offset;
    uint32_t flags;
    uint16_t header_size;
    uint16_t phdr_entry_size;
    uint16_t phdr_num_entries;
    uint16_t shdr_entry_size;
    uint16_t shdr_num_entries;
    uint16_t shdr_strings_idx;
} elf_hdr_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t x:1;
        uint32_t w:1;
        uint32_t r:1;
        uint32_t:17;
        uint32_t mask_os:8;
        uint32_t mask_proc:4;
    };
} elf_phdr_flags_t;

typedef struct {
    uint32_t type;
    elf_phdr_flags_t flags;
    uint64_t offset;
    void* vaddr;
    void* paddr;
    uint64_t filesz;
    uint64_t memsz;
    uint64_t alignment;
} elf_phdr_t;

typedef struct {
    uint32_t name_idx;
    uint32_t type;
    uint64_t flags;
    void* vaddr;
    uint64_t offset;
    uint64_t size;
    uint32_t link;
    uint32_t info;
    uint64_t alignment;
    uint64_t entry_size;
} elf_shdr_t;

typedef struct {
    uint32_t name;
    uint8_t info;
    uint8_t other;
    uint16_t sh_idx;
    uint64_t value;
    uint64_t size;
} elf_sym_t;

int elf_check_header(elf_hdr_t* hdr);

void* elf_load_program(tcb_t* tcb);

void elf_load_tls(tcb_t* tcb, elf_phdr_t* tls_phdr);

char* elf_find_symbol_name(elf_sym_t* ret_info, void* filebuf, void* addr);
