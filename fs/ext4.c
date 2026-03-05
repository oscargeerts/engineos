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

    kernel_log("EXT4: Set active partition to LBA %d", new_partition_lba);
    partition_lba = new_partition_lba;

    memset(&bg_desc, 0, sizeof(ext4_block_group_descriptor_t));
    nvme_read(&bg_desc, ext4_lba_from_block(2), 1);

    __attribute__((aligned(NVME_PAGE_SIZE))) ext4_inode_t inode_table[64];
    nvme_read(inode_table, ext4_lba_from_block(bg_desc.inode_table_addr_low), 32);

    return 0;
}

uint64_t ext4_lba_from_block(uint64_t block) {
    return partition_lba + ((1 << (superblock.block_size + 10)) / NVME_SECTOR_SIZE) * block;
}
