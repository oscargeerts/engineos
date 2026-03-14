#include <stdint.h>

#include "init.h"

void* memset(void* s, uint8_t c, size_t n){
    for (size_t i = 0; i < n; i++) {
        ((uint8_t*)s)[i] = c;
    }

    return s;
}

void* memcpy(void* restrict dst, const void* restrict src, size_t n) {
    if (src == dst) return dst;
    if (n == 0) return dst;

    for (size_t i = 0; i < n; i++) {
        ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
    }

    return dst;
}

void* memmove(void* dst, const void* src, size_t n) {
    if ((uint64_t)src == (uint64_t)dst) return dst;
    if (n == 0) return dst;

    if ((uint64_t)src > (uint64_t)dst) {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
        }
    } else {
        for (size_t i = n; i > 0; i--) {
            ((uint8_t*)dst)[i-1] = ((uint8_t*)src)[i-1];
        }
    }

    return dst;
}

int memcmp(const void* s1, const void* s2, size_t n) {
    if (n == 0) return 0;

    for (size_t i = 0; i < n; i++) {
        int tmp = ((uint8_t*)s1)[i] - ((uint8_t*)s2)[i];
        if (tmp != 0) return tmp;
    }

    return 0;
}

int strlen(const char* str) {
    uint64_t i;
    for (i = 0; str[i] != '\0'; i++);
    return i;
}

int strcmp(const char* s1, const char* s2) {
    int n1 = strlen(s1), n2 = strlen(s2);
    return memcmp(s1, s2, 1 + (n1 < n2 ? n1 : n2));
}

void construct_higher_half_page_tables(uint64_t* pml4t, uint64_t* pdpt, uint64_t pdts[][PT_ENTRIES]) {
    pml4t[0] = (uint64_t)pdpt | 0x7;

    for (uint64_t i = 0; i < PT_NUM_PDTS; i++) {
        pdpt[i] = (uint64_t)&pdts[i] | 0x27;

        for (uint64_t j = 0; j < PT_ENTRIES; j++) {
           pdts[i][j] = (uint64_t)(i<<30 | PAGE_SIZE*j | 0x87);
        }
    }
    __asm__ volatile("mov cr3, %0" :: "a"(pml4t));

    pml4t[0x1ff] = (uint64_t)pdpt | 0x7;
    for (uint64_t i = 0; i < 2; i++) {
        pdpt[0x1fe + i] = (uint64_t)&pdts[i] | 0x27;
    }

    __asm__ volatile("mov cr3, %0" :: "a"(pml4t));
}

uint64_t elf_find_section_offset(char* string_table, elf_hdr_t* hdr, elf_shdr_t* shdrs, const char* label) {
    for (int i = 0; i < hdr->shdr_num_entries; i++) {
        elf_shdr_t* curr = shdrs + i;
        if (strcmp(string_table + curr->name_idx, label) == 0) return curr->offset;
    }

    return -1ULL;
}

uint64_t elf_find_symbol(elf_hdr_t* hdr, elf_phdr_t* phdrs, elf_sym_t* symtab, char* strtab, const char* label) {
    for (int i = 0;; i++) {
        elf_sym_t* curr = symtab + i;
        if (strcmp(strtab + curr->name, label) == 0) return curr->value;
    }

    return -1ULL;
}

int elf_load_psegments(void* kernelbuf, elf_hdr_t* hdr, elf_phdr_t* phdrs) {
    elf_phdr_t* curr_phdr;
    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        curr_phdr = phdrs + i;
        if (curr_phdr->type != ELF_PHDR_TYPE_LOAD) continue;

        void* load_addr = curr_phdr->vaddr;
        void* file_addr = kernelbuf + curr_phdr->offset;
        memset(load_addr, 0, curr_phdr->memsz);
        memmove(load_addr, file_addr, curr_phdr->filesz);
    }

    return 0;
}

void* elf_load_kernel(void* kernelbuf) {
    elf_hdr_t* hdr = (elf_hdr_t*)kernelbuf;
    elf_phdr_t* phdrs = (void*)hdr + (uint64_t)hdr->phdr_offset;
    
    elf_load_psegments(kernelbuf, hdr, phdrs);

    elf_shdr_t* shdrs = (void*)hdr + (uint64_t)hdr->shdr_offset;
    elf_shdr_t* str_table_shdr = shdrs + hdr->shdr_strings_idx;
    char* string_table = kernelbuf + str_table_shdr->offset;

    elf_sym_t* symtab = kernelbuf + elf_find_section_offset(string_table, hdr, shdrs, ".symtab");
    char* strtab = kernelbuf + elf_find_section_offset(string_table, hdr, shdrs, ".strtab");

    return (void*)elf_find_symbol(hdr, phdrs, symtab, strtab, "main");
}

__attribute__((noreturn)) void init() {
    uint64_t __attribute__((aligned(0x1000))) pml4t[PT_ENTRIES];
    uint64_t __attribute__((aligned(0x1000))) pdpt[PT_ENTRIES];
    uint64_t __attribute__((aligned(0x1000))) pdts[PT_NUM_PDTS][PT_ENTRIES];

    construct_higher_half_page_tables(pml4t, pdpt, pdts);

    void (*kernel_main)(void) = elf_load_kernel((void*)0x8c00);
    (*kernel_main)();

    __builtin_unreachable();
}
