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

static size_t ext4_split_path(char** split, char* path);

static ext4_file_t* ext4_find_file_in_directory(ext4_file_t* directory, const char* target_filename);

static size_t ext4_inode_from_path(const char* path);

static size_t ext4_get_inode_size(int inode);

static FILE* ext4_read_inode(int inode);

bool ext4_is_initialised = false;

static dev_nvme_t* drive;
static size_t partition_lba;

static __attribute__((aligned(NVME_PAGE_SIZE))) uint8_t ext4_info_buf[EXT4_INFO_SIZE];

static ext4_superblock_t* superblock = (void*)ext4_info_buf;
static ext4_block_group_descriptor_t* bg_desc = ((void*)ext4_info_buf) + sizeof(ext4_superblock_t);
static ext4_inode_t* inode_table = NULL;

int ext4_initialise(dev_nvme_t* root_drive, size_t partition_start_lba) {
    drive = root_drive;
    kernel_log("EXT4: Initialising... (Partition at drive %d LBA %d)", drive->id, partition_start_lba);

    kernel_log("EXT4: Reading Ext4 superblock and Block Group Descriptor 0 to %x", partition_start_lba, &superblock);
    errorif(nvme_read(drive, ext4_info_buf, partition_start_lba + 2, 3) == -1, return -1,
            "EXT4: Error: cannot read Ext4 info at LBA %d.", partition_start_lba);

    errorif(superblock->magic != EXT4_MAGIC, return -1, "EXT4: Error: not an Ext4 partition.");

    size_t num_block_groups1 = uint_div_ceil(superblock->num_blocks, superblock->num_blocks_per_group);
    size_t num_block_groups2 = uint_div_ceil(superblock->num_inodes, superblock->num_inodes_per_group);
    errorif(num_block_groups1 != num_block_groups2, return -1,
        "EXT4: Error: Inconsistant block group count (%d/%d = %d != %d = %d/%d).",
        superblock->num_blocks, superblock->num_blocks_per_group, num_block_groups1,
        num_block_groups2, superblock->num_inodes, superblock->num_inodes_per_group
    );

    kernel_log("EXT4: Set active partition to LBA %d", partition_start_lba);
    partition_lba = partition_start_lba;

    ext4_load_inode_table();

    ext4_is_initialised = true;
    return 0;
}

static int ext4_load_inode_table() {
    inode_table = VMM_alloc_pages_kernelmode(num_pages(superblock->num_inodes * sizeof(ext4_inode_t)), PAGE_SIZE_4KB);

    size_t lba = ext4_lba_from_block(bg_desc->inode_table_addr_low);
    size_t sectors = (superblock->inode_size * superblock->num_inodes_per_group) / NVME_SECTOR_SIZE;

    errorif(nvme_read(drive, (void*)inode_table, lba, sectors) == -1, return -1, "EXT4: Failed to read inode table.");

    kernel_log("EXT4: Loaded inode table at %x", inode_table);
    return 0;
}

static size_t ext4_lba_from_block(size_t block) {
    return partition_lba + ((1 << (superblock->block_size + 10)) / NVME_SECTOR_SIZE) * block;
}

static size_t ext4_lba_from_extent_tree(ext4_extent_header_t* extent_hdr) {
    errorif(extent_hdr->depth != 0, return -1, "EXT4: Non-leaf extent tree headers are currently unsupported.");

    ext4_extent_t* extent = (void*)(extent_hdr + 1);
    size_t start_block = (size_t)extent->start_high << 32 | extent->start_low;
    return ext4_lba_from_block(start_block);
}

static size_t ext4_lba_from_inode(size_t inode) {
    errorif((inode_table[inode-1].flags & EXT4_EXTENTS_FLAG) == 0, return -1, "EXT4: Error: volume does not support extent trees.");
    return ext4_lba_from_extent_tree(&(inode_table[inode-1].extent_hdr));
}

