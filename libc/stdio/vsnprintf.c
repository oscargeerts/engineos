#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <stdio.h>
#include <string.h>

#define BASE_MIN 2
#define BASE_MAX 36

int sputc(char* buf, const char chr) {
    *buf = chr;
    return 1;
}

int sputs(char* buf, const char* str) {
    strcpy(buf, str);
    return strlen(str);
}

static int ltostr(char* buf, long n, size_t base, size_t min, size_t max, char pad) {
    if (base != 0 && (base < BASE_MIN || base > BASE_MAX)) return 0;

    static const char* ctable = "0123456789abcdefghijklmnopqrstuvwxyz";

    if (n == 0) {
        int len = min ? min : 1;
        for (int i = 0; i < len; i++) {
            sputs(buf + i, "0");
        }
        return len;
    }
    long sign = (n < 0 && base == 10) ? -1 : 1;

    char strbuf[8*sizeof(long) + 1] = {};
    size_t i;
    for (i = 8*sizeof(long) - 1; n != 0; i--) {
        strbuf[i] = ctable[n % base];
        n /= base;
    }

    if (sign == -1) {
        strbuf[i] = '-';
        i--;
    }

    while (strlen(strbuf + i + 1) < min) {
        strbuf[i] = pad;
        i--;
    }
    while (strlen(strbuf + i + 1) > max) {
        i++;
    }

    return sputs(buf, strbuf + i + 1);
}

static int itostr(char* buf, int n, size_t base, size_t min, size_t max, char pad) {
    if (base != 0 && (base < BASE_MIN || base > BASE_MAX)) return 0;

    static const char* ctable = "0123456789abcdefghijklmnopqrstuvwxyz";

    if (n == 0) {
        int len = min ? min : 1;
        for (int i = 0; i < len; i++) {
            sputs(buf + i, "0");
        }
        return len;
    }
    int sign = (n < 0 && base == 10) ? -1 : 1;

    char strbuf[8*sizeof(int) + 1] = {};
    size_t i;
    for (i = 8*sizeof(int) - 1; n != 0; i--) {
        strbuf[i] = ctable[n % base];
        n /= base;
    }

    if (sign == -1) {
        strbuf[i] = '-';
        i--;
    }

    while (strlen(strbuf + i + 1) < min) {
        strbuf[i] = pad;
        i--;
    }
    while (strlen(strbuf + i + 1) > max) {
        i++;
    }

    return sputs(buf, strbuf + i + 1);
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
                    case 'd': case 'i': len += ltostr(str + len, va_arg(ap, long), 10, 0, SIZE_MAX, '\0'); break;
                    case 'x': len += ltostr(str + len, va_arg(ap, size_t), 16, 0, SIZE_MAX, '\0'); break;
                }
                i++;
                break;
            case '.' :
                switch (format[i + 3]) {
                    case 'd': case 'i': len += itostr(str + len, va_arg(ap, int), 10, format[i+2] - '0', SIZE_MAX, '0'); break;
                    case 'x': len += itostr(str + len, va_arg(ap, unsigned int), 16, format[i+2] - '0', SIZE_MAX, '0'); break;
                }
                i += 2;
                break;
            case 'd': case 'i': len += itostr(str + len, va_arg(ap, int), 10, 0, SIZE_MAX, '\0'); break;
            case 'x': len += itostr(str + len, va_arg(ap, unsigned int), 16, 0, SIZE_MAX, '\0'); break;
            case 'p': len += ltostr(str + len, va_arg(ap, size_t), 16, 0, SIZE_MAX, '\0'); break;
            case 's': len += sputs(str + len, va_arg(ap, const char*)); break;
            case '%': len += sputc(str + len, '%');
        }
        i++;
    }

    return len;
}
