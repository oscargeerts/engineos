#include <stdint.h>
#include <efi.h>

#include "acpi.h"
#include "apic.h"
#include "asm.h"
#include "ioapic.h"
#include "iommu.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/config.h"
#include "../../kernel/kernel.h"
#include "../../kernel/memory.h"
#include "../../kernel/sched.h"

#include "../../drivers/pci.h"

static int ACPI_get_RSDP();
static int ACPI_get_XSDT();
static int ACPI_parse_MADT();
static int ACPI_load_tables();

static rsdp_t* rsdp = NULL;
static sdt_hdr_t* xsdt = NULL;
static acpi_fadt_t* fadt = NULL;
static acpi_madt_t* madt = NULL;
static acpi_mcfg_t* mcfg = NULL;
static acpi_dmar_t* dmar = NULL;
static sdt_hdr_t* hpet = NULL;
static sdt_hdr_t* dsdt = NULL;
static sdt_hdr_t* ssdt = NULL;

static int ACPI_get_RSDP() {
    kernel_log("ACPI: Locating Root System Descriptor Pointer.");

#if !ENABLE_EXITBOOTSERVICES
    efi_system_table->ConfigurationTable = get_vaddr((paddr_t)efi_system_table->ConfigurationTable);
#endif

    EFI_GUID acpi_guid = ACPI_20_TABLE_GUID;
    for (size_t i = 0; i < efi_system_table->NumberOfTableEntries; i++) {
        EFI_CONFIGURATION_TABLE* curr_entry = efi_system_table->ConfigurationTable + i;

        EFI_GUID entry_guid = curr_entry->VendorGuid;
        if (memcmp(&acpi_guid, &entry_guid, sizeof(EFI_GUID))) continue;

        rsdp = get_vaddr((paddr_t)curr_entry->VendorTable);
        kernel_log("ACPI: Root System Descriptor Pointer found at %x", rsdp);
        return 0;
    }

    kernel_log("ACPI: Fatal: RSDP not found.");
    return -1;
}

static int ACPI_get_XSDT() {
    kernel_log("ACPI: Locating Extended System Descriptor Table.");

    errorif(ACPI_get_RSDP() == -1, return -1, "ACPI: Could not locate RSDP.");

    xsdt = get_vaddr(rsdp->xsdt_paddr);
    if (xsdt == VADDR_NULL) xsdt = get_vaddr(rsdp->rsdt_paddr);

    kernel_log("ACPI: Extended System Descriptor Table found at %x.", xsdt);
    return 0;
}

static int ACPI_parse_MADT() {
    kernel_log("ACPI: Parsing MADT...");

    size_t num_lapics = 0;
    uint8_t lapics[MAX_LAPICS];

    acpi_madt_field_hdr_t* start = (void*)(madt + 1);
    acpi_madt_field_hdr_t* end = (void*)madt + madt->hdr.length;
    for (acpi_madt_field_hdr_t* curr = start; curr < end; curr = (void*)curr + curr->len) {
        switch (curr->type) {
            case MADT_ENTRY_LAPIC:
                acpi_madt_lapic_t* curr_lapic = (void*)curr;
                lapics[num_lapics++] = curr_lapic->apic_id;
                break;
            case MADT_ENTRY_IOAPIC:
                ioapic_info = (void*)curr;
                break;
            case MADT_ENTRY_IOAPIC_OVERRIDE:
                acpi_madt_ioapic_override_t* curr_ioapic_iso = (void*)curr;
                (void)curr_ioapic_iso;
                break;
            case MADT_ENTRY_LAPIC_NMI:
                acpi_madt_lapic_nmi_t* curr_lapic_nmi = (void*)curr;
                (void)curr_lapic_nmi;
                break;
            default:
                kernel_log("ACPI: Unhandled MADT entry with type %d", curr->type);
                break;
        }
    }

    lapics_initialise(lapics, num_lapics);

    kernel_log("ACPI: Parsed all MADT entries.");
    return 0;
}

static int ACPI_load_tables() {
    kernel_log("ACPI: Loading ACPI tables...");

    size_t num_entries = (xsdt->length - sizeof(*xsdt)) / ACPI_XSDT_ENTRY_SIZE;
    for (size_t i = 0; i < num_entries; i++) {
        xsdt_hdr_t* curr = (void*)xsdt + sizeof(*xsdt) + i*ACPI_XSDT_ENTRY_SIZE;
        sdt_hdr_t* curr_table = get_vaddr(*curr);

        // Copy here for string printing; the byte after curr_table->signature is the length (i.e. not zero)
        uint64_t signature = curr_table->signature;
        kernel_log("ACPI: Loading table: \"%s\".", &signature);

        // Switch the endianness for the mutli-character literals; TODO investigate how to get GCC to use little-endian multichars
        switch (curr_table->signature) {
            case __builtin_bswap32('APIC'): madt = (acpi_madt_t*)curr_table; ACPI_parse_MADT(); break;
            case __builtin_bswap32('DMAR'): dmar = (acpi_dmar_t*)curr_table; vtd_initialise(dmar); break;
            case __builtin_bswap32('FACP'): fadt = (acpi_fadt_t*)curr_table; dsdt = get_vaddr(fadt->xdsdt); break;
            case __builtin_bswap32('HPET'): hpet = curr_table; break;
            case __builtin_bswap32('MCFG'): mcfg = (acpi_mcfg_t*)curr_table; PCIe_load_mmio_regions(mcfg); break;
            case __builtin_bswap32('SSDT'): ssdt = curr_table; break;
            default: kernel_log("ACPI: Unhandled table: \"%s\".", &signature);
        }
    }

    kernel_log("ACPI: Found all available ACPI tables.");
    return 0;
}

int ACPI_initialise() {
    kernel_log("ACPI: Initialising.");

    errorif(ACPI_get_XSDT() == -1, return -1, "ACPI: Could not locate XSDT.");

    ACPI_load_tables();

    return 0;
}
