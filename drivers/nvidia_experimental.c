#include <stdint.h>

#include "nvidia_experimental.h"

#include "../kernel/debug.h"
#include "../kernel/macros.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"

#include "../arch/x86/vmm.h"

void* nv_bar0_addr;

int nv_initialise(void* pcie_base) {
    kernel_log("NVIDIA: Initialising.");

    static pci_bar_info_t nv_base_bars[PCI_MAX_BARS];
    nv_base_bars[0] = (pci_bar_info_t){.is_64bit = 0, .size = TU102_BAR0_SIZE};
    nv_base_bars[1] = (pci_bar_info_t){.is_64bit = 1, .size = TU102_BAR12_SIZE};
    nv_base_bars[3] = (pci_bar_info_t){.is_64bit = 1, .size = TU102_BAR34_SIZE};
    PCI_map_device_bars(pcie_base, nv_base_bars, 5);

    void* base = get_vaddr_mmio(nv_base_bars[0].base);

    nv_bar0_addr = base;

    errorif(*(uint32_t*)nv_bar0_addr >> 16 != NVIDIA_ID_TU102, return -1, "NVIDIA: Unsupported (non-TU102) GPU detected.  Aborting.");

    kernel_log("NVIDIA: PMC status == %x", *(uint32_t*)(nv_bar0_addr + 0x200));

    /*
    uint32_t* addr = nv_bar0_addr + 0x1700;
    kernel_log("%x", addr);
    for (int i = 0; i < 17; i++) {
        kernel_log("%x %x %x %x", addr[4*i], addr[4*i+1], addr[4*i+2], addr[4*i+3]);
    }
    */

    return 0;
}
