#pragma once

#include <efi.h>
#include <stdint.h>

#define HV_X64_MSR_TSC_FREQUENCY 0x40000022
#define CPUID_TSC_FREQUENCY 0x15

#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define MAX_PRINTF_LEN 0x1000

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

    size_t boot_tsc;

    void* kernel;
    size_t kernel_size;
    size_t kernel_loaded_size;

    void* font;
    size_t font_size;
} boot_info_t;

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);
