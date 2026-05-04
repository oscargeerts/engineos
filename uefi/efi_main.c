#include <efi.h>
#include <efilib.h>

#include <stdint.h>
#include <stdarg.h>

#include "efi_main.h"

EFI_SYSTEM_TABLE* st = NULL;
EFI_BOOT_SERVICES* bs = NULL;

EFI_STATUS efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE *system_table) {
    st = system_table;
    bs = st->BootServices;

    EFI_GUID li_guid = LOADED_IMAGE_PROTOCOL;
    EFI_LOADED_IMAGE_PROTOCOL* loaded_image;
    bs->HandleProtocol(image_handle, &li_guid, (void**)&loaded_image);

    EFI_GUID bio_guid = BLOCK_IO_PROTOCOL;
    EFI_BLOCK_IO_PROTOCOL* block_io;
    bs->HandleProtocol(loaded_image->DeviceHandle, &bio_guid, (void**)&block_io);

    volatile uint8_t buf[512];
    memset(buf, 0, sizeof(buf));
    block_io->ReadBlocks(block_io, block_io->Media->MediaId, 0, 512, (void*)buf);

    for (int i = 0; i < 64; i++) {
        uprintf(L"%d %x\r\n", i, ((uint64_t*)buf)[i]);
    }

    for (;;);
}

volatile void* memset(volatile void* s, uint8_t c, size_t n){
    for (size_t i = 0; i < n; i++) {
        ((volatile uint8_t*)s)[i] = c;
    }

    return s;
}

int strlen(const CHAR16* str) {
    uint64_t i;
    for (i = 0; str[i]; i++);
    return i;
}

int uputs(const CHAR16* str) {
    if (str == NULL) return 0;

    st->ConOut->OutputString(st->ConOut, (CHAR16*)str);

    return strlen(str);
}

int uprintf(const CHAR16* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    CHAR16 buf[MAX_PRINTF_LEN];
    memset(buf, 0, sizeof(buf));

    int len = vsprintf(buf, fmt, args);
    uputs(buf);

    return len;
}

int sputc(CHAR16* buf, const CHAR16 chr) {
    *buf = chr;
    return 1;
}

int sputs(CHAR16* buf, const CHAR16* str) {
    for (int i = 0; str[i]; i++) {
        buf[i] = str[i];
    }
    return strlen(str);
}

int sprint_hex(CHAR16* buf, uint64_t n) {
    static const CHAR16* chr = (CHAR16*)L"0123456789abcdef";

    CHAR16 strbuf[U64_MAX_HEX_DIGITS + 1];
    memset(strbuf, 0, sizeof(strbuf));
    strbuf[0] = L'0';
    strbuf[1] = L'x';

    for (int i = 0; i < U64_MAX_HEX_DIGITS - 2; i++) {
        strbuf[i+2] = chr[n >> (4*(15-i)) & 0xf];
    }

    sputs(buf, strbuf);
    return strlen(strbuf);
}

int sprint_decimal(CHAR16* buf, int64_t n) {
    CHAR16 strbuf[U64_MAX_DECIMAL_DIGITS + 1];
    memset(strbuf, 0, sizeof(strbuf));

    uint8_t is_negative = (n < 0);
    int64_t magnitude = is_negative ? -n : n;

    uint8_t idx = U64_MAX_DECIMAL_DIGITS - 1;
    do {
        strbuf[idx] = L'0' + magnitude % 10;
        magnitude /= 10;
        idx--;
    } while (magnitude);

    if (is_negative) {
        strbuf[idx] = L'-';
        idx--;
    }

    sputs(buf, strbuf + idx + 1);
    return strlen(strbuf + idx + 1);
}

int sprintf(CHAR16* buf, const CHAR16* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    return vsprintf(buf, fmt, args);
}

int vsprintf(CHAR16* buf, const CHAR16* fmt, va_list args) {
    if (fmt == NULL) return 0;

    int len = 0;
    for (int i = 0; fmt[i] != L'\0'; i++) {
        if (fmt[i] != L'%') {
            len += sputc(buf + len, fmt[i]);
            continue;
        }

        switch (fmt[i + 1]) {
            case L'd': len += sprint_decimal(buf + len, va_arg(args, int64_t)); break;
            case L'x': len += sprint_hex(buf + len, va_arg(args, uint64_t)); break;
            case L's': len += sputs(buf + len, va_arg(args, const CHAR16*)); break;
        }
        i++;
    }

    va_end(args);

    return len;
}
