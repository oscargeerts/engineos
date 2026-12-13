#include <stddef.h>
#include <stdint.h>

#include <stdio.h>
#include <string.h>

#include <engineos/syscalls.h>
#include <engineos/time.h>

int main(int argc, char** argv) {
    if (argc == 1) return -1;

    size_t result = system_clock_ms() % (argc - 1);

    printf("Verifying integrity of wheel...");
    sleep_ms(1000);
    printf(" Confirmed.\nChecking rigging status...");
    sleep_ms(1000);
    printf(" Not rigged.\nPreparing wheel...\n");
    sleep_ms(1000);

    for (uint32_t i = 0; i < 2000; i++) {
        printf("\r%s", argv[1 + (i % (argc-1))]);
        sleep_ms(1);
    }
    for (uint32_t i = result; i <= 20 + result; i++) {
        printf("\r%s", argv[1 + (i % (argc-1))]);
        sleep_ms((i-result)*(i-result));
    }
    printf("\n");
}
