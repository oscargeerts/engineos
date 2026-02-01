#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "time.h"
#include "print.h"
#include "shell.h"

#include "shutils.h"

uint8_t sh_echo(int argc, char** argv) {
    sh_printf("\n");
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '\0') continue;
        sh_printf("%s ", argv[i]);
    }

    return 0;
}

uint64_t atoh(char* str) {
    int len = strlen(str);

    if (len <= 2 || len > U64_MAX_HEX_DIGITS) return -1;
    if (str[0] != '0' || str[1] != 'x') return -1;

    uint64_t ret = 0;
    uint8_t shift = 0;
    for (int i = len - 1; i >= 2; i--) {
        uint64_t digit = -1;
        
        if ('0' <= str[i] && str[i] <= '9') digit = str[i] - '0';
        if ('a' <= str[i] && str[i] <= 'f') digit = str[i] - 'a' + 0xa;
        if ('A' <= str[i] && str[i] <= 'F') digit = str[i] - 'A' + 0xA;
        
        if (digit == -1ULL) return -1;

        ret |= digit << (uint64_t)(shift);
        shift += 4;
    }
    
    return ret;
}

int64_t atoi(char* str) {
    int len = strlen(str);

    int64_t ret = 0;
    int64_t mult = 1;
    for (int i = len - 1; i >= 0; i--) {
        int digit = -1;

        if ('0' <= str[i] && str[i] <= '9') digit = str[i] - '0';
        if (i == 0 && str[i] == '-') return -ret;
        
        if (digit == -1) return -1;

        ret += digit * mult;
        mult *= 10;
    }
    
    return ret;
}

uint8_t sh_x(int argc, char** argv) {
    if (argc < 3) return -1;

    uint64_t addr = atoh(argv[1]);
    uint64_t num = atoi(argv[2]);

    return sh_x_parsed((uint64_t*)addr, num);
}

uint8_t sh_x_parsed(uint64_t* addr, uint64_t num) {
    for (uint64_t i = 0; i < num; i++) {
        sh_printf_no_draw("\n%x: %x %x", addr, *addr, *(addr + 1));
        addr += 2;
    }

    return 0;
}

uint8_t sh_sleep(int argc, char** argv) {
    if (argc != 2) return -1;

    uint64_t ms = atoi(argv[1]);
    sleep_ms(ms);

    return 0;
}
