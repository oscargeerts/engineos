#include <stdint.h>
#include <efi.h>

#include "pmm.h"
#include "vmm.h"

#include "../../kernel/debug.h"
#include "../../kernel/memory.h"

#include "../../uefi/efi_main.h"

static void PMM_set_kernel_frame_used(size_t frame);
static void PMM_set_kernel_frame_unused(size_t frame);
static size_t PMM_get_kernel_frame_status(size_t frame);
static size_t PMM_get_contiguous_kernel_frames(size_t n);

static void PMM_initialise_kernel_frame_bitmap();
static int PMM_parse_EFI_memory_map(boot_info_t* boot_info);

static pmm_state_t PMM_state;

static size_t kernel_frame_bitmap[PMM_NUM_KERNEL_BITMAP_ENTRIES];

pmm_state_t PMM_get_state() {
    return PMM_state;
}

static void PMM_set_kernel_frame_used(size_t frame) {
    kernel_frame_bitmap[frame / 64] |= (1ULL << (frame % 64));
}

static void PMM_set_kernel_frame_unused(size_t frame) {
    kernel_frame_bitmap[frame / 64] &= ~(1ULL << (frame % 64));
}

static size_t PMM_get_kernel_frame_status(size_t frame) {
    return kernel_frame_bitmap[frame / 64] >> frame & 1;
}

static size_t PMM_get_contiguous_kernel_frames(size_t n) {
    if (n >= PMM_NUM_KERNEL_FRAMES) return -1;

    for (size_t i = 0; i <= PMM_NUM_KERNEL_FRAMES - n; i++) {
        if (PMM_get_kernel_frame_status(i)) continue;

        int found = 1;
        for (size_t j = 1; j < n; j++) {
            found &= (PMM_get_kernel_frame_status(i+j) != 1);
        }
        if (found) return i;
    }

    return -1;
}

paddr_t PMM_alloc_kernel_frames(size_t n) {
    size_t base_frame = PMM_get_contiguous_kernel_frames(n);

    // This may be caused by fragmentation.  TODO attempt to resolve if possible.
    errorif(base_frame == -1ULL, "PMM: Fatal: Out of memory.  Cannot allocate frame.");

    for (size_t i = 0; i < n; i++) {
        PMM_set_kernel_frame_used(base_frame + i);
    }

    return base_frame << 12;
}

void PMM_free_kernel_frames(paddr_t base, size_t n) {
    size_t frame = base >> 12;

    for (size_t i = 0; i < n; i++) {
        PMM_set_kernel_frame_unused(frame + i);
    }
}

static void PMM_initialise_kernel_frame_bitmap() {
    kernel_log("PMM: Initialising kernel frame allocation bitmap...");

    // Set all pages to allocated state; free pages will be noted when parsing EFI memory map
    memset(kernel_frame_bitmap, 0xff, sizeof(kernel_frame_bitmap));
}

static int PMM_parse_EFI_memory_region(boot_info_t* boot_info, EFI_MEMORY_DESCRIPTOR* entry) {
    size_t kernel_static_size = boot_info->kernel_static_size;

    size_t base = entry->PhysicalStart, limit = entry->PhysicalStart + entry->NumberOfPages*FRAME_SIZE;
    switch (entry->Type) {
        // Free or reclaimable memory
        case EfiLoaderCode: case EfiLoaderData:
        case EfiBootServicesCode: case EfiBootServicesData:
        case EfiConventionalMemory:
            PMM_state.total_bytes_free += entry->NumberOfPages * FRAME_SIZE;

            if (base > kernel_static_size && limit <= PMM_KERNEL_PADDR_LIMIT) {
                // Region resides in kernel pages; free entries in bitmap
                for (size_t i = 0; i < entry->NumberOfPages; i++) {
                    PMM_set_kernel_frame_unused((base >> 12) + i);
                }
            }

            break;

        // Reserved or inaccessible memory
        case EfiRuntimeServicesCode: case EfiRuntimeServicesData:
        case EfiACPIMemoryNVS: case EfiACPIReclaimMemory:
        case EfiReservedMemoryType: case EfiMemoryMappedIO:
            PMM_state.total_bytes_reserved += entry->NumberOfPages * FRAME_SIZE;
    }

    PMM_state.total_frames += entry->NumberOfPages;
    return 0;
}

static int PMM_parse_EFI_memory_map(boot_info_t* boot_info) {
    kernel_log("PMM: Parsing physical memory map...");

    efi_mmap_t* memory_map = &boot_info->memory_map;

    for (size_t i = 0; i < memory_map->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)memory_map->entries + memory_map->descriptor_size * i;
        PMM_parse_EFI_memory_region(boot_info, curr_entry);
    }

    size_t used_kernel_frames = 0;
    for (size_t i = 0; i < PMM_NUM_KERNEL_FRAMES; i++) {
        used_kernel_frames += PMM_get_kernel_frame_status(i);
    }

    kernel_log("PMM: %d/%d kernel pages used (%d%%)", used_kernel_frames, PMM_NUM_KERNEL_FRAMES, (used_kernel_frames*100)/PMM_NUM_KERNEL_FRAMES);
    kernel_log("PMM: Total memory: %d bytes free (%d bytes reserved)", PMM_state.total_bytes_free, PMM_state.total_bytes_reserved);
    return 0;
}

int PMM_initialise(boot_info_t* boot_info) {
    kernel_log("PMM: Initialising...");

    PMM_initialise_kernel_frame_bitmap();

    PMM_parse_EFI_memory_map(boot_info);

    paddr_t new1 = PMM_alloc_kernel_frames(16);
    paddr_t new2 = PMM_alloc_kernel_frames(1);
    PMM_free_kernel_frames(new2, 1);
    paddr_t new3 = PMM_alloc_kernel_frames(2);
    paddr_t new4 = PMM_alloc_kernel_frames(524288);
    kernel_log("%x %x %x %x", new1, new2, new3, new4);

    kernel_log("PMM: Initialised.");
    return 0;
}
