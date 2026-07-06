#include <stdlib.h>

#include <errno.h>

int system(const char* command) {
    // Placeholder; no usermode shell at the moment
    (void)command;
    return ENOENT;
}
