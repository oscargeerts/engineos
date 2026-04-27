#include <stdint.h>
#include <stdarg.h>

#include "debug.h"
#include "print.h"

#include "../arch/x86/io.h"
#include "../arch/x86/time.h"

static void vga_set_position(uint8_t x, uint8_t y);
static void vga_scroll();
static void vga_newline();
static void vga_puts(char* str);

static uint16_t* curr_pos = VGA_VRAM;

static void vga_set_position(uint8_t x, uint8_t y) {
    curr_pos = VGA_VRAM + y*VGA_COLS + x;
}

void vga_update_cursor(int x, int y) {
	uint16_t pos = y * VGA_COLS + x;

	outb(VGA_INDEX_PORT, VGA_CURSOR_POS_LOW);
	outb(VGA_DATA_PORT, pos & 0xff);
	outb(VGA_INDEX_PORT, VGA_CURSOR_POS_HIGH);
	outb(VGA_DATA_PORT, pos >> 8);
}

void vga_clear() {
    // A "rep stos" including the cursor position irreversibly disables it;
    // move cursor to (0, 0) and don't include the first bytes in the clear.
    vga_update_cursor(0, 0);

    __asm__ volatile(
        "push rdi\n\t"

        // memset(VGA_VRAM + 4, 0, 2*(VGA_COLS*VGA_ROWS - 1));
        "xor eax, eax\n\t"
        "mov rdi, %0\n\t"
        "mov ecx, 0x1e3\n\t"
        "rep stosq\n\t"

        "pop rdi;"
        :
        : "i"(VGA_VRAM + 4)
    );
}

static void vga_scroll() {
    __asm__ volatile(
        "push rdi; push rsi\n\t"

        // memmove(VGA_VRAM, VGA_VRAM + VGA_COLS, 2*(VGA_ROWS-1)*VGA_COLS);
        "mov rdi, %0\n\t"
        "mov rsi, %1\n\t"
        "mov ecx, 0x1e0\n\t"
        "rep movsq\n\t"

        // memset(VGA_VRAM + (VGA_ROWS-1)*VGA_COLS, 0, 2*VGA_COLS);
        "xor eax, eax\n\t"
        "mov ecx, 0x14\n\t"
        "rep stosq\n\t"

        "pop rsi; pop rdi;"
        :
        : "i"(VGA_VRAM), "i"(VGA_VRAM + VGA_COLS)
    );
}

static void vga_newline() {
    uint8_t y_pos = (curr_pos - VGA_VRAM) / VGA_COLS;

    if (y_pos == VGA_ROWS-1) {
        vga_scroll();
        vga_set_position(0, y_pos);
        return;
    }

    vga_set_position(0, y_pos+1);
}

void vga_putc_at_pos(char chr, int x, int y) {
    VGA_VRAM[VGA_COLS * y + x] = VGA_COLOUR << 8 | chr;
}

static void vga_puts(char* str) {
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

    int len = 0;
#if QEMU
    uint64_t time = system_clock_ms;
    uint64_t seconds = time / 1000;
    char ms_str[4] = {(time / 100 % 10) + '0', (time / 10 % 10) + '0', time % 10 + '0', '\0'};

    len += sprintf(buf, "[%d.%s] ", seconds, ms_str);
#endif
    len += vsprintf(buf + len, fmt, args);
    buf[len] = '\n';

#if QEMU
    for (int i = 0; buf[i]; i++) {
        outb(QEMU_STDOUT_PORT, buf[i]);
    }
#else
    vga_puts(buf);
#endif
}
