#include <stdint.h>

#include "memory.h"
#include "print.h"
#include "shell.h"
#include "shutils.h"

#include "exfat.h"

exfat_headers_t* ef_headers = BOOT_SECTOR_ADDR;
exfat_headers_t* ef_headers_backup = BACKUP_BOOT_SECTOR_ARR;

uint32_t ef_boot_checksum(uint8_t* boot_sectors) {
    uint32_t n = EXFAT_SECTOR_SIZE * (EXFAT_NUM_BOOT_SECTORS - 1);

    uint32_t checksum = 0;
    for (uint32_t i = 0; i < n; i++) {
        if (i == 106 || i == 107 || i == 112) continue;
        checksum = ((checksum & 1) ? 0x80000000 : 0) + (checksum>>1) + (uint32_t)boot_sectors[i];
    }

    return checksum;
}
