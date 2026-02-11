#pragma once

#include <stdint.h>

#include "memory.h"
#include "print.h"

#define ROOTFS_PARTITION_LBA 0x800

#define EXFAT_NUM_BOOT_SECTORS 12
#define EXFAT_SECTOR_SIZE 512
#define EXFAT_CLUSTER_SIZE 4096
#define EXFAT_FILE_ENTRIES_PER_CLUSTER 128
#define EXFAT_MAX_FILENAME_LENGTH 256
#define EXFAT_MAX_FILE_DEPTH 128

#define EXFAT_FILE_ENTRY_TYPE 0x85
#define EXFAT_FILE_INFO_ENTRY_TYPE 0xc0
#define EXFAT_FILE_NAME_ENTRY_TYPE 0xc1

#define EXFAT_IS_DIRECTORY 0x10

typedef struct __attribute__((packed)) ef_headers {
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
} ef_headers_t;

typedef struct __attribute__((packed)) {
    uint8_t entry_type;
    uint8_t entry_count;
    uint16_t checksum;
    uint16_t flags;
    uint16_t reserved;
    uint32_t creation;
    uint32_t modification;
    uint32_t access;
    uint8_t pad[12];
} ef_file_entry_t;

typedef struct __attribute__((packed)) {
    uint8_t entry_type;
    uint8_t flags;
    uint8_t reserved;
    uint8_t file_name_length;
    uint16_t file_name_hash;
    uint16_t reserved_2;
    uint64_t valid_filesize;
    uint32_t reserved_3;
    uint32_t start_cluster;
    uint64_t file_size;
} ef_file_info_entry_t;

typedef struct __attribute__((packed)) {
    uint8_t entry_type;
    uint8_t entry_count;
    uint16_t name[15];
} ef_file_name_entry_t;

typedef struct __attribute__((packed)) {
    ef_file_entry_t entry;
    ef_file_info_entry_t info;
    ef_file_name_entry_t name[14];
} ef_file_t;

extern ef_file_t ef_root_dir_file;

uint32_t ef_boot_checksum(uint8_t* boot_sectors);

void ef_print_headers();

void ef_set_partition(uint64_t partition_lba);
uint64_t ef_lba_from_cluster(uint64_t cluster);
void ef_split_path(char** split, char* path);
void ef_get_file_name(char* buf, ef_file_entry_t* file_entry);
uint16_t ef_is_directory(ef_file_t* file);
void ef_list_directory_contents(ef_file_t* directory);

uint32_t ef_find_file_in_directory(ef_file_entry_t* directory, char* target_filename);
void ef_get_file(ef_file_t* filebuf, char* path);
uint64_t ef_get_file_lba(char* path);

void ef_read_file(uint8_t* buf, char* path);
