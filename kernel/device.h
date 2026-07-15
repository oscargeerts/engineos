#pragma once

#include <stddef.h>

#include "../arch/x86/vmm.h"

#define CONVERT_PTR_TO_USER(ptr) (ptr - VMM_KERNEL_BASE_ADDR + USER_PHYS_MAP_BASE)

typedef struct {
    paddr_t base;
    size_t num_pages;

    pt_entry_t flags;
} dev_section_t;

void** map_device(dev_section_t* sections, size_t num_sections, void** members, size_t ret_size);
void unmap_device(void** device, size_t device_size, dev_section_t* sections, size_t num_sections);
