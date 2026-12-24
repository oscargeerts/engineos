#include <stdint.h>
#include <efi.h>

#include "pmm.h"
#include "cpu_info.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/config.h"
#include "../../kernel/display.h"
#include "../../kernel/kernel.h"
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

static size_t PMM_get_total_frames();

static void PMM_allocate_frame_bitmap();

static int PMM_parse_EFI_memory_region(EFI_MEMORY_DESCRIPTOR* entry);
static int PMM_parse_EFI_memory_map();

static int PMM_load_kernel_frame_allocations();

static int PMM_initialise_memory_frame_bitmap();

size_t PMM_total_frames;

size_t PMM_total_bytes_free;
size_t PMM_total_bytes_reserved;

uint8_t* PMM_frame_bitmap;
size_t PMM_frame_bitmap_length_frames;
size_t PMM_first_free_frame;

size_t PMM_frames_allocated;

static lock_t PMM_lock;

static void PMM_set_frame_used(size_t frame) {
    PMM_frame_bitmap[frame / 8] |= (1ull << (frame % 8));
}

static void PMM_set_frame_unused(size_t frame) {
    PMM_frame_bitmap[frame / 8] &= ~(1ull << (frame % 8));
}

static void PMM_set_frames_used(size_t base, size_t n) {
    // If huge region, align for non-temporal memset
    size_t memset_align = (n > 8*PAGE_SIZE_2MB) ? 256 : 8;

    if (n < memset_align) {
        for (size_t i = 0; i < n; i++) PMM_set_frame_used(base + i);
        return;
    }

    size_t base_aligned = align_up(base, memset_align);
    size_t end_aligned = align_down(base + n, memset_align);

    for (size_t i = base; i < base_aligned; i++) {
        PMM_set_frame_used(i);
    }

    for (size_t i = end_aligned; i < base + n; i++) {
        PMM_set_frame_used(i);
    }

    size_t whole_entries = (end_aligned - base_aligned) / 8;
    memset(PMM_frame_bitmap + base_aligned / 8, 0xff, whole_entries);
}

static void PMM_set_frames_unused(size_t base, size_t n) {
    // If huge region, align for non-temporal memset
    size_t memset_align = (n > 8*PAGE_SIZE_2MB) ? 256 : 8;

    if (n < memset_align) {
        for (size_t i = 0; i < n; i++) PMM_set_frame_unused(base + i);
        return;
    }

    size_t base_aligned = align_up(base, memset_align);
    size_t end_aligned = align_down(base + n, memset_align);

    for (size_t i = base; i < base_aligned; i++) {
        PMM_set_frame_unused(i);
    }

    for (size_t i = end_aligned; i < base + n; i++) {
        PMM_set_frame_unused(i);
    }

    size_t whole_entries = (end_aligned - base_aligned) / 8;
    memset(PMM_frame_bitmap + base_aligned/8, 0, whole_entries);
}

static size_t PMM_get_frame_status(size_t frame) {
    return PMM_frame_bitmap[frame / 8] >> (frame % 8) & 1;
}

static size_t PMM_get_contiguous_frames(size_t n, size_t alignment) {
    if (n >= PMM_total_frames) return -1;

    size_t frame_alignment = alignment >> 12;
    size_t start = align_up(PMM_first_free_frame, frame_alignment);

    outer: for (size_t i = start; i <= PMM_total_frames - n; i = align_up(i, frame_alignment)) {
        for (size_t j = 0; j < n; j++) {
            if (PMM_get_frame_status(i+j)) {
                i += j + 1;
                continue outer;
            }
        }
        return i;
    }

    return PADDR_INVALID;
}

paddr_t PMM_alloc_frames_aligned(size_t n, size_t alignment) {
    size_t base_frame;
    thread_locked (PMM_lock, __ATOMIC_RELAXED) {
        base_frame = PMM_get_contiguous_frames(n, alignment);

        // This may be caused by fragmentation.  TODO attempt to resolve if possible.
        panicif(base_frame == -1ULL, "PMM: Fatal: Out of memory.  Cannot allocate %d frames.", n);

        PMM_set_frames_used(base_frame, n);

        PMM_first_free_frame = PMM_get_contiguous_frames(1, FRAME_SIZE);
        PMM_frames_allocated += n;
    }

    PMM_trace_log("PMM: Allocated %d frames at %x.", n, base_frame << 12);
    return base_frame << 12;
}

paddr_t PMM_alloc_frames(size_t n) {
    return PMM_alloc_frames_aligned(n, FRAME_SIZE);
}

void PMM_free_frames(paddr_t base, size_t n) {
    size_t base_frame = base >> 12;
    thread_locked (PMM_lock, __ATOMIC_RELAXED) {
        PMM_set_frames_unused(base_frame, n);

        if (base_frame < PMM_first_free_frame) PMM_first_free_frame = base_frame;
        PMM_frames_allocated -= n;
    }

    PMM_trace_log("PMM: Freed %d frames at %x.", n, base);
}

