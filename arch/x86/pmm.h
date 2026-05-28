#pragma once

#include <stdint.h>
#include <stddef.h>

#include "../../uefi/efi_main.h"

#define FRAME_SIZE 0x1000

#define PMM_KERNEL_PADDR_LIMIT (1ull<<31)
#define PMM_NUM_KERNEL_FRAMES (PMM_KERNEL_PADDR_LIMIT >> 12)

typedef uintptr_t paddr_t;

typedef struct {
    size_t total_bytes_free;
    size_t total_bytes_reserved;

    size_t total_frames;
} pmm_state_t;

pmm_state_t PMM_get_state();
int PMM_initialise(boot_info_t* boot_info);
