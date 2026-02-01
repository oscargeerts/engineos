#include <stdint.h>

#include "memory.h"
#include "pci.h"
#include "time.h"
#include "print.h"
#include "shell.h"
#include "shutils.h"

#include "nvme.h"

static void* nvme_base_addr = NULL;

static __attribute__((aligned(0x1000))) uint8_t admin_subm_queue_buf[PAGE_SIZE];
static nvme_queue_t admin_subm_queue = {NVME_QUEUE_SIZE - 1, admin_subm_queue_buf};

static __attribute__((aligned(0x1000))) uint8_t admin_comp_queue_buf[PAGE_SIZE];
static nvme_queue_t admin_comp_queue = {NVME_QUEUE_SIZE - 1, admin_comp_queue_buf};

static __attribute__((aligned(0x1000))) uint8_t io_subm_queue_buf[PAGE_SIZE];
static nvme_queue_t io_subm_queue = {NVME_QUEUE_SIZE - 1, io_subm_queue_buf};

static __attribute__((aligned(0x1000))) uint8_t io_comp_queue_buf[PAGE_SIZE];
static nvme_queue_t io_comp_queue = {NVME_QUEUE_SIZE - 1, io_comp_queue_buf};

void* nvme_get_base_addr(uint8_t bus, uint8_t dev) {
    uint64_t bar0 = PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET);
    uint64_t bar1 = PCI_read_at_offset(bus, dev, 0, PCI_BAR1_OFFSET);
    
    return (void*)((bar1 << 32) | (bar0 & 0xfffffff0));
}

uint32_t nvme_read_reg32(uint32_t offset) {
    return *(volatile uint32_t*)((uint64_t)nvme_base_addr+offset);
}

uint64_t nvme_read_reg64(uint32_t offset) {
    return *(volatile uint64_t*)((uint64_t)nvme_base_addr+offset);
}

void nvme_set_reg32(uint32_t offset, uint32_t val) {
    *(volatile uint32_t*)((uint64_t)nvme_base_addr+offset) = val;
}

void nvme_set_reg64(uint32_t offset, uint64_t val) {
    *(volatile uint64_t*)((uint64_t)nvme_base_addr+offset) = val;
}

void nvme_shutdown_controller() {
    uint32_t nvme_cc = nvme_read_reg32(NVME_CC_OFFSET);
    nvme_set_reg32(NVME_CC_OFFSET, nvme_cc & ~(0x1));

    while ((volatile uint32_t)nvme_read_reg32(NVME_CSTS_OFFSET) & 0x1);
}

void nvme_start_controller() {
    uint32_t nvme_cc = nvme_read_reg32(NVME_CC_OFFSET);
    nvme_set_reg32(NVME_CC_OFFSET, nvme_cc | 0x1);

    while (!((volatile uint32_t)nvme_read_reg32(NVME_CSTS_OFFSET) & 0x1));
}

void nvme_create_io_queue_pair(nvme_queue_t* subm, nvme_queue_t* comp) {
    nvme_subm_queue_entry_t cmd_compq = {
        0x00010000 | NVME_CREATE_COMP_QUEUE_OPCODE, 
        0, 
        {0, 0}, 
        NULL, 
        {comp->addr, NULL}, 
        {0x003f0001, 0x00000001, 0, 0, 0, 0}
    };
    nvme_subm_queue_entry_t cmd_submq = {
        0x00020000 | NVME_CREATE_SUBM_QUEUE_OPCODE, 
        0, 
        {0, 0}, 
        NULL, 
        {subm->addr, NULL}, 
        {0x003f0002, 0x00010001, 0, 0, 0, 0}
    };
    
    memcpy(admin_subm_queue.addr, &cmd_compq, sizeof(cmd_compq));
    nvme_set_reg32(NVME_ASQ_DB_OFFSET, 0x1);
    while(!(*(volatile uint64_t*)((uint64_t)admin_comp_queue.addr + 0x8) >> 48));

    memcpy((void*)((uint64_t)((uint64_t)admin_subm_queue.addr + sizeof(nvme_subm_queue_entry_t))), &cmd_submq, sizeof(cmd_submq));
    nvme_set_reg32(NVME_ASQ_DB_OFFSET, 0x2);
    while(!(*(volatile uint64_t*)((uint64_t)admin_comp_queue.addr + 0x8) >> 48));
}

void nvme_initialise() {
    uint32_t nvme_busdev = PCI_find_busdev_with_id(NVME_PCI_ID);
    uint32_t bus = nvme_busdev >> 5, dev = nvme_busdev & 0x1f;

    nvme_base_addr = nvme_get_base_addr(bus, dev);

    nvme_shutdown_controller();
    
    nvme_set_reg64(NVME_ASQ_OFFSET, (uint64_t)(admin_subm_queue.addr));
    nvme_set_reg64(NVME_ACQ_OFFSET, (uint64_t)(admin_comp_queue.addr));
    nvme_set_reg32(NVME_AQA_OFFSET, admin_comp_queue.size << 16 | admin_subm_queue.size);
    
    nvme_set_reg32(NVME_CC_OFFSET, 0x00460000);

    nvme_start_controller();

    nvme_create_io_queue_pair(&io_subm_queue, &io_comp_queue);
}

