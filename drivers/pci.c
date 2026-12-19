#include <stdint.h>

#include "pci.h"
#include "nvme.h"
#include "nvidia_experimental.h"
#include "usb/xhc.h"

#include "../kernel/config.h"
#include "../kernel/memory.h"
#include "../kernel/sched.h"

#include "../arch/x86/acpi.h"
#include "../arch/x86/apic.h"
#include "../arch/x86/cpu_info.h"
#include "../arch/x86/msr.h"
#include "../arch/x86/pmm.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

static void* PCIe_mmio_base = NULL;

static void PCI_write_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint32_t val);
static uint64_t PCI_read_at_offset64(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset);
static void PCI_write_at_offset64(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint64_t val);

static size_t PCI_get_BAR_size(paddr_t base, uint8_t bus, uint8_t dev, size_t offset);
static paddr_t PCI_get_BAR_base(uint8_t bus, uint8_t dev, size_t offset);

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

        VMM_map_region(base, size, VMM_MMIO_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat0 = 1, .pat1 = 1, .xd = 1});
    }

    PCIe_mmio_base = get_vaddr_mmio(mmio_regions[0].base);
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
    if (PCI_STRICT_IO_WIDTH) {
        uint64_t low = PCI_read_at_offset(bus, dev, func, offset);
        uint64_t high = PCI_read_at_offset(bus, dev, func, offset + 4);
        return high << 32 | low;
    }

    volatile uint64_t* addr = PCIe_mmio_base + (bus << 20 | dev << 15 | func << 12 | offset);
    return *addr;
}

static void PCI_write_at_offset64(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint64_t val) {
    if (PCI_STRICT_IO_WIDTH) {
        PCI_write_at_offset(bus, dev, func, offset, val & 0xffffffff);
        PCI_write_at_offset(bus, dev, func, offset + 4, val >> 32);
    } else {
        volatile uint64_t* addr = PCIe_mmio_base + (bus << 20 | dev << 15 | func << 12 | offset);
        *addr = val;
    }
}

static uint32_t PCI_get_vendor_device_info(uint8_t bus, uint8_t dev) {
    return PCI_read_at_offset(bus, dev, 0, 0);
}

uint32_t PCI_get_device_type(uint8_t bus, uint8_t dev) {
    return PCI_read_at_offset(bus, dev, 0, PCI_CLASS_SUBCLASS_PROG_REV_OFFSET) & ~(0xff);
}

static size_t PCI_get_BAR_size(paddr_t base, uint8_t bus, uint8_t dev, size_t offset) {
    // Write to BAR to retrieve size
    PCI_write_at_offset64(bus, dev, 0, offset, -1);

    size_t size = -(PCI_read_at_offset64(bus, dev, 0, offset) & PCI_BAR_ADDR_MASK);

    // Restore BAR
    PCI_write_at_offset64(bus, dev, 0, offset, base);

    return size;
}

static paddr_t PCI_get_BAR_base(uint8_t bus, uint8_t dev, size_t offset) {
    pci_bar_t bar;

    bar.raw = PCI_read_at_offset64(bus, dev, 0, offset);
    if (bar.raw == 0) return PADDR_NULL;
    if (bar.type != PCI_BAR_MEM) return PADDR_NULL;
    bool is_64bit = (bar.mb_type == PCI_MB_TYPE_64BIT);

    paddr_t base = bar.mb_addr << 4;

    // If 32 bit BAR truncate accordingly
    if (!is_64bit) base = (uint32_t)base;

    return base;
}

void PCI_map_device_bars(void* base, pci_bar_info_t* bars, size_t num_bars) {
    pci_addr_t addr = {.raw = base};

    for (size_t i = 0; i < num_bars; i++) {
        size_t bar_offset = PCI_BAR0_OFFSET + i * sizeof(uint32_t);

        bars[i].base = PCI_get_BAR_base(addr.bus, addr.dev, bar_offset);
        if (bars[i].base == PADDR_NULL) continue;

        if (!bars[i].size) bars[i].size = PCI_get_BAR_size(bars[i].base, addr.bus, addr.dev, bar_offset);

        VMM_map_region(bars[i].base, bars[i].size, VMM_MMIO_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat0 = 1, .pat1 = 1, .xd = 1});

        if (bars[i].is_64bit) i++; // 64 bit BAR; don't re-read the high 32 bits
    }

    kernel_log("PCI: Mapped device BARs to %x.", bars);
}

uint8_t PCI_find_func_with_class_subclass(uint8_t bus, uint8_t dev, uint8_t class, uint8_t subclass) {
    kernel_log("PCI: Searching for device function with class %d, subclass %d...", class, subclass);

    for (uint8_t f = 0; f < 8; f++) {
        pci_device_type_t reg = {PCI_read_at_offset(bus, dev, f, PCI_CLASS_SUBCLASS_PROG_REV_OFFSET)};
        if (reg.class != class || reg.subclass != subclass) continue;

        kernel_log("PCI: Found with Function ID = %d.", f);
        return f;
    }

    kernel_log("PCI: Could not find device function with class %d subclass %d.", class, subclass);
    return -1;
}

uint32_t PCI_find_cap_with_id(uint8_t bus, uint8_t dev, uint8_t func, uint8_t id) {
    kernel_log("PCI: Searching for device capability with ID %d...", id);

    uint8_t cap_ptr = PCI_read_at_offset(bus, dev, func, PCI_CAP_OFFSET);
    while (cap_ptr) {
        pci_cap_hdr_t cap = {PCI_read_at_offset(bus, dev, func, cap_ptr)};

        if (cap.id == id) {
            kernel_log("PCI: Device capability with ID %d found at %x", id, cap_ptr);
            return cap_ptr;
        }

        cap_ptr = cap.next;
    }

    kernel_log("PCI: Could not find device capability with ID %d", id);
    return -1;
}

