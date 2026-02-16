#include <stdint.h>

#include "exfat.h"

#include "../kernel/memory.h"
#include "../kernel/print.h"

#include "../drivers/nvme.h"

#include "../shell/shell.h"
#include "../shell/shutils.h"

uint8_t ef_headers_buf[EXFAT_SECTOR_SIZE];
ef_headers_t* ef_headers = (void*)ef_headers_buf;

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
    nvme_read(ef_headers, ROOTFS_PARTITION_LBA, 1);

    sh_printf(
        "partition_offset = %x\nvolume_length = %x\nFAT_offset = %x\nFAT_length = %x\ncluster_heap_offset = %x\ncluster_count = %x\nroot_dir_cluster = %x\nserial_number = %x\nflags = %x\nbyte_to_sector_shift = %x\nsector_to_cluster_shift = %x\nnum_FATs = %x\ndrive_id = %x\npercent_full = %x\n", 
        ef_headers->partition_offset,
        ef_headers->volume_length,
        ef_headers->FAT_offset,
        ef_headers->FAT_length,
        ef_headers->cluster_heap_offset,
        ef_headers->cluster_count,
        ef_headers->root_dir_cluster,
        ef_headers->serial_number,
        ef_headers->flags,
        ef_headers->byte_to_sector_shift,
        ef_headers->sector_to_cluster_shift,
        ef_headers->num_FATs,
        ef_headers->drive_id,
        ef_headers->percent_full
    );
}

void ef_set_partition(uint64_t partition_lba) {
    kernel_log("ExFAT: Setting active partition to LBA %x", partition_lba);

    nvme_read(ef_headers, partition_lba, 1);

    ef_root_dir_file.info.start_cluster = ef_headers->root_dir_cluster;
    ef_root_dir_file.entry.flags = EXFAT_IS_DIRECTORY;

    kernel_log("ExFAT: Set active partition to LBA %x", partition_lba);
}

uint64_t ef_lba_from_cluster(uint64_t cluster) {
    return ROOTFS_PARTITION_LBA + ef_headers->cluster_heap_offset + ((cluster-2) << ef_headers->sector_to_cluster_shift);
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

void ef_get_file_name(char* buf, ef_file_entry_t* file_entry) {
    if (file_entry->entry_type != EXFAT_FILE_ENTRY_TYPE) return;

    ef_file_name_entry_t* curr_file_name_entry;

    uint64_t buf_idx = 0;
    for (uint32_t i = 2; i <= file_entry->entry_count; i++) {
        curr_file_name_entry = (ef_file_name_entry_t*)(file_entry + i);

        for (uint32_t j = 0; j < 15; j++) {
            buf[buf_idx] = (char)(curr_file_name_entry->name[j] & 0xff);
            buf_idx++;
        }
    }
}

uint16_t ef_is_directory(ef_file_t* file) {
    return (file->entry.flags & EXFAT_IS_DIRECTORY);
}

void ef_list_directory_contents(ef_file_t* directory) {
    if (!ef_is_directory(directory)) return;

    kernel_log("ExFAT: Listing directory contents of cluster %d", directory->info.start_cluster);

    ef_file_entry_t directory_contents[EXFAT_FILE_ENTRIES_PER_CLUSTER];

    uint64_t lba = ef_lba_from_cluster(directory->info.start_cluster);
    nvme_read(directory_contents, lba, 1<<ef_headers->sector_to_cluster_shift);

    for (int i = 0; i < EXFAT_FILE_ENTRIES_PER_CLUSTER; i++) {
        if (directory_contents[i].entry_type != EXFAT_FILE_ENTRY_TYPE) continue;

        char buf[EXFAT_MAX_FILENAME_LENGTH] = {};
        ef_get_file_name(buf, directory_contents + i);
        sh_printf("%s", buf);
        if (ef_is_directory((void*)(directory_contents + i))) sh_printf("/");
        sh_printf("\n");
    }
}

uint32_t ef_find_file_in_directory(ef_file_entry_t* directory, const char* target_filename) {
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

void ef_get_file(ef_file_t* filebuf, const char* path) {
    static ef_file_entry_t directory_buf[EXFAT_FILE_ENTRIES_PER_CLUSTER] = {};

    char path_copy[EXFAT_MAX_FILENAME_LENGTH*EXFAT_MAX_FILE_DEPTH] = {};
    char* path_split[EXFAT_MAX_FILE_DEPTH + 1] = {};

    if (path[0] != '/') return;

    kernel_log("ExFAT: Retrieving file entry for %s", path);

    strcpy(path_copy, path);
    ef_split_path(path_split, path_copy);

    uint64_t curr_directory_lba = ef_lba_from_cluster(ef_headers->root_dir_cluster);
    uint32_t file_idx = 0;
    for (int i = 0; path_split[i] && i < EXFAT_MAX_FILE_DEPTH; i++) {
        nvme_read(directory_buf, curr_directory_lba, 1<<ef_headers->sector_to_cluster_shift);

        char* next_file = path_split[i];
        file_idx = ef_find_file_in_directory(directory_buf, next_file);

        if (file_idx == -1U) {
            kernel_log("ExFAT: %s: File not found.", path);
            return;
        }

        ef_file_info_entry_t info = ((ef_file_info_entry_t*)directory_buf)[file_idx + 1];
        uint64_t next_directory_cluster = info.start_cluster;
        curr_directory_lba = ef_lba_from_cluster(next_directory_cluster);
    }

    memcpy(filebuf, directory_buf + file_idx, sizeof(ef_file_entry_t)*(directory_buf[file_idx].entry_count));
    kernel_log("ExFAT: File entry found for %s", path);
}

uint64_t ef_get_file_lba(const char* path) {
    ef_file_t file = {};
    ef_get_file(&file, path);

    return ef_lba_from_cluster(file.info.start_cluster);
}

void ef_read_file(uint8_t* buf, const char* path) {
    kernel_log("ExFAT: Reading file %s to %x", path, buf);

    ef_file_t file = {};
    ef_get_file(&file, path);

    uint64_t start_lba = ef_lba_from_cluster(file.info.start_cluster);
    uint64_t file_size = file.info.file_size;
    uint64_t file_blocks = file_size / EXFAT_SECTOR_SIZE + 1;

    for (uint64_t i = 0; i < file_blocks; i += NVME_MAX_TRANSFER_BLOCKS) {
        nvme_read(
            buf + i*EXFAT_SECTOR_SIZE,
            start_lba + i,
            (file_blocks - i <= NVME_MAX_TRANSFER_BLOCKS) ? (file_blocks - i - 1) : NVME_MAX_TRANSFER_BLOCKS
        );
    }

    uint8_t end_buf[EXFAT_SECTOR_SIZE];
    nvme_read(end_buf, start_lba + file_blocks - 1, 1);
    memmove(buf + (file_blocks - 1)*EXFAT_SECTOR_SIZE, end_buf, file_size % EXFAT_SECTOR_SIZE);

    kernel_log("ExFAT: Read file %s to %x", path, buf);
}
