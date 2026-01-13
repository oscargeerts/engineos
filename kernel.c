#include <stdint.h>

void die() {
    __asm__ volatile("hlt");
}

int main() {
    volatile uint8_t* vram = (uint8_t*)0xb8000;

    char* str = "Hello, world!";

    for (int i = 0; str[i]; i++) {
        vram[2*i] = str[i];
        vram[2*i+1] = 0x0f;
    }

    die();
}
