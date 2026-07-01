#include <stdint.h>

#include "elf.h"
#include "debug.h"
#include "memory.h"

#include "../fs/ext4.h"

static int elf_check_header(elf_hdr_t* hdr);

static uint64_t elf_get_base_addr(elf_hdr_t* hdr, elf_phdr_t* phdrs);

static uint64_t elf_find_section_offset(char* string_table, elf_hdr_t* hdr, elf_shdr_t* shdrs, const char* label);
static uint64_t elf_find_symbol_offset(elf_hdr_t* hdr, elf_phdr_t* phdrs, elf_sym_t* symtab, char* strtab, const char* label);

static int elf_load_psegments(void* progbuf, void* filebuf, elf_hdr_t* hdr, elf_phdr_t* phdrs);

static int elf_check_header(elf_hdr_t* hdr) {
    errorif(hdr->magic != ELF_MAGIC, -1, "ELF: Not an ELF executable.");
    errorif(hdr->word_size != ELF_WS_64, -1, "ELF: Unsupported word size.");
    errorif(hdr->endian != ELF_LITTLE_ENDIAN, -1, "ELF: Unsupported endian-ness.");
    errorif(hdr->instruction_set != ELF_X86_64, -1, "ELF: Unsupported instruction set.");
    errorif(hdr->header_version != ELF_VERSION_1, -1, "ELF: Unsupported ELF version.");
    errorif(hdr->type != ELF_TYPE_EXECUTABLE, -1, "ELF: Unsupported ELF type.");

    return 0;
}

static uint64_t elf_get_base_addr(elf_hdr_t* hdr, elf_phdr_t* phdrs) {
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

static uint64_t elf_find_section_offset(char* string_table, elf_hdr_t* hdr, elf_shdr_t* shdrs, const char* label) {
    for (int i = 0; i < hdr->shdr_num_entries; i++) {
        elf_shdr_t* curr = shdrs + i;
        if (strcmp(string_table + curr->name_idx, label) == 0) return curr->offset;
    }

    return -1ULL;
}

static uint64_t elf_find_symbol_offset(elf_hdr_t* hdr, elf_phdr_t* phdrs, elf_sym_t* symtab, char* strtab, const char* label) {
    uint64_t base = elf_get_base_addr(hdr, phdrs);

    for (int i = 0; i < 64; i++) {
        elf_sym_t* curr = symtab + i;
        if (strcmp(strtab + curr->name, label) == 0) return curr->value - base;
    }

    return -1ULL;
}

static int elf_load_psegments(void* progbuf, void* filebuf, elf_hdr_t* hdr, elf_phdr_t* phdrs) {
    uint64_t base = elf_get_base_addr(hdr, phdrs);

    elf_phdr_t* curr_phdr;
    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        curr_phdr = phdrs + i;
        if (curr_phdr->type != ELF_PHDR_TYPE_LOAD) continue;

        void* load_addr = progbuf + (uint64_t)curr_phdr->vaddr - base;
        void* file_addr = filebuf + (uint64_t)curr_phdr->offset;
        memset(load_addr, 0, curr_phdr->memsz);
        memmove(load_addr, file_addr, curr_phdr->filesz);
    }

    return 0;
}

void* elf_load_file(void* progbuf, const char* path) {
    kernel_log("ELF: Attempting to load %s.", path);

    file_read_t file = ext4_read_file(path);
    errorif(file_is_invalid(file), NULL, "ELF: Failed to read file %s", path);
    errorif(elf_check_header(file.buf) == -1, NULL, "ELF: Failed to load %s", path);

    elf_hdr_t* hdr = (elf_hdr_t*)file.buf;
    elf_phdr_t* phdrs = (void*)hdr + (uint64_t)hdr->phdr_offset;
    errorif(elf_load_psegments(progbuf, file.buf, hdr, phdrs) == -1, NULL, "ELF: Failed to load program segments.");

    elf_shdr_t* shdrs = (void*)hdr + (uint64_t)hdr->shdr_offset;
    elf_shdr_t* str_table_shdr = shdrs + hdr->shdr_strings_idx;
    char* string_table = file.buf + str_table_shdr->offset;

    elf_sym_t* symtab = file.buf + elf_find_section_offset(string_table, hdr, shdrs, ".symtab");
    errorif(symtab == (void*)-1ULL, NULL, "ELF: Failed to find symbol table");
    char* strtab = (char*)file.buf + elf_find_section_offset(string_table, hdr, shdrs, ".strtab");
    errorif(strtab == (void*)-1ULL, NULL, "ELF: Failed to find symbol table");

    uint64_t program_entry = elf_find_symbol_offset(hdr, phdrs, symtab, strtab, "_start");
    errorif(program_entry == -1ULL, NULL, "ELF: Failed to find _start");

    ext4_close_file(file);

    kernel_log("ELF: Successfully loaded executable %s to %x", path, progbuf);
    return hdr->pentry_offset;
}
