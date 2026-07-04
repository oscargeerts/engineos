#include <string.h>

char* strrchr(const char* s, int c) {
    char* curr = NULL;
    char* prev;

    do {
        prev = curr;
        curr = strchr(s, c);
    } while (curr);

    return prev;
}
