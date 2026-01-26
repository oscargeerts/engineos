#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "print.h"
#include "shell.h"

uint8_t sh_exit() {
    sh_terminate();
    return 0;
} 

uint8_t sh_echo(int argc, char** argv) {
    sh_printf("\n");
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '\0') continue;
        sh_printf("%s ", argv[i]);
    }

    return 0;
}
