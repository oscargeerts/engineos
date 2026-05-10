#include <stdint.h>

#include <efi.h>

#include "bga.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"
#include "../kernel/print.h"
#include "../kernel/tty.h"

#include "../arch/x86/io.h"
#include "../arch/x86/vmm.h"

uint32_t* framebuffer = NULL;

#if QEMU

static uint16_t BGA_read_register(uint8_t idx);
static void BGA_set_register(uint8_t idx, uint16_t value);

static void BGA_set_res(uint64_t width, uint64_t height, uint8_t bpp);

static void* BGA_get_framebuffer(uint8_t bus, uint8_t dev);

static uint16_t BGA_read_register(uint8_t idx) {
    outw(BOCHS_INDEX_PORT, idx);
    return inw(BOCHS_DATA_PORT);
}

static void BGA_set_register(uint8_t idx, uint16_t value) {
    outw(BOCHS_INDEX_PORT, idx);
    outw(BOCHS_DATA_PORT, value);
}

static void BGA_set_res(uint64_t width, uint64_t height, uint8_t bpp) {
    BGA_set_register(VBE_DISPI_INDEX_ENABLE, 0);
    BGA_set_register(VBE_DISPI_INDEX_XRES, width);
    BGA_set_register(VBE_DISPI_INDEX_YRES, height);
    BGA_set_register(VBE_DISPI_INDEX_BPP, bpp);

    kernel_log("BGA: Resolution set to %dx%dx%d.", width, height, bpp);
}

static void* BGA_get_framebuffer(uint8_t bus, uint8_t dev) {
    uint64_t fb = PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET) & ~0xf;

    kernel_log("BGA: Framebuffer found at %x.", fb);

    return get_vaddr(fb);
}

void BGA_enable() {
    BGA_set_register(VBE_DISPI_INDEX_ENABLE, 1 | VBE_DISPI_LFB_ENABLED);
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION mode_info = {
        .HorizontalResolution = XRES,
        .VerticalResolution = YRES,
        .PixelsPerScanLine = XRES
    };
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE gop_mode = {
        .FrameBufferBase = get_paddr(framebuffer),
        .Info = &mode_info
    };
    tty_set_video_mode(&gop_mode);
    kp_set_pos(0, 0);
}

void BGA_initialise(uint8_t bus, uint8_t dev) {
    kernel_log("BGA: Initialising.");

    BGA_set_res(XRES, YRES, VBE_DISPI_BPP_32);
    framebuffer = BGA_get_framebuffer(bus, dev);

    kernel_log("BGA: Initialisation complete.");
}

#endif // QEMU