static size_t ext4_split_path(char** split, char* path) {
    size_t depth = 0;
    for (int i = 0; path[i]; i++) {
        if (path[i] != '/') continue;
        path[i] = '\0';
        if (path[i+1] == '\0') break;
        split[depth++] = path + i + 1;
    }

    split[depth] = NULL;
    return depth;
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
    ext4_file_t* directory_buf = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);

    static char path_copy[EXT4_MAX_PATH_LEN] = {};
    static char* path_split[EXT4_MAX_FILE_DEPTH + 1] = {};

    kernel_log("EXT4: Locating inode of \"%s\"", path);

    errorif(path[0] != '/', return -1, "EXT4: %s: Invalid path.", path);

    strcpy(path_copy, path);
    size_t depth = ext4_split_path(path_split, path_copy);

    size_t curr_inode = EXT4_ROOT_INODE;
    for (size_t i = 0; i < depth; i++) {
        size_t curr_directory_lba = ext4_lba_from_inode(curr_inode);
        errorif(curr_directory_lba == -1ULL, return -1, "EXT4: Failed to resolve LBA of inode %d", curr_inode);

        errorif(nvme_read(drive, directory_buf, curr_directory_lba, 8) == -1, return -1,
                "EXT4: Failed to read directory contents at LBA %d.", curr_directory_lba);

        ext4_file_t* next_file = ext4_find_file_in_directory(directory_buf, path_split[i]);
        errorif(next_file == NULL, return -1, "EXT4: %s: File not found.", path);
        curr_inode = next_file->inode;
    }

    kernel_log("EXT4: \"%s\" identified as inode %d", path, curr_inode);
    VMM_free_pages_kernelmode(directory_buf, 1);
    return curr_inode;
}

int ext4_is_directory(const char* path) {
    size_t inode = ext4_inode_from_path(path);
    if (inode == -1ull) return 0;
    return inode_table[inode-1].file_mode & EXT4_INODE_DIRECTORY_TYPE;
}

static size_t ext4_get_inode_size(int inode) {
    size_t size_low = inode_table[inode - 1].size_low;
    size_t size_high = inode_table[inode - 1].size_high;
    return size_high << 32 | size_low;
}

static FILE* ext4_read_inode(int inode) {
    kernel_log("EXT4: Reading data of inode %d.", inode);

    errorif((inode_table[inode-1].flags & EXT4_EXTENTS_FLAG) == 0, return NULL,
            "EXT4: Error: volume does not support extent trees.");

    ext4_extent_header_t* extent_header = &inode_table[inode-1].extent_hdr;
    ext4_extent_t* extents = (void*)(extent_header + 1);

    size_t size = ext4_get_inode_size(inode);
    size_t pages = num_pages(size);
    void* buf = VMM_alloc_pages_kernelmode(pages, PAGE_SIZE_4KB);
    void* curr_buf_ptr = buf;

    nvme_read_recipt_t* read_recipts = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);

    kernel_log("EXT4: %d extents found for inode %d", extent_header->entries, inode);
    for (int i = 0; i < extent_header->entries; i++) {
        size_t start_block = (size_t)extents[i].start_high << 32 | extents[i].start_low;
        size_t lba = ext4_lba_from_block(start_block);
        size_t sectors = (extents[i].length << (superblock->block_size + 10)) / NVME_SECTOR_SIZE;

        // Ensure sparse blocks are filled before reading further from disk
        if (i > 0) {
            size_t sparse_blocks = extents[i].block - (extents[i-1].block + extents[i-1].length);
            size_t sparse_bytes = sparse_blocks << (superblock->block_size + 10);
            memset(curr_buf_ptr, 0, sparse_bytes);
            curr_buf_ptr += sparse_bytes;
        }

        read_recipts[i] = nvme_read_async(drive, curr_buf_ptr, lba, sectors);

        curr_buf_ptr += sectors * NVME_SECTOR_SIZE;
    }

    errorif(nvme_accept_reads(drive, read_recipts, extent_header->entries) == -1, return NULL, "EXT4: Failed to read inode %d", inode);
    VMM_free_pages_kernelmode(read_recipts, 1);

    FILE* file = VMM_alloc_pages_kernelmode(num_pages(sizeof(FILE)), PAGE_SIZE_4KB);
    *file = (FILE){.buf = buf, .pages = pages, size = size};
    return file;
}

FILE* ext4_read_file(const char* path) {
    kernel_log("EXT4: Reading file %s.", path);

    size_t file_inode = ext4_inode_from_path(path);
    errorif(file_inode == -1ULL, return NULL, "EXT4: Cannot locate %s.", path);

    FILE* ret = ext4_read_inode(file_inode);
    errorif(file_is_invalid(ret), return NULL, "EXT4: Could not read %s", path);

    kernel_log("EXT4: Successfully read %s.", path);
    return ret;
}

int ext4_list_directory_contents(const char* path) {
    static char filename_buf[EXT4_MAX_FILENAME_LEN + 1];

    errorif(!ext4_is_directory(path), return -1, "EXT4: Error: cannot list contents of non-directory \"%s\"", path);

    FILE* dir = ext4_read_file(path);
    errorif(file_is_invalid(dir), return -1, "EXT4: Could not read directory \"%s\"", path);

    ext4_file_t* directory = (void*)dir->buf;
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
    VMM_free_pages_kernelmode(file->buf, file->pages);
    VMM_free_pages_kernelmode(file, num_pages(sizeof(FILE)));
}
