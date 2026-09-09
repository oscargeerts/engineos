#include <stdint.h>

#include "nvme.h"

#include "../kernel/debug.h"
#include "../kernel/macros.h"
#include "../kernel/memory.h"
#include "../kernel/pci.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

static int nvme_disable_controller();
static int nvme_enable_controller();

static nvme_cmd_recipt_t nvme_submit_async(nvme_submq_t* submq, nvme_compq_t* compq,
                                           size_t opcode, size_t nsid, nvme_cmd_data_t data, nvme_cmd_specific_t cmd_specific);
static int nvme_accept_completion(nvme_compq_t* compq, nvme_cmd_recipt_t cmd_recipt);
static int nvme_send_command(nvme_submq_t* submq, nvme_compq_t* compq,
                            size_t opcode, size_t nsid, nvme_cmd_data_t data, nvme_cmd_specific_t cmd_specific);
static int nvme_create_io_queue_pair(nvme_submq_t** subm, nvme_compq_t** comp);

static volatile nvme_regs_t* nvme_regs = NULL;
static volatile nvme_doorbell_t* nvme_doorbells = NULL;

static nvme_identify_controller_t controller_info;
static size_t max_transfer_sectors;

static __attribute__((aligned(NVME_PAGE_SIZE))) nvme_submq_entry_t admin_submq_buf[NVME_QUEUE_SIZE];
static __attribute__((aligned(NVME_PAGE_SIZE))) nvme_compq_entry_t admin_compq_buf[NVME_QUEUE_SIZE];
static nvme_submq_t admin_submq = {.addr = admin_submq_buf, .size = NVME_QUEUE_SIZE - 1};
static nvme_compq_t admin_compq = {.addr = admin_compq_buf, .size = NVME_QUEUE_SIZE - 1};

static nvme_submq_t* io_submq = NULL;
static nvme_compq_t* io_compq = NULL;

static int nvme_disable_controller() {
    nvme_regs->cc.en = 0;
    kernel_log("NVMe: Disabling controller.");
    spin_while_timeout_ms (nvme_regs->csts.rdy, 20);
    error_if_timeout(return -1, "NVMe: Could not disable controller.");

    return 0;
}

static int nvme_enable_controller() {
    nvme_regs->cc.en = 1;
    kernel_log("NVMe: Enabling controller.");
    spin_while_timeout_ms (!nvme_regs->csts.rdy, 20);
    error_if_timeout(return -1, "NVMe: Could not enable controller.");

    return 0;
}

static nvme_cmd_recipt_t nvme_submit_async(nvme_submq_t* submq, nvme_compq_t* compq,
                                           size_t opcode, size_t nsid, nvme_cmd_data_t data, nvme_cmd_specific_t cmd_specific) {
    submq->addr[submq->tail] = (nvme_submq_entry_t){
        .opcode = opcode,
        .cmd_id = submq->curr_cmd_id++,
        .nsid = nsid,
        .data = data,
        .cmd_specific = cmd_specific,
    };

    nvme_cmd_recipt_t ret = {.queue_idx = compq->tail, .initial_phase = compq->addr[compq->tail].phase};
    nvme_doorbells[submq->queue_id].submq_doorbell = submq->tail + 1;

    if (++submq->tail == submq->size) submq->tail = 0;
    if (++compq->tail == compq->size) compq->tail = 0;

    return ret;
}

static bool nvme_cmd_done(nvme_compq_t* compq, nvme_cmd_recipt_t cmd_recipt) {
    return compq->addr[cmd_recipt.queue_idx].phase != cmd_recipt.initial_phase;
}

static int nvme_accept_completion(nvme_compq_t* compq, nvme_cmd_recipt_t cmd_recipt) {
    nvme_doorbells[compq->queue_id].compq_doorbell = cmd_recipt.queue_idx + 1;
    return compq->addr[cmd_recipt.queue_idx].status;
}

static int nvme_send_command(nvme_submq_t* submq, nvme_compq_t* compq,
                             size_t opcode, size_t nsid, nvme_cmd_data_t data, nvme_cmd_specific_t cmd_specific) {
    nvme_cmd_recipt_t cmd_recipt = nvme_submit_async(submq, compq, opcode, nsid, data, cmd_specific);
    kernel_log("NVMe: Sending command (Opcode %d)", opcode);
    spin_while (!nvme_cmd_done(compq, cmd_recipt));
    return nvme_accept_completion(compq, cmd_recipt);
}

static int nvme_identify_controller() {
    nvme_cmd_data_t data = {.prp1 = get_paddr(&controller_info)};
    nvme_cmd_specific_t cmd_specific = {.dword10 = NVME_IDENTIFY_CONTROLLER};

    int status = nvme_send_command(&admin_submq, &admin_compq, NVME_IDENTIFY_OPCODE, 0, data, cmd_specific);
    errorif(status, return -1, "NVMe: Failed to load controller info.");

    kernel_log("NVMe: Loaded controller info.");
    return status;
}

