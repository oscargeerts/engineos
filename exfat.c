#include <stdint.h>

#include "memory.h"
#include "print.h"
#include "shell.h"
#include "shutils.h"

#include "exfat.h"

exfat_headers_t* ef_headers = BOOT_SECTOR_ADDR;
exfat_headers_t* ef_headers_backup = BACKUP_BOOT_SECTOR_ARR;


