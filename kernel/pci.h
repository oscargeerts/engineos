#pragma once

#include <stdint.h>

#define SERIAL_CONFIG_ADDRESS 0x0cf8
#define SERIAL_CONFIG_DATA 0x0cfc

#define PCI_DEVICE_VENDOR_OFFSET 0x0
#define PCI_STATUS_COMMAND_OFFSET 0x4
#define PCI_CLASS_SUBCLASS_PROG_REV_OFFSET 0x8
#define PCI_BAR0_OFFSET 0x10
#define PCI_BAR1_OFFSET 0x14
#define PCI_BAR2_OFFSET 0x18
#define PCI_BAR3_OFFSET 0x1c
#define PCI_BUSES_OFFSET 0x18

#define PCI_EXP_ROM_OFFSET 0x30
#define PCI_CAP_OFFSET 0x34

#define PCI_MSI_X_CAP_ID 0x11

#define PCI_MAX_BUSES 0x100
#define PCI_MAX_DEVICES_PER_BUS 0x20

#define PCI_DEVICE_NONE 0xffffff00
#define PCI_DEVICE_BRIDGE 0x06040000
#define PCI_DEVICE_NVME 0x01080200
#define PCI_DEVICE_XHCI 0x0c033000
#define PCI_DEVICE_VGA 0x03000000

#define PCI_BGA_VENDOR_DEVICE 0x11111234

typedef struct __attribute__((packed)) {
    void* msg_addr;
    uint32_t msg_data;
    uint32_t vector_ctrl;
} msi_x_table_entry_t;

uint32_t PCI_read_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset);
void PCI_write_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset, uint8_t val);

uint32_t PCI_get_vendor_device_info(uint8_t bus, uint8_t dev);
uint32_t PCI_get_device_type(uint8_t bus, uint8_t dev);

uint32_t PCI_find_busdev_with_id(uint32_t id);
uint8_t PCI_find_func_with_class_subclass(uint8_t bus, uint8_t dev, uint8_t class, uint8_t subclass);
uint32_t PCI_find_cap_with_id(uint8_t bus, uint8_t dev, uint8_t func, uint8_t id);

void* PCI_get_MSI_table(uint8_t bus, uint8_t dev, uint8_t func);

void PCI_probe_bridge(uint8_t bus, uint8_t dev);
void PCI_probe_devices_on_bus(uint8_t bus);
void PCI_probe_devices();
