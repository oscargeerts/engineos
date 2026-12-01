#pragma once

#include <stdint.h>

#include "../kernel/config.h"
#include "../kernel/macros.h"

#include "../arch/x86/idt.h"
#include "../arch/x86/pmm.h"

#if QEMU
#define XHC_BAR_SIZE 0x4000
#else
#define XHC_BAR_SIZE 0x10000
#endif

#define XHC_MAX_PORTS 256

#define XHC_NUM_CTXS 32

#define XHC_CMD_RING_ENTRIES 256
#define XHC_EVENT_RING_ENTRIES 256
#define XHC_TRANSFER_RING_ENTRIES 256

#define XHC_PORT_REGS_OFFSET 0x400

#define XHC_EXT_CAP_RESERVED 0
#define XHC_EXT_CAP_USB_LEGACY 1
#define XHC_EXT_CAP_SUPPORTED_PROTOCOL 2
#define XHC_EXT_CAP_EXT_POWER_MANAGEMENT 3
#define XHC_EXT_CAP_IO_VIRTUALISATION 4
#define XHC_EXT_CAP_MSG_INTERRUPT 5
#define XHC_EXT_CAP_LOCAL_MEMORY 6
#define XHC_EXT_CAP_USB_DEBUG_CAPABILITY 10
#define XHC_EXT_CAP_EXT_MSG_INTERRUPT 17

#define XHC_TRB_TYPE_NONE 0
#define XHC_TRB_TYPE_NORMAL 1
#define XHC_TRB_TYPE_SETUP_STAGE 2
#define XHC_TRB_TYPE_DATA_STAGE 3
#define XHC_TRB_TYPE_STATUS_STAGE 4
#define XHC_TRB_TYPE_LINK 6
#define XHC_TRB_TYPE_NOP 8
#define XHC_TRB_TYPE_ENABLE_SLOT 9
#define XHC_TRB_TYPE_DISABLE_SLOT 10
#define XHC_TRB_TYPE_ADDRESS_DEVICE 11
#define XHC_TRB_TYPE_CONFIGURE_ENDPOINT 12
#define XHC_TRB_TYPE_TRANSFER_EVENT 32
#define XHC_TRB_TYPE_COMMAND_COMPLETION_EVENT 33

#define XHC_EP_TYPE_INTERRUPT_IN 7

#define XHC_EVENT_CC_SUCCESS 1

#define XHC_CMD_RING_DB 0

#define XHC_SPEED_UNKNOWN 0
#define XHC_FULL_SPEED 1
#define XHC_LOW_SPEED 2
#define XHC_HIGH_SPEED 3
#define XHC_SUPER_SPEED 4
#define XHC_SUPER_SPEED_PLUS 5
#define XHC_PACKET_SIZE_FULL_SPEED 64
#define XHC_PACKET_SIZE_LOW_SPEED 8
#define XHC_PACKET_SIZE_HIGH_SPEED 64
#define XHC_PACKET_SIZE_SUPER_SPEED 512
#define XHC_PACKET_SIZE_SUPER_SPEED_PLUS 512

#define USB_DESC_TYPE_DEVICE 1
#define USB_DESC_TYPE_CONFIGURATION 2
#define USB_DESC_TYPE_INTERFACE 4
#define USB_DESC_TYPE_ENDPOINT 5
#define USB_DESC_TYPE_HID 0x21
#define USB_DESC_TYPE_USB2_HUB 0x29
#define USB_DESC_TYPE_USB3_HUB 0x2a
#define USB_DESC_TYPE_SS_EP 0x30

#define USB_REQ_GET_STATUS 0
#define USB_REQ_CLEAR_FEATURE 1
#define USB_REQ_SET_FEATURE 3
#define USB_REQ_SET_ADDRESS 5
#define USB_REQ_GET_DESCRIPTOR 6
#define USB_REQ_SET_DESCRIPTOR 7
#define USB_REQ_GET_CONFIGURATION 8
#define USB_REQ_SET_CONFIGURATION 9
#define USB_REQ_GET_INTERFACE 10
#define USB_REQ_SET_INTERFACE 11
#define USB_REQ_SYNCH_FRAME 12

