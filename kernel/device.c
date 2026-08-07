#include <stddef.h>
#include <stdint.h>

#include "device.h"
#include "macros.h"
#include "memory.h"
#include "proc.h"

#include "../arch/x86/pmm.h"
#include "../arch/x86/vmm.h"

void** map_device(dev_section_t* sections, size_t num_sections, void** members, size_t ret_size) {
    kernel_log("DEVICE: Mapping device %x with %d members.", members, ret_size / sizeof(void*));

    // Map each required section with appropriate permission flags.
    for (size_t i = 0; i < num_sections; i++) {
        VMM_map_region(
            sections[i].base,
            sections[i].base + sections[i].num_pages * PAGE_SIZE_4KB,
            (vaddr_t)USER_PHYS_MAP_BASE,
            sections[i].flags
        );
    }

    // Assemble return struct and convert all pointers to reside within usermode-accessible regions.
    void** ret = VMM_alloc_pages_usermode(ret_size / FRAME_SIZE + !!(ret_size % FRAME_SIZE));
    size_t num_members = ret_size / sizeof(void*);
    for (size_t i = 0; i < num_members; i++) {
        ret[i] = CONVERT_PTR_TO_USER(members[i]);
    }

    return ret;
}

void unmap_device(void** device, size_t device_size, dev_section_t* sections, size_t num_sections) {
    kernel_log("DEVICE: Unmapping device and %d sections.", num_sections);

    VMM_free_pages_usermode(device, device_size / FRAME_SIZE + !!(device_size % FRAME_SIZE));

    for (size_t i = 0; i < num_sections; i++) {
        VMM_unmap_region(
            (vaddr_t)(sections[i].base + USER_PHYS_MAP_BASE),
            (vaddr_t)(sections[i].base + sections[i].num_pages * FRAME_SIZE + USER_PHYS_MAP_BASE)
        );
    }
}
