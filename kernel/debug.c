#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>

#include "debug.h"
#include "kernel.h"
#include "macros.h"
#include "memory.h"
#include "print.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/apic.h"
#include "../arch/x86/registers.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

static void debug_log_header();
static void debug_log_output(char chr);

#if QEMU
static __attribute__((noinit)) char debug_log_buf[PAGE_SIZE_2MB];
static size_t debug_log_buf_idx = 0;
#endif

void debug_log_printf(const char* fmt, ...) {
    static char buf[MAX_KERNEL_PRINTF_LEN * 16] = {};

    va_list args;
    va_start(args, fmt);

    char* thread_buf = buf + MAX_KERNEL_PRINTF_LEN * lapic_id();
    int len = vsprintf(thread_buf, fmt, args);

    thread_locked (__ATOMIC_RELAXED) {
        debug_log_header();
        for (int i = 0; i < len; i++) {
            debug_log_output(thread_buf[i]);
            if (thread_buf[i] == '\n') debug_log_header();
        }
        debug_log_output('\n');
    }
}

static void debug_log_header() {
    uint64_t time = system_clock_ms();
    uint64_t seconds = time / 1000;
    char ms_str[4] = {(time / 100 % 10) + '0', (time / 10 % 10) + '0', time % 10 + '0', '\0'};

    char buf[32] = {};
    sprintf(buf, "[T%d][%d.%s] ", lapic_id(), seconds, ms_str);

    for (int i = 0; buf[i]; i++) {
        debug_log_output(buf[i]);
    }
}

static void debug_log_output(char chr) {
#if QEMU
    debug_log_buf[debug_log_buf_idx++] = chr;
#else
    kp_putc(chr);
#endif
}

void debug_log_flush() {
#if QEMU
    thread_locked (__ATOMIC_RELAXED) {
        char* boot_log = get_vaddr_kernel((paddr_t)boot_info.bootloader_log);
        for (size_t i = 0; boot_log[i]; i++) {
            outb(QEMU_STDOUT_PORT, boot_log[i]);
        }

        for (size_t i = 0; i < debug_log_buf_idx; i++) {
            outb(QEMU_STDOUT_PORT, debug_log_buf[i]);
        }
    }
#endif
}

void debug_log_registers(gp_regs_t* gp_regs) {
    debug_log_printf("DEBUG: Register contents:" for_all_gp_regs(gp_reg_fmt) for_all_gp_regs(gp_reg_arg));
}

void debug_backtrace(gp_regs_t* gp_regs) {
    stack_frame_t* curr = (void*)gp_regs->rbp;

    debug_log_printf("DEBUG: Performing backtrace...");
    for (size_t d = 1; curr != NULL && curr->return_addr != NULL; d++) {
        debug_log_printf("Frame %d: %x", d, curr->return_addr);
        curr = curr->next;
    }
}