#define portsc_rwm_mask (~(((xhc_portsc_t) \
    {.ped = 1, .rsvdz = 1, .pr = 1, .lws = 1, .csc = 1, .pec = 1, .wrc = 1, .occ = 1, .prc = 1, .plc = 1, .cec = 1, .cas = 1, . rsvdz2 = 3, .wpr = 1} \
).raw))

#define portsc_write(port, ...) do { \
    xhc_portsc_t __portsc = xhc_port_regs[port].portsc; \
    __portsc.raw &= portsc_rwm_mask; \
    __portsc.raw |= (xhc_portsc_t){__VA_ARGS__}.raw; \
    xhc_port_regs[port].portsc = __portsc; \
} while (0)

typedef union {
    uint32_t raw;
    struct {
        uint32_t maxslots:8;
        uint32_t maxintrs:11;
        uint32_t:5;
        uint32_t maxports:8;
    };
} xhc_hcsparams1_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t ist:4;
        uint32_t erst_max:4;
        uint32_t:13;
        uint32_t max_scratchpad_bufs_hi:5;
        uint32_t spr:1;
        uint32_t max_scratchpad_bufs_lo:5;
    };
} xhc_hcsparams2_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t u1_device_exit_latency:8;
        uint32_t:8;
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
        uint32_t:22;
    };
} xhc_hccparams2_t;

typedef struct {
    const uint8_t caplength;

    pad_bytes(0x1);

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
        uint32_t:3;
        uint32_t lchcrst:1;
        uint32_t css:1;
        uint32_t crs:1;
        uint32_t ewe:1;
        uint32_t eu3s:1;
        uint32_t:1;
        uint32_t cme:1;
        uint32_t ete:1;
        uint32_t tsc_en:1;
        uint32_t vtioe:1;
        uint32_t:15;
    };
} xhc_usbcmd_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t hch:1;
        uint32_t:1;
        uint32_t hse:1;
        uint32_t eint:1;
        uint32_t pcd:1;
        uint32_t:3;
        uint32_t sss:1;
        uint32_t rss:1;
        uint32_t sre:1;
        uint32_t cnr:1;
        uint32_t hce:1;
        uint32_t:19;
    };
} xhc_usbsts_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t page_size:16;
        uint32_t:16;
    };
} xhc_pagesize_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t notification_enable:16;
        uint32_t:16;
    };
} xhc_dnctrl_t;

typedef union {
    uint32_t raw[2];
    struct {
        uint32_t rcs:1;
        uint32_t cs:1;
        uint32_t ca:1;
        uint32_t crr:1;
        uint32_t:2;
        uint32_t cmd_ring_ptr_lo:26;
        uint32_t cmd_ring_ptr_hi:32;
    };
} xhc_crcr_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t maxslotsen:8;
        uint32_t u3e:1;
        uint32_t cie:1;
        uint32_t:22;
    };
} xhc_config_t;

typedef struct {
    xhc_usbcmd_t usbcmd;
    xhc_usbsts_t usbsts;
    xhc_pagesize_t pagesize;

    uint32_t:32;
    uint32_t:32;

    xhc_dnctrl_t dnctrl;

    xhc_crcr_t crcr;

    pad_bytes(0x10);

    struct {
        uint32_t dcbaap_lo:32;
        uint32_t dcbaap_hi:32;
    };
    xhc_config_t config;
} xhc_opp_regs_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t capability_id:8;
        uint32_t next:8;
        uint32_t capability_specific:16;
    };
} xhc_ext_cap_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t psid:4;
        uint32_t psie:2;
        uint32_t plt:2;
        uint32_t pfd:1;
        uint32_t:5;
        uint32_t lp:2;
        uint32_t psim:16;
    };
} xhc_psi_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t capability_id:8;
        uint32_t next:8;
        uint32_t hc_bios_owned_semaphore:1;
        uint32_t:7;
        uint32_t hc_os_owned_semaphore:1;
        uint32_t:7;
    };
} xhc_ulegsup_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t usb_smi_enable:1;
        uint32_t:3;
        uint32_t smi_on_host_system_error_enable:1;
        uint32_t:8;
        uint32_t smi_on_os_ownership_enable:1;
        uint32_t smi_on_pci_command_enable:1;
        uint32_t smi_on_bar_enable:1;
        uint32_t smi_on_event_interrupt_enable:1;
        uint32_t:3;
        uint32_t smi_on_host_system_error:1;
        uint32_t:8;
        uint32_t smi_on_os_ownership_change:1;
        uint32_t smi_on_pci_command:1;
        uint32_t smi_on_bar:1;
    };
} xhc_ulegctlsts_t;

