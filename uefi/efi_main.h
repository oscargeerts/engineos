#pragma once

#include <efi.h>

#define MAX_KERNEL_SPACE_PADDR 0x7fffffff

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);
