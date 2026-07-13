#include <string.h>

#include <stdlib.h>

char* strdup(const char* s) {
    size_t size = strlen(s) + 1;

    char* ret = malloc(size);

    return memcpy(ret, s, size) - size;
}
