#pragma once

#include <efi.h>

#include <stddef.h>

#include "../uefi/efi_main.h"
#include "../uefi/efi_display.h"

typedef struct {
    EFI_SYSTEM_TABLE* system_table;
    efi_mmap_t memory_map;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* gop_mode;

    size_t TSC_base;
    size_t TSC_frequency;

    void* kernel;
    size_t kernel_size;
    size_t kernel_loaded_size;

    void* tls_phdr;

    char* bootloader_log;

    edid_t* display_edid;
    size_t display_edid_size;
} boot_info_t;
