#pragma once

#include <stdint.h>

#include "memory.h"
#include "print.h"
#include "shell.h"
#include "shutils.h"

#define EXFAT_NUM_BOOT_SECTORS 12
#define EXFAT_SECTOR_SIZE 512

#define BOOT_SECTOR_ADDR ((void*)0x7c00)
#define BACKUP_BOOT_SECTOR_ARR ((void*)(0x7c00 + EXFAT_NUM_BOOT_SECTORS * EXFAT_SECTOR_SIZE))

typedef struct __attribute__((packed)) exfat_headers {
    uint8_t jmp_boot[3];
    uint64_t filesystem_name;
    uint8_t zero_section[53];
    uint64_t partition_offset;
    uint64_t volume_length;
    uint32_t FAT_offset;
    uint32_t FAT_length;
    uint32_t cluster_heap_offset;
    uint32_t cluster_count;
    uint32_t root_dir_cluster;
    uint32_t serial_number;
    uint16_t revision;
    uint16_t flags;
    uint8_t byte_to_sector_shift;
    uint8_t sector_to_cluster_shift;
    uint8_t num_FATs;
    uint8_t drive_id;
    uint8_t percent_full;
    uint8_t reserved[7];
    uint8_t boot_code[390];
    uint16_t boot_signature;
} exfat_headers_t;

uint32_t ef_boot_checksum(uint8_t* boot_sectors);
