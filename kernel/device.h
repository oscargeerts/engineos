#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../arch/x86/vmm.h"

#define DEVICE_MAP_BASE_VADDR 0x400000000000ul

#define DEVICE_CONVERT_PTR(ptr) (ptr - VMM_KERNEL_BASE_ADDR + DEVICE_MAP_BASE_VADDR)

typedef struct {
    paddr_t base;
    size_t num_pages;

    pt_entry_t flags;
} dev_section_t;

void* map_device(dev_section_t* sections, size_t num_sections, void** members, size_t ret_size);
void unmap_device(void** device, dev_section_t* sections, size_t num_sections);
