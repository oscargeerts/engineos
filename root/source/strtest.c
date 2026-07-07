#include <stdio.h>
#include <string.h>
#include <strings.h>

int main() {
    char buf[0x1000] = {};
    memset(buf, 'a', 10);

    printf("0x%lx %ld\n", (size_t)buf, (long)123456789);

    char buf2[0x1000] = {};
    memset(buf2, 'b', 10);

    memcpy(buf, buf2, 10);

    puts(buf);

    printf("%d\n", !!strncasecmp("bruh2", "BRUHd", 5));
}
