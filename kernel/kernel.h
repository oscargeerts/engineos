#pragma once

#define QEMU_POWER_PORT 0x604
#define QEMU_SHUTDOWN 0x2000

__attribute__ ((noreturn)) void die();
__attribute__ ((noreturn)) void hang();
__attribute__ ((noreturn)) void shutdown();
__attribute__ ((noreturn)) void reboot();
int main();
