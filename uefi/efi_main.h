#pragma once

#include <efi.h>
#include <stdint.h>

#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define MAX_PRINTF_LEN 0x1000

typedef struct __attribute__((packed)) {
    EFI_SYSTEM_TABLE* system_table;
    EFI_MEMORY_DESCRIPTOR* memory_map;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* gop_mode;
    void* font;
} boot_info_t;

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);
