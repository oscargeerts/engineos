#include <stdint.h>
#include "print.h"

void die() {
    __asm__ volatile("hlt");
}

int main() {
    tputs("Hello from tputs!\nHello from newline!\n");

    die();
}
