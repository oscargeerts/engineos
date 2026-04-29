#pragma once

#include <stdint.h>

#include "../kernel/debug.h"

#include "../arch/x86/vmm.h"

#define XHC_MAX_DEVS 256
#define XHC_MAX_INTRS 1024

#define XHC_CMD_RING_SIZE 256
#define XHC_EVENT_RING_SIZE 256

// TODO write physical memory allocator and determine these at boot-time
#define XHC_PAGE_SIZE 8192
#if QEMU
#define XHC_SCRATCHPAD_BUFS 0
#else
#define XHC_SCRATCHPAD_BUFS 34
#endif

#define XHC_TRB_ID_NONE 0
#define XHC_TRB_ID_LINK 6
#define XHC_TRB_ID_NOP 8
#define XHC_TRB_ID_ENABLE_SLOT 9
#define XHC_TRB_ID_DISABLE_SLOT 10
#define XHC_TRB_ID_ADDRESS_DEVICE 11
#define XHC_TRB_ID_CONFIGURE_ENDPOINT 12

#define XHC_EVENT_CC_SUCCESS 1

typedef union {
    uint32_t raw;
    struct {
        uint32_t maxslots:8;
        uint32_t maxintrs:11;
        uint32_t rsvd:5;
        uint32_t maxports:8;
    };
} xhc_hcsparams1_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t ist:4;
        uint32_t erst_max:4;
        uint32_t rsvd:13;
        uint32_t max_scratchpad_bufs_hi:5;
        uint32_t spr:1;
        uint32_t max_scratchpad_bufs_lo:5;
    };
} xhc_hcsparams2_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t u1_device_exit_latency:8;
        uint32_t rsvd:8;
        uint32_t u2_device_exit_latency:16;
    };
} xhc_hcsparams3_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t ac64:1;
        uint32_t bnc:1;
        uint32_t csz:1;
        uint32_t ppc:1;
        uint32_t pind:1;
        uint32_t lhrc:1;
        uint32_t ltc:1;
        uint32_t nss:1;
        uint32_t pae:1;
        uint32_t spc:1;
        uint32_t sec:1;
        uint32_t cfc:1;
        uint32_t maxpsasize:4;
        uint32_t xecp:16;
    };
} xhc_hccparams1_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t u3c:1;
        uint32_t cmc:1;
        uint32_t fsc:1;
        uint32_t ctc:1;
        uint32_t lec:1;
        uint32_t cic:1;
        uint32_t etc:1;
        uint32_t etc_tsc:1;
        uint32_t gsc:1;
        uint32_t vtc:1;
        uint32_t rsvd:22;
    };
} xhc_hccparams2_t;

typedef struct {
    const uint8_t caplength;
    const uint8_t rsvd;
    const uint16_t hciversion;
    const xhc_hcsparams1_t hcsparams1;
    const xhc_hcsparams2_t hcsparams2;
    const xhc_hcsparams3_t hcsparams3;
    const xhc_hccparams1_t hccparams1;
    const uint32_t dboff;
    const uint32_t rtsoff;
    const xhc_hccparams2_t hccparams2;
} xhc_caps_regs_t;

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
} xhc_usbcmd_t;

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
} xhc_usbsts_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t page_size:16;
        uint32_t rsvd:16;
    };
} xhc_pagesize_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t notification_enable:16;
        uint32_t rsvdp:16;
    };
} xhc_dnctrl_t;

typedef union {
    paddr_t raw;
    struct {
        uint64_t rcs:1;
        uint64_t cs:1;
        uint64_t ca:1;
        uint64_t crr:1;
        uint64_t rsvdp:2;
        uint64_t cmd_ring_ptr:58;
    };
} xhc_crcr_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t maxslotsen:8;
        uint32_t u3e:1;
        uint32_t cie:1;
        uint32_t rsvdp:22;
    };
} xhc_config_t;

typedef struct {
    xhc_usbcmd_t usbcmd;
    xhc_usbsts_t usbsts;
    xhc_pagesize_t pagesize;
    uint32_t rsvdz[2];
    xhc_dnctrl_t dnctrl;

    xhc_crcr_t crcr;

    uint64_t rsvdz2[2];
    paddr_t dcbaap;
    xhc_config_t config;
} xhc_opp_regs_t;

typedef struct {
    uint32_t portsc;
    uint32_t portpmsc;
    uint32_t portli;
    uint32_t reserved;
} xhc_port_regs_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t ip:1;
        uint32_t ie:1;
        uint32_t rsvdp:30;
    };
} xhc_iman_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t imodi:16;
        uint32_t imodc:16;
    };
} xhc_imod_t;

typedef union {
    paddr_t raw;
    struct {
        uint64_t desi:3;
        uint64_t ehb:1;
        uint64_t event_ring_dequeue_pointer:60;
    };
} xhc_erdp_t;

typedef struct {
    xhc_iman_t iman;
    xhc_imod_t imod;

    struct {
        uint32_t erstsz:16;
        uint32_t rsvd:16;
    };

    paddr_t erstba;
    xhc_erdp_t erdp;
} xhc_interupt_regs_t;

typedef struct {
    uint32_t mfindex:14;
    uint32_t rsvdp:18;

    uint32_t rsvdz[7];

    xhc_interupt_regs_t irs[XHC_MAX_INTRS];
} xhc_runtime_regs_t;

typedef struct {
    paddr_t segment_base_address;
    struct {
        uint32_t ring_segment_size:16;
        uint32_t rsvdz:16;
        uint32_t rsvdz2:32;
    };
} xhc_erst_entry_t;

typedef struct {
    uint32_t db_target:8;
    uint32_t rsvdz:8;
    uint32_t db_stream_id:16;
} xhc_db_t;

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
} xhc_slot_ctx_t;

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
} xhc_endpoint_ctx_t;

typedef struct {
    xhc_slot_ctx_t slot_context;
    xhc_endpoint_ctx_t ep_ctxs[];
} xhc_dev_ctx_t;

typedef struct {
    uint64_t parameter;
    uint32_t status;

    union {
        uint32_t raw;
        struct {
            uint32_t c:1;
            uint32_t ent:1;
            uint32_t avl:8;
            uint32_t trb_type:6;
            uint32_t control:16;
        };
    } control;
} xhc_trb_t;

typedef union {
    xhc_trb_t raw;

    struct {
        paddr_t ring_segment_pointer;

        uint32_t rsvdz:22;
        uint32_t interrupter_target:10;

        uint32_t c:1;
        uint32_t tc:1;
        uint32_t rsvdz2:2;
        uint32_t ch:1;
        uint32_t ioc:1;
        uint32_t rsvdz3:4;
        uint32_t trb_type:6;
        uint32_t rsvdz4:16;
    };
} xhc_link_trb_t;

typedef union {
    xhc_trb_t raw;

    struct {
        paddr_t command_trb_pointer;

        uint32_t command_completion_parameter:24;
        uint32_t completion_code:8;

        uint32_t c:1;
        uint32_t rsvdz:9;
        uint32_t trb_type:6;
        uint32_t vf_id:8;
        uint32_t slot_id:8;
    };
} xhc_command_completion_event_trb;

typedef struct {
    xhc_trb_t* buf;

    uint32_t size;
    uint32_t tail;

    struct {
        uint32_t rcs:1;
        uint32_t avl:31;
    };
} xhc_trb_ring_t;

int xhc_send_controller_command(xhc_trb_t* trb);

void xhc_initialise(uint8_t bus, uint8_t dev);
