#include <stdint.h>

#include "nvidia_experimental.h"

#include "../kernel/debug.h"
#include "../kernel/kernel.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"
#include "../kernel/print.h"

#include "../arch/x86/vmm.h"

uint64_t* nv_exp_rom_addr;

void nv_initialise(uint8_t bus, uint8_t dev) {
    kernel_log("NVIDIA: Initialising.");

    uint16_t* nv16_exp_rom_addr = get_vaddr(PCI_read_at_offset(bus, dev, 0, PCI_EXP_ROM_OFFSET) & ~(0xfff));
    while (*(nv16_exp_rom_addr) != 0xb8ff)
        nv16_exp_rom_addr++;

    nv_exp_rom_addr = (void*)nv16_exp_rom_addr;

    kernel_log("%x", nv_exp_rom_addr);
    for (int i = 0; i < 17; i++) {
        char buf[1024];
        memset(buf, 0, sizeof(buf));
        sprintf(buf, "%x %x %x %x\n", nv_exp_rom_addr[0], nv_exp_rom_addr[1], nv_exp_rom_addr[2], nv_exp_rom_addr[3]);
        vga_puts(buf);
        nv_exp_rom_addr += 4;
    }

    for (;;) {__asm__ volatile("hlt");}
}
