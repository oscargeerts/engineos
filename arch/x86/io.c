#include <stdint.h>

#include "io.h"

void outb(uint16_t port, uint8_t data) {
    __asm__ volatile("out dx, al" :: "d"(port), "a"(data));
}

void outw(uint16_t port, uint16_t data) {
    __asm__ volatile("out dx, ax" :: "d"(port), "a"(data));
}

void outd(uint16_t port, uint32_t data) {
    __asm__ volatile("out dx, eax" :: "d"(port), "a"(data));
}

uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile("in al, dx" : "=a"(ret) : "d"(port));
    return ret;
}

uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ volatile("in ax, dx" : "=a"(ret) : "d"(port));
    return ret;
}

uint32_t ind(uint16_t port) {
    uint32_t ret;
    __asm__ volatile("in eax, dx" : "=a"(ret) : "d"(port));
    return ret;
}
