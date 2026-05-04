#include <efi.h>
#include <efilib.h>

#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define MAX_PRINTF_LEN 0x1000

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);

volatile void* memset(volatile void* s, uint8_t c, size_t n);
int strlen(const CHAR16* str);

int uputs(const CHAR16* str);
int uprintf(const CHAR16* fmt, ...);

int sputc(CHAR16* buf, const CHAR16 chr);
int sputs(CHAR16* buf, const CHAR16* str);

int sprint_hex(CHAR16* buf, uint64_t n);
int sprint_decimal(CHAR16* buf, int64_t n);

int sprintf(CHAR16* buf, const CHAR16* fmt, ...);

int vsprintf(CHAR16* buf, const CHAR16* fmt, va_list args);
