#include <stddef.h>
#include <stdint.h>

#include "device.h"
#include "debug.h"
#include "memory.h"

#include "../arch/x86/pmm.h"
#include "../arch/x86/vmm.h"

void* map_device(dev_section_t* sections, size_t num_sections, void** members, size_t ret_size) {
    kernel_log("DEVICE: Mapping device %x with %d members.", members, ret_size / sizeof(void*));

    // Map each required section with appropriate permission flags.
    for (size_t i = 0; i < num_sections; i++) {
        for (size_t j = 0; j < sections[i].num_pages; j++) {
            paddr_t curr_paddr = sections[i].base + j*PAGE_SIZE_4KB;
            vaddr_t curr_vaddr = (vaddr_t)(curr_paddr + DEVICE_MAP_BASE_VADDR);
            VMM_map_page(curr_paddr, curr_vaddr, sections[i].flags, PAGE_SIZE_4KB);
        }
    }

    // Assemble return struct and convert all pointers to reside within usermode-accessible regions.
    paddr_t ret_paddr = PMM_alloc_frames(1);
    void** ret = (void*)ret_paddr + DEVICE_MAP_BASE_VADDR;
    VMM_map_page(ret_paddr, (vaddr_t){.ptr = ret}, (pt_entry_t){.present = 1, .writable = 1, .usermode = 1}, PAGE_SIZE_4KB);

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
        for (size_t j = 0; j < sections[i].num_pages; j++) {
            vaddr_t curr_vaddr = (vaddr_t)(sections[i].base + j*PAGE_SIZE_4KB + DEVICE_MAP_BASE_VADDR);
            VMM_unmap_page(curr_vaddr, PAGE_SIZE_4KB);
        }
    }
}
