#include <stdint.h>
#include <efi.h>

#include "pmm.h"
#include "vmm.h"

#include "../../kernel/debug.h"

#include "../../uefi/efi_main.h"

static int PMM_parse_EFI_memory_map(efi_mmap_t* memory_map);

static size_t paddr_space_max = 0, total_bytes_free = 0, total_bytes_reserved = 0;

static int PMM_parse_EFI_memory_map(efi_mmap_t* memory_map) {
    kernel_log("PMM: Parsing physical memory map:");

    for (size_t i = 0; i < memory_map->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)memory_map->entries + memory_map->descriptor_size * i;

        paddr_t base = (paddr_t)curr_entry->PhysicalStart;
        paddr_t limit = base + curr_entry->NumberOfPages * PAGE_SIZE_4KB;
        switch (curr_entry->Type) {
            // Free or reclaimable memory
            case EfiLoaderCode:
            case EfiLoaderData:
            case EfiBootServicesCode:
            case EfiBootServicesData:
            case EfiConventionalMemory:
                total_bytes_free += (limit - base);
                break;

            // Reserved or inaccessible memory
            case EfiRuntimeServicesCode:
            case EfiRuntimeServicesData:
            case EfiACPIMemoryNVS:
            case EfiACPIReclaimMemory:
            case EfiReservedMemoryType:
            case EfiMemoryMappedIO:
                total_bytes_reserved += limit - base;
                break;
        }

        paddr_space_max = limit > paddr_space_max ? limit : paddr_space_max;
    }

    kernel_log("PMM: Total memory: %d bytes free (%d bytes reserved)", total_bytes_free, total_bytes_reserved);
    return 0;
}

size_t PMM_get_paddr_space_max() {
    return paddr_space_max;
}

int PMM_initialise(efi_mmap_t* memory_map) {
    kernel_log("PMM: Initialising...");

    PMM_parse_EFI_memory_map(memory_map);

    kernel_log("PMM: Initialised.");
    return 0;
}
