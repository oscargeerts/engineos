#pragma once

#include <stdint.h>

#include "../arch/x86/vmm.h"

#define XHCI_MAX_DEVS 256

#define XHCI_TRB_ID_NONE 0
#define XHCI_TRB_ID_LINK 6
#define XHCI_TRB_ID_NOP 8
#define XHCI_TRB_ID_ENABLE_SLOT 9
#define XHCI_TRB_ID_DISABLE_SLOT 10
#define XHCI_TRB_ID_ADDRESS_DEVICE 11
#define XHCI_TRB_ID_CONFIGURE_ENDPOINT 12

typedef struct {
    const uint8_t caplength;
    const uint8_t rsvd;
    const uint16_t hciversion;
    const uint32_t hcsparams1;
    const uint32_t hcsparams2;
    const uint32_t hcsparams3;
    const uint32_t hccparams1;
    const uint32_t dboff;
    const uint32_t rtsoff;
    const uint32_t hccparams2;
} xhci_caps_regs_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t rs:1;
        uint32_t hcrst:1;
        uint32_t inte:1;
        uint32_t hsee:1;
        uint32_t rsvdp:3;
        uint32_t lchcrst:1;
        uint32_t css:1;
        uint32_t crs:1;
        uint32_t ewe:1;
        uint32_t eu3s:1;
        uint32_t rsvdp2:1;
        uint32_t cme:1;
        uint32_t ete:1;
        uint32_t tsc_en:1;
        uint32_t vtioe:1;
        uint32_t rsvdp3:15;
    };
} xhci_usbcmd_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t hch:1;
        uint32_t rsvdz:1;
        uint32_t hse:1;
        uint32_t eint:1;
        uint32_t pcd:1;
        uint32_t rsvdz2:3;
        uint32_t sss:1;
        uint32_t rss:1;
        uint32_t sre:1;
        uint32_t cnr:1;
        uint32_t hce:1;
        uint32_t rsvdz3:19;
    };
} xhci_usbsts_t;

typedef struct {
    union {
        paddr_t raw;
        struct {
            uint64_t rcs:1;
            uint64_t cs:1;
            uint64_t ca:1;
            uint64_t crr:1;
            uint64_t rsvdp:2;
            uint64_t cmd_ring_ptr:58;
        };
    };
} xhci_crcr_t;

typedef struct {
    xhci_usbcmd_t usbcmd;
    xhci_usbsts_t usbsts;
    uint32_t pagesize;
    uint32_t rsvd1[2];
    uint32_t dnctrl;

    xhci_crcr_t crcr;

    uint64_t rsvd3[2];
    paddr_t dcbaap;
    uint32_t config;
} xhci_opp_regs_t;

typedef struct {
    uint32_t portsc;
    uint32_t portpmsc;
    uint32_t portli;
    uint32_t reserved;
} xhci_port_regs_t;

typedef struct {
    uint32_t iman;
    uint32_t imod;
    uint32_t erstsz;
    paddr_t* erstba;
    paddr_t* erdp;
} xhci_interupt_regs_t;

typedef struct {
    uint8_t mfindex[0x20];
    xhci_interupt_regs_t irs[];
} xhci_runtime_regs_t;

typedef struct {
    uint32_t db_target:8;
    uint32_t rsvdz:8;
    uint32_t db_stream_id:16;
} xhci_db_t;

typedef struct {
    uint64_t route_string:20;
    uint64_t speed:4;
    uint64_t rsvdz:1;
    uint64_t mtt:1;
    uint64_t hub:1;
    uint64_t context_entries:5;

    uint64_t max_exit_latency:16;
    uint64_t root_hub_port_number:8;
    uint64_t number_of_ports:8;

    uint64_t parent_hub_slot_id:8;
    uint64_t parent_port_number:8;
    uint64_t tt_think_time:2;
    uint64_t rsvdz2:4;
    uint64_t interrupter_target:10;

    uint64_t usb_device_address:8;
    uint64_t rsvdz3:19;
    uint64_t slot_state:5;

    uint64_t rsvdo[2];
} xhci_slot_ctx_t;

typedef struct {
    uint64_t ep_state:3;
    uint64_t rsvdz:5;
    uint64_t mult:2;
    uint64_t max_primary_streams:5;
    uint64_t linear_stream_array:1;
    uint64_t interval:8;
    uint64_t max_esit_payload_hi:8;

    uint64_t rsvdz2:1;
    uint64_t error_count:2;
    uint64_t ep_type:3;
    uint64_t rsvdz3:1;
    uint64_t host_initiate_disable:1;
    uint64_t max_burst_size:8;
    uint64_t max_packet_size:16;

    union {
        paddr_t tr_dequeue_paddr;
        struct {
            uint64_t dequeue_cycle_state:1;
            uint64_t rsvdz4:3;
            uint64_t tr_dequeue_ptr_hi:60;
        };
    };

    uint64_t average_trb_length:16;
    uint64_t max_esit_payload_lo:16;

    uint32_t rsvdo[3];
} xhci_endpoint_ctx_t;

typedef struct {
    xhci_slot_ctx_t slot_context;
    xhci_endpoint_ctx_t ep_ctxs[];
} xhci_dev_ctx_t;

typedef struct {
    uint64_t parameter;
    uint32_t status;

    uint32_t cycle:1;
    uint32_t ent:1;
    uint32_t avl:8;
    uint32_t trb_type:6;
    uint32_t control:16;
} xhci_trb_t;

void* xhci_get_base_addr(uint8_t bus, uint8_t dev);

void xhci_reset_controller();

void xhci_set_cmd_ring(xhci_trb_t* new);

void xhci_initialise(uint8_t bus, uint8_t dev);
