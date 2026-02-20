#include <stdint.h>

#define QEMU 1
#define QEMU_STDOUT_PORT 0xe9

#if QEMU
#define kernel_log(fmt, ...) do {\
    qemu_log_stdout(fmt __VA_OPT__(,) __VA_ARGS__); \
} while (0)
#else
#define kernel_log(fmt, ...)
#endif

void qemu_log_stdout(const char* fmt, ...);
