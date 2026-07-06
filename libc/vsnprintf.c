#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <stdio.h>
#include <string.h>

int sputc(char* buf, const char chr) {
    *buf = chr;
    return 1;
}

int sputs(char* buf, const char* str) {
    strcpy(buf, str);
    return strlen(str);
}

static int sprint_hex(char* buf, uint64_t n) {
    static const char* chr = "0123456789abcdef";

    char strbuf[U64_MAX_HEX_DIGITS + 1] = {};
    strbuf[0] = '0';
    strbuf[1] = 'x';

    for (int i = 0; i < U64_MAX_HEX_DIGITS - 2; i++) {
        strbuf[i+2] = chr[n >> (4*(15-i)) & 0xf];
    }

    sputs(buf, strbuf);
    return strlen(strbuf);
}

static int sprint_decimal(char* buf, uint64_t n) {
    char strbuf[U64_MAX_DECIMAL_DIGITS + 1] = {};

    uint8_t is_negative = ((int64_t)n < 0);
    uint64_t magnitude = is_negative ? (uint64_t)-n : (uint64_t)n;

    uint8_t idx = U64_MAX_DECIMAL_DIGITS - 1;
    do {
        strbuf[idx] = '0' + magnitude % 10;
        magnitude /= 10;
        idx--;
    } while (magnitude);

    if (is_negative) strbuf[idx] = '-';

    sputs(buf, strbuf + idx + 1);
    return strlen(strbuf + idx + 1);
}

int vsnprintf(char* str, size_t size, const char* format, va_list ap) {
    size_t len = 0;

    for (int i = 0; format[i]; i++) {
        if (len >= size) break;
        if (format[i] != '%') {
            len += sputc(str + len, format[i]);
            continue;
        }

        switch (format[i + 1]) {
            case 'l':
                switch (format[i + 2]) {
                    case 'd': len += sprint_decimal(str + len, va_arg(ap, int64_t)); break;
                    case 'x': len += sprint_hex(str + len, va_arg(ap, uint64_t)); break;
                }
                i++;
                break;
            case 's': len += sputs(str + len, va_arg(ap, const char*)); break;
            case '%': len += sputc(str + len, '%');
        }
        i++;
    }

    return len;
}
