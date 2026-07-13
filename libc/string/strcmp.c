#include <stddef.h>

#include <string.h>

int strcmp(const char *s1, const char *s2) {
    int c1 = 0, c2 = 0;

    for (size_t i = 0; s1[i] || s2[i]; i++) {
        c1 = s1[i];
        c2 = s2[i];
        if (c1 != c2) break;
    }

    return c1 - c2;
}
