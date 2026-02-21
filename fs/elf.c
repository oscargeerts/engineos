#include <stdint.h>

#include "elf.h"
#include "exfat.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"

#include "../shell/shell.h"

int elf_check_header(elf_header_t* hdr) {
    errorif(hdr->magic != ELF_MAGIC, "ELF: Not an ELF executable.");
    errorif(hdr->word_size != ELF_WS_64, "ELF: Unsupported word size.");
    errorif(hdr->endian != ELF_LENDIAN, "ELF: Unsupported endian-ness.");
    errorif(hdr->instruction_set != ELF_X86_64, "ELF: Unsupported instruction set.");
    errorif(hdr->header_version != ELF_VERSION_1, "ELF: Unsupported ELF version.");
    errorif(hdr->type != ELF_TYPE_EXECUTABLE, "ELF: Unsupported ELF type.");
    
    return 0;
}

int elf_load_file(void* buf, const char* path) {
    kernel_log("ELF: Attempting to load %s.", path);

    errorif(ef_read_file(buf, path) == -1, "ELF: Failed to read file %s", path);
    errorif(elf_check_header(buf) == -1, "ELF: Failed to load %s", path);

    elf_header_t* hdr = (elf_header_t*)buf;
    elf_p64_header_t* phdrs = (void*)((uint64_t)hdr + hdr->pheader_offset);
    elf_s64_header_t* shdrs = (void*)((uint64_t)hdr + hdr->sheader_offset);
    (void)phdrs;
    (void)shdrs;

    return 0;
}
