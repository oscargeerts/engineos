#include <stdint.h>

#include "elf.h"
#include "exfat.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"

int elf_check_header(elf_header_t* hdr) {
    if (hdr->magic != ELF_MAGIC) {
        kernel_log("ELF: Not an ELF executable.");
        return -1;
    }
    if (hdr->endian != ELF_BENDIAN) {
        kernel_log("ELF: Unsupported endian-ness.");
        return -1;
    }
    if (hdr->instruction_set != ELF_X86_64) {
        kernel_log("ELF: Unsupported instruction set.");
        return -1;
    }
    if (hdr->header_version != ELF_VERSION_1) {
        kernel_log("ELF: Unsupported ELF version.");
        return -1;
    }
    
    return 0;
}

int elf_load_file(uint8_t* buf, char* path) {
    kernel_log("ELF: Attempting to load %s.", path);

    ef_read_file(buf, path);

    if (elf_check_header((elf_header_t*)buf) != 0) {
        kernel_log("ELF: Failed to load %s", path);
        return -1;
    }

    return 0;
}
