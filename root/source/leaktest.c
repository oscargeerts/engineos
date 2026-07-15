#include <stdio.h>
#include <stdlib.h>

#include <engineos/keyboard.h>

keyboard_t* map_keyboard() {
    keyboard_t* ret;
    __asm__ volatile("xor edi, edi; mov eax, 7; syscall; mov %0, rax" : "=m"(ret));
    return ret;
}

int main() {
    void* leak = malloc(10000);
    printf("Leaking malloc at %lx\n", (size_t)leak);

    FILE* file = fopen("/source/leaktest.c", NULL);
    printf("Leaking file %s at %lx\n", "/source/leaktest.c", (size_t)file);

    keyboard_t* kb = map_keyboard();
    printf("Leaking device at %lx\n", (size_t)kb);
}
