#pragma once

#include <stdint.h>

#include "../arch/x86/vmm.h"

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
        uint64_t rsvd:5;
        uint64_t to:8;
        uint64_t dstrd:4;
        uint64_t nssrs:1;
        uint64_t css:8;
        uint64_t bps:1;
        uint64_t rsvd2:2;
        uint64_t mpsmin:4;
        uint64_t mpsmax:4;
        uint64_t pmrs:1;
        uint64_t cmbs:1;
        uint64_t rsvd3:6;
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
        uint32_t rsvd:3;
        uint32_t css:3;
        uint32_t mps:4;
        uint32_t ams:3;
        uint32_t shn:2;
        uint32_t iosqes:4;
        uint32_t iocqes:4;
        uint32_t rsvd2:8;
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
        uint32_t rsvd:22;
    };
} nvme_csts_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t asqs:12;
        uint32_t rsvd:4;
        uint32_t acqs:12;
        uint32_t rsvd2:4;
    };
} nvme_aqa_t;

typedef struct {
    const nvme_cap_t cap;
    const nvme_vs_t vs;
    uint32_t intms;
    uint32_t intmc;
    nvme_cc_t cc;
    const uint32_t rsvd;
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
    uint32_t reserved[2];
    void* metadata;
    void* data_ptr[2];
    uint32_t cmd_specific[6];
} nvme_subm_queue_entry_t;

typedef struct __attribute__ ((packed)) {
    uint32_t cmd_specific;
    uint32_t reserved;
    uint16_t subm_queue_head_ptr;
    uint16_t subm_queue_id;
    uint16_t cmd_id;
    uint16_t phase_status;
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

void* nvme_get_base_addr(uint8_t bus, uint8_t dev);

void nvme_disable_controller();
void nvme_enable_controller();

uint8_t nvme_get_compq_phase_bit(nvme_comp_queue_t* compq);

int nvme_send_command(nvme_subm_queue_t* submq, nvme_comp_queue_t* compq, uint16_t opcode, uint32_t nsid, uint64_t data[2], uint32_t cmd_specific[6]);

int nvme_create_io_queue_pair(nvme_subm_queue_t* subm, nvme_comp_queue_t* comp);

int nvme_read(void* buf, uint64_t lba, uint16_t sectors);
int nvme_write(void* buf, uint64_t lba, uint16_t sectors);

int nvme_initialise(uint8_t bus, uint8_t dev);
