#include <efi.h>

#include "efi_elfload.h"
#include "efi_macros.h"
#include "efi_memory.h"
#include "efi_print.h"

#include "../kernel/config.h"

extern EFI_SYSTEM_TABLE* system_table;

void* elf_load_kernel(void* kernelbuf, size_t* restrict kernel_loaded_size) {
    elf_hdr_t* hdr = (elf_hdr_t*)kernelbuf;
    elf_phdr_t* phdrs = (void*)hdr + (size_t)hdr->phdr_offset;

    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        void* load_addr = phdrs[i].vaddr;
        void* file_addr = kernelbuf + phdrs[i].offset;

        size_t limit = (size_t)load_addr + phdrs[i].memsz;
        *kernel_loaded_size = limit & ~(VMM_KERNEL_BASE_ADDR);

        if (phdrs[i].type != ELF_PHDR_TYPE_LOAD) continue;

        memcpy(load_addr, file_addr, phdrs[i].filesz);
        memset(load_addr + phdrs[i].filesz, 0, phdrs[i].memsz - phdrs[i].filesz);
    }

#if SERIAL_LOGGING
    uefi_log("UEFI: Loaded kernel at %x (entry point at %x).", VMM_KERNEL_BASE_ADDR, hdr->pentry_offset);
#endif

    return (void*)hdr->pentry_offset;
}
