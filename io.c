#include <stdint.h>
#include "io.h"
#include "print.h"

void outb(uint16_t port, uint8_t data) {
    __asm__ volatile("out dx, al"::"d"(port), "a"(data));
}

void outw(uint16_t port, uint16_t data) {
    __asm__ volatile("out dx, ax"::"d"(port), "a"(data));
}

void outd(uint16_t port, uint32_t data) {
    __asm__ volatile("out dx, eax"::"d"(port), "a"(data));
}

uint8_t inb(uint16_t port) {
    uint8_t ret = 0;
    __asm__ volatile("in al, dx"::"a"(ret), "d"(port));
    return ret;
}

uint16_t inw(uint16_t port) {
    uint16_t ret = 0;
    __asm__ volatile("in ax, dx"::"a"(ret), "d"(port));
    return ret;
}

uint32_t ind(uint16_t port) {
    uint32_t ret = 0;
    __asm__ volatile("in eax, dx"::"a"(ret), "d"(port));
    return ret;
}

uint32_t PCI_get_vendor_device_info(uint16_t bus, uint8_t dev) {
    uint32_t addr = (1 << 31) | (bus << 16) | (dev << 11);
    outd(SERIAL_CONFIG_ADDRESS, addr);
    return ind(SERIAL_CONFIG_DATA);
}

uint32_t PCI_read_at_offset(uint32_t bus, uint32_t dev, uint32_t offset) {
    uint32_t addr = 1 << 31 | bus << 16 | dev << 11 | offset;
    outd(SERIAL_CONFIG_ADDRESS, addr);
    return ind(SERIAL_CONFIG_DATA);
}
