#include <stddef.h>
#include <stdint.h>

#include "../include/engineos/display.h"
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

display_t* map_display() {
    display_t* ret;
    __asm__ volatile("mov edi, 1; mov eax, 7; syscall; mov %0, rax" : "=m"(ret));
    return ret;
}

void unmap_display(display_t* kb) {
    __asm__ volatile("mov rsi, rdi; mov edi, 1; mov eax, 8; syscall");
}

int main() {
    keyboard_t* kb = map_keyboard();
    display_t* dp = map_display();

    for (int i = 0; i < dp->video_mode->stride * dp->video_mode->yres; i++) {
        dp->framebuffer[i] = i;
    }

    for (;;) {
        uint8_t key = kb->keyboard_dequeue(kb);
        if (key == CKEY_ESC) break;
    }

    unmap_keyboard(kb);
    unmap_display(dp);
}
