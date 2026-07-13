#include <stdarg.h>

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

int vsscanf(const char* restrict str, const char* restrict format, va_list ap) {
    int ret = 0;

    for (; *format; format++, str++) {
        while (isspace(*format)) {
            while (isspace(*str)) str++;
            format++;
        }

        if (*format == '%') {
            switch (*(format + 1)) {
                case 'd': *(va_arg(ap, long*)) = strtol(str, (char**)&str, 10);
                case 'x': *(va_arg(ap, long*)) = strtol(str, (char**)&str, 16);
                case 'o': *(va_arg(ap, long*)) = strtol(str, (char**)&str, 8);
                case 'i': *(va_arg(ap, long*)) = strtol(str, (char**)&str, 0);
            }
            ret++;
        }

        if (*format != *str) break;
    }

    return ret;
}
