#include <stdint.h>

#include "io.h"

__attribute__((naked)) void outb(uint16_t port, uint8_t data) {
    __asm__ volatile(
        "mov edx, edi\n\t"
        "mov eax, esi\n\t"
        "out dx, al\n\t"
        "ret"
    );
}

__attribute__((naked)) void outw(uint16_t port, uint16_t data) {
    __asm__ volatile(
        "mov edx, edi\n\t"
        "mov eax, esi\n\t"
        "out dx, ax\n\t"
        "ret"
    );
}

__attribute__((naked)) void outd(uint16_t port, uint32_t data) {
    __asm__ volatile(
        "mov edx, edi\n\t"
        "mov eax, esi\n\t"
        "out dx, eax\n\t"
        "ret"
    );
}

__attribute__((naked)) uint8_t inb(uint16_t port) {
    __asm__ volatile(
        "xor eax, eax\n\t"
        "mov edx, edi\n\t"
        "in al, dx\n\t"
        "ret"
    );
}

__attribute__((naked)) uint16_t inw(uint16_t port) {
    __asm__ volatile(
        "xor eax, eax\n\t"
        "mov edx, edi\n\t"
        "in ax, dx\n\t"
        "ret"
    );
}

__attribute__((naked)) uint32_t ind(uint16_t port) {
    __asm__ volatile(
        "mov edx, edi\n\t"
        "in eax, dx\n\t"
        "ret"
    );
}
