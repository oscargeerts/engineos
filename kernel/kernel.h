#pragma once

#include "../uefi/efi_main.h"

#define QEMU_POWER_PORT 0x604
#define QEMU_SHUTDOWN 0x2000

extern boot_info_t* boot_info;
extern EFI_SYSTEM_TABLE* efi_system_table;

__attribute__((noreturn)) void die();
__attribute__((noreturn)) void all_die();
__attribute__((noreturn)) void shutdown();
__attribute__((noreturn)) void reboot();
int kernel_main(boot_info_t* boot_info);
