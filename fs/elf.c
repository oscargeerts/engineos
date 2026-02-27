#include <stdint.h>

#include "elf.h"
#include "exfat.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"

int elf_check_header(elf_hdr_t* hdr) {
    errorif(hdr->magic != ELF_MAGIC, "ELF: Not an ELF executable.");
    errorif(hdr->word_size != ELF_WS_64, "ELF: Unsupported word size.");
    errorif(hdr->endian != ELF_LITTLE_ENDIAN, "ELF: Unsupported endian-ness.");
    errorif(hdr->instruction_set != ELF_X86_64, "ELF: Unsupported instruction set.");
    errorif(hdr->header_version != ELF_VERSION_1, "ELF: Unsupported ELF version.");
    errorif(hdr->type != ELF_TYPE_EXECUTABLE, "ELF: Unsupported ELF type.");
    
    return 0;
}

uint64_t elf_get_base_addr(elf_hdr_t* hdr, elf_phdr_t* phdrs) {
    uint64_t base = -1ULL;

    elf_phdr_t* curr_phdr;
    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        curr_phdr = phdrs + i;
        if (curr_phdr->type != ELF_PHDR_TYPE_LOAD) continue;

        uint64_t vaddr = (uint64_t)curr_phdr->vaddr;
        base = base < vaddr ? base : vaddr;
    }

    return base;
}

uint64_t elf_find_section_offset(char* string_table, elf_hdr_t* hdr, elf_shdr_t* shdrs, const char* label) {
    for (int i = 0; i < hdr->shdr_num_entries; i++) {
        elf_shdr_t* curr = shdrs + i;
        if (strcmp(string_table + curr->name_idx, label) == 0) return curr->offset;
    }

    return -1ULL;
}

uint64_t elf_find_symbol_offset(elf_hdr_t* hdr, elf_phdr_t* phdrs, elf_sym_t* symtab, char* strtab, const char* label) {
    uint64_t base = elf_get_base_addr(hdr, phdrs);

    for (int i = 0; i < 64; i++) {
        elf_sym_t* curr = symtab + i;
        if (strcmp(strtab + curr->name, label) == 0) return curr->value - base;
    }

    return -1ULL;
}

int elf_load_psegments(void* progbuf, void* filebuf, elf_hdr_t* hdr, elf_phdr_t* phdrs) {
    uint64_t base = elf_get_base_addr(hdr, phdrs);

    elf_phdr_t* curr_phdr;
    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        curr_phdr = phdrs + i;
        if (curr_phdr->type != ELF_PHDR_TYPE_LOAD) continue;

        void* load_addr = (void*)((uint64_t)progbuf + (uint64_t)curr_phdr->vaddr - base);
        void* file_addr = (void*)((uint64_t)filebuf + curr_phdr->offset);
        memset(load_addr, 0, curr_phdr->memsz);
        memmove(load_addr, file_addr, curr_phdr->filesz);
    }

    return 0;
}

uint64_t elf_load_file(void* progbuf, void* filebuf, const char* path) {
    kernel_log("ELF: Attempting to load %s.", path);

    errorif(ef_read_file(filebuf, path) == -1, "ELF: Failed to read file %s", path);
    errorif(elf_check_header(filebuf) == -1, "ELF: Failed to load %s", path);

    elf_hdr_t* hdr = (elf_hdr_t*)filebuf;
    elf_phdr_t* phdrs = (void*)((uint64_t)hdr + hdr->phdr_offset);
    errorif(elf_load_psegments(progbuf, filebuf, hdr, phdrs) == -1, "ELF: Failed to load program segments.");

    elf_shdr_t* shdrs = (void*)((uint64_t)hdr + hdr->shdr_offset);
    elf_shdr_t* str_table_shdr = shdrs + hdr->shdr_strings_idx;
    char* string_table = (char*)filebuf + str_table_shdr->offset;

    elf_sym_t* symtab = (void*)((uint64_t)filebuf + elf_find_section_offset(string_table, hdr, shdrs, ".symtab"));
    errorif(symtab == ((void*)-1ULL), "ELF: Failed to find symbol table");
    char* strtab = (char*)filebuf + elf_find_section_offset(string_table, hdr, shdrs, ".strtab");
    errorif(strtab == ((void*)-1ULL), "ELF: Failed to find symbol table");

    uint64_t program_entry = elf_find_symbol_offset(hdr, phdrs, symtab, strtab, "_start");
    errorif(program_entry == -1ULL, "ELF: Failed to find _start");

    return (uint64_t)progbuf + program_entry;
}
