#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    char* buf = calloc(101, 1);
    printf("%lx\n", (size_t)buf);
    memset(buf, 'a', 100);
    puts(buf);

    buf = realloc(buf, 102);
    printf("%lx\n", (size_t)buf);
    puts(buf);

    char* strbuf = strdup("bruh");
    printf("%lx\n", (size_t)strbuf);
    puts(strbuf);
    free(strbuf);

    free(buf);
}
