#pragma once

#include <stdint.h>
#include <stddef.h>

#include "../../uefi/efi_main.h"

#define FRAME_SIZE 0x1000

#define PMM_KERNEL_PADDR_LIMIT (1ULL<<31)
#define PMM_NUM_KERNEL_FRAMES (PMM_KERNEL_PADDR_LIMIT >> 12)
#define PMM_NUM_KERNEL_BITMAP_ENTRIES (PMM_NUM_KERNEL_FRAMES / (8*sizeof(size_t)))

typedef uintptr_t paddr_t;

typedef struct {
    size_t total_bytes_free;
    size_t total_bytes_reserved;

    size_t total_frames;
} pmm_state_t;

pmm_state_t PMM_get_state();

paddr_t PMM_alloc_kernel_frames(size_t n);
void PMM_free_kernel_frames(paddr_t base, size_t n);

int PMM_initialise(boot_info_t* boot_info);
