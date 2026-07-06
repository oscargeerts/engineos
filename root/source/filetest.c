#include <stdio.h>

int main() {
    FILE* file = fopen("/source/filetest.c", NULL);

    char buf[0x1000];
    fread(buf, sizeof(buf), 1, file);

    puts(buf);

    fclose(file);
}
