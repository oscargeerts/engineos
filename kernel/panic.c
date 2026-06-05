#include <stdint.h>

#include "panic.h"

#include "debug.h"
#include "kernel.h"
#include "print.h"

#include "../arch/x86/vmm.h"

__attribute__((noreturn)) void panic(const char* msg) {
    static gp_regs_t gp_regs;

    FOR_ALL_GP_REGS(MOV_REG_TO_STRUCT_MEMBER);

    kernel_log("SYSTEM: Kernel panic.  %s", msg);

    FOR_ALL_GP_REGS(PRINT_REG_STRUCT_MEMBER);

    debug_backtrace(&gp_regs);

    die();
}
