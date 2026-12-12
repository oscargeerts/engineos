#include <stddef.h>

#include "elf.h"
#include "debug.h"
#include "macros.h"
#include "memory.h"
#include "proc.h"

#include "../arch/x86/pmm.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#include "../fs/ext4.h"

static int elf_check_header(elf_hdr_t* hdr);

static size_t elf_get_base_addr(elf_hdr_t* hdr, elf_phdr_t* phdrs);
static size_t elf_find_load_frames(elf_hdr_t* hdr, elf_phdr_t* phdrs, size_t filesize);

static elf_shdr_t* elf_find_section(char* string_table, elf_hdr_t* hdr, elf_shdr_t* shdrs, const char* label);
static size_t elf_find_symbol_offset(elf_hdr_t* hdr, elf_phdr_t* phdrs, elf_shdr_t* symtab_section, elf_shdr_t* strtab_section, const char* label);

static int elf_load_psegments(void* progbuf, void* filebuf, elf_hdr_t* hdr, elf_phdr_t* phdrs);

static int elf_check_header(elf_hdr_t* hdr) {
    errorif(hdr->magic != ELF_MAGIC, return -1, "ELF: Not an ELF executable.");
    errorif(hdr->word_size != ELF_WS_64, return -1, "ELF: Unsupported word size.");
    errorif(hdr->endian != ELF_LITTLE_ENDIAN, return -1, "ELF: Unsupported endian-ness.");
    errorif(hdr->instruction_set != ELF_X86_64, return -1, "ELF: Unsupported instruction set.");
    errorif(hdr->header_version != ELF_VERSION_1, return -1, "ELF: Unsupported ELF version.");
    errorif(hdr->type != ELF_TYPE_EXECUTABLE, return -1, "ELF: Unsupported ELF type.");

    return 0;
}

static size_t elf_get_base_addr(elf_hdr_t* hdr, elf_phdr_t* phdrs) {
    size_t base = -1ULL;

    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        if (phdrs[i].type != ELF_PHDR_TYPE_LOAD) continue;
        base = min(base, (size_t)phdrs[i].vaddr);
    }

    return base;
}

static size_t elf_find_load_frames(elf_hdr_t* hdr, elf_phdr_t* phdrs, size_t filesize) {
    size_t base = elf_get_base_addr(hdr, phdrs);
    size_t load_size = 0;

    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        if (phdrs[i].type != ELF_PHDR_TYPE_LOAD) continue;

        errorif(phdrs[i].filesz > phdrs[i].memsz, return -1ull, "ELF: Invalid program header: filesz > memsz.");
        errorif(phdrs[i].offset + phdrs[i].filesz > filesize, return -1ull, "ELF: Invalid program header: filesz larger than file size.");

        size_t limit = (size_t)phdrs[i].vaddr + phdrs[i].memsz;
        load_size = max(limit - base, load_size);
    }

    return (load_size + (FRAME_SIZE - 1)) / FRAME_SIZE;
}

static elf_shdr_t* elf_find_section(char* string_table, elf_hdr_t* hdr, elf_shdr_t* shdrs, const char* label) {
    for (int i = 0; i < hdr->shdr_num_entries; i++) {
        elf_shdr_t* curr = shdrs + i;
        if (strcmp(string_table + curr->name_idx, label) == 0) return curr;
    }

    return NULL;
}

static size_t elf_find_symbol_offset(elf_hdr_t* hdr, elf_phdr_t* phdrs, elf_shdr_t* symtab_section, elf_shdr_t* strtab_section, const char* label) {
    size_t base = elf_get_base_addr(hdr, phdrs);
    elf_sym_t* symtab = (void*)hdr + symtab_section->offset;
    char* strtab = (void*)hdr + strtab_section->offset;

    for (size_t i = 0; i < symtab_section->size / symtab_section->entry_size; i++) {
        elf_sym_t* curr = symtab + i;
        if (strcmp(strtab + curr->name, label) == 0) return curr->value - base;
    }

    return -1ULL;
}

