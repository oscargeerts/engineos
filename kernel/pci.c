#include <stdint.h>

#include "pci.h"
#include "debug.h"
#include "kernel.h"
#include "memory.h"
#include "sched.h"

#include "../arch/x86/acpi.h"
#include "../arch/x86/apic.h"
#include "../arch/x86/asm.h"
#include "../arch/x86/pmm.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#include "../drivers/nvme.h"
#include "../drivers/nvidia_experimental.h"
#include "../drivers/usb.h"

static volatile void* PCIe_mmio_base = NULL;

static void PCI_write_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint32_t val);
static uint64_t PCI_read_at_offset64(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset);
static void PCI_write_at_offset64(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint64_t val);

static pci_bar_info_t PCI_get_device_bar(uint8_t bus, uint8_t dev, size_t offset);
static void* PCI_map_device_bars(size_t num_bars, uint8_t bus, uint8_t dev);

static int PCI_initialise_device(pci_device_init_args_t* args);
static void PCI_initialise_device_dispatch(kernel_task_sig_t init_func, size_t num_bars, uint8_t bus, uint8_t dev);

static uint32_t PCI_get_vendor_device_info(uint8_t bus, uint8_t dev);

static void PCI_probe_bridge(uint8_t bus, uint8_t dev);
static void PCI_probe_devices_on_bus(uint8_t bus);

int PCIe_load_mmio_regions(acpi_mcfg_t* mcfg) {
    kernel_log("PCI: Loading PCIe MMIO regions.");

    pcie_mmio_descriptor_t* mmio_regions = mcfg->pcie_mmio_regions;

    size_t len = mcfg->hdr.length;
    for (int i = 0; (size_t)(mmio_regions + i) - (size_t)mcfg < len; i++) {
        paddr_t base = mcfg->pcie_mmio_regions[i].base;
        size_t num_buses = mmio_regions[i].bus_end - mmio_regions[i].bus_start + 1;
        size_t size = num_buses * PCI_DEV_PER_BUS * PCI_FUNC_PER_DEV * PAGE_SIZE_4KB;
        VMM_map_region(base, size, VMM_PHYS_MEM_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat1 = 1});
    }

    PCIe_mmio_base = get_vaddr(mmio_regions[0].base);
    kernel_log("PCI: Loaded PCIe MMIO regions.");
    return 0;
}

uint32_t PCI_read_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset) {
    volatile uint32_t* addr = PCIe_mmio_base + (bus << 20 | dev << 15 | func << 12 | offset);
    return *addr;
}

static void PCI_write_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint32_t val) {
    volatile uint32_t* addr = PCIe_mmio_base + (bus << 20 | dev << 15 | func << 12 | offset);
    *addr = val;
}

uint64_t PCI_read_at_offset64(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset) {
    volatile uint64_t* addr = PCIe_mmio_base + (bus << 20 | dev << 15 | func << 12 | offset);
    return *addr;
}

static void PCI_write_at_offset64(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint64_t val) {
    volatile uint64_t* addr = PCIe_mmio_base + (bus << 20 | dev << 15 | func << 12 | offset);
    *addr = val;
}

static uint32_t PCI_get_vendor_device_info(uint8_t bus, uint8_t dev) {
    return PCI_read_at_offset(bus, dev, 0, 0);
}

uint32_t PCI_get_device_type(uint8_t bus, uint8_t dev) {
    return PCI_read_at_offset(bus, dev, 0, PCI_CLASS_SUBCLASS_PROG_REV_OFFSET) & ~(0xff);
}

static pci_bar_info_t PCI_get_device_bar32(pci_bar_t bar, uint8_t bus, uint8_t dev, size_t offset) {
    // Write to BAR to retrieve size
    PCI_write_at_offset(bus, dev, 0, offset, -1);

    paddr_t base = bar.mb_addr << 4;
    size_t size = -(PCI_read_at_offset(bus, dev, 0, offset) & PCI_BAR_ADDR_MASK);

    // Restore BAR
    PCI_write_at_offset(bus, dev, 0, offset, bar.raw);

    return (pci_bar_info_t){.base = base, .size = size, .is_64bit = 0};
}

static pci_bar_info_t PCI_get_device_bar64(pci_bar_t bar, uint8_t bus, uint8_t dev, size_t offset) {
    // Write to BAR to retrieve size
    PCI_write_at_offset64(bus, dev, 0, offset, -1);

    paddr_t base = bar.mb_addr << 4;
    size_t size = -(PCI_read_at_offset64(bus, dev, 0, offset) & PCI_BAR_ADDR_MASK);

    // Restore BAR
    PCI_write_at_offset64(bus, dev, 0, offset, bar.raw);

    return (pci_bar_info_t){.base = base, .size = size, .is_64bit = 1};
}

