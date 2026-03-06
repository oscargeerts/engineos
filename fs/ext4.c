#include <stdint.h>

#include "ext4.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"

#include "../drivers/nvme.h"

static uint64_t partition_lba;

static __attribute__((aligned(NVME_PAGE_SIZE))) ext4_superblock_t superblock;
static __attribute__((aligned(NVME_PAGE_SIZE))) ext4_block_group_descriptor_t bg_desc;

int ext4_set_partition(uint64_t new_partition_lba) {
    kernel_log("EXT4: Setting active partition to LBA %d", new_partition_lba);

    kernel_log("EXT4: Reading Ext4 superblock of partition LBA %d to %x", new_partition_lba, &superblock);
    memset(&superblock, 0, sizeof(ext4_superblock_t));
    errorif(nvme_read(&superblock, new_partition_lba + 2, 2) == -1,
            "EXT4: Error: cannot read superblock at LBA %d.", new_partition_lba);

    errorif(superblock.magic != EXT4_MAGIC, "EXT4: Error: not an Ext4 partition.");

    uint64_t num_block_groups1 = superblock.num_blocks / superblock.num_blocks_per_group; 
    uint64_t num_block_groups2 = superblock.num_inodes / superblock.num_inodes_per_group; 
    errorif(num_block_groups1 != num_block_groups2, "EXT4: Error: Inconsistant block group count.");

    kernel_log("EXT4: Reading Ext4 Block Group Descriptor 0 of partition LBA %d to %x", new_partition_lba, &bg_desc);
    memset(&bg_desc, 0, sizeof(ext4_block_group_descriptor_t));
    errorif(nvme_read(&bg_desc, new_partition_lba + 4, 1) == -1,
            "EXT4: Error: cannot read Block Group Descriptor at LBA %d.", new_partition_lba + 4);

    kernel_log("EXT4: Set active partition to LBA %d", new_partition_lba);
    partition_lba = new_partition_lba;

    return 0;
}

uint64_t ext4_lba_from_block(uint64_t block) {
    return partition_lba + ((1 << (superblock.block_size + 10)) / NVME_SECTOR_SIZE) * block;
}

uint64_t ext4_lba_from_extent_tree(ext4_extent_header_t* extent_hdr) {
    errorif(extent_hdr->depth != 0, "EXT4: Non-leaf extent tree headers are currently unsupported.");

    ext4_extent_t* extent = (void*)(extent_hdr + 1);
    uint64_t start_block = (uint64_t)extent->start_high << 32 | extent->start_low;
    return ext4_lba_from_block(start_block);
}

uint64_t ext4_lba_from_inode(uint64_t inode) {
    __attribute__((aligned(NVME_PAGE_SIZE))) ext4_inode_t inode_table[64];

    errorif(nvme_read(inode_table, ext4_lba_from_block(bg_desc.inode_table_addr_low), 32) == -1,
            "EXT4: Error reading inode table.");

    uint64_t idx = inode - 1 % superblock.num_inodes_per_group;
    errorif((inode_table[idx].flags & EXT4_EXTENTS_FLAG) == 0, "EXT4: Error: volume does not support extent trees.");

    return ext4_lba_from_extent_tree(&(inode_table[idx].extent_hdr));
}
