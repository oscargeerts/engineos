#include <stdint.h>
#include "print.h"
#include "vesa.h"

void die() {
    __asm__ volatile("hlt");
}

int main() {
    //fill_screen_white();
    tclear();
    print_mode_info();
    //tprint_hex(0x1234);
 
    //tputs("Hello from tputs!\nHello from newline!\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23\n24\n25\nsup\n\n\n\n\nbruh");

    die();
}
