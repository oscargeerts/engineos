#include <stdlib.h>

#include <ctype.h>

double strtod(const char* restrict nptr, char** restrict endptr) {
    (void)endptr;

    double ret = 0;

    while (isspace(*nptr)) nptr++;

    return ret;
}
