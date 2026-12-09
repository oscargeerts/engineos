#include <efi.h>

#include <stdarg.h>

#include "efi_print.h"
#include "efi_macros.h"
#include "efi_memory.h"

#include "../kernel/config.h"

#include "../arch/x86/time.h"

static int strlen(const char* str);

static int sputc(char* buf, const char chr);
static int sputs(char* buf, const char* str);

static int sprint_hex(char* buf, uint64_t n);
static int sprint_decimal(char* buf, uint64_t n);
static int sprint_time(char* buf, size_t clock, size_t conversion);

static int sprintf(char* buf, const char* fmt, ...);

static int vsprintf(char* buf, const char* fmt, va_list args);

extern EFI_SYSTEM_TABLE* system_table;

extern char* bootloader_log;
extern size_t bootloader_log_idx;

int uputs(const char* str) {
    // OutputString only accepts CHAR16 string
    CHAR16* char16buf = NULL;
    size_t buf_len = strlen(str) + 3;
    EFI_STATUS status = system_table->BootServices->AllocatePages(AllocateAnyPages, EfiLoaderData, num_pages(buf_len), (paddr_t*)&char16buf);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePages failed with status = %x", status);

    // Can't memcpy due to different character sizes
    for (size_t i = 0; i < buf_len; i++) {
        char16buf[i] = str[i];
    }

    status = system_table->ConOut->OutputString(system_table->ConOut, char16buf);
    panicif(EFI_ERROR(status), "UEFI: Fatal: OutputString failed with status = %x", status);

    status = system_table->BootServices->FreePages((paddr_t)char16buf, num_pages(buf_len));
    panicif(EFI_ERROR(status), "UEFI: Fatal: FreePages failed with status = %x", status);

    return buf_len - 1;
}

void ulprintf(const char* fmt, ...) {
    static char buf[MAX_UEFI_PRINTF_LEN];

    va_list args;
    va_start(args, fmt);

    size_t lapic_id = cpuid(1, 0, ebx) >> 24;
    int len = sprintf(buf, "[T%d][%tm] ", lapic_id, system_clock_us());
    len += vsprintf(buf + len, fmt, args);

#if DEFERED_LOGGING
    buf[len] = '\n';
    buf[len+1] = '\0';
    for (size_t i = 0; buf[i]; i++) {
        bootloader_log[bootloader_log_idx++] = buf[i];
    }
#else
#if SERIAL_LOGGING
    buf[len] = '\n';
    buf[len+1] = '\0';
    for (size_t i = 0; buf[i]; i++) {
        outb(QEMU_DEBUGCON_PORT, buf[i]);
    }
#else
    buf[len] = '\r';
    buf[len+1] = '\n';
    buf[len+2] = '\0';
    uputs(buf);
#endif
#endif
}

void bootloader_log_flush() {
#if SERIAL_LOGGING
    for (size_t i = 0; i < bootloader_log_idx; i++) {
        outb(QEMU_DEBUGCON_PORT, bootloader_log[i]);
    }
#else
    uputs(bootloader_log);
#endif
}

static int strlen(const char* str) {
    size_t i;
    for (i = 0; str[i]; i++);
    return i;
}

static int sputc(char* buf, const char chr) {
    *buf = chr;
    return 1;
}

static int sputs(char* buf, const char* str) {
    for (int i = 0; str[i]; i++) {
        buf[i] = str[i];
    }
    return strlen(str);
}

static int sprint_hex(char* buf, uint64_t n) {
    static const char* chr = "0123456789abcdef";

    int len = sputs(buf, "0x");
    for (int i = 0; i < U64_MAX_HEX_DIGITS; i++) {
        len += sputc(buf + len, chr[n >> (4*(15-i)) & 0xf]);
    }

    return len;
}

static int sprint_decimal(char* buf, uint64_t n) {
    uint8_t is_negative = ((int64_t)n < 0);
    uint64_t magnitude = is_negative ? (uint64_t)-n : (uint64_t)n;

    int len = 0;
    if (is_negative) len += sputc(buf, '-');

    size_t div = 1;
    while (div * 10 < magnitude) div *= 10;

    while (div) {
        len += sputc(buf + len, ((magnitude / div) % 10) + '0');
        div /= 10;
    }

    return len;
}

static int sprint_time(char* buf, size_t clock, size_t conversion) {
    uint64_t seconds = clock / conversion;

    int len = sprint_decimal(buf, seconds);
    len += sputc(buf + len, '.');

    for (size_t div = conversion / 10; div; div /= 10) {
        len += sputc(buf + len, (clock / div % 10) + '0');
    }
    return len;
}

static int sprintf(char* buf, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    int len = vsprintf(buf, fmt, args);

    va_end(args);
    return len;
}

static int vsprintf(char* buf, const char* fmt, va_list args) {
    if (fmt == NULL) return 0;

    int len = 0;
    for (int i = 0; fmt[i]; i++) {
        if (fmt[i] != '%') {
            len += sputc(buf + len, fmt[i]);
            continue;
        }

        switch (fmt[i + 1]) {
            case 'd': len += sprint_decimal(buf + len, va_arg(args, int64_t)); break;
            case 'x': len += sprint_hex(buf + len, va_arg(args, uint64_t)); break;
            case 's': len += sputs(buf + len, va_arg(args, const char*)); break;
            case 't': switch (fmt[i + 2]) {
                case 'm': len += sprint_time(buf + len, va_arg(args, size_t), S_TO_MS); break;
                case 'u': len += sprint_time(buf + len, va_arg(args, size_t), S_TO_US); break;
                case 'n': len += sprint_time(buf + len, va_arg(args, size_t), S_TO_NS); break;
            } i++; break;
            case '%': len += sputc(buf + len, '%'); break;
        }
        i++;
    }

    return len;
}
