#include <stdint.h>

#include "ext4.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"

#include "../drivers/nvme.h"

static __attribute__((aligned(NVME_PAGE_SIZE))) ext4_superblock_t superblock;

int ext4_set_partition(uint64_t partition_lba) {
    kernel_log("EXT4: Setting active partition to LBA %d", partition_lba);

    kernel_log("EXT4: Reading Ext4 superblock of partition LBA %d to %x", partition_lba, &superblock);
    memset(&superblock, 0, sizeof(ext4_superblock_t));
    errorif(nvme_read(&superblock, partition_lba + 2, 2) == -1, 
            "EXT4: Error: cannot read superblock at LBA %d.", partition_lba);

    errorif(superblock.magic != EXT4_MAGIC, "EXT4: Error: not an Ext4 partition.");

    uint64_t num_block_groups1 = superblock.num_blocks / superblock.num_blocks_per_group; 
    uint64_t num_block_groups2 = superblock.num_inodes / superblock.num_inodes_per_group; 
    errorif(num_block_groups1 != num_block_groups2, "EXT4: Error: Inconsistant block group count.");

    kernel_log("EXT4: Set active partition to LBA %d", partition_lba);
    return 0;
}
