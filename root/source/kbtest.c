#include <stddef.h>
#include <stdint.h>

#include "../include/engineos/keyboard.h"

int puts(const char* str) {
    __asm__ volatile("mov rsi, rdi; mov eax, 2; syscall" ::: "rcx", "r11" , "memory");
    return 0;
}

keyboard_t* map_keyboard() {
    keyboard_t* ret;
    __asm__ volatile("xor edi, edi; mov eax, 7; syscall; mov %0, rax" : "=m"(ret));
    return ret;
}

void unmap_keyboard(keyboard_t* kb) {
    __asm__ volatile("mov rsi, rdi; xor edi, edi; mov eax, 8; syscall");
}

int main() {
    puts("Press keys (ESC to quit):\n");

    keyboard_t* kb = map_keyboard();

    for (;;) {
        uint8_t key = kb->keyboard_dequeue(kb);
        if (key == CKEY_ESC) break;

        if (key != KEY_NONE && !(key & KEY_RELEASED)) {
            char* str = "_\n";
            str[0] = kb->key_get_char(kb, key);
            puts((const char*)str);
        }
    }

    unmap_keyboard(kb);
}
