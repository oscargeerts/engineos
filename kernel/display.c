#include <stddef.h>
#include <stdint.h>

#include "display.h"
#include "debug.h"
#include "device.h"
#include "kernel.h"
#include "macros.h"
#include "panic.h"
#include "proc.h"
#include "tty.h"

#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

extern char __start_dev_display_text, __stop_dev_display_text;
extern char __start_dev_display_data, __stop_dev_display_data;

static dev_section_t sections[DISPLAY_NUM_DEVICE_SECTIONS];

uint32_t* framebuffer;
size_t __attribute__((section("dev_display_data"))) framebuffer_size = 0;
video_mode_t __attribute__((section("dev_display_data"))) video_mode;

display_t __attribute__((section("dev_display_data"))) display = (display_t) {
    .framebuffer = NULL,
    .framebuffer_size = &framebuffer_size,
    .video_mode = &video_mode,

    .fb_memset_non_temporal = fb_memset_non_temporal,
    .fb_memcpy_non_temporal = fb_memcpy_non_temporal
};

void display_initialise() {
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* gop_mode = boot_info->gop_mode;

    video_mode = (video_mode_t){
        .xres = gop_mode->Info->HorizontalResolution,
        .yres = gop_mode->Info->VerticalResolution,
        .stride = gop_mode->Info->PixelsPerScanLine,
    };

    framebuffer_size = video_mode.stride * video_mode.yres * sizeof(uint32_t);

    // Map framebuffer
    paddr_t fb_paddr = gop_mode->FrameBufferBase;
    vaddr_t fb_base = (vaddr_t)VMM_FRAMEBUFFER_BASE;
    pt_entry_t* pml4t = (void*)get_reg(cr3);

    // The framebuffer must be handled separately to other mappings as it's write-combining.
    // We use PAT[6] == PAT[0b110] for this, so need to set .pat1 and .pat2
    pt_entry_t* pdpt = (void*)(pml4t[fb_base.pml4].raw & PT_ENTRY_ADDR_MASK);
    pdpt[fb_base.pdp] = (pt_entry_t){.addr = fb_paddr >> 12, .p = 1, .rw = 1, .pat1 = 1, .g = 1, .ps = 1};
    pdpt[fb_base.pdp].pat2 = 1;
    framebuffer = fb_base.ptr;

#if QEMU
    kernel_log("Display: Set video mode to %dx%d (Framebuffer: %x, Stride: %d)",
            video_mode.xres, video_mode.yres, framebuffer, video_mode.stride);
#endif
}

display_t* map_dev_display() {
    sections[0] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_display_text),
        .size = (size_t)&__stop_dev_display_text - (size_t)&__start_dev_display_text,
        .flags = (pt_entry_t){.p = 1, .us = 1},
    };
    sections[1] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_display_data),
        .size = (size_t)&__stop_dev_display_data - (size_t)&__start_dev_display_data,
        .flags = (pt_entry_t){.p = 1, .rw = 1, .us = 1},
    };

    paddr_t fb_paddr = get_paddr(framebuffer);
    VMM_map_region(fb_paddr, *display.framebuffer_size, USER_PHYS_MAP_BASE, (pt_entry_t){.p = 1, .rw = 1, .us = 1});

    return (display_t*)map_device(sections, DISPLAY_NUM_DEVICE_SECTIONS, (void**)&display, sizeof(display_t));
}

void unmap_dev_display(display_t* dp) {
    tty_clear(&tty, framebuffer);

    unmap_device((void**)dp, sizeof(display_t), sections, DISPLAY_NUM_DEVICE_SECTIONS);
}

void __attribute__((section("dev_display_text"), naked)) fb_memset_non_temporal(void*, uint8_t, size_t) {
    __asm__ volatile(
        "mov eax, esi;"
        "vmovd xmm0, eax;"
        "vpbroadcastb ymm0, xmm0;"

        "1:;"
        "vmovntdq [rdi], ymm0;"
        "add rdi, 32;"
        "sub rdx, 32;"
        "jnz 1b;"

        "sfence;"
        "ret;"
    );
}

void __attribute__((section("dev_display_text"), naked)) fb_memcpy_non_temporal(void*, void*, size_t){
    __asm__ volatile(
        "1:;"
        "vmovdqu ymm0, [rsi];"
        "vmovntdq [rdi], ymm0;"
        "add rdi, 32;"
        "add rsi, 32;"
        "sub rdx, 32;"
        "jnz 1b;"

        "sfence;"
        "ret;"
    );
}
