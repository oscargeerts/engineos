#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../kernel/macros.h"

#include "../drivers/nvme.h"

#define EXT4_MAGIC 0xef53

#define EXT4_INFO_SIZE (NVME_SECTOR_SIZE*num_sectors(sizeof(ext4_superblock_t) + sizeof(ext4_block_group_descriptor_t)))

#define EXT4_EXTENTS_FLAG 0x80000

#define EXT4_ROOT_INODE 2
#define EXT4_MAX_FILENAME_LEN 255
#define EXT4_MAX_FILE_DEPTH 16
#define EXT4_MAX_PATH_LEN 4096

#define EXT4_INODE_DIRECTORY_TYPE 0x4000

#define EXT4_FILETYPE_UNKNOWN 0
#define EXT4_FILETYPE_FILE 1
#define EXT4_FILETYPE_DIRECTORY 2
#define EXT4_FILETYPE_CHARDEV 3
#define EXT4_FILETYPE_BLOCKDEV 4
#define EXT4_FILETYPE_FIFO 5
#define EXT4_FILETYPE_SOCKET 6
#define EXT4_FILETYPE_SYMLINK 7

typedef union {
    uint32_t raw;
    struct {
        uint32_t compression:1;
        uint32_t filetype:1;
        uint32_t recover:1;
        uint32_t journel_dev:1;
        uint32_t meta_bg:1;
        uint32_t:1;
        uint32_t extents:1;
        uint32_t desc_64bit:1;
        uint32_t mmp:1;
        uint32_t flex_bg:1;
        uint32_t ea_inode:1;
        uint32_t:1;
        uint32_t dirdata:1;
        uint32_t csum_seed:1;
        uint32_t largedir:1;
        uint32_t inline_data:1;
        uint32_t encrypt:1;
        uint32_t casefold:1;
        uint32_t:14;
    };
} ext4_s_features_incompat_t;

typedef struct __attribute__((packed)) {
    uint32_t num_inodes;
    uint32_t num_blocks;
    uint32_t num_reserved_blocks;
    uint32_t num_unallocated_blocks;
    uint32_t num_unallocated_inodes;
    uint32_t superblock_block;
    uint32_t block_size;
    uint32_t fragment_size;
    uint32_t num_blocks_per_group;
    uint32_t num_fragments_per_group;
    uint32_t num_inodes_per_group;
    uint32_t mount_time;
    uint32_t write_time;
    uint16_t num_mounts;
    uint16_t remaining_mounts;
    uint16_t magic;
    uint16_t state;
    uint16_t error_action;
    uint16_t version_low;
    uint32_t last_check_time;
    uint32_t check_interval;
    uint32_t os;
    uint32_t version_high;
    uint16_t reserved_block_user;
    uint16_t reserved_block_group;

    // Dynamic superblock fields
    uint32_t first_non_reserved_inode;
    uint16_t inode_size;
    uint16_t superblock_block_group;
    uint32_t optional_features;
    ext4_s_features_incompat_t features_incompat;
    uint32_t writeable_features;
    uint8_t uuid[16];
    char volume_name[16];
    char last_mount_path[64];
    uint32_t compression_algorithm;
    uint8_t num_file_prealloc_blocks;
    uint8_t num_directory_prealloc_blocks;
    uint16_t num_expansoin_gdt_entries;
    uint8_t journal_uuid[16];
    uint32_t journal_inode;
    uint32_t journal_dev_number;
    uint32_t orphan_inode_list_head;
    uint32_t hash_seed[4];
    uint8_t directory_hash_algorithm;
    uint8_t journal_blocks_field;
    uint16_t group_desc_size;
    uint32_t mount_options;
    uint32_t first_metablock_group;
    uint32_t creation_time;
    uint32_t journal_indoe_backup[17];

    // 64-bit fields
    uint32_t num_blocks_high;
    uint32_t num_inodes_high;
    uint32_t num_unallocated_blocks_high;
    uint16_t min_inode_size;
    uint16_t min_inode_reservation_size;
    uint32_t misc_flags;
    uint16_t raid_num_blocks_read;
    uint16_t multi_mount_prevent_wait;
    uint64_t multi_mount_prevent_block;
    uint32_t num_blocks_before_return_to_current;
    uint8_t groups_per_flex;
    uint8_t metadata_checksum_algorithm;
    uint8_t encryption_version;

    pad_bytes(1);

    uint64_t total_kb_written;
    uint32_t active_snapshot_inode;
    uint32_t active_snapshot_seq_id;
    uint64_t active_snapshot_reserved_blocks;
    uint32_t disk_snapshot_list_head_inode;
    uint32_t num_errors;

    uint32_t first_error_time;
    uint32_t first_error_inode;
    uint64_t first_error_block;
    char first_error_function[32];
    uint32_t first_error_line_number;

    uint32_t recent_error_time;
    uint32_t recent_error_inode;
    uint64_t recent_error_block;
    char recent_error_function[32];
    uint32_t recent_error_line_number;

    char mount_options_str[64];
    uint32_t user_quota_inode;
    uint32_t group_quota_inode;
    uint32_t overhead_blocks_clusters;
    uint8_t backup_superblock_groups[8];
    uint8_t encryption_algorithms[4];
    uint8_t str2key_salt[16];
    uint32_t lost_found_inode;
    uint32_t project_tracker_inode;
    uint32_t uuid_checksum;

    uint8_t last_write_time_high;
    uint8_t last_mount_time_high;
    uint8_t creation_time_high;
    uint8_t last_consistancy_check_time_high;
    uint8_t first_error_time_high;
    uint8_t recent_error_time_high;

    uint8_t first_error_code;
    uint8_t recent_error_code;
    uint16_t filename_charset_encoding;
    uint16_t filename_charset_encoding_flags;

    pad_bytes(380);

    uint32_t checksum;
} ext4_superblock_t;

