#pragma once

#include <stdint.h>

#include "../kernel/macros.h"
#include "../arch/x86/pmm.h"

#define NVME_DB_OFFSET 0x1000

#define NVME_QUEUE_SIZE 64
#define NVME_SECTOR_SIZE 0x200
#define NVME_PAGE_SIZE 0x1000
#define NVME_MAX_TRANSFER_SECTORS 0x400

#define NVME_CREATE_SUBM_QUEUE_OPCODE 0x1
#define NVME_CREATE_COMP_QUEUE_OPCODE 0x5
#define NVME_IDENTIFY_OPCODE 0x6
#define NVME_READ_OPCODE 0x2
#define NVME_WRITE_OPCODE 0x1

#define NVME_QUEUE_CONTIGUOUS 0x1

typedef union {
    uint64_t raw;
    struct {
        uint64_t mqes:16;
        uint64_t cqr:1;
        uint64_t cms:2;
        uint64_t:5;
        uint64_t to:8;
        uint64_t dstrd:4;
        uint64_t nssrs:1;
        uint64_t css:8;
        uint64_t bps:1;
        uint64_t:2;
        uint64_t mpsmin:4;
        uint64_t mpsmax:4;
        uint64_t pmrs:1;
        uint64_t cmbs:1;
        uint64_t:6;
    };
} nvme_cap_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t ter:8;
        uint32_t mnr:8;
        uint32_t mjr:16;
    };
} nvme_vs_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t en:1;
        uint32_t:3;
        uint32_t css:3;
        uint32_t mps:4;
        uint32_t ams:3;
        uint32_t shn:2;
        uint32_t iosqes:4;
        uint32_t iocqes:4;
        uint32_t:8;
    };
} nvme_cc_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t rdy:1;
        uint32_t cfs:1;
        uint32_t shst:2;
        uint32_t mps:4;
        uint32_t nssro:1;
        uint32_t pp:1;
        uint32_t:22;
    };
} nvme_csts_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t asqs:12;
        uint32_t:4;
        uint32_t acqs:12;
        uint32_t:4;
    };
} nvme_aqa_t;

typedef struct {
    const nvme_cap_t cap;
    const nvme_vs_t vs;
    uint32_t intms;
    uint32_t intmc;
    nvme_cc_t cc;
    pad_bytes(4);
    nvme_csts_t csts;
    uint32_t nssr;
    nvme_aqa_t aqa;
    paddr_t asq;
    paddr_t acq;
} nvme_regs_t;

typedef struct __attribute__ ((packed)) {
    uint32_t submq_doorbell;
    uint32_t compq_doorbell;
} nvme_doorbell_t;

typedef struct __attribute__ ((packed)) {
    uint8_t opcode;
    uint8_t misc_flags;
    uint16_t cmd_id;
    uint32_t nsid;
    pad_bytes(8);
    void* metadata;
    void* data_ptr[2];
    uint32_t cmd_specific[6];
} nvme_subm_queue_entry_t;

typedef struct __attribute__ ((packed)) {
    uint32_t cmd_specific;
    pad_bytes(4);
    uint16_t subm_queue_head_ptr;
    uint16_t subm_queue_id;
    uint16_t cmd_id;
    uint16_t phase:1;
    uint16_t status:15;
} nvme_comp_queue_entry_t;

typedef struct __attribute__ ((packed)) {
    nvme_subm_queue_entry_t* addr;
    uint16_t queue_id;
    uint16_t curr_cmd_id;
    uint8_t size;
    uint8_t tail;
} nvme_subm_queue_t;

typedef struct __attribute__ ((packed)) {
    nvme_comp_queue_entry_t* addr;
    uint16_t queue_id;
    uint16_t curr_cmd_id;
    uint8_t size;
    uint8_t tail;
} nvme_comp_queue_t;

int nvme_read(void* buf, uint64_t lba, uint16_t sectors);
int nvme_write(void* buf, uint64_t lba, uint16_t sectors);

int nvme_initialise(void* base);
