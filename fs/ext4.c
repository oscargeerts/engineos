#include <stdint.h>

#include "ext4.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"

#include "../drivers/nvme.h"

#include "../shell/shell.h"

static int ext4_load_inode_table();

static uint64_t ext4_lba_from_block(uint64_t block);
static uint64_t ext4_lba_from_extent_tree(ext4_extent_header_t* extent_hdr);

static uint64_t ext4_lba_from_inode(uint64_t inode);

static void ext4_split_path(char** split, char* path);

static ext4_file_t* ext4_find_file_in_directory(ext4_file_t* directory, const char* target_filename);

static uint64_t ext4_inode_from_path(const char* path);

static int ext4_read_inode(uint8_t* buf, int inode);

static uint64_t partition_lba;

static __attribute__((aligned(NVME_PAGE_SIZE))) ext4_superblock_t superblock;
static __attribute__((aligned(NVME_PAGE_SIZE))) ext4_block_group_descriptor_t bg_desc;
static __attribute__((aligned(NVME_PAGE_SIZE))) ext4_inode_t inode_table[EXT4_MAX_INODES];

int ext4_set_partition(uint64_t new_partition_lba) {
    kernel_log("EXT4: Setting active partition to LBA %d", new_partition_lba);

    kernel_log("EXT4: Reading Ext4 superblock of partition LBA %d to %x", new_partition_lba, &superblock);
    memset(&superblock, 0, sizeof(ext4_superblock_t));
    errorif(nvme_read(&superblock, new_partition_lba + 2, 2) == -1, -1,
            "EXT4: Error: cannot read superblock at LBA %d.", new_partition_lba);

    errorif(superblock.magic != EXT4_MAGIC, -1, "EXT4: Error: not an Ext4 partition.");

    uint64_t num_block_groups1 = superblock.num_blocks / superblock.num_blocks_per_group; 
    uint64_t num_block_groups2 = superblock.num_inodes / superblock.num_inodes_per_group; 
    errorif(num_block_groups1 != num_block_groups2, -1, "EXT4: Error: Inconsistant block group count.");

    kernel_log("EXT4: Reading Ext4 Block Group Descriptor 0 of partition LBA %d to %x", new_partition_lba, &bg_desc);
    memset(&bg_desc, 0, sizeof(ext4_block_group_descriptor_t));
    errorif(nvme_read(&bg_desc, new_partition_lba + 4, 1) == -1, -1,
            "EXT4: Error: cannot read Block Group Descriptor at LBA %d.", new_partition_lba + 4);

    kernel_log("EXT4: Set active partition to LBA %d", new_partition_lba);
    partition_lba = new_partition_lba;

    ext4_load_inode_table();

    return 0;
}

static int ext4_load_inode_table() {
    kernel_log("EXT4: Loading inode table at %x", inode_table);

    uint64_t lba = ext4_lba_from_block(bg_desc.inode_table_addr_low);
    uint64_t sectors = (superblock.inode_size * superblock.num_inodes_per_group) / NVME_SECTOR_SIZE;

    for (uint64_t j = 0; j < sectors; j += NVME_MAX_TRANSFER_SECTORS) {
        uint64_t read_blocks = (sectors - j <= NVME_MAX_TRANSFER_SECTORS) ? sectors - j : NVME_MAX_TRANSFER_SECTORS;
        errorif(nvme_read((void*)inode_table + j*NVME_SECTOR_SIZE, lba + j, read_blocks) == -1, -1,
                "EXT4: Failed to read inode table.");
    }

    return 0;
}

static uint64_t ext4_lba_from_block(uint64_t block) {
    return partition_lba + ((1 << (superblock.block_size + 10)) / NVME_SECTOR_SIZE) * block;
}

static uint64_t ext4_lba_from_extent_tree(ext4_extent_header_t* extent_hdr) {
    errorif(extent_hdr->depth != 0, -1, "EXT4: Non-leaf extent tree headers are currently unsupported.");

    ext4_extent_t* extent = (void*)(extent_hdr + 1);
    uint64_t start_block = (uint64_t)extent->start_high << 32 | extent->start_low;
    return ext4_lba_from_block(start_block);
}

static uint64_t ext4_lba_from_inode(uint64_t inode) {
    errorif((inode_table[inode-1].flags & EXT4_EXTENTS_FLAG) == 0, -1, "EXT4: Error: volume does not support extent trees.");

    uint64_t lba = ext4_lba_from_extent_tree(&(inode_table[inode-1].extent_hdr));
    return lba;
}

static void ext4_split_path(char** split, char* path) {
    uint32_t depth = 0;
    for (int i = 0; path[i]; i++) {
        if (path[i] != '/') continue;

        path[i] = '\0';
        split[depth++] = path + i + 1;
    }

    if (*split[depth-1] == '\0') split[depth-1] = NULL;
}

