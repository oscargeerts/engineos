#pragma once

#include <efi.h>

#define MAX_UEFI_PRINTF_LEN 0x1000

#define U64_MAX_HEX_DIGITS 16

int uputs(const char* str);
void ulprintf(const char* fmt, ...);

void bootloader_log_flush();
