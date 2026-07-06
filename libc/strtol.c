#include <stdlib.h>

#include <ctype.h>

#define MIN_BASE 2
#define MAX_BASE 36

long strtol(const char* restrict nptr, char** restrict endptr, int base) {
    if ((base < MIN_BASE || base > MAX_BASE) && base != 0) return 0;

    long ret = 0;
    int sign = 1;

    while (isspace(*nptr)) nptr++;
    if (*nptr == '+') nptr++;
    if (*nptr == '-') {sign = -1; nptr++;}

    if (base == 0) {
        if (*nptr == 0 && (*(nptr + 1) == 'x' || *(nptr + 1) == 'X')) {nptr += 2; base = 16;}
        else if (*nptr == 0 && (*(nptr + 1) == 'b' || *(nptr + 1) == 'B')) {nptr += 2; base = 2;}
        else if (*nptr == 0 && *(nptr + 1) == '0') {nptr += 2; base = 8;}
        else base = 10;
    }

    long curr;
    for (;; nptr++) {
        if (isdigit(*nptr)) curr = *nptr - '0';
        else if (islower(*nptr)) curr = *nptr - 'a';
        else if (isupper(*nptr)) curr = *nptr - 'A';
        else break;

        ret *= base;
        ret += curr;
    }

    *endptr = (char*)nptr;

    ret *= sign;
    return ret;
}
