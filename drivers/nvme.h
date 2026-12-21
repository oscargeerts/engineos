#pragma once

#include <stdint.h>

#include "pci.h"

#include "../kernel/macros.h"

#include "../arch/x86/pmm.h"

#define NVME_MAX_DRIVES 8

#define NVME_DB_OFFSET 0x1000

#define NVME_QUEUE_SIZE 64
#define NVME_SECTOR_SIZE 0x200
#define NVME_PAGE_SIZE 0x1000
#define NVME_BAR_SIZE 0x4000

#define NVME_CREATE_SUBM_QUEUE_OPCODE 0x1
#define NVME_CREATE_COMP_QUEUE_OPCODE 0x5
#define NVME_IDENTIFY_OPCODE 0x6
#define NVME_READ_OPCODE 0x2
#define NVME_WRITE_OPCODE 0x1

#define NVME_IDENTIFY_NAMESPACE 0
#define NVME_IDENTIFY_CONTROLLER 1
#define NVME_IDENTIFY_NAMESPACE_LIST 2

#define NVME_QUEUE_CONTIGUOUS 0x1

typedef union {
    uint64_t raw;
    struct {
        uint64_t mqes:16;
        uint64_t cqr:1;
        uint64_t cms:2;
        uint64_t:5;
        uint64_t to:8;
        uint64_t dstrd:4;
        uint64_t nssrs:1;
        uint64_t css:8;
        uint64_t bps:1;
        uint64_t:2;
        uint64_t mpsmin:4;
        uint64_t mpsmax:4;
        uint64_t pmrs:1;
        uint64_t cmbs:1;
        uint64_t:6;
    };
} nvme_cap_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t ter:8;
        uint32_t mnr:8;
        uint32_t mjr:16;
    };
} nvme_vs_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t en:1;
        uint32_t:3;
        uint32_t css:3;
        uint32_t mps:4;
        uint32_t ams:3;
        uint32_t shn:2;
        uint32_t iosqes:4;
        uint32_t iocqes:4;
        uint32_t:8;
    };
} nvme_cc_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t rdy:1;
        uint32_t cfs:1;
        uint32_t shst:2;
        uint32_t mps:4;
        uint32_t nssro:1;
        uint32_t pp:1;
        uint32_t:22;
    };
} nvme_csts_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t asqs:12;
        uint32_t:4;
        uint32_t acqs:12;
        uint32_t:4;
    };
} nvme_aqa_t;

typedef struct {
    const nvme_cap_t cap;
    const nvme_vs_t vs;

    uint32_t intms;
    uint32_t intmc;
    nvme_cc_t cc;

    pad_bytes(4);

    nvme_csts_t csts;
    uint32_t nssr;

    nvme_aqa_t aqa;
    paddr_t asq;
    paddr_t acq;
} nvme_regs_t;

typedef struct __attribute__ ((packed)) {
    uint32_t submq_doorbell;
    uint32_t compq_doorbell;
} nvme_doorbell_t;

typedef struct __attribute__((packed)) {
    paddr_t prp1;
    paddr_t prp2;
} nvme_cmd_data_t;

typedef struct __attribute__((packed)) {
    uint32_t dword10;
    uint32_t dword11;
    uint32_t dword12;
    uint32_t dword13;
    uint32_t dword14;
    uint32_t dword15;
} nvme_cmd_specific_t;

typedef struct __attribute__ ((packed)) {
    uint8_t opcode;
    uint8_t misc_flags;
    uint16_t cmd_id;
    uint32_t nsid;
    pad_bytes(8);
    void* metadata;
    nvme_cmd_data_t data;
    nvme_cmd_specific_t cmd_specific;
} nvme_submq_entry_t;

typedef struct __attribute__ ((packed)) {
    uint32_t cmd_specific;
    pad_bytes(4);
    uint16_t submq_head_ptr;
    uint16_t submq_id;
    uint16_t cmd_id;

    union {
        uint16_t phase_status;
        struct {
            uint16_t phase:1;
            uint16_t status:15;
        };
    };
} nvme_compq_entry_t;

typedef struct __attribute__ ((packed)) {
    nvme_submq_entry_t* addr;
    uint16_t queue_id;
    uint16_t curr_cmd_id;
    uint8_t size;
    uint8_t tail;
} nvme_submq_t;

typedef struct __attribute__ ((packed)) {
    nvme_compq_entry_t* addr;
    uint16_t queue_id;
    uint16_t curr_cmd_id;
    uint8_t size;
    uint8_t tail;
} nvme_compq_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t queue_idx:7;
        uint8_t initial_phase:1;
    };
} nvme_cmd_recipt_t;

