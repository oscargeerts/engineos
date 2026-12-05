#include <efi.h>

#include <stddef.h>

#include "efi_main.h"
#include "efi_display.h"
#include "efi_elfload.h"
#include "efi_files.h"
#include "efi_macros.h"
#include "efi_memory.h"
#include "efi_other.h"
#include "efi_print.h"

#include "../kernel/boot_info.h"
#include "../kernel/config.h"

#include "../arch/x86/asm.h"

EFI_HANDLE image_handle;
EFI_SYSTEM_TABLE* system_table;

boot_info_t* boot_info = (void*)MAX_KERNEL_SPACE_PADDR;

size_t TSC_base;
size_t TSC_frequency;

char* bootloader_log = (char*)MAX_KERNEL_SPACE_PADDR;
size_t bootloader_log_idx;

EFI_STATUS efi_main(EFI_HANDLE i_handle, EFI_SYSTEM_TABLE *s_table) {
    TSC_base = rdtsc();
    TSC_frequency = TSC_get_frequency();

    efi_set_control_registers();

    image_handle = i_handle;
    system_table = s_table;

    EFI_STATUS status;

#if SERIAL_LOGGING
    status = system_table->BootServices->AllocatePages(AllocateMaxAddress, EfiRuntimeServicesData, 1, (paddr_t*)&bootloader_log);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePages failed with status = %x", status);
#endif

    status = system_table->BootServices->AllocatePages(AllocateMaxAddress, EfiRuntimeServicesData, num_pages(sizeof(boot_info_t)), (paddr_t*)&boot_info);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePages failed with status = %x", status);

    boot_info->TSC_base = TSC_base;
    boot_info->TSC_frequency = TSC_frequency;

    uefi_log("UEFI: Initialised control registers, log buffer, and Boot TSC.");

#if !ENABLE_EXITBOOTSERVICES
    efi_disable_lapic_interrupts();
#endif

    EFI_FILE_HANDLE esp_root;
    efi_open_esp(&esp_root);

    boot_info->system_table = system_table;
    boot_info->kernel = efi_read_esp_file(esp_root, L"\\engineos\\kernel.elf", &boot_info->kernel_size);
    boot_info->tls_phdr = elf_load_kernel_tls(boot_info->kernel);
    boot_info->bootloader_log = bootloader_log;
    boot_info->display_edid = efi_get_display_edid(&boot_info->display_edid_size);
    boot_info->gop_mode = efi_get_gop_mode(boot_info->display_edid);

    boot_info->memory_map = efi_handoff();

#if ENABLE_EXITBOOTSERVICES
    efi_update_virtual_address_map(&boot_info->memory_map);
#endif

    efi_map_high_2gb();

    void* kernel_entry = elf_load_kernel(boot_info->kernel, &boot_info->kernel_loaded_size);

    __asm__ volatile("jmp %0" :: "a"(kernel_entry), "D"(boot_info));

    unreachable();
}
