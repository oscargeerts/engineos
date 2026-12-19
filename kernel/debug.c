#include <stdbool.h>
#include <stdarg.h>

#include "debug.h"
#include "boot_info.h"
#include "config.h"
#include "macros.h"
#include "print.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/apic.h"
#include "../arch/x86/cpu_info.h"
#include "../arch/x86/registers.h"
#include "../arch/x86/time.h"

static void debug_log_header();
static void debug_log_output(char* str);

static bool is_valid_frame(stack_frame_t* frame);

static volatile bool log_lock = 0;

#if DEFERED_LOGGING
static __attribute__((noinit)) char debug_log_buf[PAGE_SIZE_2MB];
static size_t debug_log_buf_idx = 0;
#endif

void debug_log_printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

#if DEFERED_LOGGING
    thread_locked (log_lock, __ATOMIC_RELAXED) {
        debug_log_buf_idx += sprintf(debug_log_buf + debug_log_buf_idx, "[T%d][%tm] ", cpu_info->lapic_id, system_clock_us());
        debug_log_buf_idx += vsprintf(debug_log_buf + debug_log_buf_idx, fmt, args);
    }
#else
    thread_locked (__ATOMIC_RELAXED) {
        static char buf[MAX_KERNEL_PRINTF_LEN];
        vsprintf(buf, fmt, args);

        debug_log_header();
        debug_log_output(buf);
    }
#endif
}

static void debug_log_header() {
    static char buf[64];
    sprintf(buf, "[T%d][%tm] ", cpu_info->lapic_id, system_clock_us());
    debug_log_output(buf);
}

static void debug_log_output(char* str) {
    for (size_t i = 0; str[i]; i++) {
#if SERIAL_LOGGING
        outb(QEMU_DEBUGCON_PORT, str[i]);
#else
        kp_putc(str[i]);
#endif
    }
}

void debug_log_flush() {
#if DEFERED_LOGGING
    char* boot_log = get_vaddr_kernel((paddr_t)boot_info->bootloader_log);

    thread_locked (log_lock, __ATOMIC_RELAXED) {
        debug_log_output(boot_log);
        debug_log_output(debug_log_buf);
    }
#endif
}

void debug_log_registers(gp_regs_t* gp_regs) {
    debug_log_printf("DEBUG: Register contents:\n");
    for_all_gp_regs(log_reg);
}

static bool is_valid_frame(stack_frame_t* frame) {
    // Check if frame is valid virtual address (i.e. bits 48-63 match bit 47)
    if ((size_t)frame >> 47 != 0 && (size_t)frame >> 47 != 0x1ffff) return false;

    // Check if frame is mapped
    if (get_paddr(frame) == PADDR_INVALID) return false;
    if (get_paddr(frame->return_addr) == PADDR_INVALID) return false;

    return true;
}

void debug_backtrace(gp_regs_t* gp_regs) {
    stack_frame_t* curr = (void*)gp_regs->rbp;

    debug_log_printf("DEBUG: Performing backtrace...\n");
    for (size_t d = 1; is_valid_frame(curr); d++) {
        elf_sym_t symbol;
        char* name = elf_find_symbol_name(&symbol, boot_info->kernel, curr->return_addr);
        size_t offset = (size_t)curr->return_addr - symbol.value;

        debug_log_printf("Frame %d: %x (%s+%d)\n", d, curr->return_addr, name, offset);
        curr = curr->next;
    }
}
