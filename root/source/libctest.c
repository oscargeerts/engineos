#include <stdio.h>
#include <string.h>

int main() {
    int result = strncmp("bruh", "hurb", 4);
    if (result) puts("bruh\n");

    return 0;
}
