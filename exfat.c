#include <stdint.h>

#include "memory.h"
#include "print.h"
#include "nvme.h"
#include "shell.h"
#include "shutils.h"

#include "exfat.h"

uint8_t ef_headers_buf[EXFAT_SECTOR_SIZE];
ef_headers_t* ef_headers = (void*)ef_headers_buf;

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
    nvme_read(ef_headers, partition_lba, 1);
    kernel_log("ExFAT: set active partition to LBA %x", partition_lba);
}

uint64_t ef_lba_from_cluster(uint64_t cluster) {
    return ROOTFS_PARTITION_LBA + ef_headers->cluster_heap_offset + ((cluster-2) << ef_headers->sector_to_cluster_shift);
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

void ef_list_directory_contents(uint64_t directory_cluster) {
    static ef_file_entry_t directory_buf[128] = {};

    uint64_t directory_lba = ef_lba_from_cluster(directory_cluster);
    nvme_read(directory_buf, directory_lba, 1<<ef_headers->sector_to_cluster_shift);

    for (int i = 0; i < 128; i++) {
        if (directory_buf[i].entry_type != EXFAT_FILE_ENTRY_TYPE) continue;

        char buf[256] = {};
        ef_get_file_name(buf, directory_buf + i);
        sh_printf("%s\n", buf);
    }
}

void ef_get_file(ef_file_t* filebuf, char* path) {
    static ef_file_entry_t directory_buf[128] = {};

    if (path[0] != '/') return;

    kernel_log("ExFAT: Retrieving file entry for %s", path);

    uint64_t curr_directory_lba = ef_lba_from_cluster(ef_headers->root_dir_cluster);
    uint64_t file_entry = 0;
    char* remaining_path = path + 1;
    while (*(remaining_path-1) != '\0') {
        nvme_read(directory_buf, curr_directory_lba, 1<<ef_headers->sector_to_cluster_shift);

        char filename_buf[256] = {};

        uint8_t next_directory_found = 0;
        for (int i = 0; i < 128; i++) {
            if (directory_buf[i].entry_type != EXFAT_FILE_ENTRY_TYPE) continue;

            memset(filename_buf, 0, 256);
            ef_get_file_name(filename_buf, directory_buf + i);
            
            if (memcmp(remaining_path, filename_buf, strlen(filename_buf)) == 0) {
                ef_file_info_entry_t info = *(ef_file_info_entry_t*)(directory_buf + i + 1);
                uint64_t next_directory_cluster = info.start_cluster;
                curr_directory_lba = ef_lba_from_cluster(next_directory_cluster);

                next_directory_found = 1;
                file_entry = i;
                break;
            }
        }

        if (!next_directory_found) break;

        remaining_path += strlen(filename_buf) + 1;
    }

    if (*remaining_path != '\0' && *(remaining_path - 1) != '\0') {
        kernel_log("ExFAT: %s: File not found.", path);
        return;
    }

    memcpy(filebuf, directory_buf + file_entry, sizeof(ef_file_entry_t)*(directory_buf[file_entry].entry_count));
    kernel_log("ExFAT: File entry found for %s", path);
}

uint64_t ef_get_file_lba(char* path) {
    ef_file_t file = {};
    ef_get_file(&file, path);

    return ef_lba_from_cluster(file.info.start_cluster);
}

void ef_read_file(uint8_t* buf, char* path) {
    kernel_log("ExFAT: Reading file %s to %x", path, buf);

    ef_file_t file = {};
    ef_get_file(&file, path);
    
    uint64_t lba = ef_lba_from_cluster(file.info.start_cluster);
    uint64_t file_size = file.info.file_size;
    
    uint64_t i;
    for (i = 0; i < file_size / EXFAT_SECTOR_SIZE; i += 16) {
        nvme_read(buf + i*EXFAT_SECTOR_SIZE, lba + i, 16);
    }
    
    uint16_t end_buf[8*EXFAT_SECTOR_SIZE];
    nvme_read(end_buf, file_size / EXFAT_SECTOR_SIZE, 16);
    memcpy(buf + i*EXFAT_SECTOR_SIZE, end_buf, file_size & 0x1fff);

    kernel_log("ExFAT: Read file %s to %x", path, buf);
}
