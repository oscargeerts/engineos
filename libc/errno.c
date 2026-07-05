#include <stddef.h>

#include <errno.h>

static size_t errno_static;

size_t* errno_addr() {
    return &errno_static;
}
