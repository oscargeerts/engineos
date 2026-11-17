#pragma once

#include <stddef.h>

#include "../arch/x86/registers.h"

#define QEMU_DEBUGCON_PORT 0xe9

typedef struct stack_frame stack_frame_t;
struct stack_frame {
    stack_frame_t* next;
    void* return_addr;
};

void debug_log_printf(const char* fmt, ...);
void debug_log_flush();
void debug_log_registers(gp_regs_t* gp_regs);
void debug_backtrace(gp_regs_t* gp_regs);
