#include <stdint.h>
#include <stdarg.h>

#include "debug.h"
#include "print.h"

#include "../arch/x86/io.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

void debug_log_printf(const char* fmt, ...) {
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

#if QEMU
    for (int i = 0; buf[i]; i++) {
        outb(QEMU_STDOUT_PORT, buf[i]);
    }
    kp_puts(buf);
#else
    kp_puts(buf);
#endif
}

void debug_backtrace(gp_regs_t* gp_regs) {
    stack_frame_t* curr = (void*)gp_regs->rbp;

    kernel_log("SYSTEM: Performing backtrace...");
    for (size_t d = 1; (uint64_t)curr->next > VMM_KERNEL_BASE_ADDR; d++) {
        kernel_log("Frame %d: %x", d, curr->return_addr);
        curr = curr->next;
    }
}
