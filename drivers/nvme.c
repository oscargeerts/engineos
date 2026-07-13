#include <stdint.h>

#include "nvme.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"

#include "../arch/x86/vmm.h"

static void* nvme_get_base_addr(uint8_t bus, uint8_t dev);

static void nvme_disable_controller();
static void nvme_enable_controller();

static uint8_t nvme_get_compq_phase_bit(nvme_comp_queue_t* compq);

static int nvme_send_command(nvme_subm_queue_t* submq, nvme_comp_queue_t* compq, uint16_t opcode, uint32_t nsid, uint64_t data[2], uint32_t cmd_specific[6]);
static int nvme_create_io_queue_pair(nvme_subm_queue_t* subm, nvme_comp_queue_t* comp);

static volatile nvme_regs_t* nvme_regs = NULL;
static volatile nvme_doorbell_t* nvme_doorbells = NULL;

static __attribute__((aligned(NVME_PAGE_SIZE))) nvme_subm_queue_entry_t admin_subm_queue_buf[NVME_QUEUE_SIZE];
static nvme_subm_queue_t admin_subm_queue = {(void*)admin_subm_queue_buf, 0, 0, NVME_QUEUE_SIZE - 1, 0};

static __attribute__((aligned(NVME_PAGE_SIZE))) nvme_comp_queue_entry_t admin_comp_queue_buf[NVME_QUEUE_SIZE];
static nvme_comp_queue_t admin_comp_queue = {(void*)admin_comp_queue_buf, 0, 0, NVME_QUEUE_SIZE - 1, 0};

static __attribute__((aligned(NVME_PAGE_SIZE))) nvme_subm_queue_entry_t io_subm_queue_buf[NVME_QUEUE_SIZE];
static nvme_subm_queue_t io_subm_queue = {io_subm_queue_buf, 1, 0, NVME_QUEUE_SIZE - 1, 0};

static __attribute__((aligned(NVME_PAGE_SIZE))) nvme_comp_queue_entry_t io_comp_queue_buf[NVME_QUEUE_SIZE];
static nvme_comp_queue_t io_comp_queue = {io_comp_queue_buf, 1, 0, NVME_QUEUE_SIZE - 1, 0};

static void* nvme_get_base_addr(uint8_t bus, uint8_t dev) {
    uint64_t bar0 = PCI_read_at_offset(bus, dev, 0, PCI_BAR0_OFFSET);
    uint64_t bar1 = PCI_read_at_offset(bus, dev, 0, PCI_BAR1_OFFSET);

    uint64_t paddr = (bar1 << 32) | (bar0 & 0xfffffff0);

    kernel_log("NVMe: Found base address at %x.", paddr);

    VMM_map_page(paddr, (vaddr_t)get_vaddr(paddr), (pt_entry_t){.p = 1, .rw = 1, .pat1 = 1}, PAGE_SIZE_2MB);
    return get_vaddr(paddr);
}

static void nvme_disable_controller() {
    nvme_regs->cc.en = 0;
    while (nvme_regs->csts.rdy) __asm__ volatile("pause":::"memory");
    kernel_log("NVMe: Controller disabled.");
}

static void nvme_enable_controller() {
    nvme_regs->cc.en = 1;
    while (!nvme_regs->csts.rdy) __asm__ volatile("pause":::"memory");
    kernel_log("NVMe: Controller enabled.");
}

static uint8_t nvme_get_compq_phase_bit(nvme_comp_queue_t* compq) {
    return ((volatile nvme_comp_queue_entry_t*)compq->addr)[compq->tail].phase_status & 1;
}

static int nvme_send_command(nvme_subm_queue_t* submq, nvme_comp_queue_t* compq, uint16_t opcode, uint32_t nsid, uint64_t data[2], uint32_t cmd_specific[6]) {
    submq->addr[submq->tail] = (nvme_subm_queue_entry_t) {
        .opcode = opcode,
        .misc_flags = 0,
        .cmd_id = submq->curr_cmd_id,
        .nsid = nsid,
        .metadata = NULL,
        .data_ptr = {},
        .cmd_specific = {}
    };

    memcpy((submq->addr + submq->tail)->data_ptr, data, 2*sizeof(void*));
    memcpy((submq->addr + submq->tail)->cmd_specific, cmd_specific, 6*sizeof(uint32_t));

    uint8_t curr_phase = nvme_get_compq_phase_bit(compq);
    nvme_doorbells[submq->queue_id].submq_doorbell = ++submq->tail;
    if (submq->tail == submq->size) submq->tail = 0;

    kernel_log("NVMe: Sending command (Opcode %d)", opcode);
    while(nvme_get_compq_phase_bit(compq) == curr_phase) __asm__ volatile("pause":::"memory");

    nvme_doorbells[compq->queue_id].compq_doorbell = ++compq->tail;
    if (compq->tail == compq->size) compq->tail = 0;

    submq->curr_cmd_id++;
    compq->curr_cmd_id++;

    errorif(compq->addr->phase_status >> 1 != 0, -1, "NVMe: Command failed with status = %x", compq->addr->phase_status);

    return 0;
}

