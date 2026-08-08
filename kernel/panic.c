#include <stdint.h>
#include <stdarg.h>

#include "panic.h"

#include "debug.h"
#include "kernel.h"
#include "macros.h"
#include "print.h"

__attribute__((noreturn)) void panic(const char* fmt, ...) {
    static char print_buf[MAX_KERNEL_PRINTF_LEN];

    static gp_regs_t gp_regs;
    FOR_ALL_GP_REGS(MOV_GP_REG_TO_STRUCT_MEMBER);

    va_list args;
    va_start(args, fmt);
    int len = sputs(print_buf, "SYSTEM: Kernel panic.\n");
    vsprintf(print_buf + len, fmt, args);
    debug_log_printf(print_buf);

    debug_log_registers(&gp_regs);
    debug_backtrace(&gp_regs);

    die();
}
