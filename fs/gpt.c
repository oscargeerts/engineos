#include <stddef.h>

#include "gpt.h"
#include "ext4.h"

#include "../kernel/debug.h"
#include "../kernel/macros.h"

#include "../arch/x86/cpu_info.h"
#include "../arch/x86/locks.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#include "../drivers/nvme.h"

static __attribute__((aligned(PAGE_SIZE_4KB))) gpt_partition_header_t gpt_header;
static gpt_partition_t* partition_table = NULL;

int gpt_parse_partitions(dev_nvme_t* drive) {
    kernel_log("GPT: Parsing partitions of NVMe drive.");

    thread_locked {
        errorif(nvme_read(drive, &gpt_header, GPT_HEADER_LBA, 1) == -1, return -1, "GPT: Could not read GPT header.");
        kernel_log("GPT: %d partitions detected.", gpt_header.num_partitions);

        size_t partition_table_size = gpt_header.partition_entry_size * gpt_header.num_partitions;

        partition_table = VMM_alloc_pages_kernelmode(num_pages(partition_table_size), PAGE_SIZE_4KB);
        errorif(nvme_read(drive, partition_table, gpt_header.partition_array_lba, num_sectors(partition_table_size)) == -1,
                return -1, "GPT: Could not read GPT header.");

        for (size_t i = 0; i < gpt_header.num_partitions; i++) {
            switch (partition_table[i].type) {
                case GPT_PARTITION_TYPE_ESP:
                    kernel_log("GPT: Found EFI System Partition at LBA %d.", partition_table[i].start);
                    break;
                case GPT_PARTITION_TYPE_EXT4:
                    kernel_log("GPT: Found Ext4 Partition at LBA %d.", partition_table[i].start);
                    ext4_initialise(drive, partition_table[i].start);
                    break;
                case 0: break;
                default:
                    kernel_log("GPT: Unknown partition with type %x %x.",
                               (uint64_t)partition_table[i].type,
                               (uint64_t)(partition_table[i].type >> 64)
                    );
            }
        }
    }

    kernel_log("GPT: Parsed all partitions of NVMe drive.");
    return 0;
}
