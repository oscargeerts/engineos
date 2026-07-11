#include <stddef.h>
#include <stdint.h>

#include "device.h"
#include "debug.h"
#include "memory.h"

#include "../arch/x86/pmm.h"
#include "../arch/x86/vmm.h"

void** map_device(dev_section_t* sections, size_t num_sections, void** members, size_t ret_size) {
    kernel_log("DEVICE: Mapping device %x with %d members.", members, ret_size / sizeof(void*));

    // Map each required section with appropriate permission flags.
    for (size_t i = 0; i < num_sections; i++) {
        VMM_map_region(
            sections[i].base,
            sections[i].base + sections[i].num_pages * PAGE_SIZE_4KB,
            (vaddr_t)DEVICE_MAP_BASE_VADDR,
            sections[i].flags
        );
    }

    // Assemble return struct and convert all pointers to reside within usermode-accessible regions.
    paddr_t ret_paddr = PMM_alloc_frames(ret_size / FRAME_SIZE + !!(ret_size % FRAME_SIZE));
    void** ret = (void*)ret_paddr + DEVICE_MAP_BASE_VADDR;
    VMM_map_page(ret_paddr, (vaddr_t){.ptr = ret}, (pt_entry_t){.p = 1, .rw = 1, .us = 1}, PAGE_SIZE_4KB);

    size_t num_members = ret_size / sizeof(void*);
    for (size_t i = 0; i < num_members; i++) {
        ret[i] = DEVICE_CONVERT_PTR(members[i]);
    }

    return ret;
}

void unmap_device(void** device, dev_section_t* sections, size_t num_sections) {
    kernel_log("DEVICE: Unmapping device and %d sections.", num_sections);

    VMM_free_pages(get_vaddr((size_t)device - DEVICE_MAP_BASE_VADDR), 1, PAGE_SIZE_4KB);

    for (size_t i = 0; i < num_sections; i++) {
        VMM_unmap_region(
            (vaddr_t)(sections[i].base + DEVICE_MAP_BASE_VADDR),
            (vaddr_t)(sections[i].base + sections[i].num_pages * FRAME_SIZE + DEVICE_MAP_BASE_VADDR)
        );
    }
}
