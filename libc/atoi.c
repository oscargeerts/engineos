#include <stdlib.h>

int atoi(const char* nptr) {
    int ret = 0, sign = 1;

    if (*nptr == '-') {
        sign = -1;
        nptr++;
    }

    for (int i = 0; nptr[i] != '\0'; i++) {
        ret *= 10;
        ret += nptr[i] - '\0';
    }

    return sign * ret;
}
