#include <stdint.h>

#include <string.h>

int memcmp(const void* s1, const void* s2, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int tmp = ((uint8_t*)s1)[i] - ((uint8_t*)s2)[i];
        if (tmp != 0) return tmp;
    }

    return 0;
}
