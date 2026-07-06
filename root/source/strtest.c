#include <stdio.h>
#include <string.h>

int main() {
    char buf[0x1000] = {};
    memset(buf, 'a', 10);

    char buf2[0x1000] = {};
    memset(buf2, 'b', 10);

    memcpy(buf, buf2, 10);

    puts(buf);
    puts("\n");
}
