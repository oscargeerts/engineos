#include <stdint.h>
#include <stdarg.h>

#include "panic.h"
#include "debug.h"
#include "kernel.h"
#include "macros.h"
#include "print.h"

#include "../arch/x86/apic.h"

bool panic_active = false;

__attribute__((noreturn)) void panic(const char* fmt, ...) {
    static __attribute__((noinit)) char print_buf[MAX_KERNEL_PRINTF_LEN];

    va_list args;
    va_start(args, fmt);

    gp_regs_t gp_regs;
    for_all_gp_regs(mov_gp_reg_to_struct_member);

    x2apic_broadcast_ipi(AP_DIE_VECTOR, DEST_ALL_NON_SELF);

    panic_active = true;

    debug_log_printf("SYSTEM: Kernel panic.\n");

    int len = vsprintf(print_buf, fmt, args);
    sputc(print_buf + len, '\n');
    debug_log_printf(print_buf);

    debug_log_registers(&gp_regs);
    debug_backtrace(&gp_regs);

    shutdown();
}
