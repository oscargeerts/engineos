#pragma once

#include <stdint.h>

#define XHCI_MAX_DEVS 64

#define XHCI_TRB_ID_NONE 0
#define XHCI_TRB_ID_LINK 6
#define XHCI_TRB_ID_NOP 8
#define XHCI_TRB_ID_ENABLE_SLOT 9
#define XHCI_TRB_ID_DISABLE_SLOT 10
#define XHCI_TRB_ID_ADDRESS_DEVICE 11
#define XHCI_TRB_ID_CONFIGURE_ENDPOINT 12

typedef struct __attribute__((packed)) {
    uint8_t length;
    uint8_t reserved;
    uint16_t iversion;
    uint32_t sparams_1;
    uint32_t sparams_2;
    uint32_t sparams_3;
    uint32_t cparams_1;
    uint32_t db_offset;
    uint32_t rts_offset;
    uint32_t cparams_2;
} xhci_caps_regs_t;

typedef struct __attribute__((packed)) {
    uint64_t ring_cycle_state:1;
    uint64_t cmd_stop:1;
    uint64_t cmd_abort:1;
    uint64_t cmd_ring_running:1;
    uint64_t rsvd2:2;
    uint64_t cmd_ring_ptr:58;
} xhci_cmd_ring_ctrl_t;

typedef struct __attribute__((packed)) {
    uint32_t usb_cmd;
    uint32_t usb_status;
    uint32_t page_size;
    uint32_t rsvd1[2];
    uint32_t notification_ctrl;

    union {
        uint64_t cmd_ring_ctrl_raw;
        xhci_cmd_ring_ctrl_t cmd_ring_ctrl;
    };

    uint64_t rsvd3[2];
    uint64_t dev_ctx_arr_paddr;
    uint32_t config;
} xhci_opp_regs_t;

typedef struct __attribute__((packed)) {
    uint32_t status_ctrl;
    uint32_t power_status_ctrl;
    uint32_t link_info;
    uint32_t reserved;
} xhci_port_regs_t;

typedef struct __attribute__((packed)) {
    uint32_t management;
    uint32_t moderation;
    uint32_t table_size;
    void* base_addr;
    void* dequeue_ptr;
} xhci_interupt_regs_t;

typedef struct __attribute__((packed)) {
    uint8_t microframe_idx[0x20];
    xhci_interupt_regs_t reg_sets[];
} xhci_runtime_regs_t;

typedef struct __attribute__((packed)) {
    uint64_t route_str:20;
    uint64_t speed:4;
    uint64_t rsvd1:1;
    uint64_t mtt:1;
    uint64_t is_hub:1;
    uint64_t num_entries:5;

    uint64_t max_exit_latency:16;
    uint64_t root_hub_port:8;
    uint64_t num_ports:8;

    uint64_t parent_hub_slot:8;
    uint64_t parent_port:8;
    uint64_t tt_think_time:2;
    uint64_t rsvd2:4;
    uint64_t interrupter_target:10;

    uint64_t dev_address:8;
    uint64_t rsvd3:19;
    uint64_t slot_state:5;

    uint64_t rsvd4[2];
} xhci_slot_ctx_t;

typedef struct __attribute__((packed)) {
    uint64_t ep_state:3;
    uint64_t rsvd1:5;
    uint64_t mult:2;
    uint64_t max_primary_streams:5;
    uint64_t linear_stream_array:1;
    uint64_t interval:8;
    uint64_t max_esit_payload_high:8;

    uint64_t rsvd2:1;
    uint64_t err_count:2;
    uint64_t ep_type:3;
    uint64_t rsvd3:1;
    uint64_t host_init_disable:1;
    uint64_t max_burst_size:8;
    uint64_t max_packet_size:16;

    uint64_t tr_dequeue_paddr;

    uint64_t avg_trb_len:16;
    uint64_t max_esit_payload_low:16;

    uint32_t rsvd4[3];
} xhci_endpoint_ctx_t;

typedef struct __attribute__((packed)) {
    xhci_slot_ctx_t slot_ctx;
    xhci_endpoint_ctx_t ep_ctx_arr[];
} xhci_dev_ctx_t;

typedef struct __attribute__((packed)) {
    uint64_t parameter;
    uint32_t status;

    uint32_t cycle:1;
    uint32_t ent:1;
    uint32_t avl:8;
    uint32_t trb_type:6;
    uint32_t control:16;
} xhci_trb_t;

void* xhci_get_base_addr(uint8_t bus, uint8_t dev);

void xhci_disable_controller();
void xhci_enable_controller();

void xhci_initialise(uint8_t bus, uint8_t dev);
