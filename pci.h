#pragma once
#include <stdint.h>

#include "io.h"

#define SERIAL_CONFIG_ADDRESS 0x0cf8
#define SERIAL_CONFIG_DATA 0x0cfc

#define PCI_DEVICE_VENDOR_OFFSET 0x0
#define PCI_STATUS_COMMAND_OFFSET 0x4
#define PCI_CLASS_SUBCLASS_PROG_REV_OFFSET 0x8
#define PCI_BAR0_OFFSET 0x10
#define PCI_BAR1_OFFSET 0x14

#define PCI_CAP_OFFSET 0x34

#define PCI_MSI_X_CAP_ID 0x11

uint32_t PCI_read_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset);

uint32_t PCI_get_vendor_device_info(uint8_t bus, uint8_t dev);

uint32_t PCI_find_busdev_with_id(uint32_t id);
uint8_t PCI_find_func_with_class_subclass(uint8_t bus, uint8_t dev, uint8_t class, uint8_t subclass);
uint32_t PCI_find_cap_with_id(uint8_t bus, uint8_t dev, uint8_t func, uint8_t id);

void* PCI_get_MSI_table(uint8_t bus, uint8_t dev, uint8_t func);

void PCI_probe_devices();
