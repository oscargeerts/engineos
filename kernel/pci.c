#include <stdint.h>

#include "pci.h"
#include "debug.h"
#include "kernel.h"
#include "memory.h"

#include "../arch/x86/io.h"
#include "../arch/x86/vmm.h"

#include "../drivers/nvme.h"
#include "../drivers/nvidia_experimental.h"
#include "../drivers/usb.h"
#include "../drivers/bga.h"

static void PCI_probe_bridge(uint8_t bus, uint8_t dev);
static void PCI_probe_devices_on_bus(uint8_t bus);

uint32_t PCI_read_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset) {
    uint32_t addr = 1 << 31 | bus << 16 | dev << 11 | func << 8 | offset;
    outd(SERIAL_CONFIG_ADDRESS, addr);
    return ind(SERIAL_CONFIG_DATA);
}

void PCI_write_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint8_t val) {
    uint32_t addr = 1 << 31 | bus << 16 | dev << 11 | func << 8 | offset;
    outd(SERIAL_CONFIG_ADDRESS, addr);
    outb(SERIAL_CONFIG_DATA, val);
}

uint32_t PCI_get_vendor_device_info(uint8_t bus, uint8_t dev) {
    return PCI_read_at_offset(bus, dev, 0, 0);
}

uint32_t PCI_get_device_type(uint8_t bus, uint8_t dev) {
    return PCI_read_at_offset(bus, dev, 0, PCI_CLASS_SUBCLASS_PROG_REV_OFFSET) & ~(0xff);
}

uint32_t PCI_find_busdev_with_id(uint32_t id) {
    kernel_log("PCI: Searching for device with ID %x...", id);

    for (uint16_t busdev = 0; busdev < (1<<8)*(1<<5); busdev++) {
        uint8_t bus = busdev >> 5, dev = busdev & 0x1f;
        if (PCI_get_vendor_device_info(bus, dev) != id) continue;

        kernel_log("PCI: Found at bus = %d, dev = %d.", bus, dev);
        return busdev;
    }

    kernel_log("PCI: ERROR: Not found.");

    return -1;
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
                goto done;
            case PCI_DEVICE_BRIDGE:
                kernel_log("PCI: Found PCI-to-PCI bridge at bus = %d, device = %d", bus, dev);
                PCI_probe_bridge(bus, dev);
                break;
            case PCI_DEVICE_NVME:
                kernel_log("PCI: Found NVMe block device at bus = %d, device = %d", bus, dev);
                nvme_initialise(bus, dev);
                break;
            case PCI_DEVICE_XHCI:
                kernel_log("PCI: Found XHCI USB Controller at bus = %d, device = %d", bus, dev);
                xhc_initialise(bus, dev);
                break;
            case PCI_DEVICE_VGA:
                kernel_log("PCI: Found VGA capable graphics device at bus = %d, device = %d", bus, dev);
#if QEMU
                if (PCI_get_vendor_device_info(bus, dev) == PCI_BGA_VENDOR_DEVICE) BGA_initialise(bus, dev);
#else
                nv_initialise(bus, dev);
#endif
                break;
            default:
                kernel_log("PCI: Found Unknown PCI device (Class %d, Subclass %d, Prog IF %d) at bus = %d, device = %d", 
                        device_type>>24, device_type>>16&0xff, device_type>>8&0xff, bus, dev);
                break;
        }
    }

done:
    kernel_log("PCI: Found all available devices on bus %d.", bus);
}

void PCI_probe_devices() {
    kernel_log("PCI: Probing devices.");

    PCI_probe_devices_on_bus(0);

    kernel_log("PCI: Found all available devices.");
}
