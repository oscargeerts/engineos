#pragma once

#include <efi.h>
#include <stdint.h>

#define MAX_KERNEL_SPACE_PADDR 0x7fffffff

#define HV_X64_MSR_TSC_FREQUENCY 0x40000022
#define CPUID_CLOCK_FREQUENCY 0x16

typedef struct {
    EFI_MEMORY_DESCRIPTOR* entries;
    size_t num_entries;

    uint64_t descriptor_size;
    uint32_t descriptor_version;
} efi_mmap_t;

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);
