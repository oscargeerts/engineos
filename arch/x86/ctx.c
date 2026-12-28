#include <stddef.h>

#include "ctx.h"
#include "asm.h"
#include "cpu_info.h"

#include "../../kernel/proc.h"

void __attribute__((naked)) ctx_switch(tcb_t*, tcb_t*) {
    __asm__ volatile(
        "cli;"

        "push rbx;"
        "push rbp;"
        "push r12;"
        "push r13;"
        "push r14;"
        "push r15;"
        "mov [rdi + %0], rsp;"

        "mov rax, -1;"
        "mov rdx, -1;"
        "mov rcx, qword [rdi + %1];"
        "xsaves [rcx];"

        "mov rcx, [rsi + %0];"
        "mov [gs:%2], rcx;"

        "mov rax, -1;"
        "mov rdx, -1;"
        "mov rcx, qword [rsi + %1];"
        "xsaves [rcx];"

        "mov rsp, [rsi + %0];"
        "pop r15;"
        "pop r14;"
        "pop r13;"
        "pop r12;"
        "pop rbp;"
        "pop rbx;"

        "sti;"
        "ret;"
        :: "i"(offsetof(tcb_t, rsp)), "i"(offsetof(tcb_t, xsaves_buf) - 8), "i"(offsetof(cpu_info_t, kernel_rsp))
    );
}
