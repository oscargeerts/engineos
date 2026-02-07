#include <stdint.h>

#include "memory.h"
#include "print.h"
#include "nvme.h"
#include "shell.h"
#include "shutils.h"

#include "exfat.h"

uint8_t ef_headers_buf[EXFAT_SECTOR_SIZE];
exfat_headers_t* ef_headers = (void*)ef_headers_buf;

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
