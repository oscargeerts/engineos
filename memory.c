#include <stddef.h>
#include <stdint.h>
#include "memory.h"

void* memset(void* s, uint8_t c, size_t n){
    if (s == NULL) return NULL;
    if (n == 0) return NULL;

    for (size_t i = 0; i < n; i++) {
        ((uint8_t*)s)[i] = c;
    }

    return s;
}

void* memcpy(void* dst, const void* src, size_t n) {
    if (dst == NULL || src == NULL) return NULL;
    if (src == dst) return dst;
    if (n == 0) return dst;

    // Memory areas must not overlap
    if ((uint64_t)src < (uint64_t)dst && (uint64_t)src + n > (uint64_t)dst) return NULL;
    if ((uint64_t)src > (uint64_t)dst && (uint64_t)src < (uint64_t)dst + n) return NULL;

    for (size_t i = 0; i < n; i++) {
        ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
    }

    return dst;
}

void* memmove(void* dst, const void* src, size_t n) {
    if (dst == NULL || src == NULL) return NULL;
    if (src == dst) return dst;
    if (n == 0) return dst;

    uint8_t tmp[n];

    for (size_t i = 0; i < n; i++) {
        tmp[i] = ((uint8_t*)src)[i];
    }

    for (size_t i = 0; i < n; i++) {
        ((uint8_t*)dst)[i] = tmp[i];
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
