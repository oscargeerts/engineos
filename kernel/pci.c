#include <stdint.h>

#include "pci.h"
#include "debug.h"
#include "kernel.h"
#include "memory.h"

#include "../arch/x86/acpi.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/pmm.h"
#include "../arch/x86/vmm.h"

#include "../drivers/nvme.h"
#include "../drivers/nvidia_experimental.h"
#include "../drivers/usb.h"

static void* PCIe_mmio_base = NULL;

static void PCI_write_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint32_t val);

static uint32_t PCI_get_vendor_device_info(uint8_t bus, uint8_t dev);

static void PCI_probe_bridge(uint8_t bus, uint8_t dev);
static void PCI_probe_devices_on_bus(uint8_t bus);

int PCIe_load_mmio_regions(sdt_hdr_t* mcfg) {
    kernel_log("PCI: Loading PCIe MMIO regions.");

    // MCFG has an 8-byte reserved field in addition to the normal header
    pcie_mmio_descriptor_t* mmio_region = (void*)(mcfg + 1) + sizeof(uint64_t);

    size_t n = (mcfg->length - sizeof(sdt_hdr_t) - sizeof(uint64_t)) / sizeof(pcie_mmio_descriptor_t);
    errorif(n > 1, -1, "PCI: More than one PCIe segment found.");

    VMM_map_page(mmio_region->base, (vaddr_t)get_vaddr(mmio_region->base), (pt_entry_t){.p = 1, .rw = 1, .pat1 = 1}, PAGE_SIZE_2MB);
    PCIe_mmio_base = get_vaddr(mmio_region->base);

    return 0;
}

uint32_t PCI_read_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset) {
    uint32_t* addr = PCIe_mmio_base + (bus << 20 | dev << 15 | func << 12 | offset);
    return *addr;
}

static void PCI_write_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint32_t val) {
    uint32_t* addr = PCIe_mmio_base + (bus << 20 | dev << 15 | func << 12 | offset);
    *addr = val;
}

static uint32_t PCI_get_vendor_device_info(uint8_t bus, uint8_t dev) {
    return PCI_read_at_offset(bus, dev, 0, 0);
}

uint32_t PCI_get_device_type(uint8_t bus, uint8_t dev) {
    return PCI_read_at_offset(bus, dev, 0, PCI_CLASS_SUBCLASS_PROG_REV_OFFSET) & ~(0xff);
}

static void* PCI_map_device_base_addr(uint8_t bus, uint8_t dev) {
    pci_bar_t bar0 = {.raw = PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET)};
    pci_bar_t bar1 = {.raw = PCI_read_at_offset(bus, dev, 0, PCI_BAR1_OFFSET)};

    // Write 0xffffffff to BARs to retrive size later
    PCI_write_at_offset(bus, dev, 0, PCI_BAR0_OFFSET, -1);
    PCI_write_at_offset(bus, dev, 0, PCI_BAR1_OFFSET, -1);

    errorif(bar0.type != PCI_BAR_MEM, NULL, "PCI: Non-memory BAR found.");

    paddr_t base = bar0.raw & PCI_BAR_ADDR_MASK;
    if (bar0.mb_type == PCI_MB_TYPE_64BIT) base |= ((size_t)bar1.raw << 32);
    spin_while(PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET) == -1u);
    size_t size = -(PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET) & PCI_BAR_ADDR_MASK);

    VMM_map_region(base, base + size, (vaddr_t)VMM_PHYS_MEM_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat1 = 1});

    // Restore BARs
    PCI_write_at_offset(bus, dev, 0, PCI_BAR0_OFFSET, bar0.raw);
    PCI_write_at_offset(bus, dev, 0, PCI_BAR1_OFFSET, bar1.raw);

    kernel_log("PCI: Mapped device base address to %x.", get_vaddr(base));
    return get_vaddr(base);
}

