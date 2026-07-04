#include <stddef.h>

#include <strings.h>

int strncasecmp(const char s1[], const char s2[], size_t n) {
    int c1 = 0, c2 = 0;

    for (size_t i = 0; (s1[i] || s2[i]) && i < n; i++) {
        c1 = s1[i];
        c2 = s2[i];
        if (c1 != c2) break;
    }

    return c1 - c2;
}
