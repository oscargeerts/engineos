#include <stdint.h>
#include "memory.h"
#include "print.h"
#include "bga.h"
#include "io.h"

uint32_t* framebuffer = NULL;

uint16_t read_BGA_register(uint8_t idx) {
    outw(BOCHS_INDEX_PORT, idx);
    return inw(BOCHS_DATA_PORT);
}

void set_BGA_register(uint8_t idx, uint16_t value) {
    outw(BOCHS_INDEX_PORT, idx);
    outw(BOCHS_DATA_PORT, value);
}

void BGA_set_res(uint64_t width, uint64_t height, uint8_t bpp) {
    set_BGA_register(VBE_DISPI_INDEX_ENABLE, 0);
    set_BGA_register(VBE_DISPI_INDEX_XRES, width);
    set_BGA_register(VBE_DISPI_INDEX_YRES, height);
    set_BGA_register(VBE_DISPI_INDEX_BPP, bpp);
}

void* BGA_get_framebuffer() {
    uint32_t bus, dev;
    for (uint32_t bus_dev = 0; bus_dev < (1<<8)*(1<<5); bus_dev++) {
        bus = bus_dev >> 5;
        dev = bus_dev & 0x1f;
        if (PCI_get_vendor_device_info(bus, dev) == BGA_PCI_ID) break;
    }

    return (void*)((uint64_t)PCI_read_at_offset(bus, dev, PCI_BAR0_OFFSET) & 0xfffffffffffffff0);
}

void BGA_set_framebuffer(uint32_t* new_fb) {
    framebuffer = new_fb;
}
