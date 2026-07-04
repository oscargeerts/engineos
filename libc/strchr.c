#include <string.h>

char* strchr(const char* s, int c) {
    while (*s != c && *s) s++;
    if (*s == '\0' && c != '\0') return NULL;
    return (char*)s;
}
