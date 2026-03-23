#include <stdint.h>

#include "acpi.h"

#include "../../kernel/debug.h"
#include "../../kernel/memory.h"

#include "../../shell/shell.h"

static rsdp_t* rsdp;
static xsdt_entry_t* xsdt;

int ACPI_get_RSDP() {
    kernel_log("ACPI: Locating Root System Descriptor Pointer.");

    uint64_t* base = get_vaddr(BIOS_EXT_DATA_BASE);
    uint64_t* limit = get_vaddr(BIOS_EXT_DATA_LIMIT);
    for (uint64_t* i = base; i < limit; i++) {
        if (*i != ACPI_RSDP_SIGNATURE) continue;

        kernel_log("ACPI: Root System Descriptor Pointer found at %x", i);
        rsdp = (rsdp_t*)i;
        return 0;
    }

    return -1;
}

int ACPI_get_XSDT() {
    kernel_log("ACPI: Locating Extended System Descriptor Table.");

    errorif(ACPI_get_RSDP() == -1, "ACPI: Could not locate RSDP.");

    xsdt = get_vaddr(rsdp->xsdt_paddr);
    if ((void*)rsdp->xsdt_paddr == NULL) xsdt = get_vaddr(rsdp->rsdt_paddr);

    sh_printf_no_draw("%x\n", xsdt);

    kernel_log("ACPI: Extended System Descriptor Table found at %x.", xsdt);
    return 0;
}

int ACPI_initialise() {
    kernel_log("ACPI: Initialising.");

    errorif(ACPI_get_XSDT() == -1, "ACPI: Could not locate XSDT.");

    return 0;
}
