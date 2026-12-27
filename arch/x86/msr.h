#pragma once

#include <stdint.h>

#define MSR_LAPIC_BASE 0x1b
#define MSR_IA32_PERFEVTSEL0 0x186
#define MSR_IA32_PERFEVTSEL1 0x187
#define MSR_IA32_PERFEVTSEL2 0x188
#define MSR_IA32_PERFEVTSEL3 0x189
#define MSR_IA32_PAT 0x277

#define MSR_IA32_TSC_DEADLINE 0x6e0

#define MSR_IA32_PM_ENABLE 0x770
#define MSR_IA32_HWP_CAPABILITIES 0x771
#define MSR_IA32_HWP_REQUEST 0x774

#define MSR_X2APIC_BASE 0x800

#define MSR_HV_X64_TSC_FREQUENCY 0x40000022

#define MSR_IA32_EFER 0xc0000080
#define MSR_IA32_STAR 0xc0000081
#define MSR_IA32_LSTAR 0xc0000082
#define MSR_IA32_CSTAR 0xc0000083
#define MSR_IA32_SFMASK 0xc0000084

#define MSR_GS_BASE 0xc0000101
#define MSR_KERNEL_GS_BASE 0xc0000102

typedef union {
    uint64_t raw;
    struct {
        uint64_t event_select:8;
        uint64_t umask:8;
        uint64_t usr:1;
        uint64_t os:1;
        uint64_t e:1;
        uint64_t pc:1;
        uint64_t apic_en:1;
        uint64_t anythread:1;
        uint64_t en:1;
        uint64_t inv:1;
        uint64_t cmask:8;
        uint64_t:32;
    };
} msr_perf_select_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t hwp_enable:1;
        uint64_t:63;
    };
} msr_ia32_pm_enable_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t highest_performance:8;
        uint64_t guaranteed_performance:8;
        uint64_t most_efficient_perf:8;
        uint64_t lowest_performance:8;
        uint64_t:32;
    };
} msr_ia32_hwp_capabilities_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t minimum_performance:8;
        uint64_t maximum_performance:8;
        uint64_t desired_performance:8;
        uint64_t energy_performance_pref:8;
        uint64_t activity_window:10;
        uint64_t package_control:1;
        uint64_t:16;
        uint64_t activity_window_valid:1;
        uint64_t epp_valid:1;
        uint64_t desired_valid:1;
        uint64_t maximum_valid:1;
        uint64_t minimum_valid:1;
    };
} msr_ia32_hwp_request_t;
