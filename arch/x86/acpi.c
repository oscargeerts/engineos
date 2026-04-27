#include <stdint.h>

#include "acpi.h"
#include "io.h"
#include "lapic.h"
#include "vmm.h"

#include "../../kernel/debug.h"
#include "../../kernel/memory.h"
#include "../../kernel/pci.h"

#include "../../shell/shell.h"

#if QEMU
#define ACPI_XSDT_ENTRY_SIZE 4
typedef uint32_t xsdt_hdr_t;
#else
#define ACPI_XSDT_ENTRY_SIZE 8
typedef uint64_t xsdt_hdr_t;
#endif

static int ACPI_get_RSDP();
static int ACPI_get_XSDT();
static int ACPI_load_table(void** table, const char* signature);

static rsdp_t* rsdp = NULL;
static sdt_hdr_t* xsdt = NULL;
static acpi_fadt_t* fadt = NULL;
static acpi_madt_t* madt = NULL;
static sdt_hdr_t* hpet = NULL;
static sdt_hdr_t* dsdt = NULL;
static sdt_hdr_t* ssdt = NULL;

static int ACPI_get_RSDP() {
    kernel_log("ACPI: Locating Root System Descriptor Pointer.");

    uint64_t* base = get_vaddr(BIOS_EXT_DATA_BASE);
    uint64_t* limit = get_vaddr(BIOS_EXT_DATA_LIMIT);
    for (uint64_t* i = base; i < limit; i++) {
        if (*i != ACPI_RSDP_SIGNATURE) continue;

        kernel_log("ACPI: Root System Descriptor Pointer found at %x", i);
        rsdp = (rsdp_t*)i;
        return 0;
    }

    kernel_log("ACPI: Fatal: RSDP not found.");
    return -1;
}

static int ACPI_get_XSDT() {
    kernel_log("ACPI: Locating Extended System Descriptor Table.");

    errorif(ACPI_get_RSDP() == -1, "ACPI: Could not locate RSDP.");

    xsdt = get_vaddr(rsdp->xsdt_paddr);
    if ((void*)rsdp->xsdt_paddr == NULL) xsdt = get_vaddr(rsdp->rsdt_paddr);

    kernel_log("ACPI: Extended System Descriptor Table found at %x.", xsdt);
    return 0;
}

static int ACPI_load_table(void** table, const char* signature) {
    kernel_log("ACPI: Locating table with signature \"%s\".", signature);

    uint32_t key = *(uint32_t*)signature;

    int num_entries = (xsdt->length - sizeof(*xsdt)) / ACPI_XSDT_ENTRY_SIZE;
    for (int i = 0; i < num_entries; i++) {
        xsdt_hdr_t* curr = (void*)xsdt + sizeof(*xsdt) + i*ACPI_XSDT_ENTRY_SIZE;
        sdt_hdr_t* curr_table = get_vaddr(*curr);

        if (curr_table->signature != key) continue;

        *table = curr_table;
        return 0;
    }

    kernel_log("ACPI: Table \"%s\" not found.", signature);
    return -1;
}

void ACPI_reset() {
    switch (fadt->reset_reg.addr_space) {
        case ACPI_ADDRSPACE_SYSTEM_MEMORY:
            *(uint8_t*)get_vaddr(fadt->reset_reg.paddr) = fadt->reset_val;
            break;
        case ACPI_ADDRSPACE_SYSTEM_IO:
            outb(fadt->reset_reg.paddr, fadt->reset_val);
            break;
        case ACPI_ADDRSPACE_PCI_CONFIG:
            PCI_write_at_offset(
                0,
                fadt->reset_reg.paddr >> 32 & 0xffff,
                fadt->reset_reg.paddr >> 16 & 0xffff,
                fadt->reset_reg.paddr & 0xffff,
                fadt->reset_val
            );
            break;
    }

    kernel_log("ACPI: Reset failed (Address space %d unsupported)", fadt->reset_reg.addr_space);
}

int ACPI_initialise() {
    kernel_log("ACPI: Initialising.");

    errorif(ACPI_get_XSDT() == -1, "ACPI: Could not locate XSDT.");

    ACPI_load_table((void**)&fadt, "FACP");

    ACPI_load_table((void**)&madt, "APIC");
    lapic_initialise(madt);

    ACPI_load_table((void**)&hpet, "HPET");
    ACPI_load_table((void**)&dsdt, "DSDT");
    ACPI_load_table((void**)&ssdt, "SSDT");

    return 0;
}
