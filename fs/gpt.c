#include <stddef.h>

#include "gpt.h"
#include "ext4.h"

#include "../kernel/debug.h"
#include "../kernel/macros.h"

#include "../arch/x86/vmm.h"

#include "../drivers/nvme.h"

static __attribute__((aligned(PAGE_SIZE_4KB))) gpt_partition_header_t gpt_header;

int gpt_parse_partitions() {
    kernel_log("GPT: Parsing partitions of NVMe drive.");

    uint8_t buf[512];
    nvme_read(buf, 2, 1);
    kernel_log("%x %x", *(uint64_t*)buf, *(uint64_t*)(buf + 8));
    kernel_log("%x %x", *(uint64_t*)(buf + 128), *(uint64_t*)(buf + 136));

    (void)gpt_header;
    return 0;
}
