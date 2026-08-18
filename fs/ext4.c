#include <stdint.h>

#include "ext4.h"

#include "../kernel/debug.h"
#include "../kernel/macros.h"
#include "../kernel/memory.h"

#include "../arch/x86/time.h"

#include "../drivers/nvme.h"

#include "../shell/shell.h"

static int ext4_load_inode_table();

static size_t ext4_lba_from_block(size_t block);
static size_t ext4_lba_from_extent_tree(ext4_extent_header_t* extent_hdr);
static size_t ext4_lba_from_inode(size_t inode);

static void ext4_split_path(char** split, char* path);

static ext4_file_t* ext4_find_file_in_directory(ext4_file_t* directory, const char* target_filename);

static size_t ext4_inode_from_path(const char* path);

static size_t ext4_get_inode_size(int inode);

static FILE* ext4_read_inode(int inode);

static size_t partition_lba;

static __attribute__((aligned(NVME_PAGE_SIZE), noinit)) ext4_superblock_t superblock;
static __attribute__((aligned(NVME_PAGE_SIZE), noinit)) ext4_block_group_descriptor_t bg_desc;
static ext4_inode_t* inode_table = NULL;

int ext4_set_partition(size_t new_partition_lba) {
    kernel_log("EXT4: Setting active partition to LBA %d", new_partition_lba);

    kernel_log("EXT4: Reading Ext4 superblock of partition LBA %d to %x", new_partition_lba, &superblock);
    memset(&superblock, 0, sizeof(ext4_superblock_t));
    errorif(nvme_read(&superblock, new_partition_lba + 2, 2) == -1, -1,
            "EXT4: Error: cannot read superblock at LBA %d.", new_partition_lba);

    errorif(superblock.magic != EXT4_MAGIC, -1, "EXT4: Error: not an Ext4 partition.");

    size_t num_block_groups1 = superblock.num_blocks / superblock.num_blocks_per_group; 
    size_t num_block_groups2 = superblock.num_inodes / superblock.num_inodes_per_group; 
    errorif(num_block_groups1 != num_block_groups2, -1, "EXT4: Error: Inconsistant block group count.");

    kernel_log("EXT4: Reading Ext4 Block Group Descriptor 0 of partition LBA %d to %x", new_partition_lba, &bg_desc);
    memset(&bg_desc, 0, sizeof(ext4_block_group_descriptor_t));
    errorif(nvme_read(&bg_desc, new_partition_lba + 4, 1) == -1, -1,
            "EXT4: Error: cannot read Block Group Descriptor at LBA %d.", new_partition_lba + 4);

    kernel_log("EXT4: Set active partition to LBA %d", new_partition_lba);
    partition_lba = new_partition_lba;

    inode_table = VMM_alloc_pages((superblock.num_inodes * sizeof(ext4_inode_t)) / PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    ext4_load_inode_table();

    return 0;
}

static int ext4_load_inode_table() {
    kernel_log("EXT4: Loading inode table at %x", inode_table);

    size_t lba = ext4_lba_from_block(bg_desc.inode_table_addr_low);
    size_t sectors = (superblock.inode_size * superblock.num_inodes_per_group) / NVME_SECTOR_SIZE;

    for (size_t j = 0; j < sectors; j += NVME_MAX_TRANSFER_SECTORS) {
        size_t read_blocks = (sectors - j <= NVME_MAX_TRANSFER_SECTORS) ? sectors - j : NVME_MAX_TRANSFER_SECTORS;
        errorif(nvme_read((void*)inode_table + j*NVME_SECTOR_SIZE, lba + j, read_blocks) == -1, -1,
                "EXT4: Failed to read inode table.");
    }

    return 0;
}

static size_t ext4_lba_from_block(size_t block) {
    return partition_lba + ((1 << (superblock.block_size + 10)) / NVME_SECTOR_SIZE) * block;
}

static size_t ext4_lba_from_extent_tree(ext4_extent_header_t* extent_hdr) {
    errorif(extent_hdr->depth != 0, -1, "EXT4: Non-leaf extent tree headers are currently unsupported.");

    ext4_extent_t* extent = (void*)(extent_hdr + 1);
    size_t start_block = (size_t)extent->start_high << 32 | extent->start_low;
    return ext4_lba_from_block(start_block);
}

static size_t ext4_lba_from_inode(size_t inode) {
    errorif((inode_table[inode-1].flags & EXT4_EXTENTS_FLAG) == 0, -1, "EXT4: Error: volume does not support extent trees.");

    size_t lba = ext4_lba_from_extent_tree(&(inode_table[inode-1].extent_hdr));
    return lba;
}

static void ext4_split_path(char** split, char* path) {
    if (!strcmp(path, "/")) {
        *split = NULL;
        return;
    }

    uint32_t depth = 0;
    for (int i = 0; path[i]; i++) {
        if (path[i] != '/') continue;

        path[i] = '\0';
        split[depth++] = path + i + 1;
    }
    split[depth] = NULL;
}

static ext4_file_t* ext4_find_file_in_directory(ext4_file_t* directory, const char* target_filename) {
    static char filename_buf[EXT4_MAX_FILENAME_LEN + 1];

    ext4_file_t* curr = directory;
    while (curr->inode != 0) {
        memset(filename_buf, 0, EXT4_MAX_FILENAME_LEN + 1);
        memcpy(filename_buf, curr + 1, curr->name_len);

        if (strncmp(target_filename, filename_buf, curr->name_len) == 0) return curr;

        curr = (void*)curr + curr->entry_len;
    }

    return NULL;
}

static size_t ext4_inode_from_path(const char* path) {
    ext4_file_t* directory_buf = VMM_alloc_pages(1, PAGE_SIZE_4KB);

    static char path_copy[EXT4_MAX_PATH_LEN] = {};
    static char* path_split[EXT4_MAX_FILE_DEPTH + 1] = {};

    kernel_log("EXT4: Locating inode of \"%s\"", path);

    errorif(path[0] != '/', -1, "EXT4: %s: Invalid path.", path);

    strcpy(path_copy, path);
    ext4_split_path(path_split, path_copy);

    size_t curr_inode = EXT4_ROOT_INODE;
    for (int i = 0; path_split[i] && i < EXT4_MAX_FILE_DEPTH; i++) {
        size_t curr_directory_lba = ext4_lba_from_inode(curr_inode);
        errorif(curr_directory_lba == -1ULL, -1, "EXT4: Failed to resolve LBA of inode %d", curr_inode);

        errorif(nvme_read(directory_buf, curr_directory_lba, 8) == -1, -1,
                "EXT4: Failed to read directory contents at LBA %d.", curr_directory_lba);

        ext4_file_t* next_file = ext4_find_file_in_directory(directory_buf, path_split[i]);
        errorif(next_file == NULL, -1, "EXT4: %s: File not found.", path);
        curr_inode = next_file->inode;
    }

    kernel_log("EXT4: \"%s\" identified as inode %d", path, curr_inode);
    VMM_free_pages(directory_buf, 1, PAGE_SIZE_4KB);
    return curr_inode;
}

int ext4_is_directory(const char* path) {
    size_t inode = ext4_inode_from_path(path);

    return inode_table[inode-1].file_mode & EXT4_INODE_DIRECTORY_TYPE;
}

static size_t ext4_get_inode_size(int inode) {
    size_t size_low = inode_table[inode - 1].size_low;
    size_t size_high = inode_table[inode - 1].size_high;
    return size_high << 32 | size_low;
}

static FILE* ext4_read_inode(int inode) {
    kernel_log("EXT4: Reading data of inode %d.", inode);

    errorif((inode_table[inode-1].flags & EXT4_EXTENTS_FLAG) == 0, NULL,
            "EXT4: Error: volume does not support extent trees.");

    ext4_extent_header_t* extent_header = &inode_table[inode-1].extent_hdr;
    ext4_extent_t* extents = (void*)(extent_header + 1);

    size_t size = ext4_get_inode_size(inode);
    size_t frames = size / FRAME_SIZE + 1;
    void* buf = VMM_alloc_pages(frames, PAGE_SIZE_4KB);
    void* curr_buf_ptr = buf;

    kernel_log("EXT4: %d extents found for inode %d", extent_header->entries, inode);
    for (int i = 0; i < extent_header->entries; i++) {
        size_t start_block = (size_t)extents[i].start_high << 32 | extents[i].start_low;
        size_t lba = ext4_lba_from_block(start_block);
        size_t sectors = (extents[i].length << (superblock.block_size + 10)) / NVME_SECTOR_SIZE;

        // Ensure sparse blocks are filled before reading further from disk
        if (i > 0) {
            size_t sparse_blocks = extents[i].block - (extents[i-1].block + extents[i-1].length);
            size_t sparse_bytes = sparse_blocks << (superblock.block_size + 10);
            memset(curr_buf_ptr, 0, sparse_bytes);
            curr_buf_ptr += sparse_bytes;
        }

        for (size_t j = 0; j < sectors; j += NVME_MAX_TRANSFER_SECTORS) {
            size_t read_blocks = (sectors - j <= NVME_MAX_TRANSFER_SECTORS) ? sectors - j : NVME_MAX_TRANSFER_SECTORS;
            errorif(nvme_read(curr_buf_ptr + j*NVME_SECTOR_SIZE, lba + j, read_blocks) == -1, NULL,
                    "EXT4: Failed to read inode %d", inode);
        }

        curr_buf_ptr += sectors * NVME_SECTOR_SIZE;
    }

    FILE* file = VMM_alloc_pages(1, PAGE_SIZE_4KB);
    *file = (FILE){.frames = frames, .buf = buf, .size = size};
    return file;
}

FILE* ext4_read_file(const char* path) {
    kernel_log("EXT4: Reading file %s.", path);

    size_t file_inode = ext4_inode_from_path(path);
    errorif(file_inode == -1ULL, NULL, "EXT4: Cannot locate %s.", path);

    FILE* ret = ext4_read_inode(file_inode);
    errorif(file_is_invalid(ret), NULL, "EXT4: Could not read %s", path);

    kernel_log("EXT4: Successfully Read %s to %x.", path, ret->buf);
    return ret;
}

int ext4_list_directory_contents(const char* path) {
    errorif(!ext4_is_directory(path), -1, "EXT4: Error: cannot list contents of non-directory \"%s\"", path);

    FILE* dir = ext4_read_file(path);
    errorif(file_is_invalid(dir), -1, "EXT4: Could not read directory \"%s\"", path);

    ext4_file_t* directory = (void*)dir->buf;
    char filename_buf[EXT4_MAX_FILENAME_LEN + 1];
    while (directory->inode != 0) {
        memset(filename_buf, 0, EXT4_MAX_FILENAME_LEN + 1);
        memcpy(filename_buf, directory + 1, directory->name_len);
        sh_printf("%s%s\n", filename_buf, directory->type == EXT4_FILETYPE_DIRECTORY ? "/" : "");

        directory = (void*)directory + directory->entry_len;
    }

    ext4_close_file(dir);

    return 0;
}

void ext4_close_file(FILE* file) {
    VMM_free_pages(file->buf, file->frames, PAGE_SIZE_4KB);
    VMM_free_pages(file, 1, PAGE_SIZE_4KB);
}
