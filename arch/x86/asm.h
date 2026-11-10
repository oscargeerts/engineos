#pragma once

#include <stddef.h>
#include <stdint.h>

#include "gdt.h"
#include "registers.h"
#include "vmm.h"

#include "../../kernel/proc.h"

#define MONITOR_ALIGNMENT 0x40

#define fence() __asm__ volatile("" ::: "memory")

#define disable_interrupts() __asm__ volatile("cli");
#define enable_interrupts() __asm__ volatile("sti");
#define pause() __asm__ volatile("pause" ::: "memory")
#define sleep() __asm__ volatile("sti; hlt; nop"); // nop present so idle threads appear sleeping to GDB

#define save_stack(ptr) __asm__ volatile("mov %0, rsp" : "=r"(ptr) :: "memory")
#define set_stack(ptr) __asm__ volatile("mov rsp, %0; mov rbp, %0" :: "r"(ptr) : "memory")

#define cpuid(leaf, subleaf, reg) ({ \
    uint32_t eax = leaf, ebx = subleaf, ecx = 0, edx = 0; \
    cpuid_raw(&eax, &ebx, &ecx, &edx); \
    reg; \
})

#define get_reg(reg) ({ \
    uint64_t val; \
    __asm__ volatile("mov %0, " #reg : "=r"(val)); \
    val; \
})

#define set_reg(reg, val) do { \
    __asm__ volatile("mov " #reg ", %0" :: "r"(val)); \
} while (0);

typedef union {
    uint64_t raw;
    struct {
        uint64_t substate:4;
        uint64_t state:4;
    };
} sleep_state_t;

static inline void outb(uint16_t port, uint8_t data) {
    __asm__ volatile("out dx, al" :: "d"(port), "a"(data));
}

static inline void outw(uint16_t port, uint16_t data) {
    __asm__ volatile("out dx, ax" :: "d"(port), "a"(data));
}

static inline void outd(uint16_t port, uint32_t data) {
    __asm__ volatile("out dx, eax" :: "d"(port), "a"(data));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile("in al, dx" : "=a"(ret) : "d"(port));
    return ret;
}

static inline uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ volatile("in ax, dx" : "=a"(ret) : "d"(port));
    return ret;
}

static inline uint32_t ind(uint16_t port) {
    uint32_t ret;
    __asm__ volatile("in eax, dx" : "=a"(ret) : "d"(port));
    return ret;
}

static inline size_t get_MSR(uint32_t msr) {
    size_t hi, lo;
    __asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return hi << 32 | lo;
}

static inline void set_MSR(uint32_t msr, size_t val) {
    uint32_t hi = val >> 32;
    uint32_t lo = val & 0xffffffff;
    __asm__ volatile("wrmsr" :: "a"(lo), "d"(hi), "c"(msr));
}

static inline size_t get_XCR(uint32_t xcr) {
    size_t hi, lo;
    __asm__ volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(xcr));
    return hi << 32 | lo;
}

static inline void set_XCR(uint32_t xcr, size_t val) {
    uint32_t hi = val >> 32;
    uint32_t lo = val & 0xffffffff;
    __asm__ volatile("xsetbv" :: "a"(lo), "d"(hi), "c"(xcr));
}

static inline size_t TSC_read() {
    size_t hi, lo;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return hi << 32 | lo;
}

static inline int cpuid_raw(uint32_t* restrict eax, uint32_t* restrict ebx, uint32_t* restrict ecx, uint32_t* restrict edx) {
    __asm__ volatile(
        "cpuid"
        : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
        : "a"(*eax), "b"(*ebx), "c"(*ecx), "d"(*edx)
    );

    // Query failed if all registers are set to zero
    return (*eax || *ebx || *ecx || *edx);
}

static inline void set_gdt(gdtr_t gdtr) {
    __asm__ volatile("lgdt %0" :: "m"(gdtr));
}

static inline gdtr_t get_gdt() {
    gdtr_t ret;
    __asm__ volatile("sgdt %0" : "=m"(ret));
    return ret;
}

static inline void set_idt(idtr_t idtr) {
    __asm__ volatile("lidt %0" :: "m"(idtr));
}

static inline idtr_t get_idt() {
    idtr_t ret;
    __asm__ volatile("sidt %0" : "=m"(ret));
    return ret;
}

static inline void set_tss(uint16_t tss_segment) {
    __asm__ volatile("ltr %w0" :: "m"(tss_segment));
}

static inline uint16_t get_tss() {
    uint16_t ret;
    __asm__ volatile("str %w0" : "=m"(ret));
    return ret;
}

static inline void write_fs_base(vaddr_t val) {
    __asm__ volatile("wrfsbase %0" :: "r"(val));
}

static inline void write_gs_base(vaddr_t val) {
    __asm__ volatile("wrgsbase %0" :: "r"(val));
}

static inline void write_kernel_gs_base(vaddr_t val) {
    __asm__ volatile(
        "swapgs;"
        "wrgsbase %0;"
        "swapgs;"
        :: "r"(val)
    );
}

static inline void xsaves(vaddr_t buf) {
    __asm__ volatile("xsaves [%0]" :: "r"(buf), "a"(-1ul), "d"(-1ul) : "memory");
}

static inline void xrstors(vaddr_t buf) {
    __asm__ volatile("xrstors [%0]" :: "r"(buf), "a"(-1ul), "d"(-1ul) : "memory");
}

static inline void monitor(vaddr_t wakeup_addr) {
    __asm__ volatile("monitor %0, %1, %2" :: "a"(wakeup_addr), "c"(0), "d"(0));
}

static inline void mwait(sleep_state_t sleep_state) {
    __asm__ volatile("mwait" :: "a"(sleep_state), "c"(0));
}

static inline void cpu_save_state(pcb_t* pcb) {
    for_all_callee_saved_regs(push_gp_reg);
    push_flags();
    save_stack(pcb->rsp);
    xsaves(pcb->xsaves_buf);
}

static inline void cpu_load_state(pcb_t* pcb) {
    xrstors(pcb->xsaves_buf);
    set_stack(pcb->rsp);
    pop_flags();
    for_all_callee_saved_regs(pop_gp_reg);
}

static inline uint64_t kvm_vmcall(uint64_t rax, uint64_t rbx, uint64_t rcx, uint64_t rdx, uint64_t rsi) {
    __asm__ volatile(
        "vmcall"
        : "=a"(rax)
        : "a"(rax), "b"(rbx), "c"(rcx), "d"(rdx), "S"(rsi)
        : "memory"
    );
    return rax;
}
