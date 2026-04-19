#include <stdint.h>

#include "usb.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"

#include "../arch/x86/vmm.h"

static volatile void* xhc_base_addr = NULL;
volatile xhc_caps_regs_t* xhc_cap_regs = NULL;
volatile xhc_opp_regs_t* xhc_opp_regs = NULL;
volatile xhc_runtime_regs_t* xhc_runtime_regs = NULL;
volatile xhc_db_t* xhc_doorbells = NULL;

static volatile xhc_dev_ctx_t * volatile xhc_dev_ctx_arr[XHCI_MAX_DEVS];

static volatile __attribute__((aligned(PAGE_SIZE_4KB))) xhc_trb_t command_ring[0x100];

void* xhc_get_base_addr(uint8_t bus, uint8_t dev) {
    uint64_t bar0 = PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET);
    uint64_t bar1 = PCI_read_at_offset(bus, dev, 0, PCI_BAR1_OFFSET);

    uint64_t addr = (bar1 << 32) | (bar0 & ~0xf);

    kernel_log("XHCI: Found base address at %x.", addr);

    return get_vaddr(addr);
}

void xhc_reset_controller() {
    xhc_opp_regs->usbcmd.rs = 0;
    while (!xhc_opp_regs->usbsts.hch) __asm__ volatile("pause":::"memory");

    xhc_opp_regs->usbcmd.hcrst = 1;

    while (xhc_opp_regs->usbcmd.hcrst || xhc_opp_regs->usbsts.cnr) __asm__ volatile("pause":::"memory");

    kernel_log("XHCI: Controller reset.");
}

void xhc_configure_opp_regs() {
    // Enable notifications of all types
    xhc_opp_regs->dnctrl.notification_enable = 0xffff;

    // Enable all available device slots
    xhc_opp_regs->config.maxslotsen = xhc_cap_regs->hcsparams1.maxslots;
}

void xhc_set_cmd_ring(xhc_trb_t* new) {
    xhc_opp_regs->crcr.cs = 1;
    xhc_opp_regs->crcr.cmd_ring_ptr = get_paddr(new) >> 6;
    xhc_opp_regs->crcr.rcs = 0;
    xhc_opp_regs->crcr.cs = 0;
    xhc_opp_regs->crcr.crr = 1;

    kernel_log("XHCI: Initialised new command ring at %x", new);
}

void xhc_initialise(uint8_t bus, uint8_t dev) {
    kernel_log("XHCI: Initialising.");

    xhc_base_addr = xhc_get_base_addr(bus, dev);
    xhc_cap_regs = xhc_base_addr;
    xhc_opp_regs = xhc_base_addr + xhc_cap_regs->caplength;
    xhc_runtime_regs = xhc_base_addr + xhc_cap_regs->rtsoff;
    xhc_doorbells = xhc_base_addr + xhc_cap_regs->dboff;

    xhc_reset_controller();

    xhc_configure_opp_regs();

    volatile uint64_t* dev_ctx_paddrs = get_vaddr(xhc_opp_regs->dcbaap);
    for (int i = 1; dev_ctx_paddrs[i]; i++) {
        xhc_dev_ctx_arr[i] = get_vaddr(dev_ctx_paddrs[i]);
    }

    xhc_set_cmd_ring((void*)command_ring);

    command_ring[0].trb_type = XHCI_TRB_ID_NOP;
    command_ring[0].cycle = 1;

    xhc_doorbells[0] = (xhc_db_t){};

    kernel_log("XHCI: Initialisation incomplete. TODO.");

    //for (;;) __asm__ volatile("hlt");
}