typedef struct __attribute__((packed)) {
    uint64_t free_clusters;
    uint32_t free_inodes;
    uint32_t used_directories;
} ext4_flex_block_info_t;

typedef struct __attribute__((packed)) {
    uint32_t block_usage_bitmap_low;
    uint32_t inode_usage_bitmap_low;
    uint32_t inode_table_addr_low;
    uint16_t num_unallocated_blocks_low;
    uint16_t num_unallocated_inodes_low;
    uint16_t num_directories_low;
    uint16_t features;
    uint32_t snapshot_exclude_bitmap_low;
    uint16_t block_checksum_low;
    uint16_t inode_checksum_low;
    uint16_t num_free_inodes_low;
    uint16_t checksum;

    // 64-bit fields
    uint32_t block_usage_bitmap_high;
    uint32_t inode_usage_bitmap_high;
    uint32_t inode_table_addr_high;
    uint16_t num_unallocated_blocks_high;
    uint16_t num_unallocated_inodes_high;
    uint16_t num_directories_high;
    uint16_t num_free_inodes_high;
    uint32_t snapshot_exclude_bitmap_high;
    uint16_t block_checksum_high;
    uint16_t inode_checksum_high;
    uint32_t reserved;
} ext4_block_group_descriptor_t;

typedef struct __attribute__((packed)) {
    uint16_t magic;
    uint16_t entries;
    uint16_t max_entries;
    uint16_t depth;
    uint32_t generation;
} ext4_extent_header_t;

typedef struct __attribute__((packed)) {
    uint32_t block;
    uint32_t next_node_low;
    uint16_t next_node_high;
    pad_bytes(2);
} ext4_extent_idx_t;

typedef struct __attribute__((packed)) {
    uint32_t block;
    uint16_t length;
    uint16_t start_high;
    uint32_t start_low;
} ext4_extent_t;

typedef struct __attribute__((packed)) {
    uint16_t file_mode;
    uint16_t uid_low;
    uint32_t size_low;
    uint32_t last_access;
    uint32_t last_change;
    uint32_t last_data_modification;
    uint32_t deletion_time;
    uint16_t gid_low;
    uint16_t hard_link_count;
    uint32_t block_count_low;
    uint32_t flags;
    uint32_t os_reserved_1;

    ext4_extent_header_t extent_hdr;
    uint32_t block_map[12];

    uint32_t file_version;
    uint32_t generation;
    uint32_t ext_attr_block_low;
    uint32_t size_high;
    uint32_t fragment_addr;
    uint8_t os_reserved_2[12];
    uint16_t extra_size;
    uint16_t checksum_high;
    uint32_t last_access_extra;
    uint32_t last_change_extra;
    uint32_t last_data_modification_extra;
    uint32_t creation_time;
    uint32_t creation_time_extra;
    uint32_t version_high;
    uint32_t project_id;
    pad_bytes(92);
} ext4_inode_t;

typedef struct __attribute__((packed)) {
    uint32_t inode;
    uint16_t entry_len;
    uint8_t name_len;
    uint8_t type;
} ext4_file_t;

typedef struct {
    void* buf;
    size_t pages;

    size_t size;
    long curr_pos;

    char eof;
} FILE;

extern bool ext4_is_initialised;

static inline int file_is_invalid(FILE* file) {return file == NULL || file->pages == 0 || file->buf == NULL;}

int ext4_initialise(dev_nvme_t* root_drive, size_t partition_start_lba);

int ext4_is_directory(const char* path);

FILE* ext4_read_file(const char* path);
int ext4_list_directory_contents(const char* path);
void ext4_close_file(FILE* file);