int PCI_install_MSI_interrupt(pci_addr_t base, size_t vector) {
    uint8_t bus = base.bus, dev = base.dev, func = base.func;
    kernel_log("PCI: Searching for MSI address for device with bus = %d, dev = %d, func = %d", bus, dev, func);

    uint32_t msi_cap_ptr = PCI_find_cap_with_id(bus, dev, func, PCI_MSI_CAP_ID);

    volatile msi_cap_t msi_cap;
    for (int i = 0; i < 4; i++) {
        msi_cap.raw[i] = PCI_read_at_offset(bus, dev, func, msi_cap_ptr + i * sizeof(uint32_t));
    }

    uint32_t status_command = PCI_read_at_offset(bus, dev, func, PCI_STATUS_COMMAND_OFFSET);
    PCI_write_at_offset(bus, dev, func, PCI_STATUS_COMMAND_OFFSET, status_command | (1 << 10) | (1 << 2));

    uint64_t lapic_base = rdmsr(MSR_LAPIC_BASE) & ~0xfff;
    msi_cap.msg_addr.raw = (lapic_base | cpu_info->lapic_id << 12);
    msi_cap.msg_data = (msi_msg_data_t){.vector = vector};

    msi_cap.msg_ctrl.multiple_msg_enable = msi_cap.msg_ctrl.multiple_msg_capable;
    msi_cap.msg_ctrl.enable = 1;

    for (int i = 0; i < 4; i++) {
        PCI_write_at_offset(bus, dev, func, msi_cap_ptr + i * sizeof(uint32_t), msi_cap.raw[i]);
    }

    kernel_log("PCI: MSI interrupt installed for vector %d.", vector);
    return 0;
}

void* PCI_get_MSI_X_table(pci_addr_t base, pci_bar_info_t* bars) {
    uint8_t bus = base.bus, dev = base.dev, func = base.func;
    kernel_log("PCI: Searching for MSI-X table for device with bus = %d, dev = %d, func = %d", bus, dev, func);

    uint32_t msi_x_cap_ptr = PCI_find_cap_with_id(bus, dev, func, PCI_MSI_X_CAP_ID);
    errorif(msi_x_cap_ptr == -1u, return NULL, "PCI: Could not find MSI-X table.");
    volatile msi_x_cap_t msi_x_cap = {
        .raw[0] = PCI_read_at_offset(bus, dev, func, msi_x_cap_ptr),
        .raw[1] = PCI_read_at_offset(bus, dev, func, msi_x_cap_ptr + sizeof(uint32_t)),
        .raw[2] = PCI_read_at_offset(bus, dev, func, msi_x_cap_ptr + 2 * sizeof(uint32_t)),
    };

    msi_x_cap.msg_ctrl.enable = 1;
    msi_x_cap.msg_ctrl.function_mask = 0;
    PCI_write_at_offset(bus, dev, func, msi_x_cap_ptr, msi_x_cap.raw[0]);

    uint64_t msi_table = bars[msi_x_cap.bir].base | (msi_x_cap.table_offset << 3);
    kernel_log("PCI: MSI-X table found at %x.", msi_table);
    return get_vaddr_mmio(msi_table);
}

static void PCI_probe_bridge(uint8_t bus, uint8_t dev) {
    uint32_t status_command = PCI_read_at_offset(bus, dev, 0, PCI_STATUS_COMMAND_OFFSET);
    PCI_write_at_offset(bus, dev, 0, PCI_STATUS_COMMAND_OFFSET, status_command | (1 << 2));
    uint8_t secondary_bus = PCI_read_at_offset(bus, dev, 0, PCI_BUSES_OFFSET) >> 8 & 0xff;
    PCI_probe_devices_on_bus(secondary_bus);
}

static void PCI_probe_devices_on_bus(uint8_t bus) {
    kernel_log("PCI: Probing devices on bus %d.", bus);

    for (uint16_t dev = 0; dev < PCI_DEV_PER_BUS; dev++) {
        void* device_base = PCIe_mmio_base + (bus << 20 | dev << 15);
        pci_device_type_t device_type = {PCI_get_device_type(bus, dev)};
        switch (device_type.raw) {
            case PCI_DEVICE_NVME:
                kernel_log("PCI: Found NVMe block device at bus = %d, device = %d", bus, dev);
                sched_queue_kernel_task(nvme_initialise, device_base, 0);
                break;
            case PCI_DEVICE_ETHERNET:
                kernel_log("PCI: Found Ethernet Controller at bus = %d, device = %d", bus, dev);
                // TODO
                break;
            case PCI_DEVICE_VGA:
                kernel_log("PCI: Found VGA capable graphics device at bus = %d, device = %d", bus, dev);
#if NVIDIA_TU102
                sched_queue_kernel_task(nv_initialise, device_base, 0);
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
                sched_queue_kernel_task(xhc_initialise, device_base, 0);
                break;
            case PCI_DEVICE_NONE:
                // QEMU packs devices into the busses; we can safely return if there are none left.  Not so on real hardware.
                if (QEMU) {
                    kernel_log("PCI: Found all available devices on bus %d.", bus);
                    return;
                }
                break;
            default:
                kernel_log("PCI: Found Unknown PCI device (Class %d, Subclass %d, Prog IF %d) at bus = %d, device = %d",
                        device_type.class, device_type.subclass, device_type.prog_IF, bus, dev);
                break;
        }
    }

    kernel_log("PCI: Found all available devices on bus %d.", bus);
}

int PCI_probe_devices(void*) {
    kernel_log("PCI: Probing devices.");

    PCI_probe_devices_on_bus(0);

    kernel_log("PCI: Found all available devices.");
    return 0;
}