typedef struct __attribute__((packed)) {
    // TODO
    pad_bytes(32);
} nvme_power_state_descriptor_t;

typedef struct __attribute__((packed)) {
    uint16_t vid;
    uint16_t ssvid;
    uint8_t sn[20];
    uint8_t mn[40];
    uint64_t fr;
    uint8_t rab;
    uint8_t ieee[3];
    uint8_t cmic_bitfield;
    uint8_t mdts;
    uint16_t cntlid;
    uint32_t ver;
    uint32_t rtd3r;
    uint32_t rtd3e;
    uint32_t oaes_bitfield;
    uint32_t ctratt_bitfield;
    uint16_t rrls_bitfield;
    pad_bytes(9);
    uint8_t ctnrltype;
    uint8_t fguid[16];
    uint16_t crdt1;
    uint16_t crdt2;
    uint16_t crdt3;

    pad_bytes(106);
    pad_bytes(16); // Management interface

    uint16_t oacs_bitfield;
    uint8_t acl;
    uint8_t aerl;
    uint8_t frmw;
    uint8_t lpa;
    uint8_t elpe;
    uint8_t npss;
    uint8_t avscc_bitfield;
    uint8_t apsta_bitfield;
    uint16_t wctemp;
    uint16_t cctemp;
    uint16_t mtfa;
    uint32_t hmpre;
    uint32_t hmmin;
    uint8_t tnvmcap[16];
    uint8_t unvmcap[16];
    uint32_t rpmbs_bitfield;
    uint16_t edstt;
    uint8_t dsto_bitfield;
    uint8_t fwug;
    uint16_t kas;
    uint16_t hctma_bitfield;
    uint16_t mntmt;
    uint16_t mxtmt;
    uint32_t sanicap_bitfield;
    uint32_t hmminds;
    uint16_t hmmaxd;
    uint16_t nsetidmax;
    uint16_t endgidmax;
    uint8_t anatt;
    uint8_t anacap_bitfield;
    uint32_t anagrpmax;
    uint32_t nanagrpid;
    uint32_t pels;

    pad_bytes(156);

    uint8_t sqes;
    uint8_t cqes;
    uint16_t maxcmd;
    uint32_t nn;
    uint16_t oncs_bitfield;
    uint16_t fuses_bitfield;
    uint8_t fna_bitfield;
    uint8_t vwc_bitfield;
    uint16_t awun;
    uint16_t awupf;
    uint8_t nvscc_btifield;
    uint8_t nwpc_bitfield;
    uint16_t acwu;
    pad_bytes(2);
    uint32_t sgls_bitfield;
    uint32_t mnan;

    pad_bytes(224);

    char subnqn[256];

    pad_bytes(768);
    pad_bytes(256); // NVMe over fabrics

    nvme_power_state_descriptor_t psd[32];

    pad_bytes(1024);
} nvme_identify_controller_t;

typedef struct {
    nvme_compq_t* compq;

    paddr_t* prp_lists;

    nvme_cmd_recipt_t* recipts;
    size_t num_recipts;
} nvme_read_recipt_t;

typedef struct {
    size_t id;

    void* pcie_base;

    pci_bar_info_t base_bar;

    volatile nvme_regs_t* nvme_regs;
    volatile nvme_doorbell_t* nvme_doorbells;

    size_t max_transfer_sectors;

    //__attribute__((aligned(NVME_PAGE_SIZE))) nvme_submq_entry_t admin_submq_buf[NVME_QUEUE_SIZE];
    //__attribute__((aligned(NVME_PAGE_SIZE))) nvme_compq_entry_t admin_compq_buf[NVME_QUEUE_SIZE];
    nvme_submq_entry_t* admin_submq_buf;
    nvme_compq_entry_t* admin_compq_buf;
    nvme_submq_t admin_submq;
    nvme_compq_t admin_compq;

    size_t queue_id;
    nvme_submq_t* io_submq;
    nvme_compq_t* io_compq;

    //__attribute__((aligned(NVME_PAGE_SIZE))) nvme_identify_controller_t nvme_info;
    nvme_identify_controller_t* nvme_info;
} dev_nvme_t;

extern bool nvme_is_initialised;
extern dev_nvme_t* nvme_drives[NVME_MAX_DRIVES];

nvme_read_recipt_t nvme_read_async(dev_nvme_t* drive, void* buf, size_t lba, size_t sectors);
int nvme_accept_reads(dev_nvme_t* drive, nvme_read_recipt_t* read_recipts, size_t n);
int nvme_read(dev_nvme_t* drive, void* buf, size_t lba, size_t sectors);

int nvme_write(dev_nvme_t* drive, void* buf, size_t lba, size_t sectors);

int nvme_initialise(void* pcie_base);
