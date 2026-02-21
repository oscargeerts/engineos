#pragma once

#include <stdint.h>

#define ELF_MAGIC 0x464c457f

#define ELF_WS_32 1
#define ELF_WS_64 2

#define ELF_LENDIAN 1
#define ELF_BENDIAN 2

#define ELF_VERSION_1 1

#define ELF_TYPE_RELOCATABLE 1
#define ELF_TYPE_EXECUTABLE 2
#define ELF_TYPE_SHARED 3
#define ELF_TYPE_CORE 4

#define ELF_X86_64 0x3e

#define ELF_STYPE_NULL 0
#define ELF_STYPE_LOAD 1
#define ELF_STYPE_DYNAMIC 2
#define ELF_STYPE_INTERP 3
#define ELF_STYPE_NOTE 4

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
    uint64_t pheader_offset;
    uint64_t sheader_offset;
    uint32_t flags;
    uint16_t header_size;
    uint16_t pheader_entry_size;
    uint16_t pheader_num_entries;
    uint16_t sheader_entry_size;
    uint16_t sheader_num_entries;
    uint16_t sheader_section_idx;
} elf_header_t;

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t flags;
    uint64_t p_offset;
    void* p_vaddr;
    void* p_paddr;
    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t alignment;
} elf_p64_header_t;

typedef struct __attribute__((packed)) {
    uint32_t name_idx;
    uint32_t type;
    uint32_t flags;
    void* vaddr;
    uint64_t offset;
    uint64_t size;
    uint32_t link;
    uint32_t info;
    uint64_t alignment;
    uint64_t entry_size;
} elf_s64_header_t;

int elf_check_header(elf_header_t* hdr);
int elf_load_file(void* buf, const char* path);
