#include <stdlib.h>

#include <string.h>

void* realloc(void* p, size_t size) {
    void* ret = malloc(size);

    memcpy(ret, p, size);
    free(p);

    return ret;
}
