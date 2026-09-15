#include <stdint.h>
#include <efi.h>

#include "pmm.h"

#include "time.h"
#include "vmm.h"

#include "../../kernel/debug.h"
#include "../../kernel/display.h"
#include "../../kernel/macros.h"
#include "../../kernel/memory.h"
#include "../../kernel/panic.h"

#include "../../uefi/efi_main.h"

#define PMM_trace_log(fmt, ...) do { \
    if (PMM_TRACE) kernel_log(fmt __VA_OPT__(,) __VA_ARGS__); \
} while (0)

static void PMM_set_frame_used(size_t frame);
static void PMM_set_frame_unused(size_t frame);
static void PMM_set_frames_used(size_t base, size_t n);
static void PMM_set_frames_unused(size_t base, size_t n);

static size_t PMM_get_frame_status(size_t frame);
static size_t PMM_get_contiguous_frames(size_t n, size_t alignment);

static size_t PMM_get_total_frames(boot_info_t* boot_info);

static void PMM_allocate_frame_bitmap(boot_info_t* boot_info);

static int PMM_parse_EFI_memory_region(EFI_MEMORY_DESCRIPTOR* entry);
static int PMM_parse_EFI_memory_map(boot_info_t* boot_info);

static int PMM_load_kernel_frame_allocations(boot_info_t* boot_info);

static int PMM_initialise_memory_frame_bitmap(boot_info_t* boot_info);

static pmm_state_t PMM_state;

pmm_state_t PMM_get_state() {
    return PMM_state;
}

static void PMM_set_frame_used(size_t frame) {
    PMM_state.frame_bitmap[frame / (8*sizeof(size_t))] |= (1ULL << (frame % (8*sizeof(size_t))));
}

static void PMM_set_frame_unused(size_t frame) {
    PMM_state.frame_bitmap[frame / (8*sizeof(size_t))] &= ~(1ULL << (frame % (8*sizeof(size_t))));
}

static void PMM_set_frames_used(size_t base, size_t n) {
    const size_t entry_width = 8*sizeof(size_t);
    if (n < entry_width) {
        for (size_t i = 0; i < n; i++) {
            PMM_set_frame_used(base + i);
        }
        return;
    }

    size_t start_offset = (base % entry_width) ? entry_width - (base % entry_width) : 0;
    size_t end_offset = (base + n) % entry_width;
    size_t whole_entries = (n - start_offset - end_offset) / entry_width;

    for (size_t i = 0; i < start_offset; i++) {
        PMM_set_frame_used(base + i);
    }

    for (size_t i = 0; i < whole_entries; i++) {
        PMM_state.frame_bitmap[(base + start_offset)/entry_width + i] = SIZE_MAX;
    }

    for (size_t i = 0; i < end_offset; i++) {
        PMM_set_frame_used(base + n - end_offset + i);
    }
}

static void PMM_set_frames_unused(size_t base, size_t n) {
    const size_t entry_width = 8*sizeof(size_t);
    if (n < entry_width) {
        for (size_t i = 0; i < n; i++) {
            PMM_set_frame_unused(base + i);
        }
        return;
    }

    size_t start_offset = (base % entry_width) ? entry_width - (base % entry_width) : 0;
    size_t end_offset = (base + n) % entry_width;
    size_t whole_entries = (n - start_offset - end_offset) / entry_width;

    for (size_t i = 0; i < start_offset; i++) {
        PMM_set_frame_unused(base + i);
    }

    for (size_t i = 0; i < whole_entries; i++) {
        PMM_state.frame_bitmap[(base + start_offset)/entry_width + i] = 0;
    }

    for (size_t i = 0; i < end_offset; i++) {
        PMM_set_frame_unused(base + n - end_offset + i);
    }
}

static size_t PMM_get_frame_status(size_t frame) {
    return PMM_state.frame_bitmap[frame / (8*sizeof(size_t))] >> frame & 1;
}

static size_t PMM_get_contiguous_frames(size_t n, size_t alignment) {
    if (n >= PMM_state.total_frames) return -1;

    size_t frame_alignment = alignment >> 12;
    size_t start = (PMM_state.first_free_frame + frame_alignment - 1) & ~(frame_alignment - 1);

    outer: for (size_t i = start; i <= PMM_state.total_frames - n; i += frame_alignment) {
        for (size_t j = 0; j < n; j++) {
            if (PMM_get_frame_status(i+j)) continue outer;
        }
        return i;
    }

    return PADDR_INVALID;
}

paddr_t PMM_alloc_frames_aligned(size_t n, size_t alignment) {
    size_t base_frame;
    thread_locked (__ATOMIC_RELAXED) {
        base_frame = PMM_get_contiguous_frames(n, alignment);

        // This may be caused by fragmentation.  TODO attempt to resolve if possible.
        errorif(base_frame == -1ULL, return PADDR_INVALID, "PMM: Fatal: Out of memory.  Cannot allocate frame.");

        PMM_set_frames_used(base_frame, n);

        PMM_state.first_free_frame = PMM_get_contiguous_frames(1, FRAME_SIZE);
        PMM_state.frames_allocated += n;
    }

    PMM_trace_log("PMM: Allocated %d frames at %x.", n, base_frame << 12);
    return base_frame << 12;
}

