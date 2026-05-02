#include <efi.h>
#include <efilib.h>

#include "main.h"

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
    (void)ImageHandle;
    SystemTable->ConOut->OutputString(SystemTable->ConOut, (CHAR16*)L"Hello, World!\r\n");

    for (;;);
}
