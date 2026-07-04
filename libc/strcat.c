#include <string.h>

char* strcat(char* restrict dst, const char* restrict src) {
    char* ret = dst;
    while (*dst++);
    while ((*dst++ = *src++));
    return ret;
}
