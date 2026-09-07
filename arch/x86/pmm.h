#pragma once

#include <stdint.h>
#include <stddef.h>

#include "../../uefi/efi_main.h"

#define FRAME_SIZE 0x1000

#define PMM_KERNEL_PADDR_LIMIT (1ull<<31)

typedef uintptr_t paddr_t;

#define PADDR_NULL ((paddr_t)0ull)
#define PADDR_INVALID ((paddr_t){-1ull})

typedef struct {
    size_t total_frames;

    size_t total_bytes_free;
    size_t total_bytes_reserved;

    size_t* frame_bitmap;
    size_t frame_bitmap_length_frames;
    size_t first_free_frame;

    size_t frames_allocated;
} pmm_state_t;

pmm_state_t PMM_get_state();

paddr_t PMM_alloc_frames_aligned(size_t n, size_t alignment);
paddr_t PMM_alloc_frames(size_t n);
void PMM_free_frames(paddr_t base, size_t n);

int PMM_initialise(boot_info_t* boot_info);