static pci_bar_info_t PCI_get_device_bar(uint8_t bus, uint8_t dev, size_t offset) {
    pci_bar_t bar;

    bar.raw = PCI_read_at_offset64(bus, dev, 0, offset);
    if (bar.raw == 0) return (pci_bar_info_t){};
    if (bar.type != PCI_BAR_MEM) return (pci_bar_info_t){};

    if (bar.mb_type == PCI_MB_TYPE_64BIT) return PCI_get_device_bar64(bar, bus, dev, offset);
    return PCI_get_device_bar32(bar, bus, dev, offset);
}

static void* PCI_map_device_bars(size_t num_bars, uint8_t bus, uint8_t dev) {
    pci_bar_info_t bars[PCI_MAX_BARS] = {};

    for (size_t i = 0; i < num_bars; i++) {
        size_t bar_offset = PCI_BAR0_OFFSET + i * sizeof(uint32_t);

        bars[i] = PCI_get_device_bar(bus, dev, bar_offset);
        if (bars[i].base == PADDR_NULL) continue;

        VMM_map_region(bars[i].base, bars[i].size, VMM_PHYS_MEM_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat1 = 1});

        if (bars[i].is_64bit) i++; // 64 bit BAR; don't re-read the high 32 bits
    }

    paddr_t device_base_addr = bars[0].base;
    kernel_log("PCI: Mapped device base address to %x.", get_vaddr(device_base_addr));
    return get_vaddr(device_base_addr);
}

static int PCI_initialise_device(pci_device_init_args_t* args) {
    void* base = PCI_map_device_bars(args->num_bars, args->bus, args->dev);
    return args->init_func(base);
}

static void PCI_initialise_device_dispatch(kernel_task_sig_t init_func, size_t num_bars, uint8_t bus, uint8_t dev) {
    pci_device_init_args_t args = {.init_func = init_func, .num_bars = num_bars, .bus = bus, .dev = dev};
    sched_queue_kernel_task((kernel_task_sig_t)PCI_initialise_device, &args, sizeof(pci_device_init_args_t));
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

    for (uint16_t dev = 0; dev < PCI_DEV_PER_BUS; dev++) {
        pci_device_type_t device_type = {PCI_get_device_type(bus, dev)};
        switch (device_type.raw) {
            case PCI_DEVICE_NVME:
                kernel_log("PCI: Found NVMe block device at bus = %d, device = %d", bus, dev);
                PCI_initialise_device_dispatch(nvme_initialise, 2, bus, dev);
                break;
            case PCI_DEVICE_ETHERNET:
                kernel_log("PCI: Found Ethernet Controller at bus = %d, device = %d", bus, dev);
                // TODO
                break;
            case PCI_DEVICE_VGA:
                kernel_log("PCI: Found VGA capable graphics device at bus = %d, device = %d", bus, dev);
#if !QEMU
                PCI_initialise_device_dispatch(nv_initialise, 2, bus, dev);
#endif
                break;
            case PCI_DEVICE_AUDIO:
                kernel_log("PCI: Found Audio Device at bus = %d, device = %d", bus, dev);
                // TODO
                break;
            case PCI_DEVICE_HOST_BRIDGE:
                kernel_log("PCI: Found PCI Host Bridge at bus = %d, device = %d", bus, dev);
                break;
            case PCI_DEVICE_BRIDGE:
                kernel_log("PCI: Found PCI-to-PCI Bridge at bus = %d, device = %d", bus, dev);
                PCI_probe_bridge(bus, dev);
                break;
            case PCI_DEVICE_XHCI:
                kernel_log("PCI: Found XHCI USB Controller at bus = %d, device = %d", bus, dev);
                PCI_initialise_device_dispatch(xhc_initialise, 2, bus, dev);
                break;
            case PCI_DEVICE_NONE:
#if QEMU // QEMU assigns PCI devices sequentially; not so on real hardware
                kernel_log("PCI: Found all available devices on bus %d.", bus);
                return;
#else
                break;
#endif
            default:
                kernel_log("PCI: Found Unknown PCI device (Class %d, Subclass %d, Prog IF %d) at bus = %d, device = %d",
                        device_type.class, device_type.subclass, device_type.prog_IF, bus, dev);
                break;
        }
    }

#if !QEMU
    kernel_log("PCI: Found all available devices on bus %d.", bus);
#endif
}

int PCI_probe_devices(void*) {
    kernel_log("PCI: Probing devices.");

    PCI_probe_devices_on_bus(0);

    kernel_log("PCI: Found all available devices.");
    return 0;
}
