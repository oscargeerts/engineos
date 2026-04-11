#include <stdint.h>

#include "usb.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"

#include "../arch/x86/vmm.h"

#include "../shell/shutils.h"

static volatile void* xhci_base_addr = NULL;
volatile xhci_caps_regs_t* xhci_cap_regs = NULL;
volatile xhci_opp_regs_t* xhci_opp_regs = NULL;
volatile xhci_runtime_regs_t* xhci_runtime_regs = NULL;

volatile msi_x_table_entry_t* xhci_msi_x_table = NULL;

void* xhci_get_base_addr(uint8_t bus, uint8_t dev) {
    uint64_t bar0 = PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET);
    uint64_t bar1 = PCI_read_at_offset(bus, dev, 0, PCI_BAR1_OFFSET);
    
    uint64_t addr = (bar1 << 32) | (bar0 & ~0xf);

    kernel_log("XHCI: Found base address at %x.", addr);

    return get_vaddr(addr);
}

void xhci_initialise(uint8_t bus, uint8_t dev) {
    kernel_log("XHCI: Initialising.");

    xhci_base_addr = xhci_get_base_addr(bus, dev);
    xhci_cap_regs = xhci_base_addr;
    xhci_opp_regs = (void*)xhci_base_addr + xhci_cap_regs->length;
    xhci_runtime_regs = (void*)xhci_base_addr + xhci_cap_regs->rts_offset;
    xhci_msi_x_table = PCI_get_MSI_table(bus, dev, 0);

    volatile xhci_dev_ctx_t** dev_ctx_arr = get_vaddr(xhci_opp_regs->dev_ctx_arr_paddr);
    for (int i = 0; i < 4; i++) {
        kernel_log("%x", dev_ctx_arr[i]);
    }

    xhci_opp_regs->usb_cmd &= ~(0x1);
    xhci_opp_regs->usb_cmd |= 0x1;

    kernel_log("XHCI: Initialisation incomplete. TODO.");
}
