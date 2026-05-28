#include <stdint.h>
#include <efi.h>

#include "pmm.h"
#include "vmm.h"

#include "../../kernel/debug.h"
#include "../../kernel/memory.h"

#include "../../uefi/efi_main.h"

static void PMM_alloc_kernel_frame(uint64_t frame);
static void PMM_free_kernel_frame(uint64_t frame);

static void PMM_initialise_kernel_frame_bitmap();
static int PMM_parse_EFI_memory_map(boot_info_t* boot_info);

static pmm_state_t PMM_state;

static uint64_t kernel_frame_bitmap[PMM_NUM_KERNEL_FRAMES / 64];

pmm_state_t PMM_get_state() {
    return PMM_state;
}

static void PMM_alloc_kernel_frame(uint64_t frame) {
    kernel_frame_bitmap[frame / 64] |= (1ull << (frame % 64));
}

static void PMM_free_kernel_frame(uint64_t frame) {
    kernel_frame_bitmap[frame / 64] &= ~(1ull << (frame % 64));
}

static uint64_t PMM_get_kernel_frame_status(uint64_t frame) {
    return kernel_frame_bitmap[frame / 64] >> frame & 1;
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
                    PMM_free_kernel_frame((base >> 12) + i);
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

    kernel_log("PMM: Initialised.");
    return 0;
}
