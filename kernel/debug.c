#include <stdint.h>
#include <stdarg.h>

#include "debug.h"
#include "memory.h"
#include "print.h"

#include "../arch/x86/io.h"
#include "../arch/x86/time.h"

void qemu_log_stdout(const char* fmt, ...) {
    if (*fmt == '\0') return;

    va_list args;
    va_start(args, fmt);

    char buf[MAX_PRINTF_LEN];
    memset(buf, 0, MAX_PRINTF_LEN);
    
    uint64_t time = system_clock_ms;
    uint64_t seconds = time / 1000;
    char ms_str[4] = {(time / 100 % 10) + '0', (time / 10 % 10) + '0', time % 10 + '0', '\0'};

    int len = sprintf(buf, "[%d.%s] ", seconds, ms_str);
    len += vsprintf(buf + len, fmt, args);
    buf[len] = '\n';

    for (int i = 0; buf[i]; i++) {
        outb(QEMU_STDOUT_PORT, buf[i]);
    }
}
