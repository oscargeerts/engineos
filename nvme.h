#pragma once
#include <stdint.h>

#include "memory.h"
#include "pci.h"

#define NVME_PCI_ID 0x00101b36

#define NVME_CAP_OFFSET 0x00
#define NVME_VS_OFFSET 0x08
#define NVME_INTMS_OFFSET 0x0c
#define NVME_INTMC_OFFSET 0x10
#define NVME_CC_OFFSET 0x14
#define NVME_CSTS_OFFSET 0x1c
#define NVME_AQA_OFFSET 0x24
#define NVME_ASQ_OFFSET 0x28
#define NVME_ACQ_OFFSET 0x30
#define NVME_ASQ_DB_OFFSET 0x1000
#define NVME_ACQ_DB_OFFSET 0x1004

#define NVME_QUEUE_SIZE 256
#define NVME_PAGE_SIZE 0x1000

#define NVME_CREATE_SUBM_QUEUE_OPCODE 0x1
#define NVME_CREATE_COMP_QUEUE_OPCODE 0x5
#define NVME_IDENTIFY_OPCODE 0x6
#define NVME_READ_OPCODE 0x2
#define NVME_WRITE_OPCODE 0x1

#define NVME_QUEUE_CONTIGUOUS 0x1


typedef struct __attribute__ ((packed)) nvme_queue {
    void* addr;
    uint16_t queue_id;
    uint16_t curr_cmd_id;
    uint8_t size;
    uint8_t tail;
} nvme_queue_t;

typedef struct __attribute__ ((packed)) nvme_subm_queue_entry {
    uint8_t opcode;
    uint8_t misc_flags;
    uint16_t cmd_id;
    uint32_t nsid;
    uint32_t reserved[2];
    void* metadata;
    void* data_ptr[2];
    uint32_t cmd_specific[6];
} nvme_subm_queue_entry_t;

typedef struct __attribute__ ((packed)) nvme_comp_queue_entry {
    uint32_t cmd_specific;
    uint32_t reserved;
    uint16_t subm_queue_head_ptr;
    uint16_t subm_queue_id;
    uint16_t cmd_id;
    uint16_t phase_status;
} nvme_comp_queue_entry_t;

void nvme_set_busdev(uint16_t busdev);

void* nvme_get_base_addr(uint8_t bus, uint8_t dev);

uint32_t nvme_read_reg32(uint32_t offset);
uint64_t nvme_read_reg64(uint32_t offset);
void nvme_set_reg32(uint32_t offset, uint32_t val);
void nvme_set_reg64(uint32_t offset, uint64_t val);

void nvme_disable_controller();
void nvme_enable_controller();

uint8_t nvme_get_compq_phase_bit(nvme_queue_t* compq);

void nvme_send_command(nvme_queue_t* submq, nvme_queue_t* compq, uint16_t opcode, uint32_t nsid, void* data[2], uint32_t cmd_specific[6]);

void nvme_create_io_queue_pair(nvme_queue_t* subm, nvme_queue_t* comp);

void nvme_read(void* buf, uint64_t lba, uint16_t blocks);
void nvme_write(void* buf, uint64_t lba, uint16_t blocks);

void nvme_initialise();
