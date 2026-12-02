#pragma once

#include <stdint.h>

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

int usb_get_device_descriptor(int port);
int usb_get_configuration_descriptors(int port);
int usb_parse_device_descriptors(int port);
