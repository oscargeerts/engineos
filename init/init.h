#pragma once

#include <stdint.h>
#include <stddef.h>

#define KERNEL_LOAD_ADDR ((void*)0xffffffff80000000)

#define PT_ENTRIES 0x200
#define PT_ENTRY_SIZE 0x8
#define PT_NUM_PDTS 0x4

#define PAGE_SIZE 0x200000

#define ELF_PHDR_TYPE_LOAD 1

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

void construct_higher_half_page_tables(uint64_t* pml4t, uint64_t* pdpt, uint64_t pdts[][PT_ENTRIES]);

void* elf_load_kernel(void* kernelbuf);

__attribute__((noreturn)) void init();
