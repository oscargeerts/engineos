#pragma once

#include <stdint.h>

#include "../../kernel/macros.h"

#include "../../arch/x86/pmm.h"

typedef enum : uint32_t {
    TRB_TYPE_NONE = 0,
    NORMAL = 1,
    SETUP_STAGE = 2,
    DATA_STAGE = 3,
    STATUS_STAGE = 4,
    LINK = 6,
    NOP = 8,
    ENABLE_SLOT = 9,
    DISABLE_SLOT = 10,
    ADDRESS_DEVICE = 11,
    CONFIGURE_ENDPOINT = 12,
    TRANSFER_EVENT = 32,
    COMMAND_COMPLETION_EVENT = 33,
    PORT_STATUS_CHANGE_EVENT = 34,
} xhc_trb_type_t;

typedef struct {
    uint64_t parameter;
    uint32_t status;
    union {
        uint32_t raw;
        struct {
            uint32_t c:1;
            uint32_t ent:1;
            uint32_t avl:8;
            xhc_trb_type_t trb_type:6;
            uint32_t control:16;
        };
    } control;
} xhc_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        paddr_t data_buffer_paddr;

        uint32_t trb_transfer_length:17;
        uint32_t td_size:5;
        uint32_t interrupter_target:10;

        uint32_t c:1;
        uint32_t ent:1;
        uint32_t isp:1;
        uint32_t ns:1;
        uint32_t ch:1;
        uint32_t ioc:1;
        uint32_t immediate_data:1;
        uint32_t:2;
        uint32_t bei:1;
        xhc_trb_type_t trb_type:6;
        uint32_t:0;
    };
} xhc_normal_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        uint32_t bm_request_type:8;
        uint32_t b_request:8;
        uint32_t w_value:16;

        uint32_t w_index:16;
        uint32_t w_length:16;

        uint32_t trb_transfer_length:17;
        uint32_t:5;
        uint32_t interrupter_target:10;

        uint32_t c:1;
        uint32_t:4;
        uint32_t ioc:1;
        uint32_t idt:1;
        uint32_t:3;
        xhc_trb_type_t trb_type:6;
        uint32_t transfer_type:2;
        uint32_t:0;
    };
} xhc_setup_stage_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        paddr_t data_buffer;

        uint32_t trb_transfer_length:17;
        uint32_t td_size:5;
        uint32_t interrupter_target:10;

        uint32_t c:1;
        uint32_t ent:1;
        uint32_t isp:1;
        uint32_t ns:1;
        uint32_t ch:1;
        uint32_t ioc:1;
        uint32_t immediate_data:1;
        uint32_t:3;
        xhc_trb_type_t trb_type:6;
        uint32_t dir:1;
        uint32_t:0;
    };
} xhc_data_stage_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        pad_bytes(8);

        uint32_t:22;
        uint32_t interrupter_target:10;

        uint32_t c:1;
        uint32_t ent:1;
        uint32_t:2;
        uint32_t ch:1;
        uint32_t ioc:1;
        uint32_t:4;
        xhc_trb_type_t trb_type:6;
        uint32_t dir:1;
        uint32_t:0;
    };
} xhc_status_stage_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        paddr_t ring_segment_pointer;

        uint32_t:22;
        uint32_t interrupter_target:10;

        uint32_t c:1;
        uint32_t tc:1;
        uint32_t:2;
        uint32_t ch:1;
        uint32_t ioc:1;
        uint32_t:4;
        xhc_trb_type_t trb_type:6;
        uint32_t:16;
    };
} xhc_link_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        uint32_t:32;
        uint32_t:32;
        uint32_t:32;
        uint32_t c:1;
        uint32_t:9;
        xhc_trb_type_t trb_type:6;
        uint32_t slot_type:5;
        uint32_t:11;
    };
} xhc_enable_slot_command_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        paddr_t input_ctx_ptr;

        pad_bytes(4);

        uint32_t c:1;
        uint32_t:8;
        uint32_t bsr:1;
        xhc_trb_type_t trb_type:6;
        uint32_t:8;
        uint32_t slot:8;
    };
} xhc_address_device_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        paddr_t input_ctx_ptr;

        pad_bytes(4);

        uint32_t c:1;
        uint32_t:8;
        uint32_t decnofigure:1;
        xhc_trb_type_t trb_type:6;
        uint32_t:8;
        uint32_t slot_id:8;
    };
} xhc_configure_endpoint_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        paddr_t trb_pointer;

        uint32_t trb_transfer_length:24;
        uint32_t completion_code:8;

        uint32_t c:1;
        uint32_t:1;
        uint32_t ed:1;
        uint32_t:7;
        xhc_trb_type_t trb_type:6;
        uint32_t endpoint_id:4;
        uint32_t:4;
        uint32_t slot_id:8;
    };
} xhc_transfer_event_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        paddr_t command_trb_pointer;

        uint32_t command_completion_parameter:24;
        uint32_t completion_code:8;

        uint32_t c:1;
        uint32_t:9;
        xhc_trb_type_t trb_type:6;
        uint32_t vf_id:8;
        uint32_t slot_id:8;
    };
} xhc_command_completion_event_trb_t;

typedef union {
    xhc_trb_t raw;
    struct {
        uint32_t:24;
        uint32_t port_id:8;

        pad_bytes(4);

        uint32_t:24;
        uint32_t completion_code:8;

        uint32_t c:1;
        uint32_t:9;
        xhc_trb_type_t trb_type:6;
        uint32_t:16;
    };
} xhc_port_status_change_event_trb;