static int nvme_create_io_queue_pair(nvme_submq_t** subm, nvme_compq_t** comp) {
    static uint32_t queue_id = 1;

    void* subm_addr = VMM_alloc_pages_kernelmode(NVME_PAGE_SIZE / PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    void* comp_addr = VMM_alloc_pages_kernelmode(NVME_PAGE_SIZE / PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    memset(subm_addr, 0, PAGE_SIZE_4KB);
    memset(comp_addr, 0, PAGE_SIZE_4KB);
    *subm = subm_addr + PAGE_SIZE_4KB - sizeof(nvme_submq_t);
    *comp = comp_addr + PAGE_SIZE_4KB - sizeof(nvme_compq_t);
    **subm = (nvme_submq_t){.addr = subm_addr, .queue_id = 1, .size = NVME_QUEUE_SIZE - 1};
    **comp = (nvme_compq_t){.addr = comp_addr, .queue_id = 1, .size = NVME_QUEUE_SIZE - 1};

    uint32_t irq_vector = 0, flags = NVME_QUEUE_CONTIGUOUS;
    nvme_cmd_data_t subm_cmd_data = {.prp1 = get_paddr(subm_addr)};
    nvme_cmd_specific_t subm_cmd_specific = {.dword10 = (NVME_QUEUE_SIZE - 1) << 16 | queue_id, .dword11 = queue_id << 16 | flags};
    nvme_cmd_data_t comp_cmd_data = {.prp1 = get_paddr(comp_addr)};
    nvme_cmd_specific_t comp_cmd_specific = {.dword10 = (NVME_QUEUE_SIZE - 1) << 16 | queue_id, .dword11 = irq_vector << 16 | flags};

    int subm_status = nvme_send_command(&admin_submq, &admin_compq, NVME_CREATE_COMP_QUEUE_OPCODE, 0, comp_cmd_data, comp_cmd_specific);
    int comp_status = nvme_send_command(&admin_submq, &admin_compq, NVME_CREATE_SUBM_QUEUE_OPCODE, 0, subm_cmd_data, subm_cmd_specific);
    errorif(subm_status || comp_status, return -1, "NVMe: Failed to create IO queue pair.  Statuses: SQ: %d, CQ: %d.", subm_status, comp_status);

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
        for (size_t i = 1; i <= curr_sectors / 8; i++) {
            prp_list[i-1] = prp_list_start + i * NVME_PAGE_SIZE;
        }

        nvme_cmd_data_t data = {get_paddr(curr_buf), get_paddr(prp_list)};
        nvme_cmd_specific_t cmd_specific = {curr_lba, curr_lba >> 32, (uint16_t)curr_sectors - 1, 0, 0, 0};
        status = nvme_send_command(io_submq, io_compq, NVME_READ_OPCODE, 1, data, cmd_specific);
        if (status) break;
    }

    VMM_free_pages_kernelmode(prp_list, NVME_PAGE_SIZE / PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    errorif(status, return -1, "NVMe: Failed to read %d sectors at LBA %d to %x.  Status: %d.", sectors, lba, buf, status);

    kernel_log("NVMe: Read %d sectors at LBA %d to %x", sectors, lba, buf);
    return 0;
}

int nvme_write(void* buf, size_t lba, size_t sectors) {
#if QEMU
    nvme_cmd_data_t data = {get_paddr(buf), (get_paddr(buf) + NVME_PAGE_SIZE) & ~(0xfffULL)};
    nvme_cmd_specific_t cmd_specific = {lba, 0, sectors - 1, 0, 0, 0};

    int status = nvme_send_command(io_submq, io_compq, NVME_WRITE_OPCODE, 1, data, cmd_specific);
    errorif(status, return -1, "NVMe: Failed to write %d sectors at LBA %d from %x.  Status: %d.", sectors, lba, buf, status);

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

    errorif(nvme_disable_controller() == -1, return -1, "NVMe: Initialisation failed.");

    nvme_regs->asq = get_paddr(admin_submq.addr);
    nvme_regs->acq = get_paddr(admin_compq.addr);
    nvme_regs->aqa = (nvme_aqa_t){.asqs = admin_submq.size, .acqs = admin_compq.size};
    nvme_regs->cc = (nvme_cc_t){.iosqes = 6, .iocqes = 4}; // 2**6 == 64

    errorif(nvme_enable_controller() == -1, return -1, "NVMe: Initialisation failed.");

    nvme_identify_controller();
    max_transfer_sectors = ((1 << (12 + nvme_regs->cap.mpsmin)) << controller_info.mdts) / NVME_SECTOR_SIZE;

    int ioqp_status = nvme_create_io_queue_pair(&io_submq, &io_compq);
    errorif(ioqp_status, return -1, "NVMe: Initialisation failed: Unable to create IO queue pair.  Status: %d.", ioqp_status);

    kernel_log("NVMe: Initialisation complete.");
    return 0;
}
