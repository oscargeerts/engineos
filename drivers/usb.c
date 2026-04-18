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
volatile xhci_db_t* xhci_doorbells = NULL;

static volatile xhci_dev_ctx_t * volatile xhci_dev_ctx_arr[XHCI_MAX_DEVS];

static volatile __attribute__((aligned(PAGE_SIZE_4KB))) xhci_trb_t command_ring[0x100];

void* xhci_get_base_addr(uint8_t bus, uint8_t dev) {
    uint64_t bar0 = PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET);
    uint64_t bar1 = PCI_read_at_offset(bus, dev, 0, PCI_BAR1_OFFSET);
    
    uint64_t addr = (bar1 << 32) | (bar0 & ~0xf);

    kernel_log("XHCI: Found base address at %x.", addr);

    return get_vaddr(addr);
}

void xhci_reset_controller() {
    xhci_opp_regs->usbcmd.rs = 0;
    while (!xhci_opp_regs->usbsts.hch) __asm__ volatile("pause":::"memory");

    xhci_opp_regs->usbcmd.hcrst = 1;

    while (xhci_opp_regs->usbcmd.hcrst || xhci_opp_regs->usbsts.cnr) __asm__ volatile("pause":::"memory");

    kernel_log("XHCI: Controller reset.");
}

void xhci_set_cmd_ring(xhci_trb_t* new) {
    kernel_log("XHCI: Initialising command ring at %x", new);

    xhci_opp_regs->crcr.cs = 1;
    xhci_opp_regs->crcr.cmd_ring_ptr = get_paddr(new) >> 6;
    xhci_opp_regs->crcr.rcs = 0;
    xhci_opp_regs->crcr.cs = 0;
    xhci_opp_regs->crcr.crr = 1;
}

void xhci_initialise(uint8_t bus, uint8_t dev) {
    kernel_log("XHCI: Initialising.");

    xhci_base_addr = xhci_get_base_addr(bus, dev);
    xhci_cap_regs = xhci_base_addr;
    xhci_opp_regs = xhci_base_addr + xhci_cap_regs->caplength;
    xhci_runtime_regs = xhci_base_addr + xhci_cap_regs->rtsoff;
    xhci_doorbells = xhci_base_addr + xhci_cap_regs->dboff;

    xhci_reset_controller();

    volatile uint64_t* dev_ctx_paddrs = get_vaddr(xhci_opp_regs->dcbaap);
    for (int i = 1; dev_ctx_paddrs[i]; i++) {
        xhci_dev_ctx_arr[i] = get_vaddr(dev_ctx_paddrs[i]);
    }

    xhci_set_cmd_ring((void*)command_ring);

    command_ring[0].trb_type = XHCI_TRB_ID_NOP;
    command_ring[0].cycle = 1;

    xhci_doorbells[0] = (xhci_db_t){};

    kernel_log("XHCI: Initialisation incomplete. TODO.");

    for (;;) __asm__ volatile("hlt");
}
