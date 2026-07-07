#include <stddef.h>
#include <stdint.h>

#include <stdio.h>
#include <engineos/time.h>

void clear_line() {
    __asm__ volatile("mov eax, 5; syscall" ::: "rcx", "r11");
}

int main(int argc, char** argv) {
    if (argc == 1) return -1;

    size_t result = gettime() % (argc - 1);

    printf("Verifying integrity of wheel...");
    msleep(1000);
    printf(" Confirmed.\nChecking rigging status...");
    msleep(1000);
    printf(" Not rigged.\nPreparing wheel...\n");
    msleep(1000);

    for (uint32_t i = 0; i < 2000; i++) {
        clear_line();
        printf("%s", argv[1 + (i % (argc-1))]);
        msleep(1);
    }
    for (uint32_t i = result; i <= 20 + result; i++) {
        clear_line();
        printf("%s", argv[1 + (i % (argc-1))]);
        msleep((i-result)*(i-result));
    }
    printf("\n");
}