typedef struct {
    xhc_ulegsup_t capability;
    xhc_ulegctlsts_t ctlsts;
} xhc_usb_legacy_support_capability_t;

typedef struct {
    uint32_t capability_id:8;
    uint32_t next:8;
    uint32_t minor_revision:8;
    uint32_t major_revision:8;

    uint32_t name_string;

    uint32_t compatible_port_offset:8;
    uint32_t compatible_port_count:8;
    uint32_t protocol_defined:12;
    uint32_t psic:4;

    uint32_t protocol_slot_type:5;
    uint32_t:27;

    xhc_psi_t psi_array[];
} xhc_supported_protocol_capability_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t ccs:1;
        uint32_t ped:1;
        uint32_t rsvdz:1;
        uint32_t oca:1;
        uint32_t pr:1;
        uint32_t pls:4;
        uint32_t pp:1;
        uint32_t port_speed:4;
        uint32_t pic:2;
        uint32_t lws:1;
        uint32_t csc:1;
        uint32_t pec:1;
        uint32_t wrc:1;
        uint32_t occ:1;
        uint32_t prc:1;
        uint32_t plc:1;
        uint32_t cec:1;
        uint32_t cas:1;
        uint32_t wce:1;
        uint32_t wde:1;
        uint32_t woe:1;
        uint32_t rsvdz2:2;
        uint32_t dr:1;
        uint32_t wpr:1;
    };
} xhc_portsc_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t l1s:3;
        uint32_t rwe:1;
        uint32_t besl:4;
        uint32_t l1_device_slot:8;
        uint32_t hle:1;
        uint32_t:11;
        uint32_t test_mode:4;
    };
} xhc_portpmsc_usb2_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t u1_timeout:8;
        uint32_t u2_timeout:8;
        uint32_t fla:1;
        uint32_t:15;
    };
} xhc_portpmsc_usb3_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t link_error_count:16;
        uint32_t rlc:4;
        uint32_t tlc:4;
        uint32_t:8;
    };
} xhc_portli_usb3_t;

typedef struct {
    xhc_portsc_t portsc;

    union {
        xhc_portpmsc_usb2_t portpmsc_usb2;
        xhc_portpmsc_usb3_t portpmsc_usb3;
    };

    xhc_portli_usb3_t portli;

    pad_bytes(0x4);
} xhc_port_regs_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t ip:1;
        uint32_t ie:1;
        uint32_t:30;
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
        uint32_t:16;
    };

    paddr_t erstba;
    xhc_erdp_t erdp;
} xhc_interupt_regs_t;

typedef struct {
    uint32_t mfindex:14;
    uint32_t:18;

    pad_bytes(0x1c);

    xhc_interupt_regs_t irs[];
} xhc_runtime_regs_t;

typedef struct {
    paddr_t segment_base_address;
    struct {
        uint32_t ring_segment_size:16;
        uint32_t:16;
        uint32_t:32;
    };
} xhc_erst_entry_t;

typedef struct {
    uint32_t db_target:8;
    uint32_t:8;
    uint32_t db_stream_id:16;
} xhc_db_t;

