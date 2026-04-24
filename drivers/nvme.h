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

typedef struct __attribute__((packed)) {
    uint64_t CAP;
    uint32_t VS;
    uint32_t INTMS;
    uint32_t INTMC;
    uint32_t CC;
    uint32_t reserved1;
    uint32_t CSTS;
    uint32_t reserved2;
    uint32_t AQA;
    paddr_t ASQ;
    paddr_t ACQ;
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
