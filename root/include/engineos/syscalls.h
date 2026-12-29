#pragma once

#include <stddef.h>
#include <stdint.h>

// ABI
#define SYS_EXEC 0
#define SYS_EXIT 1
#define SYS_PRINT 2
#define SYS_REBOOT 3
#define SYS_MAP_DEVICE 4
#define SYS_UNMAP_DEVICE 5
#define SYS_FOPEN 6
#define SYS_FCLOSE 7
#define SYS_ALLOC_PAGES 8
#define SYS_FREE_PAGES 9
#define SYS_RDMSR 10

// Debugging
#define SYS_NOP -1ull
#define SYS_DEBUG -2ull
#define SYS_PARENT -3ull
#define SYS_CHILD -4ull

#define DEVICE_ID_KEYBOARD 0
#define DEVICE_ID_DISPLAY 1

#define MSR_HV_X64_TSC_FREQUENCY 0x40000022

void* sc_map_device(size_t device_id, void* args);
void sc_unmap_device(size_t device_id, void* device);

size_t sc_rdmsr(uint32_t msr);
