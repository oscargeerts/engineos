#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "print.h"
#include "debug.h"
#include "display.h"
#include "memory.h"
#include "tty.h"

#include "../arch/x86/cpu_info.h"
#include "../arch/x86/locks.h"
#include "../arch/x86/time.h"

static void kp_newline();
static void kp_carriage_return();
static void kp_backspace();

static int sprint_hex(char* buf, uint64_t n);
static int sprint_decimal(char* buf, uint64_t n);
static int sprint_time(char* buf, size_t clock, size_t conversion);

static uint32_t kp_curr_x_pos = 0;
static uint32_t kp_curr_y_pos = 0;

void kp_set_pos(uint32_t x, uint32_t y) {
    kp_curr_x_pos = x;
    kp_curr_y_pos = y;
}

uint64_t kp_get_curr_idx() {
    return kp_curr_y_pos*tty_mode.cols + kp_curr_x_pos;
}

static void kp_newline() {
    kp_curr_x_pos = 0;

    if (kp_curr_y_pos == tty_mode.rows - 1) tty_scroll();
    else kp_curr_y_pos++;
}

static void kp_carriage_return() {
    kp_curr_x_pos = 0;
}

static void kp_backspace() {
    if (kp_curr_x_pos == 0) return;

    kp_curr_x_pos--;
    tty_putc_at_pos(' ', kp_curr_x_pos, kp_curr_y_pos);
}

void kp_putc(const char chr) {
    switch (chr) {
    case '\n': {kp_newline(); return;}
    case '\t': return;
    case '\r': {kp_carriage_return(); return;}
    case '\b': {kp_backspace(); return;}
    default:
        tty_putc_at_pos(chr, kp_curr_x_pos++, kp_curr_y_pos);

        if (kp_curr_x_pos == tty_mode.cols) kp_newline();
    }
}

int kp_puts(const char* str) {
    if (str == NULL) return 0;

    int i = 0;
    for (; str[i]; i++) kp_putc(str[i]);

    return i;
}

int kp_printf(const char* fmt, ...) {
    static char buf[MAX_KERNEL_PRINTF_LEN];

    va_list args;
    va_start(args, fmt);

    int len;
    thread_locked {
        len = vsprintf(buf, fmt, args);
        kp_puts(buf);
    }

    va_end(args);
    return len;
}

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
    while (div * 10 <= magnitude) div *= 10;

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

int sprintf(char* buf, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    int len = vsprintf(buf, fmt, args);

    va_end(args);
    return len;
}

int vsprintf(char* buf, const char* fmt, va_list args) {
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

    buf[len] = '\0';

    return len;
}
