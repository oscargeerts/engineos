#include <stdint.h>

#include "memory.h"
#include "pci.h"
#include "time.h"
#include "print.h"
#include "shell.h"
#include "shutils.h"

#include "nvme.h"

static void* nvme_base_addr = NULL;

static __attribute__((aligned(0x1000))) uint8_t admin_subm_queue_buf[NVME_PAGE_SIZE];
static nvme_queue_t admin_subm_queue = {admin_subm_queue_buf, 0, 0, NVME_QUEUE_SIZE - 1, 0};

static __attribute__((aligned(0x1000))) uint8_t admin_comp_queue_buf[NVME_PAGE_SIZE];
static nvme_queue_t admin_comp_queue = {admin_comp_queue_buf, 0, 0, NVME_QUEUE_SIZE - 1, 0};

static __attribute__((aligned(0x1000))) uint8_t io_subm_queue_buf[NVME_PAGE_SIZE];
static nvme_queue_t io_subm_queue = {io_subm_queue_buf, 1, 0, NVME_QUEUE_SIZE - 1, 0};

static __attribute__((aligned(0x1000))) uint8_t io_comp_queue_buf[NVME_PAGE_SIZE];
static nvme_queue_t io_comp_queue = {io_comp_queue_buf, 1, 0, NVME_QUEUE_SIZE - 1, 0};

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

uint8_t nvme_get_compq_phase_bit(nvme_queue_t* compq) {
    uint64_t offset = 2*compq->tail + 1;
    volatile uint64_t* idx = (volatile uint64_t*)compq->addr + offset;

    return (uint8_t)(*idx >> 48 & 1);
}

void nvme_send_command(nvme_queue_t* submq, nvme_queue_t* compq, uint16_t opcode, uint32_t nsid, void* data[2], uint32_t cmd_specific[6]) {
    nvme_subm_queue_entry_t cmd = {
        .opcode = opcode,
        .misc_flags = 0,
        .cmd_id = submq->curr_cmd_id,
        .nsid = nsid, 
        .reserved = {0, 0}, 
        .metadata = NULL, 
        .data_ptr = {NULL, NULL}, 
        .cmd_specific = {0, 0, 0, 0, 0, 0}
    };

    memcpy(&cmd.data_ptr, data, sizeof(cmd.data_ptr));
    memcpy(&cmd.cmd_specific, cmd_specific, sizeof(cmd.cmd_specific));

    memcpy((nvme_subm_queue_entry_t*)submq->addr + submq->tail, &cmd, sizeof(cmd));
    nvme_set_reg32(NVME_ASQ_DB_OFFSET + 8*submq->queue_id, submq->tail + 1);
    
    while(!nvme_get_compq_phase_bit(compq));

    submq->curr_cmd_id++;
    submq->tail++;

    compq->curr_cmd_id++;
    compq->tail++;
}

void nvme_create_io_queue_pair(nvme_queue_t* subm, nvme_queue_t* comp) {
    nvme_subm_queue_entry_t cmd_compq = {
        .opcode = NVME_CREATE_COMP_QUEUE_OPCODE,
        .misc_flags = 0,
        .cmd_id = 0x0001,
        .nsid = 0, 
        .reserved = {0, 0}, 
        .metadata = NULL, 
        .data_ptr = {comp->addr, NULL}, 
        .cmd_specific = {0x003f0001, 0x00000001, 0, 0, 0, 0}
    };

    nvme_subm_queue_entry_t cmd_submq = {
        .opcode = NVME_CREATE_SUBM_QUEUE_OPCODE,
        .misc_flags = 0,
        .cmd_id = 0x0002,
        .nsid = 0, 
        .reserved = {0, 0}, 
        .metadata = NULL, 
        .data_ptr = {subm->addr, NULL}, 
        .cmd_specific = {0x003f0001, 0x00010001, 0, 0, 0, 0}
    };
    
    memcpy(admin_subm_queue.addr, &cmd_compq, sizeof(cmd_compq));
    nvme_set_reg32(NVME_ASQ_DB_OFFSET, 0x1);
    while(!(*(volatile uint64_t*)((uint64_t)admin_comp_queue.addr + 0x8) >> 48));

    memcpy((void*)((uint64_t)((uint64_t)admin_subm_queue.addr + sizeof(nvme_subm_queue_entry_t))), &cmd_submq, sizeof(cmd_submq));
    nvme_set_reg32(NVME_ASQ_DB_OFFSET, 0x2);
    while(!(*(volatile uint64_t*)((uint64_t)admin_comp_queue.addr + 0x8) >> 48));
}

void nvme_read(void* buf, uint64_t lba, uint16_t blocks) {
    nvme_subm_queue_entry_t cmd_read = {
        .opcode = NVME_READ_OPCODE,
        .misc_flags = 0,
        .cmd_id = 0x0003,
        .nsid = 1, 
        .reserved = {0, 0}, 
        .metadata = NULL, 
        .data_ptr = {buf, (void*)(((uint64_t)buf + NVME_PAGE_SIZE) & ~(0xfffULL))}, 
        .cmd_specific = {lba, 0, blocks - 1, 0, 0, 0}
    };

    memcpy(io_subm_queue.addr, &cmd_read, sizeof(cmd_read));
    nvme_set_reg32(NVME_ASQ_DB_OFFSET + 8, 0x1);
    while(!(*(volatile uint64_t*)((uint64_t)io_comp_queue.addr + 0x8) >> 48));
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

    uint8_t __attribute__((aligned(NVME_PAGE_SIZE))) buf[PAGE_SIZE];
    memset(buf, 0, NVME_PAGE_SIZE);
    nvme_read(buf, 0, 33);
    //uint64_t lba = 0, blocks = 33;
    //void* data[2] = {buf, (void*)(((uint64_t)buf + NVME_PAGE_SIZE) & ~(0xfffULL))};
    //uint32_t cmd_specific[6] = {lba, 0, blocks - 1, 0, 0, 0};
    //nvme_send_command(&io_subm_queue, &io_comp_queue, NVME_READ_OPCODE, 1, data, cmd_specific);
    sh_printf("%x\n%x\n%x\n", io_comp_queue.addr, io_subm_queue.addr, buf);
}

