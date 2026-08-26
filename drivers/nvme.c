#include <stdint.h>

#include "nvme.h"

#include "../kernel/debug.h"
#include "../kernel/macros.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

static void nvme_disable_controller();
static void nvme_enable_controller();

static int nvme_send_command(nvme_subm_queue_t* submq, nvme_comp_queue_t* compq, uint16_t opcode, uint32_t nsid, uint64_t data[2], uint32_t cmd_specific[6]);
static int nvme_create_io_queue_pair(nvme_subm_queue_t** subm, nvme_comp_queue_t** comp);

static volatile nvme_regs_t* nvme_regs = NULL;
static volatile nvme_doorbell_t* nvme_doorbells = NULL;

static nvme_identify_controller_t controller_info;
static size_t max_transfer_sectors;

static __attribute__((aligned(NVME_PAGE_SIZE))) nvme_subm_queue_entry_t admin_subm_queue_buf[NVME_QUEUE_SIZE];
static __attribute__((aligned(NVME_PAGE_SIZE))) nvme_comp_queue_entry_t admin_comp_queue_buf[NVME_QUEUE_SIZE];
static nvme_subm_queue_t admin_subm_queue = {.addr = admin_subm_queue_buf, .size = NVME_QUEUE_SIZE - 1};
static nvme_comp_queue_t admin_comp_queue = {.addr = admin_comp_queue_buf, .size = NVME_QUEUE_SIZE - 1};

static nvme_subm_queue_t* io_subm_queue = NULL;
static nvme_comp_queue_t* io_comp_queue = NULL;

static void nvme_disable_controller() {
    nvme_regs->cc.en = 0;
    kernel_log("NVMe: Disabling controller.");
    spin_while(nvme_regs->csts.rdy);
}

static void nvme_enable_controller() {
    nvme_regs->cc.en = 1;
    kernel_log("NVMe: Enabling controller.");
    spin_while(!nvme_regs->csts.rdy);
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

    uint8_t curr_phase = compq->addr[compq->tail].phase;
    nvme_doorbells[submq->queue_id].submq_doorbell = ++submq->tail;
    if (submq->tail == submq->size) submq->tail = 0;

    submq->curr_cmd_id++;
    compq->curr_cmd_id++;

    kernel_log("NVMe: Sending command (Opcode %d)", opcode);
    spin_while(compq->addr[compq->tail].phase == curr_phase);
    uint16_t status = compq->addr[compq->tail].status;

    nvme_doorbells[compq->queue_id].compq_doorbell = ++compq->tail;
    if (compq->tail == compq->size) compq->tail = 0;

    return status;
}

static int nvme_identify_controller() {
    uint64_t data[2] = {get_paddr(&controller_info), 0};
    uint32_t cmd_specific[6] = {NVME_IDENTIFY_CONTROLLER, 0, 0, 0, 0, 0};

    int status = nvme_send_command(&admin_subm_queue, &admin_comp_queue, NVME_IDENTIFY_OPCODE, 0, data, cmd_specific);
    errorif(status, -1, "NVMe: Failed to load controller info.");

    kernel_log("NVMe: Loaded controller info.");
    return status;
}