static ext4_file_t* ext4_find_file_in_directory(ext4_file_t* directory, const char* target_filename) {
    char filename_buf[EXT4_MAX_FILENAME_LEN + 1];

    ext4_file_t* curr = directory;
    while (curr->inode != 0) {
        memset(filename_buf, 0, EXT4_MAX_FILENAME_LEN + 1);
        memcpy(filename_buf, curr + 1, curr->name_len);

        if (strncmp(target_filename, filename_buf, curr->name_len) == 0) return curr;

        curr = (void*)curr + curr->entry_len;
    }

    return NULL;
}

static uint64_t ext4_inode_from_path(const char* path) {
    static ext4_file_t directory_buf[256] = {};

    char path_copy[EXT4_MAX_PATH_LEN] = {};
    char* path_split[EXT4_MAX_FILE_DEPTH + 1] = {};

    kernel_log("EXT4: Locating inode of \"%s\"", path);

    errorif(path[0] != '/', -1, "EXT4: %s: Invalid path.", path);

    strcpy(path_copy, path);
    ext4_split_path(path_split, path_copy);

    uint64_t curr_inode = EXT4_ROOT_INODE;
    for (int i = 0; path_split[i] && i < EXT4_MAX_FILE_DEPTH; i++) {
        uint64_t curr_directory_lba = ext4_lba_from_inode(curr_inode);
        errorif(curr_directory_lba == -1ULL, -1, "EXT4: Failed to resolve LBA of inode %d", curr_inode);

        errorif(nvme_read(directory_buf, curr_directory_lba, 8) == -1, -1,
                "EXT4: Failed to read directory contents at LBA %d.", curr_directory_lba);

        ext4_file_t* next_file = ext4_find_file_in_directory(directory_buf, path_split[i]);
        errorif(next_file == NULL, -1, "EXT4: %s: File not found.", path);
        curr_inode = next_file->inode;
    }

    kernel_log("EXT4: \"%s\" identified as inode %d", path, curr_inode);
    return curr_inode;
}

int ext4_is_directory(const char* path) {
    uint64_t inode = ext4_inode_from_path(path);

    return inode_table[inode-1].file_mode & EXT4_INODE_DIRECTORY_TYPE;
}

static int ext4_read_inode(uint8_t* buf, int inode) {
    kernel_log("EXT4: Reading data of inode %d to %x", inode, buf);

    errorif((inode_table[inode-1].flags & EXT4_EXTENTS_FLAG) == 0, -1,
            "EXT4: Error: volume does not support extent trees.");

    ext4_extent_header_t* extent_header = &inode_table[inode-1].extent_hdr;
    ext4_extent_t* extents = (void*)(extent_header + 1);

    kernel_log("EXT4: %d extents found for inode %d", extent_header->entries, inode);
    for (int i = 0; i < extent_header->entries; i++) {
        uint64_t lba = ext4_lba_from_block((uint64_t)extents[i].start_high << 32 | extents[i].start_low);
        uint64_t sectors = extents[i].length * (1 << (superblock.block_size + 10)) / NVME_SECTOR_SIZE;

        // Ensure page-aligmnent of buffer for the larger reads.
        while((uint64_t)buf & 0xfff) {
            nvme_read(buf, lba++, 1);
            buf += NVME_SECTOR_SIZE;
            sectors--;
        }

        for (uint64_t j = 0; j < sectors; j += NVME_MAX_TRANSFER_SECTORS) {
            uint64_t read_blocks = (sectors - j <= NVME_MAX_TRANSFER_SECTORS) ? sectors - j : NVME_MAX_TRANSFER_SECTORS;
            errorif(nvme_read(buf + j*NVME_SECTOR_SIZE, lba + j, read_blocks) == -1, -1,
                    "EXT4: Failed to read inode %d", inode);
        }

        buf += sectors * NVME_SECTOR_SIZE;
    }

    return 0;
}

int ext4_read_file(uint8_t* buf, const char* path) {
    kernel_log("EXT4: Reading file %s to %x", path, buf);

    uint64_t file_inode = ext4_inode_from_path(path);
    errorif(file_inode == -1ULL, -1, "EXT4: Cannot locate %s.", path);

    ext4_read_inode(buf, file_inode);

    kernel_log("EXT4: Read file %s to %x", path, buf);
    return 0;
}

int ext4_list_directory_contents(const char* path) {
    __attribute__((aligned(NVME_PAGE_SIZE))) uint8_t dir_buf[NVME_PAGE_SIZE];

    errorif(!ext4_is_directory(path), -1, "EXT4: Error: cannot list contents of non-directory \"%s\"", path);
    errorif(ext4_read_file(dir_buf, path) == -1, -1, "EXT4: Could not read directory \"%s\"", path);

    ext4_file_t* directory = (void*)dir_buf;
    char filename_buf[EXT4_MAX_FILENAME_LEN + 1];
    while (directory->inode != 0) {
        memset(filename_buf, 0, EXT4_MAX_FILENAME_LEN + 1);
        memcpy(filename_buf, directory + 1, directory->name_len);
        sh_printf("%s%s\n", filename_buf, directory->type == EXT4_FILETYPE_DIRECTORY ? "/" : "");

        directory = (void*)directory + directory->entry_len;
    }

    return 0;
}
