#include <stddef.h>

#include <engineos/display.h>

void __attribute__((naked)) memset_non_temporal(void*, int, size_t) {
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