uint8_t PCI_find_func_with_class_subclass(uint8_t bus, uint8_t dev, uint8_t class, uint8_t subclass) {
    kernel_log("PCI: Searching for device function with class %d, subclass %d...", class, subclass);

    for (uint8_t f = 0; f < 8; f++) {
        uint32_t reg = PCI_read_at_offset(bus, dev, f, PCI_CLASS_SUBCLASS_PROG_REV_OFFSET);
        if ((reg >> 16 & 0xff) != subclass || (reg >> 24) != class) continue;

        kernel_log("PCI: Found with Function ID = %d.", f);
        return f;
    }

    kernel_log("PCI: ERROR: Not found.");

    return -1;
}

uint32_t PCI_find_cap_with_id(uint8_t bus, uint8_t dev, uint8_t func, uint8_t id) {
    uint32_t cap_ptr = PCI_read_at_offset(bus, dev, func, PCI_CAP_OFFSET);

    kernel_log("PCI: Searching for device capacity with ID %d...", id);

    while (cap_ptr) {
        uint32_t cap = PCI_read_at_offset(bus, dev, func, cap_ptr);
        if ((cap & 0xff) == id) {
            kernel_log("PCI: Device Capacity with ID %d found at %x", id, cap_ptr);
            return cap_ptr;
        }
        cap_ptr = cap >> 8 & 0xff;
    }

    kernel_log("PCI: ERROR Not found.");

    return -1;
}

void* PCI_get_MSI_table(uint8_t bus, uint8_t dev, uint8_t func) {
    kernel_log("PCI: Searching for MSI-X table for device with bus = %d, dev = %d, func = %d", bus, dev, func);

    uint32_t msi_x_cap_ptr = PCI_find_cap_with_id(bus, dev, 0, PCI_MSI_X_CAP_ID);
    uint32_t msi_x_table_offset = PCI_read_at_offset(bus, dev, 0, msi_x_cap_ptr + 0x4) & ~(0x7);
    
    uint64_t bar0 = PCI_read_at_offset(bus, dev, func, PCI_BAR0_OFFSET);
    uint64_t bar1 = PCI_read_at_offset(bus, dev, func, PCI_BAR1_OFFSET);

    uint64_t msi_table = (bar1 << 32) | bar0 | msi_x_table_offset;

    kernel_log("PCI: MSI-X table found at %x.", msi_table);
    return get_vaddr(msi_table);
}

static void PCI_probe_bridge(uint8_t bus, uint8_t dev) {
    uint8_t secondary_bus = PCI_read_at_offset(bus, dev, 0, PCI_BUSES_OFFSET) >> 8 & 0xff;
    PCI_probe_devices_on_bus(secondary_bus);
}

static void PCI_probe_devices_on_bus(uint8_t bus) {
    kernel_log("PCI: Probing devices on bus %d.", bus);

    uint32_t device_type;
    for (uint16_t dev = 0; dev < PCI_MAX_DEVICES_PER_BUS; dev++) {
        switch ((device_type = PCI_get_device_type(bus, dev))) {
            case PCI_DEVICE_NONE:
                break;
            case PCI_DEVICE_BRIDGE:
                kernel_log("PCI: Found PCI-to-PCI bridge at bus = %d, device = %d", bus, dev);
                PCI_probe_bridge(bus, dev);
                break;
            case PCI_DEVICE_NVME:
                kernel_log("PCI: Found NVMe block device at bus = %d, device = %d", bus, dev);
                nvme_initialise(PCI_map_device_base_addr(bus, dev));
                break;
            case PCI_DEVICE_XHCI:
                kernel_log("PCI: Found XHCI USB Controller at bus = %d, device = %d", bus, dev);
                xhc_initialise(PCI_map_device_base_addr(bus, dev));
                break;
            case PCI_DEVICE_VGA:
                kernel_log("PCI: Found VGA capable graphics device at bus = %d, device = %d", bus, dev);
#if !QEMU
                nv_initialise(bus, dev);
#endif
                break;
            default:
                kernel_log("PCI: Found Unknown PCI device (Class %d, Subclass %d, Prog IF %d) at bus = %d, device = %d", 
                        device_type>>24, device_type>>16&0xff, device_type>>8&0xff, bus, dev);
                break;
        }
    }

    kernel_log("PCI: Found all available devices on bus %d.", bus);
}

void PCI_probe_devices() {
    kernel_log("PCI: Probing devices.");

    PCI_probe_devices_on_bus(0);

    kernel_log("PCI: Found all available devices.");
}
