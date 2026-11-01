#pragma once

#include <efi.h>

void efi_open_esp(EFI_FILE_HANDLE* esp_root);
void* efi_read_esp_file(EFI_FILE_HANDLE esp_root, const CHAR16* path, size_t* file_size);
