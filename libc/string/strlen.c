#include <string.h>

size_t strlen(const char* s) {
    int n;
    for (n = 0; s[n] != '\0'; n++);
    return n;
}
