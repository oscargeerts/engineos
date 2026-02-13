#include <stdint.h>

#include "memory.h"
#include "pci.h"
#include "time.h"
#include "print.h"
#include "shell.h"
#include "shutils.h"

#include "nvme.h"

static volatile void* nvme_base_addr = NULL;

static __attribute__((aligned(NVME_PAGE_SIZE))) uint8_t admin_subm_queue_buf[NVME_PAGE_SIZE];
static nvme_queue_t admin_subm_queue = {admin_subm_queue_buf, 0, 0, NVME_QUEUE_SIZE - 1, 0};

static __attribute__((aligned(NVME_PAGE_SIZE))) uint8_t admin_comp_queue_buf[NVME_PAGE_SIZE];
static nvme_queue_t admin_comp_queue = {admin_comp_queue_buf, 0, 0, NVME_QUEUE_SIZE - 1, 0};

static __attribute__((aligned(NVME_PAGE_SIZE))) uint8_t io_subm_queue_buf[NVME_PAGE_SIZE];
static nvme_queue_t io_subm_queue = {io_subm_queue_buf, 1, 0, NVME_QUEUE_SIZE - 1, 0};

static __attribute__((aligned(NVME_PAGE_SIZE))) uint8_t io_comp_queue_buf[NVME_PAGE_SIZE];
static nvme_queue_t io_comp_queue = {io_comp_queue_buf, 1, 0, NVME_QUEUE_SIZE - 1, 0};

void* nvme_get_base_addr(uint8_t bus, uint8_t dev) {
    uint64_t bar0 = PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET);
    uint64_t bar1 = PCI_read_at_offset(bus, dev, 0, PCI_BAR1_OFFSET);
    
    void* addr = (void*)((bar1 << 32) | (bar0 & 0xfffffff0));

    kernel_log("NVMe: Found base address at %x.", addr);

    return addr;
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

void nvme_disable_controller() {
    uint32_t nvme_cc = nvme_read_reg32(NVME_CC_OFFSET);
    nvme_set_reg32(NVME_CC_OFFSET, nvme_cc & ~(0x1));

    while ((volatile uint32_t)nvme_read_reg32(NVME_CSTS_OFFSET) & 0x1);
    kernel_log("NVMe: Controller disabled.");
}

void nvme_enable_controller() {
    uint32_t nvme_cc = nvme_read_reg32(NVME_CC_OFFSET);
    nvme_set_reg32(NVME_CC_OFFSET, nvme_cc | 0x1);

    while (!((volatile uint32_t)nvme_read_reg32(NVME_CSTS_OFFSET) & 0x1));

    kernel_log("NVMe: Controller enabled.");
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
        .reserved = {}, 
        .metadata = NULL, 
        .data_ptr = {}, 
        .cmd_specific = {}
    };

    memcpy(&cmd.data_ptr, data, sizeof(cmd.data_ptr));
    memcpy(&cmd.cmd_specific, cmd_specific, sizeof(cmd.cmd_specific));

    memcpy((nvme_subm_queue_entry_t*)submq->addr + submq->tail, &cmd, sizeof(cmd));

    submq->curr_cmd_id++;
    submq->tail++;
    nvme_set_reg32(NVME_ASQ_DB_OFFSET + 8*submq->queue_id, submq->tail);
    if (submq->tail == submq->size) submq->tail = 0;
    
    kernel_log("NVMe: Sending command (Opcode %d)", cmd.opcode);
    while(!nvme_get_compq_phase_bit(compq));
    kernel_log("NVMe: Command processed with status = %x", *((uint64_t*)compq->addr + 2*compq->tail + 1));

    compq->curr_cmd_id++;
    compq->tail++;
    nvme_set_reg32(NVME_ASQ_DB_OFFSET + 3 + 8, compq->tail);
    if (compq->tail == compq->size) compq->tail = 0;
}

void nvme_create_io_queue_pair(nvme_queue_t* subm, nvme_queue_t* comp) {
    static uint32_t queue_id = 1;

    uint32_t irq_vector = 0, flags = NVME_QUEUE_CONTIGUOUS;
    void* compq_cmd_data[2] = {comp->addr, NULL};
    uint32_t compq_cmd_specific[6] = {
        (NVME_QUEUE_SIZE - 1) << 16 | queue_id, 
        irq_vector << 16 | flags,
        0, 0, 0, 0
    };

    void* submq_cmd_data[2] = {subm->addr, NULL};
    uint32_t submq_cmd_specific[6] = {
        (NVME_QUEUE_SIZE - 1) << 16 | queue_id, 
        queue_id << 16 | flags,
        0, 0, 0, 0
    };

    nvme_send_command(&admin_subm_queue, &admin_comp_queue, NVME_CREATE_COMP_QUEUE_OPCODE, 0, compq_cmd_data, compq_cmd_specific);
    nvme_send_command(&admin_subm_queue, &admin_comp_queue, NVME_CREATE_SUBM_QUEUE_OPCODE, 0, submq_cmd_data, submq_cmd_specific);

    queue_id++;

    kernel_log("NVMe: IO queue pair created.  SUBM %d at %x, COMP %d at %x.", queue_id, subm, queue_id, comp);
}

void nvme_read(void* buf, uint64_t lba, uint16_t blocks) {
    static __attribute__((aligned(NVME_PAGE_SIZE))) uint64_t prp_list[NVME_PAGE_SIZE];
    memset(prp_list, 0, NVME_PAGE_SIZE);

    uint64_t num_prps = 0;
    for (int i = 1; i*8 < blocks; i++, num_prps++) {
        prp_list[num_prps] = (uint64_t)buf + i * NVME_PAGE_SIZE;
    }

    void* data[2] = {buf, prp_list};
    uint32_t cmd_specific[6] = {lba, 0, blocks - 1, 0, 0, 0};

    nvme_send_command(&io_subm_queue, &io_comp_queue, NVME_READ_OPCODE, 1, data, cmd_specific);

    kernel_log("NVMe: Read %d blocks at LBA %d to %x", blocks, lba, buf);
}

void nvme_write(void* buf, uint64_t lba, uint16_t blocks) {
    void* data[2] = {buf, (void*)(((uint64_t)buf + NVME_PAGE_SIZE) & ~(0xfffULL))};
    uint32_t cmd_specific[6] = {lba, 0, blocks - 1, 0, 0, 0};

    nvme_send_command(&io_subm_queue, &io_comp_queue, NVME_WRITE_OPCODE, 1, data, cmd_specific);

    kernel_log("NVMe: Wrote %d blocks at LBA %d from %x", blocks, lba, buf);
}

void nvme_initialise(uint8_t bus, uint8_t dev) {
    kernel_log("NVMe: Initialising.");

    nvme_base_addr = nvme_get_base_addr(bus, dev);

    nvme_disable_controller();
    
    nvme_set_reg64(NVME_ASQ_OFFSET, (uint64_t)(admin_subm_queue.addr));
    nvme_set_reg64(NVME_ACQ_OFFSET, (uint64_t)(admin_comp_queue.addr));
    nvme_set_reg32(NVME_AQA_OFFSET, admin_comp_queue.size << 16 | admin_subm_queue.size);
    
    nvme_set_reg32(NVME_CC_OFFSET, 0x00460000);

    nvme_enable_controller();

    nvme_create_io_queue_pair(&io_subm_queue, &io_comp_queue);

    kernel_log("NVMe: Initialisation complete.");
}
