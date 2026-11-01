#pragma once

#include <efi.h>
#include <stdint.h>

#include "efi_display.h"

#define MAX_KERNEL_SPACE_PADDR 0x7fffffff

#define HV_X64_MSR_TSC_FREQUENCY 0x40000022
#define CPUID_CLOCK_FREQUENCY 0x16

typedef struct {
    EFI_MEMORY_DESCRIPTOR* entries;
    size_t num_entries;

    uint64_t descriptor_size;
    uint32_t descriptor_version;
} efi_mmap_t;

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

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);
