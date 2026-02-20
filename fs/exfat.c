#include <stdint.h>

#include "exfat.h"

#include "../kernel/memory.h"
#include "../kernel/print.h"

#include "../drivers/nvme.h"

#include "../shell/shell.h"
#include "../shell/shutils.h"

ef_headers_t ef_headers;
ef_file_t ef_root_dir_file;

uint32_t ef_boot_checksum(uint8_t* boot_sectors) {
    uint32_t n = EXFAT_SECTOR_SIZE * (EXFAT_NUM_BOOT_SECTORS - 1);

    uint32_t checksum = 0;
    for (uint32_t i = 0; i < n; i++) {
        if (i == 106 || i == 107 || i == 112) continue;
        checksum = ((checksum & 1) ? 0x80000000 : 0) + (checksum>>1) + (uint32_t)boot_sectors[i];
    }

    return checksum;
}

void ef_print_headers() {
    kernel_log(
        "partition_offset = %x\nvolume_length = %x\nFAT_offset = %x\nFAT_length = %x\ncluster_heap_offset = %x\ncluster_count = %x\nroot_dir_cluster = %x\nserial_number = %x\nflags = %x\nbyte_to_sector_shift = %x\nsector_to_cluster_shift = %x\nnum_FATs = %x\ndrive_id = %x\npercent_full = %x\n", 
        ef_headers.partition_offset,
        ef_headers.volume_length,
        ef_headers.FAT_offset,
        ef_headers.FAT_length,
        ef_headers.cluster_heap_offset,
        ef_headers.cluster_count,
        ef_headers.root_dir_cluster,
        ef_headers.serial_number,
        ef_headers.flags,
        ef_headers.byte_to_sector_shift,
        ef_headers.sector_to_cluster_shift,
        ef_headers.num_FATs,
        ef_headers.drive_id,
        ef_headers.percent_full
    );
}

int ef_set_partition(uint64_t partition_lba) {
    kernel_log("ExFAT: Setting active partition to LBA %x", partition_lba);

    memset(&ef_headers, 0, sizeof(ef_headers_t));
    if (nvme_read(&ef_headers, partition_lba, 1) == -1) {
        kernel_log("ExFAT: Failed to read header partition %x", partition_lba);
        return -1;
    }
    if (ef_headers.filesystem_name != EXFAT_FILESYSTEM_LABEL) {
        kernel_log("ExFAT: LBA %x does not contain ExFAT partition.", partition_lba);
        return -1;
    }

    ef_headers.partition_offset = partition_lba;

    ef_root_dir_file.info.start_cluster = ef_headers.root_dir_cluster;
    ef_root_dir_file.entry.flags = EXFAT_IS_DIRECTORY;

    kernel_log("ExFAT: Set active partition to LBA %x", partition_lba);
    return 0;
}

uint64_t ef_lba_from_cluster(uint64_t cluster) {
    return ef_headers.partition_offset + ef_headers.cluster_heap_offset + ((cluster-2) << ef_headers.sector_to_cluster_shift);
}

void ef_split_path(char** split, char* path) {
    uint32_t depth = 0;
    for (int i = 0; path[i]; i++) {
        if (path[i] != '/') continue;

        path[i] = '\0';
        split[depth++] = path + i + 1;
    }

    if (*split[depth-1] == '\0') split[depth-1] = NULL;
}

int ef_get_file_name(char* buf, ef_file_entry_t* file_entry) {
    kernel_log("ExFAT: Getting file name for file entry %x", file_entry);

    if (file_entry->entry_type != EXFAT_FILE_ENTRY_TYPE){
        kernel_log("ExFAT: %x: Invalid file entry.", file_entry);
        return -1;
    }

    ef_file_name_entry_t* curr_file_name_entry;

    uint64_t buf_idx = 0;
    for (uint32_t i = 2; i <= file_entry->entry_count; i++) {
        curr_file_name_entry = (ef_file_name_entry_t*)(file_entry + i);

        for (uint32_t j = 0; j < 15; j++) {
            buf[buf_idx] = (char)(curr_file_name_entry->name[j] & 0xff);
            buf_idx++;
        }
    }

    kernel_log("ExFAT: %x identified as \"%s\"", file_entry, buf);

    return 0;
}

uint16_t ef_is_directory(ef_file_t* file) {
    return (file->entry.flags & EXFAT_IS_DIRECTORY);
}

int ef_list_directory_contents(ef_file_t* directory) {
    kernel_log("ExFAT: Listing directory contents of cluster %d", directory->info.start_cluster);

    if (!ef_is_directory(directory)) {
        kernel_log("ExFAT: Not a directory.");
        return -1;
    }

    ef_file_entry_t directory_contents[EXFAT_FILE_ENTRIES_PER_CLUSTER];

    uint64_t lba = ef_lba_from_cluster(directory->info.start_cluster);
    if (nvme_read(directory_contents, lba, 1<<ef_headers.sector_to_cluster_shift) == -1) {
        kernel_log("ExFAT: Failed to read directory contents at LBA %x.", lba);
        return -1;
    }

    for (int i = 0; i < EXFAT_FILE_ENTRIES_PER_CLUSTER; i++) {
        if (directory_contents[i].entry_type != EXFAT_FILE_ENTRY_TYPE) continue;

        char buf[EXFAT_MAX_FILENAME_LENGTH] = {};
        ef_get_file_name(buf, directory_contents + i);
        uint8_t is_dir = ef_is_directory((void*)(directory_contents + i));

        sh_printf("%s%s\n", buf, is_dir ? "/" : "");
    }

    return 0;
}

