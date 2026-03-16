#include <stdint.h>

#include "init.h"

void construct_higher_half_page_tables(uint64_t* pml4t, uint64_t* pdpt, uint64_t pdts[][PT_ENTRIES]) {
    pml4t[0] = (uint64_t)pdpt | 0x7;

    for (uint64_t i = 0; i < PT_NUM_PDTS; i++) {
        pdpt[i] = (uint64_t)&pdts[i] | 0x27;

        for (uint64_t j = 0; j < PT_ENTRIES; j++) {
           pdts[i][j] = (uint64_t)(i<<30 | PAGE_SIZE*j | 0x87);
        }
    }

    pml4t[0x1ff] = (uint64_t)pdpt | 0x7;
    for (uint64_t i = 0; i < 2; i++) {
        pdpt[0x1fe + i] = (uint64_t)&pdts[i] | 0x27;
    }

    __asm__ volatile("mov cr3, %0" :: "a"(pml4t));
}

void* elf_load_kernel(void* kernelbuf) {
    elf_hdr_t* hdr = (elf_hdr_t*)kernelbuf;
    elf_phdr_t* phdrs = (void*)hdr + (uint64_t)hdr->phdr_offset;

    elf_phdr_t* curr_phdr;
    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        curr_phdr = phdrs + i;
        if (curr_phdr->type != ELF_PHDR_TYPE_LOAD) continue;

        uint8_t* load_addr = curr_phdr->vaddr;
        uint8_t* file_addr = kernelbuf + curr_phdr->offset;

        __asm__ volatile(
            "rep movsb\n\t"
            : "+D"(load_addr), "+S"(file_addr), "+c"(curr_phdr->filesz)
            :
            : "memory"
        );
    }
    
    return (void*)hdr->pentry_offset;
}

__attribute__((noreturn)) void init() {
    static uint64_t __attribute__((aligned(0x1000))) pml4t[PT_ENTRIES];
    static uint64_t __attribute__((aligned(0x1000))) pdpt[PT_ENTRIES];
    static uint64_t __attribute__((aligned(0x1000))) pdts[PT_NUM_PDTS][PT_ENTRIES];

    construct_higher_half_page_tables(pml4t, pdpt, pdts);

    void (*kernel_main)(void) = elf_load_kernel((void*)0x10000);
    __asm__ volatile("mov rsp, 0xfffffffffffffff8");
    (*kernel_main)();

    __builtin_unreachable();
}
