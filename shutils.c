#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "nvme.h"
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

int64_t atoi_hex(char* str) {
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

int64_t atoi_dec(char* str) {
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

int64_t atoi(char* str) {
    if (str == NULL || str[0] == '\0') return 0;
    return (str[0] == '0' && str[1] == 'x') ? atoi_hex(str) : atoi_dec(str);
}

uint8_t sh_x(int argc, char** argv) {
    if (argc < 3) return -1;

    uint64_t addr = atoi(argv[1]);
    uint64_t num = atoi(argv[2]);
    uint64_t cols = (argc == 4) ? atoi(argv[3]) : 2;

    return sh_x_parsed((uint64_t*)addr, num, cols, SH_X_PRINT_ADDRESSES);
}

uint8_t sh_x_parsed(uint64_t* addr, uint64_t num, uint64_t cols, uint8_t print_addresses) {
    for (uint64_t i = 0; i < num; i++) {
        if (i % cols == 0) {
            sh_printf_no_draw("\n");
            if (print_addresses) sh_printf_no_draw("%x: ", addr);
        }
        sh_printf_no_draw("%x ", *addr);
        addr++;
    }

    return 0;
}

uint8_t sh_sleep(int argc, char** argv) {
    if (argc != 2) return -1;

    uint64_t ms = atoi(argv[1]);
    sleep_ms(ms);

    return 0;
}

uint8_t sh_read(int argc, char** argv) {
    if (argc < 3) return -1;

    uint64_t lba = atoi(argv[1]);
    uint64_t blocks = atoi(argv[2]);

    uint8_t __attribute__((aligned(PAGE_SIZE))) buf[PAGE_SIZE];
    memset(buf, 0, PAGE_SIZE);

    for (uint32_t i = 0; i < blocks; i++) {
        nvme_read(buf + i*512, lba + i, 1);
    }
    //nvme_read(buf, lba, blocks);

    sh_x_parsed((uint64_t*)buf, 64*blocks, 4, SH_X_NO_PRINT_ADDRESSES);

    return 0;
}
