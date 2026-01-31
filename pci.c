#include <stdint.h>

#include "print.h"
#include "io.h"

#include "pci.h"

uint32_t PCI_read_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset) {
    uint32_t addr = 1 << 31 | bus << 16 | dev << 11 | func << 8 | offset;
    outd(SERIAL_CONFIG_ADDRESS, addr);
    return ind(SERIAL_CONFIG_DATA);
}

uint32_t PCI_get_vendor_device_info(uint8_t bus, uint8_t dev) {
    return PCI_read_at_offset(bus, dev, 0, 0);
}

uint32_t PCI_find_busdev_with_id(uint32_t id) {
    for (uint16_t busdev = 0; busdev < (1<<8)*(1<<5); busdev++) {
        uint8_t bus = busdev >> 5, dev = busdev & 0x1f;
        if (PCI_get_vendor_device_info(bus, dev) == id) return busdev;
    }

    return -1;
}

uint8_t PCI_find_func_with_class_subclass(uint8_t bus, uint8_t dev, uint8_t class, uint8_t subclass) {
    for (uint8_t f = 0; f < 8; f++) {
        uint32_t reg = PCI_read_at_offset(bus, dev, f, PCI_CLASS_SUBCLASS_PROG_REV_OFFSET);
        if ((reg >> 16 & 0xff) == subclass && (reg >> 24) == class) return f;
    }

    return -1;
}

