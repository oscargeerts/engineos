#pragma once

#include <stdint.h>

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

#define ELF_EXECUTABLE (1<<0)
#define ELF_WRITEABLE (1<<1)
#define ELF_READABLE (1<<2)

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t word_size;
    uint8_t endian;
    uint8_t header_version;
    uint8_t abi;
    uint8_t pad[8];
    uint16_t type;
    uint16_t instruction_set;
    uint32_t elf_version;
    uint64_t pentry_offset;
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

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    void* vaddr;
    void* paddr;
    uint64_t filesz;
    uint64_t memsz;
    uint64_t alignment;
} elf_phdr_t;

typedef struct __attribute__((packed)) {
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

typedef struct __attribute__((packed)) {
    uint32_t name;
    uint8_t info;
    uint8_t other;
    uint16_t sh_idx;
    uint64_t value;
    uint64_t size;
} elf_sym_t;

int elf_check_header(elf_hdr_t* hdr);

uint64_t elf_get_base_addr(elf_hdr_t* hdr, elf_phdr_t* phdrs);

uint64_t elf_find_section_offset(char* string_table, elf_hdr_t* hdr, elf_shdr_t* shdrs, const char* label);
uint64_t elf_find_symbol_offset(elf_hdr_t* hdr, elf_phdr_t* phdrs, elf_sym_t* symtab, char* strtab, const char* label);

int elf_load_psegments(void* progbuf, void* filebuf, elf_hdr_t* hdr, elf_phdr_t* phdrs);

uint64_t elf_load_file(void* progbuf, void* filebuf, const char* path);
