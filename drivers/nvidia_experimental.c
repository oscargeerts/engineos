#include <stdint.h>

#include "nvidia_experimental.h"

#include "../kernel/debug.h"
#include "../kernel/kernel.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"
#include "../kernel/print.h"

#include "../arch/x86/vmm.h"

void* nv_bar0_addr;

int nv_initialise(uint8_t bus, uint8_t dev) {
    kernel_log("NVIDIA: Initialising.");

    nv_bar0_addr = get_vaddr(PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET) & ~(0xfff));

    errorif(*(uint32_t*)nv_bar0_addr >> 16 != NVIDIA_ID_TU102, "NVIDIA: Unsupported (non-TU102) GPU detected.  Aborting.");

    kernel_log("NVIDIA: PMC status == %x", *(uint32_t*)(nv_bar0_addr + 0x200));

    uint32_t* addr = nv_bar0_addr + 0x1700;
    kernel_log("%x", addr);
    for (int i = 0; i < 17; i++) {
        kernel_log("%x %x %x %x", addr[4*i], addr[4*i+1], addr[4*i+2], addr[4*i+3]);
    }

    for (;;) {__asm__ volatile("hlt");}

    return 0;
}
