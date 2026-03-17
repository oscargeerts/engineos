#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "debug.h"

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

char* strcpy(char* restrict dst, const char* restrict src) {
    return memcpy(dst, src, strlen(src) + 1);
}

char* strmove(char* restrict dst, const char* restrict src) {
    return memmove(dst, src, strlen(src) + 1);
}

int strcmp(const char* s1, const char* s2) {
    int n1 = strlen(s1), n2 = strlen(s2);
    return memcmp(s1, s2, 1 + (n1 < n2 ? n1 : n2));
}

int strncmp(const char* s1, const char* s2, size_t n) {
    size_t n1 = strlen(s1), n2 = strlen(s2);
    if (n < n1 && n < n2) return memcmp(s1, s2, n);
    return memcmp(s1, s2, 1 + (n1 < n2 ? n1 : n2));
}

char* strcat(char* restrict s1, char* restrict s2) {
    return strcpy(s1 + strlen(s1), s2) - strlen(s1);
}

void parse_memory_map() {
    static const char* types[MMAP_NUM_TYPES+1] = {"\0", "Free", "Reserved", "ACPI reclaimable", "ACPI NVS", "Bad"};

    kernel_log("VMM: Parsing physical memory map:");

    mmap_entry_t* mmap = (void*)BOOT_MMAP_ADDR;
    uint64_t total_free = 0, total_reserved = 0;
    for (int i = 0; mmap[i].type; i++) {
        void* base = mmap[i].base;
        void* limit = base + mmap[i].len;
        uint32_t type = mmap[i].type;

        switch (type) {
            case MMAP_TYPE_FREE:
                total_free += mmap[i].len;
                break;
            case MMAP_TYPE_RESERVED:
                while (mmap[i+1].type == MMAP_TYPE_RESERVED) i++;
                limit = mmap[i+1].base;
                total_reserved += limit - base;
                break;
        }

        kernel_log("%x-%x (%s)", base, limit - 1, types[type]);
    }

    kernel_log("VMM: Total memory: %d bytes free (%d bytes reserved)", total_free, total_reserved);
}

void* get_paddr(void* vaddr) {
    return (void*)((uint64_t)vaddr & 0x7fffffff);
}

void* get_vaddr(void* paddr) {
    return (void*)((uint64_t)paddr | 0xffffffff80000000);
}

void construct_page_tables() {
    kernel_log("VMM: Initialising identity mapped page table.");

    static uint64_t pdts[PT_NUM_PDTS][PT_ENTRIES];
    
    uint64_t* pml4t = NULL;
    __asm__ volatile("mov %0, cr3" : "+r"(pml4t));
    uint64_t* pdpt = (void*)(pml4t[0] & ~0xfff);

    for (uint64_t i = 0; i < PT_NUM_PDTS; i++) {
        pdpt[i] = (uint64_t)get_paddr(pdts + i) | 0x3;

        for (uint64_t j = 0; j < PT_ENTRIES; j++) {
            pdts[i][j] = (uint64_t)(i<<30 | PAGE_SIZE*j | 0x83);
        }
    }

    kernel_log("VMM: Initialisation of identity mapped page table complete.");
}