int ef_find_file_in_directory(ef_file_entry_t* directory, const char* target_filename) {
    static char filename_buf[EXFAT_MAX_FILENAME_LENGTH] = {};

    for (int i = 0; i < EXFAT_FILE_ENTRIES_PER_CLUSTER; i++) {
        if (directory[i].entry_type != EXFAT_FILE_ENTRY_TYPE) continue;

        memset(filename_buf, 0, EXFAT_MAX_FILENAME_LENGTH);
        ef_get_file_name(filename_buf, directory + i);

        if (memcmp(target_filename, filename_buf, strlen(filename_buf)) == 0) {
            return i;
        }
    }

    return -1;
}

int ef_get_file(ef_file_t* filebuf, const char* path) {
    static ef_file_entry_t directory_buf[EXFAT_FILE_ENTRIES_PER_CLUSTER] = {};

    char path_copy[EXFAT_MAX_FILENAME_LENGTH*EXFAT_MAX_FILE_DEPTH] = {};
    char* path_split[EXFAT_MAX_FILE_DEPTH + 1] = {};

    kernel_log("ExFAT: Retrieving file entry for %s", path);

    if (path[0] != '/') {
        kernel_log("ExFAT: %s: Invalid path.", path);
        return -1;
    }

    strcpy(path_copy, path);
    ef_split_path(path_split, path_copy);

    uint64_t curr_directory_lba = ef_lba_from_cluster(ef_headers.root_dir_cluster);
    int file_idx = 0;
    for (int i = 0; path_split[i] && i < EXFAT_MAX_FILE_DEPTH; i++) {
        if (nvme_read(directory_buf, curr_directory_lba, 1<<ef_headers.sector_to_cluster_shift) == -1) {
            kernel_log("ExFAT: Failed to read directory contents at LBA %x.", curr_directory_lba);
            return -1;
        }

        char* next_file = path_split[i];
        file_idx = ef_find_file_in_directory(directory_buf, next_file);
        if (file_idx == -1) {
            kernel_log("ExFAT: %s: File not found.", path);
            return -1;
        }

        ef_file_info_entry_t info = ((ef_file_info_entry_t*)directory_buf)[file_idx + 1];
        uint64_t next_directory_cluster = info.start_cluster;
        curr_directory_lba = ef_lba_from_cluster(next_directory_cluster);
    }

    memcpy(filebuf, directory_buf + file_idx, sizeof(ef_file_entry_t)*(directory_buf[file_idx].entry_count));
    kernel_log("ExFAT: File entry found for %s", path);
    return 0;
}

uint64_t ef_get_file_lba(const char* path) {
    kernel_log("ExFAT: Finding LBA of file %s", path);

    ef_file_t file = {};
    if (ef_get_file(&file, path) == -1) {
        kernel_log("ExFAT: Cannot locate %s.", path);
        return -1;
    }

    return ef_lba_from_cluster(file.info.start_cluster);
}

int ef_read_file(uint8_t* buf, const char* path) {
    kernel_log("ExFAT: Reading file %s to %x", path, buf);

    ef_file_t file = {};
    if (ef_get_file(&file, path) == -1) {
        kernel_log("ExFAT: Cannot locate %s.", path);
        return -1;
    }

    uint64_t start_lba = ef_lba_from_cluster(file.info.start_cluster);
    uint64_t file_size = file.info.file_size;
    uint64_t file_blocks = file_size / EXFAT_SECTOR_SIZE + 1;

    for (uint64_t i = 0; i < file_blocks; i += NVME_MAX_TRANSFER_BLOCKS) {
        uint64_t read_blocks =  (file_blocks - i <= NVME_MAX_TRANSFER_BLOCKS) ? (file_blocks - i - 1) : NVME_MAX_TRANSFER_BLOCKS;
        if (nvme_read(buf + i*EXFAT_SECTOR_SIZE, start_lba + i, read_blocks) == -1) {
            kernel_log("ExFAT: Failed to read %s", path);
            return -1;
        }
    }

    uint8_t end_buf[EXFAT_SECTOR_SIZE];
    nvme_read(end_buf, start_lba + file_blocks - 1, 1);
    memmove(buf + (file_blocks - 1)*EXFAT_SECTOR_SIZE, end_buf, file_size % EXFAT_SECTOR_SIZE);

    kernel_log("ExFAT: Read file %s to %x", path, buf);
    return 0;
}
