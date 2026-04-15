#include <stdint.h>

#include "usb.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"

#include "../arch/x86/vmm.h"

static volatile void* xhci_base_addr = NULL;
volatile xhci_caps_regs_t* xhci_cap_regs = NULL;
volatile xhci_opp_regs_t* xhci_opp_regs = NULL;
volatile xhci_runtime_regs_t* xhci_runtime_regs = NULL;

volatile msi_x_table_entry_t* xhci_msi_x_table = NULL;

static volatile xhci_dev_ctx_t * volatile xhci_dev_ctx_arr[XHCI_MAX_DEVS];

static volatile __attribute__((aligned(PAGE_SIZE_4KB))) xhci_trb_t command_ring[0x100];

void* xhci_get_base_addr(uint8_t bus, uint8_t dev) {
    uint64_t bar0 = PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET);
    uint64_t bar1 = PCI_read_at_offset(bus, dev, 0, PCI_BAR1_OFFSET);
    
    uint64_t addr = (bar1 << 32) | (bar0 & ~0xf);

    kernel_log("XHCI: Found base address at %x.", addr);

    return get_vaddr(addr);
}

void xhci_disable_controller() {
    xhci_opp_regs->usb_cmd &= ~(0x1);
    while (!(xhci_opp_regs->usb_status & 0x1)) __asm__ volatile("pause":::"memory");
    kernel_log("XHCI: Controller disabled.");
}

void xhci_enable_controller() {
    xhci_opp_regs->usb_cmd |= 0x1;
    while (xhci_opp_regs->usb_status & 0x1) __asm__ volatile("pause":::"memory");
    kernel_log("XHCI: Controller enabled.");
}

void xhci_initialise(uint8_t bus, uint8_t dev) {
    kernel_log("XHCI: Initialising.");

    xhci_base_addr = xhci_get_base_addr(bus, dev);
    xhci_cap_regs = xhci_base_addr;
    xhci_opp_regs = (void*)xhci_base_addr + xhci_cap_regs->length;
    xhci_runtime_regs = (void*)xhci_base_addr + xhci_cap_regs->rts_offset;
    xhci_msi_x_table = PCI_get_MSI_table(bus, dev, 0);

    xhci_disable_controller();

    volatile uint64_t* dev_ctx_paddrs = get_vaddr(xhci_opp_regs->dev_ctx_arr_paddr);
    for (int i = 1; dev_ctx_paddrs[i]; i++) {
        xhci_dev_ctx_arr[i] = get_vaddr(dev_ctx_paddrs[i]);
    }

    xhci_opp_regs->cmd_ring_ctrl.cmd_ring_ptr = (uint64_t)command_ring >> 6;

    xhci_enable_controller();

    command_ring[0].trb_type = XHCI_TRB_ID_NOP;

    kernel_log("XHCI: Initialisation incomplete. TODO.");
}
