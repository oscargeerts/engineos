#include <stdint.h>
#include <stdarg.h>

#include "debug.h"
#include "print.h"

#include "../arch/x86/io.h"
#include "../arch/x86/time.h"

static uint16_t* vram = (uint16_t*)0xb8000;
static uint16_t* curr_pos = (uint16_t*)0xb8000;

void vga_set_position(uint8_t x, uint8_t y) {
    curr_pos = vram + y*VGA_COLS + x;
}

void vga_clear() {
    __asm__ volatile(
        "push rdi\n\t"

        // memset(vram, 0, 2*VGA_COLS*VGA_ROWS);
        "xor eax, eax\n\t"
        "mov edi, 0xb8000\n\t"
        "mov ecx, 0x1e4\n\t"
        "rep stosq\n\t"

        "pop rdi;"
    );
}

void vga_scroll() {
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

void vga_newline() {
    uint8_t y_pos = (curr_pos - vram) / VGA_COLS;

    if (y_pos == VGA_ROWS-1) {
        vga_scroll();
        vga_set_position(0, y_pos);
        return;
    }

    vga_set_position(0, y_pos+1);
}

void vga_putc_at_pos(char chr, int x, int y) {
    vram[VGA_COLS * y + x] = VGA_COLOUR << 8 | chr;
}

void vga_puts(char* str) {
    for (int i = 0; str[i]; i++) {
        if (str[i] == '\n') {
            vga_newline();
            continue;
        }

        if (curr_pos == VGA_VRAM_END) {
            vga_scroll();
            vga_set_position(0, VGA_ROWS-1);
        }

        *curr_pos = VGA_COLOUR << 8 | str[i];
        curr_pos++;
    }
}

void lprintf(const char* fmt, ...) {
    if (*fmt == '\0') return;

    va_list args;
    va_start(args, fmt);

    char buf[MAX_PRINTF_LEN] = {0};
    
    uint64_t time = system_clock_ms;
    uint64_t seconds = time / 1000;
    char ms_str[4] = {(time / 100 % 10) + '0', (time / 10 % 10) + '0', time % 10 + '0', '\0'};

    int len = sprintf(buf, "[%d.%s] ", seconds, ms_str);
    len += vsprintf(buf + len, fmt, args);
    buf[len] = '\n';

#if DEBUG
    vga_puts(buf);
#endif
#if QEMU
    for (int i = 0; buf[i]; i++) {
        outb(QEMU_STDOUT_PORT, buf[i]);
    }
#endif
}
