#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>

#include "debug.h"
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

void debug_log_printf(const char* fmt, ...) {
    if (*fmt == '\0') return;

    va_list args, args_copy;
    va_start(args, fmt);

    thread_locked(__ATOMIC_RELAXED) {
        char buf[MAX_KERNEL_PRINTF_LEN];
        memset(buf, 0, sizeof(buf));

        va_copy(args_copy, args);
        int len = 0;
        len += vsprintf(buf + len, fmt, args_copy);

        debug_log_header();
        for (int i = 0; buf[i]; i++) {
            debug_log_output(buf[i]);
            if (buf[i] == '\n') debug_log_header();
        }
        debug_log_output('\n');
    }

    va_end(args);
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
    outb(QEMU_STDOUT_PORT, chr);
#else
    kp_putc(chr);
#endif
}

void debug_log_registers(gp_regs_t* gp_regs) {
    debug_log_printf("DEBUG: Register contents:" FOR_ALL_GP_REGS(GP_REG_FMT) FOR_ALL_GP_REGS(GP_REG_ARG));
    (void)gp_regs;
}

void debug_backtrace(gp_regs_t* gp_regs) {
    stack_frame_t* curr = (void*)gp_regs->rbp;

    debug_log_printf("DEBUG: Performing backtrace...");
    for (size_t d = 1; (uint64_t)curr->next > VMM_KERNEL_BASE_ADDR; d++) {
        debug_log_printf("Frame %d: %x", d, curr->return_addr);
        curr = curr->next;
    }
}
