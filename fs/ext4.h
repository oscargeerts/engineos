#pragma once

#include <stdint.h>

#define EXT4_MAGIC 0xef53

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
    uint32_t required_features;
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

    uint8_t _pad1;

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

    uint8_t _pad2[380];
    
    uint32_t checksum;
} ext4_superblock_t;

int ext4_set_partition(uint64_t partition_lba);