static size_t PMM_get_total_frames() {
    const efi_mmap_t* memory_map = &boot_info->memory_map;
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

static void PMM_allocate_frame_bitmap() {
    kernel_log("PMM: Allocating allocation frame bitmap...");
    const efi_mmap_t* memory_map = &boot_info->memory_map;

    // (max_paddr / 4096) total frames; each frame in bitmap can record 4096*8 = 32768 frames
    PMM_frame_bitmap_length_frames = ((PMM_total_frames >> 12) >> 3) + 1;

    size_t kernel_loaded_size = boot_info->kernel_loaded_size;
    for (size_t i = 0; i < memory_map->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)memory_map->entries + memory_map->descriptor_size * i;
        size_t base = curr_entry->PhysicalStart, limit = curr_entry->PhysicalStart + curr_entry->NumberOfPages*FRAME_SIZE;

        // We need low memory here because VMM hasn't mapped physical address space yet.
        if (base < kernel_loaded_size || limit > PMM_KERNEL_PADDR_LIMIT) continue;
        if (curr_entry->Type != EfiLoaderCode && curr_entry->Type != EfiLoaderData &&
            curr_entry->Type != EfiBootServicesCode && curr_entry->Type != EfiBootServicesData &&
            curr_entry->Type != EfiConventionalMemory) continue;
        if (curr_entry->NumberOfPages < PMM_frame_bitmap_length_frames) continue;

        PMM_frame_bitmap = get_vaddr_kernel(base);
        kernel_log("PMM: Memory frame allocation bitmap allocated at %x.", PMM_frame_bitmap);
        return;
    }

    panic("PMM: Fatal: Could not allocate memory frame allocation bitmap; out of memory.");
}

static int PMM_parse_EFI_memory_region(EFI_MEMORY_DESCRIPTOR* entry) {
    static const char* memtypes[] = {
        [EfiReservedMemoryType] = stringify(EfiReservedMemoryType),
        [EfiLoaderCode] = stringify(EfiLoaderCode),
        [EfiLoaderData] = stringify(EfiLoaderData),
        [EfiBootServicesCode] = stringify(EfiBootServicesCode),
        [EfiBootServicesData] = stringify(EfiBootServicesData),
        [EfiRuntimeServicesCode] = stringify(EfiRuntimeServicesCode),
        [EfiRuntimeServicesData] = stringify(EfiRuntimeServicesData),
        [EfiConventionalMemory] = stringify(EfiConventionalMemory),
        [EfiUnusableMemory] = stringify(EfiUnusableMemory),
        [EfiACPIReclaimMemory] = stringify(EfiACPIReclaimMemory),
        [EfiACPIMemoryNVS] = stringify(EfiACPIMemoryNVS),
        [EfiMemoryMappedIO] = stringify(EfiMemoryMappedIO),
        [EfiMemoryMappedIOPortSpace] = stringify(EfiMemoryMappedIOPortSpace),
        [EfiPalCode] = stringify(EfiPalCode),
        [EfiPersistentMemory] = stringify(EfiPersistentMemory),
        [EfiUnacceptedMemoryType] = stringify(EfiUnacceptedMemoryType),
        [EfiMaxMemoryType] = stringify(EfiMaxMemoryType),
    };

    size_t base = entry->PhysicalStart;

    PMM_trace_log("PMM: %x-%x (%s)", base, base + entry->NumberOfPages*PAGE_SIZE_4KB - 1, memtypes[entry->Type]);

    switch (entry->Type) {
        // Free or reclaimable memory
        case EfiLoaderCode: case EfiLoaderData:
        case EfiBootServicesCode: case EfiBootServicesData:
        case EfiConventionalMemory:
            PMM_total_bytes_free += entry->NumberOfPages * FRAME_SIZE;
            PMM_set_frames_unused(base >> 12, entry->NumberOfPages);
            break;
        // Reserved or inaccessible memory
        case EfiRuntimeServicesCode: case EfiRuntimeServicesData:
        case EfiACPIMemoryNVS: case EfiACPIReclaimMemory:
        case EfiReservedMemoryType: case EfiMemoryMappedIO:
            PMM_total_bytes_reserved += entry->NumberOfPages * FRAME_SIZE;
    }

    PMM_total_frames += entry->NumberOfPages;
    return 0;
}

static int PMM_parse_EFI_memory_map() {
    kernel_log("PMM: Parsing physical memory map...");

    const efi_mmap_t* memory_map = &boot_info->memory_map;
    for (size_t i = 0; i < memory_map->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)memory_map->entries + memory_map->descriptor_size * i;
        PMM_parse_EFI_memory_region(curr_entry);
    }

    kernel_log("PMM: %d physical memory regions detected.", memory_map->num_entries);
    return 0;
}

static int PMM_load_kernel_frame_allocations() {
    // Kernel is loaded at physcial address 0x0
    PMM_set_frames_used(0, uint_div_ceil(boot_info->kernel_loaded_size, FRAME_SIZE));

    // Frame bitmap ostensibly located after kernel BSS
    size_t frame_bitmap_base_frame = get_paddr_kernel(PMM_frame_bitmap) >> 12;
    PMM_set_frames_used(frame_bitmap_base_frame, PMM_frame_bitmap_length_frames);

    return 0;
}

static int PMM_initialise_memory_frame_bitmap() {
    kernel_log("PMM: Initialising memory frame allocation bitmap...");

    memset(PMM_frame_bitmap, 0xff, PMM_total_frames / 8);
    PMM_parse_EFI_memory_map();

    kernel_log("PMM: Total memory: %d bytes free (%d bytes reserved)", PMM_total_bytes_free, PMM_total_bytes_reserved);
    return 0;
}

int PMM_initialise() {
    kernel_log("PMM: Initialising...");

    PMM_total_frames = PMM_get_total_frames();

    PMM_allocate_frame_bitmap();

    PMM_initialise_memory_frame_bitmap();

    PMM_load_kernel_frame_allocations();

    // Locate first free frame
    PMM_first_free_frame = 0;
    while (PMM_get_frame_status(++PMM_first_free_frame));

    kernel_log("PMM: Initialised.");
    return 0;
}