typedef union {
#if XHCI_64_BYTE_CTXS
    uint32_t raw[16];
#else
    uint32_t raw[8];
#endif
    struct {
        uint32_t drop_ctx_flags;
        uint32_t add_ctx_flags;

        pad_bytes(0x14);

        uint32_t configuration_value:8;
        uint32_t interface_number:8;
        uint32_t alternate_setting:8;
        uint32_t:8;

#if XHCI_64_BYTE_CTXS
        pad_bytes(32);
#endif
    };
} xhc_input_control_ctx_t;

typedef union {
#if XHCI_64_BYTE_CTXS
    uint32_t raw[16];
#else
    uint32_t raw[8];
#endif
    struct {
        uint32_t route_string:20;
        uint32_t speed:4;
        uint32_t:1;
        uint32_t mtt:1;
        uint32_t hub:1;
        uint32_t ctx_entries:5;

        uint32_t max_exit_latency:16;
        uint32_t root_hub_port_number:8;
        uint32_t number_of_ports:8;

        uint32_t parent_hub_slot_id:8;
        uint32_t parent_port_number:8;
        uint32_t tt_think_time:2;
        uint32_t:4;
        uint32_t interrupter_target:10;

        uint32_t usb_device_address:8;
        uint32_t:19;
        uint32_t slot_state:5;

        pad_bytes(0x10);
#if XHCI_64_BYTE_CTXS
        pad_bytes(32);
#endif
    };
} xhc_slot_ctx_t;

typedef union {
#if XHCI_64_BYTE_CTXS
    uint32_t raw[16];
#else
    uint32_t raw[8];
#endif
    struct {
        uint32_t ep_state:3;
        uint32_t:5;
        uint32_t mult:2;
        uint32_t max_primary_streams:5;
        uint32_t lsa:1;
        uint32_t interval:8;
        uint32_t max_esit_payload_hi:8;

        uint32_t:1;
        uint32_t error_count:2;
        uint32_t ep_type:3;
        uint32_t:1;
        uint32_t hid:1;
        uint32_t max_burst_size:8;
        uint32_t max_packet_size:16;

        union {
            paddr_t tr_dequeue_paddr;
            struct {
                uint64_t dcs:1;
                uint64_t:3;
                uint64_t tr_dequeue_paddr_hi:60;
            };
        };

        uint32_t average_trb_length:16;
        uint32_t max_esit_payload_lo:16;

        pad_bytes(0xc);
#if XHCI_64_BYTE_CTXS
        pad_bytes(32);
#endif
    };
} xhc_endpoint_ctx_t;

typedef struct {
    xhc_input_control_ctx_t input_ctrl_ctx;
    xhc_slot_ctx_t slot_ctx;
    xhc_endpoint_ctx_t ep_ctxs[XHC_NUM_CTXS - 2];
} xhc_input_ctx_t;

typedef struct {
    xhc_slot_ctx_t slot_ctx;
    xhc_endpoint_ctx_t ep_ctxs[XHC_NUM_CTXS - 1];
} xhc_output_ctx_t;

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
        uint32_t trb_type:6;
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
        uint32_t trb_type:6;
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
        uint32_t trb_type:6;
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
        uint32_t trb_type:6;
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
        uint32_t trb_type:6;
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
        uint32_t trb_type:6;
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
        uint32_t trb_type:6;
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
        uint32_t trb_type:6;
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
        uint32_t trb_type:6;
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
        uint32_t trb_type:6;
        uint32_t vf_id:8;
        uint32_t slot_id:8;
    };
} xhc_command_completion_event_trb_t;

typedef struct {
    volatile xhc_trb_t* buf;

    uint32_t size;
    uint32_t tail;

    struct {
        uint32_t rcs:1;
        uint32_t avl:31;
    };

    uint32_t ir;
} xhc_trb_ring_t;

typedef union {
    uint8_t raw[2];
    struct {
        uint8_t b_length;
        uint8_t b_descriptor_type;
    };
} usb_descriptor_hdr_t;

