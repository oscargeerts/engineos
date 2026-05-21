#pragma once

#include <efi.h>
#include <stdint.h>

#include "../kernel/debug.h"

#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define MAX_PRINTF_LEN 0x1000

#if ENABLE_LOGGING
#define uefi_log(fmt, ...) do { \
    ulprintf(fmt __VA_OPT__(,) __VA_ARGS__); \
} while (0)
#else
#define uefi_log(fmt, ...)
#endif

typedef struct __attribute__((packed)) {
    EFI_MEMORY_DESCRIPTOR* entries;
    size_t num_entries;

    uint64_t descriptor_size;
    uint32_t descriptor_version;
    uint32_t pad;
} efi_mmap_t;

typedef struct __attribute__((packed)) {
    EFI_SYSTEM_TABLE* system_table;
    efi_mmap_t memory_map;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* gop_mode;
    void* font;
} boot_info_t;

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);
