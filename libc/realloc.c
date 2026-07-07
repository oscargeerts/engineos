#include <stdlib.h>

#include <string.h>

void* realloc(void* p, size_t size) {
    if (size == 0) {
        free(p);
        return NULL;
    }

    void* ret = malloc(size);

    if (p != NULL) {
        memcpy(ret, p, size);
        free(p);
    }

    return ret;
}