typedef union {
    uint8_t raw[18];
    struct {
        uint8_t b_length;
        uint8_t b_descriptor_type;
        uint16_t bcd_usb;
        uint8_t b_device_class;
        uint8_t b_device_subclass;
        uint8_t b_device_protocol;
        uint8_t b_max_packet_size_0;
        uint16_t id_vector;
        uint16_t id_product;
        uint16_t bcd_device;
        uint8_t i_manufacturer;
        uint8_t i_product;
        uint8_t i_serial_number;
        uint8_t b_num_configurations;
    };
} usb_device_descriptor_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t:5;
        uint8_t remote_wakeup:1;
        uint8_t self_powered:1;
        uint8_t:1;
    };
} usb_configuration_descriptor_attr_t;

typedef union {
    uint8_t raw[9];
    struct {
        uint8_t b_length;
        uint8_t b_descriptor_type;
        uint16_t w_total_length;
        uint8_t b_num_interfaces;
        uint8_t b_configuration_value;
        uint8_t i_configuration;
        usb_configuration_descriptor_attr_t bm_attributes;
        uint8_t b_max_power;
    };
} usb_configuration_descriptor_t;

typedef union {
    uint8_t raw[9];
    struct {
        uint8_t b_length;
        uint8_t b_descriptor_type;
        uint8_t b_interface_number;
        uint8_t b_alternate_setting;
        uint8_t b_num_endpoints;
        uint8_t b_interface_class;
        uint8_t b_interface_subclass;
        uint8_t b_interface_protocol;
        uint8_t i_interface;
    };
} usb_interface_descriptor_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t transfer_type:2;
        uint8_t synchronisation_type:2;
        uint8_t usage_type:2;
        uint8_t:2;
    };
} usb_endpoint_descriptor_attr_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t endpoint_number:4;
        uint8_t:3;
        uint8_t direction:1;
    };
} usb_endpoint_descriptor_addr_t;

typedef union {
    uint8_t raw[7];
    struct {
        uint8_t b_length;
        uint8_t b_descriptor_type;
        usb_endpoint_descriptor_addr_t b_endpoint_address;
        usb_endpoint_descriptor_attr_t bm_attributes;
        uint16_t w_max_packet_size;
        uint8_t b_interval;
    };
} usb_endpoint_descriptor_t;

typedef union {
    uint8_t raw[2];
    struct {
        uint8_t b_descriptor_type;
        uint16_t w_descriptor_length;
    };
} usb_hid_sub_descriptor_t;

typedef union {
    uint8_t raw[7];
    struct {
        uint8_t b_length;
        uint8_t b_descriptor_type;
        uint8_t bcd_hid;
        uint8_t b_country_code;
        uint8_t b_num_descriptors;
        usb_hid_sub_descriptor_t sub_descs[];
    };
} usb_hid_descriptor_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t max_streams:5;
        uint8_t:3;
    };
    struct {
        uint8_t mult:2;
        uint8_t:5;
        uint8_t ssp_iec:2;
    };
} usb_ss_ep_descriptor_attr_t;

typedef union {
    uint8_t raw[6];
    struct {
        uint8_t b_length;
        uint8_t b_descriptor_type;
        uint8_t b_max_burst;
        uint8_t bm_attributes;
        uint16_t w_bytes_per_interval;
    };
} usb_ss_ep_descriptor_t;

typedef union {
    uint64_t raw;
    struct {
        uint8_t left_ctrl:1;
        uint8_t left_shift:1;
        uint8_t left_alt:1;
        uint8_t left_super:1;
        uint8_t right_ctrl:1;
        uint8_t right_shift:1;
        uint8_t right_alt:1;
        uint8_t right_super:1;

        pad_bytes(1);

        uint8_t keys[6];
    };
} usb_keyboard_boot_report_t;

typedef struct {
    uint8_t major_version;
    uint8_t minor_version;
    uint8_t slot_type;
    uint8_t slot;

    xhc_trb_ring_t transfer_ring;

    xhc_input_ctx_t* input_ctx;
    xhc_output_ctx_t* dev_ctx;

    usb_device_descriptor_t* descriptor;
    usb_configuration_descriptor_t* config_descriptor;
} xhc_port_info_t;

extern bool xhc_is_initialised;

void xhc_interrupt_handler(isr_stack_frame_t stack_frame);

int xhc_initialise(void* base);
