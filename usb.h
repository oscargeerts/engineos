#pragma once

#include <stdint.h>

#include "memory.h"
#include "pci.h"

void* xhci_get_base_addr(uint8_t bus, uint8_t dev);

void xhci_initialise(uint8_t bus, uint8_t dev);
