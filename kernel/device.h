#pragma once

#include <stddef.h>

#include "../arch/x86/vmm.h"

typedef struct {
    paddr_t base;
    size_t size;

    pt_entry_t flags;
} dev_section_t;

void** map_device(dev_section_t* sections, size_t num_sections, void** members, size_t ret_size);
void unmap_device(void** device, size_t device_size, dev_section_t* sections, size_t num_sections);
