#pragma once
#include <stdint.h>

#include "memory.h"
#include "pci.h"

#define NVME_PCI_ID 0x00101b36

#define NVME_CAPABILITIES_OFFSET 0x00
#define NVME_VERSION_OFFSET 0x08
#define NVME_IRQ_MASK_SET_OFFSET 0x0c
#define NVME_IRQ_MASK_CLEAR_OFFSET 0x10
#define NVME_CONFIG_OFFSET 0x14
#define NVME_STATUS_OFFSET 0x1c
#define NVME_QUEUE_ATTRIBUTES_OFFSET 0x24
#define NVME_SUBM_QUEUE_OFFSET 0x28
#define NVME_COMP_QUEUE_OFFSET 0x30

#define NVME_QUEUE_SIZE 64


typedef struct __attribute__ ((packed)) nvme_queue {
    uint64_t size;
    void* addr;
} nvme_queue_t;

typedef struct __attribute__ ((packed)) nvme_subm_queue_entry {
    uint32_t cmd;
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


void* nvme_get_base_addr();

uint32_t nvme_read_reg32(uint32_t offset);
uint64_t nvme_read_reg64(uint32_t offset);
void nvme_set_reg32(uint32_t offset, uint32_t val);
void nvme_set_reg64(uint32_t offset, uint64_t val);

void nvme_initialise();