static int nvme_create_io_queue_pair(nvme_subm_queue_t* subm, nvme_comp_queue_t* comp) {
    static uint32_t queue_id = 1;

    uint32_t irq_vector = 0, flags = NVME_QUEUE_CONTIGUOUS;

    uint64_t compq_cmd_data[2] = {get_paddr(comp->addr), 0};
    uint32_t compq_cmd_specific[6] = {(NVME_QUEUE_SIZE - 1) << 16 | queue_id, irq_vector << 16 | flags, 0, 0, 0, 0};

    uint64_t submq_cmd_data[2] = {get_paddr(subm->addr), 0};
    uint32_t submq_cmd_specific[6] = {(NVME_QUEUE_SIZE - 1) << 16 | queue_id, queue_id << 16 | flags, 0, 0, 0, 0};

    int submq_status = nvme_send_command(&admin_subm_queue, &admin_comp_queue, NVME_CREATE_COMP_QUEUE_OPCODE, 0, compq_cmd_data, compq_cmd_specific);
    int compq_status = nvme_send_command(&admin_subm_queue, &admin_comp_queue, NVME_CREATE_SUBM_QUEUE_OPCODE, 0, submq_cmd_data, submq_cmd_specific);

    errorif(submq_status == -1 || compq_status == -1, -1, "NVMe: Failed to create IO queue pair.");

    kernel_log("NVMe: IO queue pair created.  SUBM %d at %x, COMP %d at %x.", queue_id, subm->addr, queue_id, comp->addr);
    queue_id++;
    return 0;
}

int nvme_read(void* buf, uint64_t lba, uint16_t sectors) {
    static __attribute__((aligned(NVME_PAGE_SIZE))) uint64_t prp_list[NVME_PAGE_SIZE];
    memset(prp_list, 0, NVME_PAGE_SIZE);

    paddr_t prp_list_start = get_paddr(buf) & ~(NVME_PAGE_SIZE - 1);
    for (int i = 1; i*8 <= sectors; i++) {
        prp_list[i-1] = prp_list_start + i * NVME_PAGE_SIZE;
    }

    uint64_t data[2] = {get_paddr(buf), get_paddr(prp_list)};
    uint32_t cmd_specific[6] = {lba, lba >> 32, sectors - 1, 0, 0, 0};

    errorif(nvme_send_command(&io_subm_queue, &io_comp_queue, NVME_READ_OPCODE, 1, data, cmd_specific) == -1, -1,
          "NVMe: Failed to read %d sectors at LBA %d to %x", sectors, lba, buf);

    kernel_log("NVMe: Read %d sectors at LBA %d to %x", sectors, lba, buf);
    return 0;
}

int nvme_write(void* buf, uint64_t lba, uint16_t sectors) {
#if QEMU
    uint64_t data[2] = {get_paddr(buf), (get_paddr(buf) + NVME_PAGE_SIZE) & ~(0xfffULL)};
    uint32_t cmd_specific[6] = {lba, 0, sectors - 1, 0, 0, 0};

    errorif(nvme_send_command(&io_subm_queue, &io_comp_queue, NVME_WRITE_OPCODE, 1, data, cmd_specific) == -1, -1,
            "NVMe: Failed to write %d sectors at LBA %d from %x", sectors, lba, buf);

    kernel_log("NVMe: Wrote %d sectors at LBA %d from %x", sectors, lba, buf);
#else
    (void)buf;
    (void)lba;
    (void)sectors;
#endif
    return 0;
}

int nvme_initialise(uint8_t bus, uint8_t dev) {
    kernel_log("NVMe: Initialising.");

    nvme_regs = (nvme_regs_t*)nvme_get_base_addr(bus, dev);
    nvme_doorbells = (void*)nvme_regs + NVME_DB_OFFSET;

    nvme_disable_controller();

    nvme_regs->asq = get_paddr(admin_subm_queue.addr);
    nvme_regs->acq = get_paddr(admin_comp_queue.addr);
    nvme_regs->aqa = (nvme_aqa_t){.asqs = admin_subm_queue.size, .acqs = admin_comp_queue.size};
    nvme_regs->cc = (nvme_cc_t){.iosqes = 6, .iocqes = 4}; // 2**6 == 64

    nvme_enable_controller();

    errorif(nvme_create_io_queue_pair(&io_subm_queue, &io_comp_queue) == -1, -1,
            "NVMe: Initialisation failed: Unable to generate IO queue.");

    kernel_log("NVMe: Initialisation complete.");
    return 0;
}
