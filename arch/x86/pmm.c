#include <stdint.h>
#include <efi.h>

#include "pmm.h"
#include "vmm.h"

#include "../../kernel/debug.h"

#include "../../uefi/efi_main.h"

static int PMM_parse_EFI_memory_map(efi_mmap_t* memory_map);

static pmm_state_t PMM_state;

static int PMM_parse_EFI_memory_map(efi_mmap_t* memory_map) {
    kernel_log("PMM: Parsing physical memory map:");

    for (size_t i = 0; i < memory_map->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)memory_map->entries + memory_map->descriptor_size * i;

        PMM_state.total_frames += curr_entry->NumberOfPages;

        kernel_log("%x-%x (%d) (%d)",
                curr_entry->PhysicalStart, curr_entry->PhysicalStart + curr_entry->NumberOfPages*FRAME_SIZE, curr_entry->Type, curr_entry->NumberOfPages);

        switch (curr_entry->Type) {
            // Free or reclaimable memory
            case EfiLoaderCode:
            case EfiLoaderData:
            case EfiBootServicesCode:
            case EfiBootServicesData:
            case EfiConventionalMemory:
                PMM_state.total_bytes_free += curr_entry->NumberOfPages * FRAME_SIZE;
                break;

            // Reserved or inaccessible memory
            case EfiRuntimeServicesCode:
            case EfiRuntimeServicesData:
            case EfiACPIMemoryNVS:
            case EfiACPIReclaimMemory:
            case EfiReservedMemoryType:
            case EfiMemoryMappedIO:
                PMM_state.total_bytes_reserved += curr_entry->NumberOfPages * FRAME_SIZE;
                break;
        }
    }

    kernel_log("PMM: Total memory: %d bytes free (%d bytes reserved)", PMM_state.total_bytes_free, PMM_state.total_bytes_reserved);
    return 0;
}

pmm_state_t PMM_get_state() {
    return PMM_state;
}

int PMM_initialise(boot_info_t* boot_info) {
    kernel_log("PMM: Initialising...");

    PMM_parse_EFI_memory_map(&boot_info->memory_map);

    kernel_log("PMM: Initialised.");
    return 0;
}