paddr_t PMM_alloc_frames(size_t n) {
    return PMM_alloc_frames_aligned(n, FRAME_SIZE);
}

void PMM_free_frames(paddr_t base, size_t n) {
    size_t base_frame = base >> 12;
    PMM_set_frames_unused(base_frame, n);

    if (base_frame < PMM_state.first_free_frame) PMM_state.first_free_frame = base_frame;
    PMM_state.frames_allocated -= n;

    PMM_trace_log("PMM: Freed %d frames at %x.", n, base);
}

static size_t PMM_get_total_frames(boot_info_t* boot_info) {
    efi_mmap_t* memory_map = &boot_info->memory_map;
    panicif(memory_map == NULL, "PMM: EFI memory map not found.");
    panicif(memory_map->num_entries == 0 || memory_map->entries == NULL, "PMM: Invalid EFI memory map.");

    size_t max_paddr = 0;
    for (size_t i = 0; i < memory_map->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)memory_map->entries + memory_map->descriptor_size * i;
        size_t limit = curr_entry->PhysicalStart + curr_entry->NumberOfPages*FRAME_SIZE;

        max_paddr = max(max_paddr, limit);
    }

    return max_paddr >> 12;
}

static void PMM_allocate_frame_bitmap(boot_info_t* boot_info) {
    kernel_log("PMM: Allocating allocation frame bitmap...");
    efi_mmap_t* memory_map = &boot_info->memory_map;

    // (max_paddr / 4096) total frames; each frame in bitmap can record 4096*8 = 32768 frames
    PMM_state.frame_bitmap_length_frames = ((PMM_state.total_frames >> 12) >> 3) + 1;

    size_t kernel_loaded_size = boot_info->kernel_loaded_size;
    for (size_t i = 0; i < memory_map->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)memory_map->entries + memory_map->descriptor_size * i;
        size_t base = curr_entry->PhysicalStart, limit = curr_entry->PhysicalStart + curr_entry->NumberOfPages*FRAME_SIZE;

        // We need low memory here because VMM hasn't mapped physical address space yet.
        if (base < kernel_loaded_size || limit > PMM_KERNEL_PADDR_LIMIT) continue;
        if (curr_entry->Type != EfiLoaderCode && curr_entry->Type != EfiLoaderData &&
            curr_entry->Type != EfiBootServicesCode && curr_entry->Type != EfiBootServicesData &&
            curr_entry->Type != EfiConventionalMemory) continue;
        if (curr_entry->NumberOfPages < PMM_state.frame_bitmap_length_frames) continue;

        PMM_state.frame_bitmap = get_vaddr_kernel(base);
        kernel_log("PMM: Memory frame allocation bitmap allocated at %x.", PMM_state.frame_bitmap);
        return;
    }

    panic("PMM: Fatal: Could not allocate memory frame allocation bitmap; out of memory.");
}

static int PMM_parse_EFI_memory_region(EFI_MEMORY_DESCRIPTOR* entry) {
    size_t base = entry->PhysicalStart;

    switch (entry->Type) {
        // Free or reclaimable memory
        case EfiLoaderCode: case EfiLoaderData:
        case EfiBootServicesCode: case EfiBootServicesData:
        case EfiConventionalMemory:
            PMM_state.total_bytes_free += entry->NumberOfPages * FRAME_SIZE;
            PMM_set_frames_unused(base >> 12, entry->NumberOfPages);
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
        PMM_parse_EFI_memory_region(curr_entry);
    }

    kernel_log("PMM: %d physical memory regions detected.", memory_map->num_entries);
    return 0;
}

static int PMM_load_kernel_frame_allocations(boot_info_t* boot_info) {
    // Kernel is loaded at physcial address 0x0
    PMM_set_frames_used(0, boot_info->kernel_loaded_size / FRAME_SIZE);

    // Frame bitmap ostensibly located after kernel BSS
    size_t frame_bitmap_base_frame = get_paddr_kernel(PMM_state.frame_bitmap) >> 12;
    PMM_set_frames_used(frame_bitmap_base_frame, PMM_state.frame_bitmap_length_frames);

    return 0;
}

static int PMM_initialise_memory_frame_bitmap(boot_info_t* boot_info) {
    kernel_log("PMM: Initialising memory frame allocation bitmap...");

    memset(PMM_state.frame_bitmap, 0xff, PMM_state.total_frames / 8);
    PMM_parse_EFI_memory_map(boot_info);

    kernel_log("PMM: Total memory: %d bytes free (%d bytes reserved)", PMM_state.total_bytes_free, PMM_state.total_bytes_reserved);
    return 0;
}

int PMM_initialise(boot_info_t* boot_info) {
    kernel_log("PMM: Initialising...");

    PMM_state.total_frames = PMM_get_total_frames(boot_info);

    PMM_allocate_frame_bitmap(boot_info);

    PMM_initialise_memory_frame_bitmap(boot_info);

    PMM_load_kernel_frame_allocations(boot_info);

    // Locate first free frame
    PMM_state.first_free_frame = 0;
    while (PMM_get_frame_status(++PMM_state.first_free_frame));

    kernel_log("PMM: Initialised.");
    return 0;
}
