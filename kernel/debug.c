#include <stdint.h>
#include <stdarg.h>

#include "debug.h"
#include "memory.h"
#include "print.h"

#include "../arch/x86/io.h"
#include "../arch/x86/time.h"

static uint16_t* vram = (uint16_t*)0xb8000;
static uint16_t* curr_pos = (uint16_t*)0xb8000;

uint16_t get_position() {
    uint16_t x = (curr_pos - vram) % VGA_COLS;
    uint16_t y = (curr_pos - vram) / VGA_COLS;

    return x << 8 | y;
}

void set_position(uint8_t x, uint8_t y) {
    curr_pos = vram + y*VGA_COLS + x;
}

void tscroll() {
    __asm__ volatile(
        "push rdi; push rsi\n\t"

        // memmove(vram, vram + VGA_COLS, 2*(VGA_ROWS-1)*VGA_COLS);
        "mov edi, 0xb8000\n\t"
        "mov esi, 0xb80a0\n\t"
        "mov ecx, 0x1e0\n\t"
        "rep movsq\n\t"

        // memset(vram + (VGA_ROWS-1)*VGA_COLS, 0, 2*VGA_COLS);
        "xor eax, eax\n\t"
        "mov ecx, 0x14\n\t"
        "rep stosq\n\t"

        "pop rsi; pop rdi;"
    );
}

void tnewline() {
    uint8_t y = get_position() & 0xff;

    if (y == VGA_ROWS-1) {
        tscroll();
        set_position(0, y);
        return;
    }

    set_position(0, y+1);
}

int tputs(char* str) {
    if (str == NULL) return 0;

    int i = 0;
    for (; str[i]; i++) {
        if (str[i] == '\n') {
            tnewline();
            continue;
        }
        *curr_pos = VGA_COLOUR << 8 | str[i];
        curr_pos++;
        if (get_position() == ((VGA_COLS-1)<<8|(VGA_ROWS-1))) {
            tscroll();
            set_position(0, VGA_ROWS-1);
        }
    }

    return i;
}

void lprintf(const char* fmt, ...) {
    if (*fmt == '\0') return;

    va_list args;
    va_start(args, fmt);

    char buf[MAX_PRINTF_LEN];
    memset(buf, 0, MAX_PRINTF_LEN);
    
    uint64_t time = system_clock_ms;
    uint64_t seconds = time / 1000;
    char ms_str[4] = {(time / 100 % 10) + '0', (time / 10 % 10) + '0', time % 10 + '0', '\0'};

    int len = sprintf(buf, "[%d.%s] ", seconds, ms_str);
    len += vsprintf(buf + len, fmt, args);
    buf[len] = '\n';

    tputs(buf);

#if QEMU
    for (int i = 0; buf[i]; i++) {
        outb(QEMU_STDOUT_PORT, buf[i]);
    }
#endif
}