static int nvme_create_io_queue_pair(nvme_subm_queue_t** subm, nvme_comp_queue_t** comp) {
    static uint32_t queue_id = 1;

    void* subm_addr = VMM_alloc_pages_kernelmode(NVME_PAGE_SIZE / PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    void* comp_addr = VMM_alloc_pages_kernelmode(NVME_PAGE_SIZE / PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    memset(subm_addr, 0, PAGE_SIZE_4KB);
    memset(comp_addr, 0, PAGE_SIZE_4KB);
    *subm = subm_addr + PAGE_SIZE_4KB - sizeof(nvme_subm_queue_t);
    *comp = comp_addr + PAGE_SIZE_4KB - sizeof(nvme_comp_queue_t);
    **subm = (nvme_subm_queue_t){.addr = subm_addr, .queue_id = 1, .size = NVME_QUEUE_SIZE - 1};
    **comp = (nvme_comp_queue_t){.addr = comp_addr, .queue_id = 1, .size = NVME_QUEUE_SIZE - 1};

    uint32_t irq_vector = 0, flags = NVME_QUEUE_CONTIGUOUS;

    uint64_t subm_cmd_data[2] = {get_paddr(subm_addr), 0};
    uint32_t subm_cmd_specific[6] = {(NVME_QUEUE_SIZE - 1) << 16 | queue_id, queue_id << 16 | flags, 0, 0, 0, 0};

    uint64_t comp_cmd_data[2] = {get_paddr(comp_addr), 0};
    uint32_t comp_cmd_specific[6] = {(NVME_QUEUE_SIZE - 1) << 16 | queue_id, irq_vector << 16 | flags, 0, 0, 0, 0};

    int subm_status = nvme_send_command(&admin_subm_queue, &admin_comp_queue, NVME_CREATE_COMP_QUEUE_OPCODE, 0, comp_cmd_data, comp_cmd_specific);
    int comp_status = nvme_send_command(&admin_subm_queue, &admin_comp_queue, NVME_CREATE_SUBM_QUEUE_OPCODE, 0, subm_cmd_data, subm_cmd_specific);
    errorif(subm_status || comp_status, -1, "NVMe: Failed to create IO queue pair.  Statuses: SQ: %d, CQ: %d.", subm_status, comp_status);

    kernel_log("NVMe: IO queue pair created.  SUBM %d at %x, COMP %d at %x.", queue_id, subm_addr, queue_id, comp_addr);
    queue_id++;
    return 0;
}

int nvme_read(void* buf, size_t lba, size_t sectors) {
    int status = 0;

    paddr_t* prp_list = VMM_alloc_pages_kernelmode(NVME_PAGE_SIZE / PAGE_SIZE_4KB, PAGE_SIZE_4KB);

    for (size_t done_sectors = 0; done_sectors < sectors; done_sectors += max_transfer_sectors) {
        void* curr_buf = buf + done_sectors * NVME_SECTOR_SIZE;
        size_t curr_lba = lba + done_sectors;
        size_t curr_sectors = min(sectors - done_sectors, max_transfer_sectors);

        paddr_t prp_list_start = get_paddr(curr_buf) & ~(NVME_PAGE_SIZE - 1);
        for (size_t i = 1; i <= curr_sectors/8; i++) {
            prp_list[i-1] = prp_list_start + i * NVME_PAGE_SIZE;
        }

        uint64_t data[2] = {get_paddr(curr_buf), get_paddr(prp_list)};
        uint32_t cmd_specific[6] = {curr_lba, curr_lba >> 32, (uint16_t)curr_sectors - 1, 0, 0, 0};
        status = nvme_send_command(io_subm_queue, io_comp_queue, NVME_READ_OPCODE, 1, data, cmd_specific);
        if (status) break;
    }

    VMM_free_pages_kernelmode(prp_list, NVME_PAGE_SIZE / PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    errorif(status, -1, "NVMe: Failed to read %d sectors at LBA %d to %x.  Status: %d.", sectors, lba, buf, status);

    kernel_log("NVMe: Read %d sectors at LBA %d to %x", sectors, lba, buf);
    return 0;
}

int nvme_write(void* buf, size_t lba, size_t sectors) {
#if QEMU
    uint64_t data[2] = {get_paddr(buf), (get_paddr(buf) + NVME_PAGE_SIZE) & ~(0xfffULL)};
    uint32_t cmd_specific[6] = {lba, 0, sectors - 1, 0, 0, 0};

    int status = nvme_send_command(io_subm_queue, io_comp_queue, NVME_WRITE_OPCODE, 1, data, cmd_specific);
    errorif(status, -1, "NVMe: Failed to write %d sectors at LBA %d from %x.  Status: %d.", sectors, lba, buf, status);

    kernel_log("NVMe: Wrote %d sectors at LBA %d from %x", sectors, lba, buf);
#else
    (void)buf;
    (void)lba;
    (void)sectors;
#endif
    return 0;
}

int nvme_initialise(void* base) {
    kernel_log("NVMe: Initialising.");

    nvme_regs = base;
    nvme_doorbells = base + NVME_DB_OFFSET;

    nvme_disable_controller();

    nvme_regs->asq = get_paddr(admin_subm_queue.addr);
    nvme_regs->acq = get_paddr(admin_comp_queue.addr);
    nvme_regs->aqa = (nvme_aqa_t){.asqs = admin_subm_queue.size, .acqs = admin_comp_queue.size};
    nvme_regs->cc = (nvme_cc_t){.iosqes = 6, .iocqes = 4}; // 2**6 == 64

    nvme_enable_controller();

    nvme_identify_controller();
    max_transfer_sectors = ((1 << (12 + nvme_regs->cap.mpsmin)) << controller_info.mdts) / NVME_SECTOR_SIZE;

    int ioqp_status = nvme_create_io_queue_pair(&io_subm_queue, &io_comp_queue);
    errorif(ioqp_status, -1, "NVMe: Initialisation failed: Unable to create IO queue pair.  Status: %d.", ioqp_status);

    kernel_log("NVMe: Initialisation complete.");
    return 0;
}
