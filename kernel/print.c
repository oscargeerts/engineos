#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "print.h"
#include "debug.h"
#include "display.h"
#include "memory.h"
#include "tty.h"

#include "../arch/x86/time.h"

static void kp_newline();
static void kp_carriage_return();
static void kp_backspace();

static int sprint_hex(char* buf, uint64_t n);
static int sprint_decimal(char* buf, uint64_t n);

static uint32_t kp_curr_x_pos = 0;
static uint32_t kp_curr_y_pos = 0;

void kp_set_pos(uint32_t x, uint32_t y) {
    kp_curr_x_pos = x;
    kp_curr_y_pos = y;
}

uint64_t kp_get_curr_idx() {
    return kp_curr_y_pos*tty.mode->cols + kp_curr_x_pos;
}

static void kp_newline() {
    kp_curr_x_pos = 0;

    if (kp_curr_y_pos == tty.mode->rows - 1) tty.scroll(&tty, framebuffer);
    else kp_curr_y_pos++;
}

static void kp_carriage_return() {
    kp_curr_x_pos = 0;
}

static void kp_backspace() {
    if (kp_curr_x_pos == 0) return;

    kp_curr_x_pos--;
    tty.putc_at_pos(&tty, framebuffer, ' ', kp_curr_x_pos, kp_curr_y_pos);
}

void kp_putc(const char chr) {
    switch (chr) {
    case '\n': {kp_newline(); return;}
    case '\t': return;
    case '\r': {kp_carriage_return(); return;}
    case '\b': {kp_backspace(); return;}
    default:
        tty.putc_at_pos(&tty, framebuffer, chr, kp_curr_x_pos++, kp_curr_y_pos);

        if (kp_curr_x_pos == tty.mode->cols) kp_newline();
    }
}

int kp_puts(const char* str) {
    if (str == NULL) return 0;

    int i = 0;
    for (; str[i]; i++) kp_putc(str[i]);

    return i;
}

int kp_printf(const char* fmt, ...) {
    static thread_local char buf[MAX_KERNEL_PRINTF_LEN];

    va_list args;
    va_start(args, fmt);

    int len = vsprintf(buf, fmt, args);

    kp_puts(buf);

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
    static thread_local char strbuf[U64_MAX_HEX_DIGITS + 1];

    strbuf[0] = '0';
    strbuf[1] = 'x';

    for (int i = 0; i < U64_MAX_HEX_DIGITS - 2; i++) {
        strbuf[i+2] = chr[n >> (4*(15-i)) & 0xf];
    }

    sputs(buf, strbuf);
    return strlen(strbuf);
}

static int sprint_decimal(char* buf, uint64_t n) {
    static thread_local char strbuf[U64_MAX_DECIMAL_DIGITS + 1];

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

static int sprint_time(char* buf, size_t clock, size_t conversion) {
    uint64_t seconds = clock / conversion;
    char decimals_str[32] = {};

    size_t div = conversion / 10;
    for (int i = 0; div; div /= 10, i++) {
        decimals_str[i] = (clock / div % 10) + '0';
    }

    int len = sprint_decimal(buf, seconds);
    len += sputc(buf + len, '.');
    len += sputs(buf + len, decimals_str);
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

    return len;
}
