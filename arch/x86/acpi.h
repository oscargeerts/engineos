#pragma once

#include <stdint.h>

#define BIOS_EXT_DATA_BASE 0xe0000
#define BIOS_EXT_DATA_LIMIT 0x100000
#define ACPI_RSDP_SIGNATURE 0x2052545020445352 // "RSD PTR "

typedef struct __attribute__((packed)) {
    uint64_t signature;
    uint8_t checksum;
    char oem_id[6];
    uint8_t revision;
    uint32_t rsdt_paddr;

    uint32_t xsdt_len;
    uint64_t xsdt_paddr;
    uint8_t ext_checksum;
    uint8_t reserved[3];
} rsdp_t;

typedef struct __attribute__((packed)) {
    uint32_t signature;
    uint32_t length;
    uint8_t revision;
    uint8_t checksum;
    char oem_id[6];
    char oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creater_revision;
} sdt_hdr_t;

int ACPI_get_RSDP();
int ACPI_get_XSDT();

int ACPI_load_table(sdt_hdr_t** table, const char* signature);

int ACPI_initialise();
