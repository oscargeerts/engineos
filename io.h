#pragma once
#include <stdint.h>

#define SERIAL_CONFIG_ADDRESS 0x0cf8
#define SERIAL_CONFIG_DATA 0x0cfc

#define PCI_BAR0_OFFSET 0x10

void outb(uint16_t port, uint8_t data);
void outw(uint16_t port, uint16_t data);
void outd(uint16_t port, uint32_t data);

uint8_t inb(uint16_t port);
uint16_t inw(uint16_t port);
uint32_t ind(uint16_t port);

uint32_t PCI_get_vendor_device_info(uint16_t bus, uint8_t dev);
uint32_t PCI_read_at_offset(uint32_t bus, uint32_t dev, uint32_t offset);
