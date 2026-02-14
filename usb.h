#pragma once

#include <stdint.h>

#include "memory.h"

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
    uint32_t usb_cmd;
    uint32_t usb_status;
    uint32_t page_size[3];
    uint32_t notification_ctrl;
    uint64_t cmd_ring_ctrl[3];
    void* device_ctx_addr;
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


void* xhci_get_base_addr(uint8_t bus, uint8_t dev);

void xhci_initialise(uint8_t bus, uint8_t dev);
