#include <stddef.h>
#include <stdint.h>

#include "print.h"

#include "memory.h"

static uint64_t pdt[PT_NUM_PDTS][PT_ENTRIES];

void* memset(void* s, uint8_t c, size_t n){
    for (size_t i = 0; i < n; i++) {
        ((uint8_t*)s)[i] = c;
    }

    return s;
}

void* memcpy(void* restrict dst, const void* restrict src, size_t n) {
    if (dst == NULL || src == NULL) return NULL;
    if (src == dst) return dst;
    if (n == 0) return dst;

    for (size_t i = 0; i < n; i++) {
        ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
    }

    return dst;
}

void* memmove(void* dst, const void* src, size_t n) {
    if (dst == NULL || src == NULL) return NULL;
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
    if (s1 == NULL || s2 == NULL) return 0;
    if (n == 0) return 0;

    int ret = 0;
    for (size_t i = 0; i < n; i++) {
        int tmp = ((uint8_t*)s1)[i] - ((uint8_t*)s2)[i];
        if (tmp != 0) return tmp;
    }

    return 0;
}

int strlen(const char* str) {
    if (str == NULL) return -1;

    uint64_t i;
    for (i = 0; str[i]; i++);
    return i;
}

char* strcpy(char* restrict dst, const char* restrict src) {
    return memcpy(dst, src, strlen(src));
}

char* strmove(char* restrict dst, const char* restrict src) {
    return memmove(dst, src, strlen(src) + 1);
}

int strcmp(const char* s1, const char* s2) {
    int n1 = strlen(s1), n2 = strlen(s2);
    return memcmp(s1, s2, 1 + (n1 < n2 ? n1 : n2));
}

int strncmp(const char* s1, const char* s2, size_t n) {
    int n1 = strlen(s1), n2 = strlen(s2);
    if (n < n1 || n < n2) return memcmp(s1, s2, n);
    return memcmp(s1, s2, 1 + (n1 < n2 ? n1 : n2));
}

char* strcat(char* restrict s1, char* restrict s2) {
    return strcpy(s1 + strlen(s1), s2);
}

void* get_paddress(void* laddress) {
    return 0;
}

void map_vaddress(void* paddress_ptr, void* vaddress_ptr, unsigned int flags) {
    uint64_t paddress = (uint64_t)paddress_ptr & 0xfffffffffffff000;
    uint64_t vaddress = (uint64_t)vaddress_ptr & 0xfffffffffffff000;

    uint64_t pml4_addr = vaddress >> 39;
    uint64_t pdp_addr = vaddress >> 30 & 0x1ff;
    uint64_t pd_addr = vaddress >> 21 & 0x1ff;
    uint64_t pt_addr = vaddress >> 12 & 0xfff;

    uint64_t* pml4_entry;

    return;
}

void idpage_map_4gb() {
    uint64_t* pml4 = (uint64_t*)PML4T_ADDR;
    uint64_t* pdpt = (uint64_t*)BOOT_PDPT_ADDR;

    for (uint64_t i = 1; i < PT_NUM_PDTS; i++) {
        pdpt[i] = (uint64_t)&pdt[i] | 0x23;

        for (uint64_t j = 0; j < PT_ENTRIES; j++) {
            pdt[i][j] = (uint64_t)(i<<30 | PAGE_SIZE*j | 0x83);
        }
    }
}
