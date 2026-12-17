#include <stddef.h>
#include <stdint.h>

#include "memory.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/vmm.h"

void* memset(void* s, int c, size_t n) {
    if (n >= PAGE_SIZE_2MB) {
        memset_nt(s, c, n);
        return s;
    }

    if (n >= PAGE_SIZE_4KB) {
        __asm__ volatile(
            "rep stosb;"
            : "=D"(s), "=c"(n)
            : "0"(s), "a"(c), "1"(n)
            : "memory"
        );
    } else {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)s)[i] = c;
        }
    }

    return s;
}

void* memcpy(void* restrict dst, const void* restrict src, size_t n) {
    if (src == dst) return dst;
    if (n == 0) return dst;

    if (n >= PAGE_SIZE_4KB) {
        __asm__ volatile(
            "mov rcx, rdx;"
            "rep movsb;"
        );
    } else {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
        }
    }

    return dst;
}

void* memmove(void* dst, const void* src, size_t n) {
    if (src == dst) return dst;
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
    for (size_t i = 0; i < n; i++) {
        int tmp = ((uint8_t*)s1)[i] - ((uint8_t*)s2)[i];
        if (tmp != 0) return tmp;
    }

    return 0;
}

size_t strlen(const char* str) {
    size_t i;
    for (i = 0; str[i] != '\0'; i++);
    return i;
}

size_t strnlen(const char* str, size_t n) {
    size_t i;
    for (i = 0; str[i] != '\0' && i < n; i++);
    return i;
}

char* strcpy(char* restrict dst, const char* restrict src) {
    return memcpy(dst, src, strlen(src) + 1);
}

char* strncpy(char* restrict dst, const char* restrict src, size_t n) {
    return memcpy(dst, src, strnlen(src, n-1) + 1);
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

char* strcat(char* restrict s1, const char* restrict s2) {
    return strcpy(s1 + strlen(s1), s2) - strlen(s1);
}

void __attribute__((naked)) memset_nt(void*, int, size_t) {
    __asm__ volatile(
        "mov eax, esi;"
        "vmovd xmm0, eax;"
        "vpbroadcastb ymm0, xmm0;"

        "1:;"
        "vmovntdq [rdi], ymm0;"
        "add rdi, 32;"
        "sub rdx, 32;"
        "jnz 1b;"

        "sfence;"
        "ret;"
    );
}

void __attribute__((naked)) memcpy_nt(void*, void*, size_t){
    __asm__ volatile(
        "1:;"
        "vmovdqu ymm0, [rsi];"
        "vmovntdq [rdi], ymm0;"
        "add rdi, 32;"
        "add rsi, 32;"
        "sub rdx, 32;"
        "jnz 1b;"

        "sfence;"
        "ret;"
    );
}

void* user_memset(void* s, int c, size_t n) {
    enable_user_mem_access();
    void* ret = memset(s, c, n);
    disable_user_mem_access();
    return ret;
}

void* user_memcpy(void* restrict dst, const void* restrict src, size_t n) {
    enable_user_mem_access();
    void* ret = memcpy(dst, src, n);
    disable_user_mem_access();
    return ret;
}

void* user_strncpy(void* restrict dst, const void* restrict src, size_t n) {
    enable_user_mem_access();
    void* ret = strncpy(dst, src, n);
    disable_user_mem_access();
    return ret;
}
