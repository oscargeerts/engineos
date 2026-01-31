#include <stdint.h>

#include "memory.h"
#include "pci.h"
#include "print.h"

#include "nvme.h"

static void* nvme_base_addr = NULL;

static uint8_t admin_subm_queue_buf[PAGE_SIZE];
static nvme_queue_t admin_subm_queue = {NVME_QUEUE_SIZE - 1, &admin_subm_queue_buf};

static uint8_t admin_comp_queue_buf[PAGE_SIZE];
static nvme_queue_t admin_comp_queue = {NVME_QUEUE_SIZE - 1, &admin_comp_queue_buf};

static uint8_t io_subm_queue_buf[PAGE_SIZE];
static nvme_queue_t io_subm_queue = {NVME_QUEUE_SIZE - 1, &io_subm_queue_buf};

static uint8_t io_comp_queue_buf[PAGE_SIZE];
static nvme_queue_t io_comp_queue = {NVME_QUEUE_SIZE - 1, &io_comp_queue_buf};


void* nvme_get_base_addr() {
    uint32_t nvme_busdev = PCI_find_busdev_with_id(NVME_PCI_ID);
    uint32_t bus = nvme_busdev >> 5, dev = nvme_busdev & 0x1f;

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

void nvme_initialise() {
    nvme_base_addr = nvme_get_base_addr();
    
    nvme_set_reg64(NVME_SUBM_QUEUE_OFFSET, (uint64_t)(admin_subm_queue.addr));
    nvme_set_reg64(NVME_COMP_QUEUE_OFFSET, (uint64_t)(admin_comp_queue.addr));
    

}

