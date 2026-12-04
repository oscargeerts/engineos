#include <efi.h>

#include "efi_files.h"
#include "efi_macros.h"
#include "efi_print.h"

#include "../arch/x86/pmm.h"
#include "../arch/x86/vmm.h"

extern EFI_HANDLE image_handle;
extern EFI_SYSTEM_TABLE* system_table;

void efi_open_esp(EFI_FILE_HANDLE* esp_root) {
    EFI_STATUS status;

    EFI_GUID li_guid = LOADED_IMAGE_PROTOCOL;
    EFI_LOADED_IMAGE_PROTOCOL* loaded_image;
    status = system_table->BootServices->HandleProtocol(image_handle, &li_guid, (void**)&loaded_image);
    panicif(EFI_ERROR(status), "UEFI: Fatal: HandleProtocol failed with status = %x", status);

    EFI_GUID sfs_guid = SIMPLE_FILE_SYSTEM_PROTOCOL;
    EFI_FILE_IO_INTERFACE* file_volume;
    status = system_table->BootServices->HandleProtocol(loaded_image->DeviceHandle, &sfs_guid, (void**)&file_volume);
    panicif(EFI_ERROR(status), "UEFI: Fatal: HandleProtocol failed with status = %x", status);

    status = file_volume->OpenVolume(file_volume, esp_root);
    panicif(EFI_ERROR(status), "UEFI: Fatal: OpenVolume failed with status = %x", status);
}

void* efi_read_esp_file(EFI_FILE_HANDLE esp_root, const CHAR16* path, size_t* file_size) {
    EFI_STATUS status;

    EFI_FILE_HANDLE file;
    status = esp_root->Open(esp_root, &file, (CHAR16*)path, EFI_FILE_MODE_READ, EFI_FILE_READ_ONLY);
    panicif(EFI_ERROR(status), "UEFI: Fatal: Open failed with status = %x", status);

    // Position at end of file is equal to file size
    status = file->SetPosition(file, -1ull);
    panicif(EFI_ERROR(status), "UEFI: Fatal: SetPosition failed with status = %x", status);
    status = file->GetPosition(file, file_size);
    panicif(EFI_ERROR(status), "UEFI: Fatal: GetPosition failed with status = %x", status);

    paddr_t file_buf = MAX_KERNEL_SPACE_PADDR;
    size_t num_pages = num_pages(*file_size);
    status = system_table->BootServices->AllocatePages(AllocateMaxAddress, EfiRuntimeServicesData, num_pages, &file_buf);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePages failed with status = %x", status);

    status = file->SetPosition(file, 0);
    panicif(EFI_ERROR(status), "UEFI: Fatal: Setposition failed with status = %x", status);
    status = file->Read(file, file_size, (void*)file_buf);
    panicif(EFI_ERROR(status), "UEFI: Fatal: Read failed with status = %x", status);

    char path_chars[64] = {};
    for (int i = 0; path[i]; i++) path_chars[i] = path[i];
    uefi_log("UEFI: Read EFI:%s to %x", path_chars, file_buf);
    return (void*)file_buf;
}
