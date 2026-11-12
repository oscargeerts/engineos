#include <efi.h>

#include <stdarg.h>

#include "efi_macros.h"
#include "efi_main.h"
#include "efi_memory.h"
#include "efi_print.h"

#include "../arch/x86/time.h"

static int str16len(const CHAR16* str);

static int sputc(CHAR16* buf, const CHAR16 chr);
static int sputs(CHAR16* buf, const CHAR16* str);

static int sprint_hex(CHAR16* buf, uint64_t n);
static int sprint_decimal(CHAR16* buf, uint64_t n);

static int sprintf(CHAR16* buf, const CHAR16* fmt, ...);

static int vsprintf(CHAR16* buf, const CHAR16* fmt, va_list args);

extern EFI_SYSTEM_TABLE* system_table;

extern char* bootloader_log;
extern size_t bootloader_log_idx;

static int str16len(const CHAR16* str) {
    size_t i;
    for (i = 0; str[i]; i++);
    return i;
}

int uputs(const CHAR16* str) {
    EFI_STATUS status = system_table->ConOut->OutputString(system_table->ConOut, (CHAR16*)str);
    panicif(EFI_ERROR(status), "UEFI: Fatal: OutputString failed with status = %x", status);

    return str16len(str);
}

void ulprintf(const CHAR16* fmt, ...) {
    static CHAR16 buf[MAX_UEFI_PRINTF_LEN];

    va_list args;
    va_start(args, fmt);

    size_t lapic_id = cpuid(1, 0, ebx) >> 24;
    int len = sprintf(buf, L"[T%d][%tm] ", lapic_id, system_clock_us());
    len += vsprintf(buf + len, fmt, args);
    buf[len] = L'\n';
    buf[len+1] = L'\0';

#if QEMU
    for (size_t i = 0; buf[i]; i++) {
        bootloader_log[bootloader_log_idx++] = buf[i];
    }
#else
    buf[len] = L'\r';
    buf[len+1] = L'\n';
    buf[len+2] = L'\0';
    uputs(buf);
#endif
}

void bootloader_log_flush() {
#if QEMU
    for (size_t i = 0; i < bootloader_log_idx; i++) {
        outb(QEMU_STDOUT_PORT, bootloader_log[i]);
    }
#endif
}

static int sputc(CHAR16* buf, const CHAR16 chr) {
    *buf = chr;
    return 1;
}

static int sputs(CHAR16* buf, const CHAR16* str) {
    for (int i = 0; str[i]; i++) {
        buf[i] = str[i];
    }
    return str16len(str);
}

static int sprint_hex(CHAR16* buf, uint64_t n) {
    static const CHAR16* chr = (CHAR16*)L"0123456789abcdef";

    CHAR16 strbuf[U64_MAX_HEX_DIGITS + 1];
    memset(strbuf, 0, sizeof(strbuf));
    strbuf[0] = L'0';
    strbuf[1] = L'x';

    for (size_t i = 0; i < U64_MAX_HEX_DIGITS - 2; i++) {
        strbuf[i+2] = chr[n >> (4*(15-i)) & 0xf];
    }

    sputs(buf, strbuf);
    return str16len(strbuf);
}

static int sprint_decimal(CHAR16* buf, uint64_t n) {
    CHAR16 strbuf[U64_MAX_DECIMAL_DIGITS + 1] = {};

    uint8_t is_negative = ((int64_t)n < 0);
    size_t magnitude = is_negative ? (size_t)-n : (size_t)n;

    uint8_t idx = U64_MAX_DECIMAL_DIGITS - 1;
    do {
        strbuf[idx] = L'0' + magnitude % 10;
        magnitude /= 10;
        idx--;
    } while (magnitude);

    if (is_negative) strbuf[idx] = L'-';

    sputs(buf, strbuf + idx + 1);
    return str16len(strbuf + idx + 1);
}

static int sprint_time(CHAR16* buf, size_t clock, size_t conversion) {
    uint64_t seconds = clock / conversion;
    CHAR16 decimals_str[32] = {};

    size_t div = conversion / 10;
    for (int i = 0; div; div /= 10, i++) {
        decimals_str[i] = (clock / div % 10) + '0';
    }

    int len = sprint_decimal(buf, seconds);
    len += sputc(buf + len, '.');
    len += sputs(buf + len, decimals_str);
    return len;
}

static int sprintf(CHAR16* buf, const CHAR16* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    return vsprintf(buf, fmt, args);
}

static int vsprintf(CHAR16* buf, const CHAR16* fmt, va_list args) {
    if (fmt == NULL) return 0;

    int len = 0;
    for (size_t i = 0; fmt[i] != L'\0'; i++) {
        if (fmt[i] != L'%') {
            len += sputc(buf + len, fmt[i]);
            continue;
        }

        switch (fmt[i + 1]) {
            case L'd': len += sprint_decimal(buf + len, va_arg(args, int64_t)); break;
            case L'x': len += sprint_hex(buf + len, va_arg(args, uint64_t)); break;
            case L's': len += sputs(buf + len, va_arg(args, const CHAR16*)); break;
            case 't': switch (fmt[i + 2]) {
                case L'm': len += sprint_time(buf + len, va_arg(args, size_t), S_TO_MS); break;
                case L'u': len += sprint_time(buf + len, va_arg(args, size_t), S_TO_US); break;
                case L'n': len += sprint_time(buf + len, va_arg(args, size_t), S_TO_NS); break;
            } i++; break;
            case L'%': len += sputc(buf + len, L'%'); break;
        }
        i++;
    }

    va_end(args);

    return len;
}
