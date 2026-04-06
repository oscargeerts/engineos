#include <stdint.h>

#include "lapic.h"
#include "acpi.h"
#include "vmm.h"

#include "../../kernel/debug.h"
#include "../../kernel/memory.h"

static volatile lapic_regs_t* lregs = NULL;

int lapic_initialise(acpi_madt_t* madt) {
    kernel_log("LAPIC: Initialising.");

    lregs = get_vaddr(madt->lapic_paddr);

    for (int i = 0; i < 64; i++) {
        uint32_t* addr = (uint32_t*)lregs + 4*i;
        kernel_log("%x: %x", addr, *addr);
    }

    lregs->sivr.reg |= 0x100;

    return 0;
}
