#include <stddef.h>

#include <engineos/display.h>

void __attribute__((naked)) memcpy_non_temporal(void*, void*, size_t){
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
