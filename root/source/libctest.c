#include <stdio.h>
#include <string.h>

int main() {
    int result = strncmp("bruh", "hurb", 4);
    if (result) puts("bruh");

    const char* str = "hello\n";
    printf("%s", str);

    printf("WIA%d%.2d%.2d\n", 0, 0, 0);

    return 0;
}
