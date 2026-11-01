#pragma once

#include <efi.h>

#include <stdarg.h>

#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define MAX_UEFI_PRINTF_LEN 0x1000

int uputs(const CHAR16* str);
void bootloader_log_flush();

void ulprintf(const CHAR16* fmt, ...);
