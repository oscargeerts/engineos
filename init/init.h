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

void* memset(void* s, uint8_t c, size_t n);
void* memcpy(void* restrict dst, const void* restrict src, size_t n);
void* memmove(void* dst, const void* src, size_t n);
int memcmp(const void* s1, const void* s2, size_t n);

int strlen(const char* str);
int strcmp(const char* s1, const char* s2);

void construct_higher_half_page_tables(uint64_t* pml4t, uint64_t* pdpt, uint64_t pdts[][PT_ENTRIES]);

uint64_t elf_find_section_offset(char* string_table, elf_hdr_t* hdr, elf_shdr_t* shdrs, const char* label);
uint64_t elf_find_symbol(elf_hdr_t* hdr, elf_phdr_t* phdrs, elf_sym_t* symtab, char* strtab, const char* label);

int elf_load_psegments(void* kernelbuf, elf_hdr_t* hdr, elf_phdr_t* phdrs);

void* elf_load_kernel(void* kernelbuf);

__attribute__((noreturn)) void init();
