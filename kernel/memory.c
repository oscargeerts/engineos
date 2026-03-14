#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "debug.h"

//static uint64_t __attribute__((aligned(0x1000))) pml4t[PT_ENTRIES];
//static uint64_t __attribute__((aligned(0x1000))) pdpt[PT_ENTRIES];
static uint64_t __attribute__((aligned(0x1000))) pdt[PT_NUM_PDTS][PT_ENTRIES];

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

void construct_page_tables() {
    kernel_log("MM: Initialising identity mapped page table.");
    /*
    pml4t[0] = (uint64_t)pdpt | 0x7;

    for (uint64_t i = 0; i < PT_NUM_PDTS; i++) {
        pdpt[i] = (uint64_t)&pdt[i] | 0x27;

        for (uint64_t j = 0; j < PT_ENTRIES; j++) {
           pdt[i][j] = (uint64_t)(i<<30 | PAGE_SIZE*j | 0x87);
        }
    }
    */
    uint64_t* pdpt = (uint64_t*)BOOT_PDPT_ADDR;

    for (uint64_t i = 1; i < PT_NUM_PDTS; i++) {
        pdpt[i] = (uint64_t)&pdt[i] | 0x27;

        for (uint64_t j = 0; j < PT_ENTRIES; j++) {
            pdt[i][j] = (uint64_t)(i<<30 | PAGE_SIZE*j | 0x87);
        }
    }

    /*
    pml4t[0x1ff] = (uint64_t)pdpt | 0x7;

    for (uint64_t i = 0; i < PT_NUM_PDTS; i++) {
        pdpt[0x1fc + i] = (uint64_t)&pdt[i] | 0x27;

        for (uint64_t j = 0; j < PT_ENTRIES; j++) {
           pdt[i][j] = (uint64_t)(i<<30 | PAGE_SIZE*j | 0x87);
        }
    }
    */

    //__asm__ volatile("mov cr3, %0" :: "a"(pml4t));

    kernel_log("MM: Initialisation of identity mapped page table complete.");
}
