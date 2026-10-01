#pragma once

#include <stdint.h>

#include "../kernel/macros.h"

#define GPT_HEADER_LBA 1

//#define GPT_PARTITION_TYPE_ESP {0x11d2f81fc12a7328, 0x3bc93ec9a0004bba}
//#define GPT_PARTITION_TYPE_EXT4 {0x477284830fc63daf, 0xe47d47d8693d798e}
#define GPT_PARTITION_TYPE_ESP 0x3bc93ec9a0004bba11d2f81fc12a7328uwb
#define GPT_PARTITION_TYPE_EXT4 0xe47d47d8693d798e477284830fc63dafuwb

typedef __uint128_t uint128_t;

typedef struct __attribute__((packed)) {
    uint64_t signature;
    uint32_t revision;
    uint32_t header_size;
    uint32_t checksum;

    pad_bytes(4);

    uint64_t header_lba;
    uint64_t alternate_header_lba;
    uint64_t first_usable_block;
    uint64_t last_usable_block;

    uint8_t guid[16];

    uint64_t partition_array_lba;
    uint32_t num_partitions;
    uint32_t partition_entry_size;
    uint32_t partition_array_checksum;

    pad_bytes(420);
} gpt_partition_header_t;

typedef struct {
    uint128_t type;
    uint128_t guid;
    uint64_t start;
    uint64_t end;
    uint64_t attributes;
    char name[72];
} gpt_partition_t;

int gpt_parse_partitions();
