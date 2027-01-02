#pragma once

#include <stddef.h>
#include <stdint.h>

#include "gdt.h"
#include "vmm.h"

#define CACHE_LINE_SIZE 0x40

#define MONITOR_ALIGNMENT 0x40

#define fence() __asm__ volatile("" ::: "memory")
#define lfence() __asm__ volatile("lfence" ::: "memory")
#define mfence() __asm__ volatile("mfence" ::: "memory")
#define sfence() __asm__ volatile("sfence" ::: "memory")

#define pushf() __asm__ volatile("pushf" ::: "memory")
#define popf() __asm__ volatile("popf" ::: "memory", "cc")

#define sti() __asm__ volatile("sti" ::: "memory");
#define cli() __asm__ volatile("cli" ::: "memory");
#define std() __asm__ volatile("std" ::: "memory");
#define cld() __asm__ volatile("cld" ::: "memory");
#define stac() __asm__ volatile("stac" ::: "memory");
#define clac() __asm__ volatile("clac" ::: "memory");

#define swapgs() __asm__ volatile("swapgs" ::: "memory");

#define wbinvd() __asm__ volatile("wbinvd" ::: "memory");

#define pause() __asm__ volatile("pause" ::: "memory")
#define hlt() __asm__ volatile("hlt; nop" ::: "memory"); // nop present so idle threads appear sleeping to GDB

#define save_stack(ptr) __asm__ volatile("mov %0, rsp" : "=r"(ptr) :: "memory")
#define set_stack(ptr) __asm__ volatile("mov rsp, %0; mov rbp, %0" :: "r"(ptr) : "memory")

#define cpuid(leaf, subleaf, reg) ({ \
    uint32_t eax = leaf, ebx = 0, ecx = subleaf, edx = 0; \
    cpuid_raw(&eax, &ebx, &ecx, &edx); \
    reg; \
})

#define get_reg(reg) ({ \
    uint64_t val; \
    __asm__ volatile("mov %0, " #reg : "=r"(val) :: "memory"); \
    val; \
})

#define set_reg(reg, val) do { \
    __asm__ volatile("mov " #reg ", %0" :: "r"(val) : "memory"); \
} while (0);

typedef union {
    uint64_t raw;
    struct {
        uint32_t eax;
        uint32_t edx;
    };
} eax_edx_t;

typedef union {
    uint64_t raw;
    struct {
        uint32_t substate:4;
        uint32_t state:4;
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

static inline size_t rdmsr(uint32_t msr) {
    eax_edx_t ret;
    __asm__ volatile("rdmsr" : "=a"(ret.eax), "=d"(ret.edx) : "c"(msr));
    return ret.raw;
}

static inline void wrmsr(uint32_t msr, size_t val) {
    __asm__ volatile("wrmsr" :: "a"(((eax_edx_t)val).eax), "d"(((eax_edx_t)val).edx), "c"(msr));
}

static inline size_t xgetbv(uint32_t xcr) {
    eax_edx_t ret;
    __asm__ volatile("xgetbv" : "=a"(ret.eax), "=d"(ret.edx) : "c"(xcr));
    return ret.raw;
}

static inline void xsetbv(uint32_t xcr, size_t val) {
    __asm__ volatile("xsetbv" :: "a"(((eax_edx_t)val).eax), "d"(((eax_edx_t)val).edx), "c"(xcr));
}

static inline size_t rdtsc() {
    eax_edx_t ret;
    __asm__ volatile("rdtsc" : "=a"(ret.eax), "=d"(ret.edx));
    return ret.raw;
}

static inline size_t rdpmc(size_t counter) {
    eax_edx_t ret;
    __asm__ volatile("rdpmc" : "=a"(ret.eax), "=d"(ret.edx) : "c"(counter));
    return ret.raw;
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

static inline void lgdt(gdtr_t gdtr) {
    __asm__ volatile("lgdt %0" :: "m"(gdtr));
}

static inline gdtr_t sgdt() {
    gdtr_t ret;
    __asm__ volatile("sgdt %0" : "=m"(ret));
    return ret;
}

static inline void lidt(idtr_t idtr) {
    __asm__ volatile("lidt %0" :: "m"(idtr));
}

static inline idtr_t sidt() {
    idtr_t ret;
    __asm__ volatile("sidt %0" : "=m"(ret));
    return ret;
}

static inline void ltr(uint16_t tss_segment) {
    __asm__ volatile("ltr %w0" :: "m"(tss_segment));
}

static inline uint16_t str() {
    uint16_t ret;
    __asm__ volatile("str %w0" : "=m"(ret));
    return ret;
}

static inline vaddr_t rdfsbase() {
    vaddr_t ret;
    __asm__ volatile("rdfsbase %0" : "=r"(ret));
    return ret;
}

static inline void wrfsbase(vaddr_t val) {
    __asm__ volatile("wrfsbase %0" :: "r"(val));
}

static inline vaddr_t rdgsbase() {
    vaddr_t ret;
    __asm__ volatile("rdgsbase %0" : "=r"(ret));
    return ret;
}

static inline void wrgsbase(vaddr_t val) {
    __asm__ volatile("wrgsbase %0" :: "r"(val));
}

static inline void wrgsbase_kernel(vaddr_t val) {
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

static inline uint64_t vmcall(uint64_t rax, uint64_t rbx, uint64_t rcx, uint64_t rdx, uint64_t rsi) {
    __asm__ volatile(
        "vmcall"
        : "=a"(rax)
        : "a"(rax), "b"(rbx), "c"(rcx), "d"(rdx), "S"(rsi)
        : "memory"
    );
    return rax;
}

static inline void movnti(uint32_t* dst, uint32_t val) {
    __asm__ volatile("movnti dword ptr [%0], %1" :: "D"(dst), "S"(val));
}

static inline void lock_bts(volatile uint64_t* addr, uint64_t bit) {
    __asm__ volatile("lock bts %0, %1" : "+m"(*addr) : "Ir"(bit));
}

static inline bool lock_cmpxchg(volatile uint64_t *ptr, uint64_t *expected, uint64_t val) {
    bool success;
    __asm__ volatile("lock cmpxchg %1, %3" : "=@ccz"(success), "+m"(*ptr), "+a"(*expected) : "r"(val) : "memory", "cc");
    return success;
}
