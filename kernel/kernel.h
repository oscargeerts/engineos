#pragma once

#include <stdint.h>

#include "../arch/x86/vmm.h"

#define QEMU_POWER_PORT 0x604
#define QEMU_SHUTDOWN 0x2000

__attribute__ ((noreturn)) void die();
__attribute__ ((noreturn)) void shutdown();
__attribute__ ((noreturn)) void reboot();
int kernel_main(paddr_t fb);
