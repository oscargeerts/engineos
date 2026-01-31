#include <stdint.h>

#include "memory.h"
#include "io.h"
#include "pci.h"
#include "print.h"

#include "bga.h"

uint32_t* framebuffer = NULL;

uint16_t BGA_read_register(uint8_t idx) {
    outw(BOCHS_INDEX_PORT, idx);
    return inw(BOCHS_DATA_PORT);
}

void BGA_set_register(uint8_t idx, uint16_t value) {
    outw(BOCHS_INDEX_PORT, idx);
    outw(BOCHS_DATA_PORT, value);
}

void BGA_set_res(uint64_t width, uint64_t height, uint8_t bpp) {
    BGA_set_register(VBE_DISPI_INDEX_ENABLE, 0);
    BGA_set_register(VBE_DISPI_INDEX_XRES, width);
    BGA_set_register(VBE_DISPI_INDEX_YRES, height);
    BGA_set_register(VBE_DISPI_INDEX_BPP, bpp);
}

void* BGA_get_framebuffer() {
    uint32_t BGA_busdev = PCI_find_busdev_with_id(BGA_PCI_ID);
    uint8_t bus = BGA_busdev >> 5, dev = BGA_busdev & 0x1f;

    return (void*)((uint64_t)PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET) & 0xfffffffffffffff0);
}

void BGA_set_framebuffer(uint32_t* new_fb) {
    framebuffer = new_fb;
}
