#include <stdint.h>
#include <efi.h>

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

static int ACPI_get_RSDP(EFI_SYSTEM_TABLE* system_table);
static int ACPI_get_XSDT(EFI_SYSTEM_TABLE* system_table);
static int ACPI_load_table(void** table, const char* signature);

static rsdp_t* rsdp = NULL;
static sdt_hdr_t* xsdt = NULL;
static acpi_fadt_t* fadt = NULL;
static acpi_madt_t* madt = NULL;
static sdt_hdr_t* hpet = NULL;
static sdt_hdr_t* dsdt = NULL;
static sdt_hdr_t* ssdt = NULL;

static int ACPI_get_RSDP(EFI_SYSTEM_TABLE* system_table) {
    kernel_log("ACPI: Locating Root System Descriptor Pointer.");

    EFI_GUID acpi_guid = ACPI_20_TABLE_GUID;
    for (size_t i = 0; i < system_table->NumberOfTableEntries; i++) {
        EFI_GUID entry_guid = system_table->ConfigurationTable[i].VendorGuid;
        if (memcmp(&acpi_guid, &entry_guid, sizeof(EFI_GUID))) continue;

        rsdp = get_vaddr((paddr_t)system_table->ConfigurationTable[i].VendorTable);
        kernel_log("ACPI: Root System Descriptor Pointer found at %x", rsdp);
        return 0;
    }

    kernel_log("ACPI: Fatal: RSDP not found.");
    return -1;
}

static int ACPI_get_XSDT(EFI_SYSTEM_TABLE* system_table) {
    kernel_log("ACPI: Locating Extended System Descriptor Table.");

    errorif(ACPI_get_RSDP(system_table) == -1, "ACPI: Could not locate RSDP.");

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

int ACPI_initialise(EFI_SYSTEM_TABLE* system_table) {
    kernel_log("ACPI: Initialising.");

    errorif(ACPI_get_XSDT(system_table) == -1, "ACPI: Could not locate XSDT.");

    ACPI_load_table((void**)&fadt, "FACP");

    ACPI_load_table((void**)&madt, "APIC");
    lapic_initialise(madt);

    ACPI_load_table((void**)&hpet, "HPET");
    ACPI_load_table((void**)&dsdt, "DSDT");
    ACPI_load_table((void**)&ssdt, "SSDT");

    return 0;
}
