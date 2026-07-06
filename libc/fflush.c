#include <stdio.h>

int fflush(FILE* stream) {
    // At the moment files aren't buffered; fflush is a no-op.
    (void)stream;
    return 0;
}
