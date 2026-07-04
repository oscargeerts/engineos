#include <string.h>

char* strstr(const char* haystack, const char* needle) {
    while (*haystack) {
        if (strcmp(haystack, needle) == 0) return (char*)haystack;
        haystack++;
    }
    return NULL;
}