static int elf_load_psegments(void* progbuf, void* filebuf, elf_hdr_t* hdr, elf_phdr_t* phdrs) {
    size_t base = elf_get_base_addr(hdr, phdrs);

    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        if (phdrs[i].type != ELF_PHDR_TYPE_LOAD) continue;

        void* load_addr = progbuf + (size_t)phdrs[i].vaddr - base;
        void* file_addr = filebuf + (size_t)phdrs[i].offset;

        memcpy(load_addr, file_addr, phdrs[i].filesz);
        memset(load_addr + phdrs[i].filesz, 0, phdrs[i].memsz - phdrs[i].filesz);
    }

    return 0;
}

void* elf_load_program(pcb_t* pcb, void* buf, size_t size) {
    errorif(elf_check_header(buf) == -1, return NULL, "ELF: Load failed due to invalid header.");

    elf_hdr_t* hdr = (elf_hdr_t*)buf;
    elf_phdr_t* phdrs = (void*)hdr + (size_t)hdr->phdr_offset;

    size_t load_frames = elf_find_load_frames(hdr, phdrs, size);
    errorif(load_frames == -1ull, return NULL, "ELF: Invalid program headers.");
    pcb->proc_code = VMM_alloc_pages_kernelmode(load_frames, PAGE_SIZE_4KB);
    pcb->proc_code_size = load_frames * PAGE_SIZE_4KB;

    errorif(elf_load_psegments(pcb->proc_code, buf, hdr, phdrs) == -1, return NULL, "ELF: Failed to load program segments.");
    return hdr->pentry_offset;
}

void* elf_load_file(pcb_t* pcb, const char* path) {
    kernel_log("ELF: Attempting to load %s.", path);

    FILE* file = ext4_read_file(path);
    errorif(file_is_invalid(file), return NULL, "ELF: Failed to read file %s.", path);

    void* ret = elf_load_program(pcb, file->buf, file->size);
    errorif(ret == NULL, return NULL, "ELF: Failed to load file %s.", path);

    kernel_log("ELF: Successfully loaded executable %s to %x.", path, pcb->proc_code);
    ext4_close_file(file);
    return ret;
}

void elf_load_tls(elf_phdr_t* tls_phdr) {
    // Extra page to store fs_base
    void* load_addr = VMM_alloc_pages_kernelmode(num_pages(tls_phdr->memsz) + 1, PAGE_SIZE_4KB);

    void* file_addr = boot_info->kernel + tls_phdr->offset;
    memset(load_addr, 0, tls_phdr->memsz);
    memcpy(load_addr, file_addr, tls_phdr->filesz);

    void** tcb = load_addr + tls_phdr->memsz;
    *tcb = tcb;
    wrfsbase(*tcb);
}

char* elf_find_symbol_name(elf_sym_t* ret_info, void* filebuf, void* addr) {
    elf_hdr_t* hdr = (elf_hdr_t*)filebuf;

    elf_shdr_t* shdrs = (void*)hdr + (size_t)hdr->shdr_offset;
    elf_shdr_t* str_table_shdr = shdrs + hdr->shdr_strings_idx;
    char* string_table = filebuf + str_table_shdr->offset;

    elf_shdr_t* symtab_section = elf_find_section(string_table, hdr, shdrs, ".symtab");
    errorif(symtab_section == NULL, return NULL, "ELF: Failed to find symbol table");
    elf_shdr_t* strtab_section = elf_find_section(string_table, hdr, shdrs, ".strtab");
    errorif(strtab_section == NULL, return NULL, "ELF: Failed to find symbol string table");

    elf_sym_t* symtab = (void*)hdr + symtab_section->offset;
    char* strtab = (void*)hdr + strtab_section->offset;

    elf_sym_t* best_entry = NULL;
    size_t min_dist = SIZE_MAX, addr_raw = (size_t)addr;
    for (size_t i = 0; i < symtab_section->size / symtab_section->entry_size; i++) {
        elf_sym_t* curr = symtab + i;

        if (curr->value > addr_raw) continue;
        if (addr_raw - curr->value > min_dist) continue;

        min_dist = addr_raw - curr->value;
        best_entry = curr;
    }

    *ret_info = *best_entry;
    return strtab + best_entry->name;
}
