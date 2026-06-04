#include <stdint.h>

#include "panic.h"

#include "debug.h"
#include "kernel.h"
#include "print.h"

#define MOV_REG_TO_STRUCT_MEMBER(reg, ...) __asm__ volatile("mov %0, "#reg : "=m"(gp_regs.reg));
#define PRINT_REG_STRUCT_MEMBER(reg, ...) kernel_log(#reg": %x", gp_regs.reg);

__attribute__((noreturn)) void panic(const char* msg) {
    gp_regs_t gp_regs;
    
    FOR_ALL_GP_REGS(MOV_REG_TO_STRUCT_MEMBER);

    kernel_log("Kernel panic.  %s", msg);

    FOR_ALL_GP_REGS(PRINT_REG_STRUCT_MEMBER);

    die();
}
