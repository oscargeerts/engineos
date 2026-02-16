#include <stdint.h>

#include "../kernel/memory.h"
#include "../kernel/pci.h"
#include "../kernel/print.h"

#include "../arch/x86/io.h"

#include "bga.h"

uint32_t* framebuffer = NULL;
uint8_t BGA_enabled = 0;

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

    kernel_log("BGA: Resolution set to %dx%dx%d.", width, height, bpp);
}

void* BGA_get_framebuffer(uint8_t bus, uint8_t dev) {
    void* fb = (void*)((uint64_t)PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET) & 0xfffffffffffffff0);

    kernel_log("BGA: Framebuffer found at %x.", fb);

    return fb;
}

uint8_t BGA_is_enabled() {
    return BGA_enabled;
}

void BGA_initialise(uint8_t bus, uint8_t dev) {
    kernel_log("BGA: Initialising.");

    BGA_set_res(XRES, YRES, VBE_DISPI_BPP_32);
    BGA_set_register(VBE_DISPI_INDEX_ENABLE, 1 | VBE_DISPI_LFB_ENABLED);
    framebuffer = BGA_get_framebuffer(bus, dev);
    BGA_enabled = 1;

    kernel_log("BGA: Initialisation complete.");
}
