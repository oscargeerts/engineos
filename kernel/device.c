#include <stddef.h>
#include <stdint.h>

#include "device.h"
#include "macros.h"
#include "memory.h"
#include "proc.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/pmm.h"
#include "../arch/x86/vmm.h"

void** map_device(dev_section_t* sections, size_t num_sections, void** members, size_t ret_size) {
    kernel_log("DEVICE: Mapping device %x with %d members.", members, ret_size / sizeof(void*));

    // Map each required section with appropriate permission flags.
    for (size_t i = 0; i < num_sections; i++) {
        VMM_map_region(sections[i].base, sections[i].size, USER_PHYS_MAP_BASE, sections[i].flags);
    }

    // Assemble return struct and convert all pointers to reside within usermode-accessible regions.
    void** ret = VMM_alloc_pages_usermode(num_pages(ret_size));
    size_t num_members = ret_size / sizeof(void*);

    enable_user_mem_access();
    for (size_t i = 0; i < num_members; i++) {
        ret[i] = convert_ptr_to_user(members[i]);
    }
    disable_user_mem_access();

    return ret;
}

void unmap_device(void** device, size_t device_size, dev_section_t* sections, size_t num_sections) {
    kernel_log("DEVICE: Unmapping device and %d sections.", num_sections);

    VMM_free_pages_usermode(device, num_pages(device_size));

    for (size_t i = 0; i < num_sections; i++) {
        VMM_unmap_region(sections[i].base + USER_PHYS_MAP_BASE, sections[i].size);
    }
}
