#include <efi.h>
#include <efilib.h>

#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define MAX_PRINTF_LEN 0x1000

#define ELF_PHDR_TYPE_LOAD 1

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t word_size;
    uint8_t endian;
    uint8_t header_version;
    uint8_t abi;
    uint8_t pad[8];
    uint16_t type;
    uint16_t instruction_set;
    uint32_t elf_version;
    uint64_t pentry_offset;
    uint64_t phdr_offset;
    uint64_t shdr_offset;
    uint32_t flags;
    uint16_t header_size;
    uint16_t phdr_entry_size;
    uint16_t phdr_num_entries;
    uint16_t shdr_entry_size;
    uint16_t shdr_num_entries;
    uint16_t shdr_strings_idx;
} elf_hdr_t;

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    void* vaddr;
    void* paddr;
    uint64_t filesz;
    uint64_t memsz;
    uint64_t alignment;
} elf_phdr_t;

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);
