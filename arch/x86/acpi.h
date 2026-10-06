#pragma once

#include <stdint.h>
#include <efi.h>

#include "pmm.h"

#include "../../kernel/macros.h"

#define ACPI_MAX_CPUS 256

#define ACPI_XSDT_ENTRY_SIZE 8

#define ACPI_ADDRSPACE_SYSTEM_MEMORY 0
#define ACPI_ADDRSPACE_SYSTEM_IO 1
#define ACPI_ADDRSPACE_PCI_CONFIG 2

#define MADT_ENTRY_LAPIC 0
#define MADT_ENTRY_IOAPIC 1
#define MADT_ENTRY_IOAPIC_OVERRIDE 2
#define MADT_ENTRY_APIC_NMI_SOURCE 3
#define MADT_ENTRY_LAPIC_NMI 4
#define MADT_ENTRY_LAPIC_ADDR_OVERRIDE 5
#define MADT_ENTRY_LX2APIC 9

typedef uint64_t xsdt_hdr_t;

typedef struct __attribute__((packed)) {
    uint64_t signature;
    uint8_t checksum;
    char oem_id[6];
    uint8_t revision;
    uint32_t rsdt_paddr;

    uint32_t xsdt_len;
    uint64_t xsdt_paddr;
    uint8_t ext_checksum;

    uint8_t:8;
    uint8_t:8;
    uint8_t:8;
} rsdp_t;

typedef struct __attribute__((packed)) {
    uint32_t signature;
    uint32_t length;
    uint8_t revision;
    uint8_t checksum;
    char oem_id[6];
    char oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creater_revision;
} sdt_hdr_t;

typedef struct __attribute__((packed)) {
    uint8_t addr_space;
    uint8_t bit_width;
    uint8_t bit_offset;
    uint8_t access_size;
    uint64_t paddr;
} acpi_gas_t;

typedef struct __attribute__((packed)) {
    sdt_hdr_t hdr;

    uint32_t firmware_ctrl;
    uint32_t dsdt;

    uint8_t rsvd1;

    uint8_t profile;
    uint16_t sci_int_vector;
    uint32_t smi_cmd_port;

    uint8_t acpi_enable;
    uint8_t acpi_disable;
    uint8_t s4_bios_req;
    uint8_t pstate_ctrl;

    uint32_t pm1a_event_block;
    uint32_t pm1b_event_block;
    uint32_t pm1a_ctrl_block;
    uint32_t pm1b_ctrl_block;
    uint32_t pm2_ctrl_block;
    uint32_t pm_timer_block;
    uint32_t gpe0_block;
    uint32_t gpe1_block;

    uint8_t pm1_event_len;
    uint8_t pm1_ctrl_len;
    uint8_t pm2_ctrl_len;
    uint8_t pm_timer_len;
    uint8_t gpe0_len;
    uint8_t gpe1_len;

    uint8_t gpe1_base;
    uint8_t cstate_ctrl;
    uint16_t worst_c1_latency;
    uint16_t worst_c2_latency;
    uint16_t flush_size;
    uint16_t flush_stride;
    uint8_t duty_offset;
    uint8_t duty_width;

    uint8_t day_alarm;
    uint8_t month_alarm;
    uint8_t century;

    uint16_t boot_arch_flags;
    uint8_t rsvd2;
    uint32_t flags;

    acpi_gas_t reset_reg;
    uint8_t reset_val;
    uint8_t rsvd3[3];

    uint64_t xfirmware_ctrl;
    uint64_t xdsdt;

    acpi_gas_t xpm1a_event_block;
    acpi_gas_t xpm1b_event_block;
    acpi_gas_t xpm1a_ctrl_block;
    acpi_gas_t xpm1b_ctrl_block;
    acpi_gas_t xpm2_ctrl_block;
    acpi_gas_t xpm_timer_block;
    acpi_gas_t xgpe0_block;
    acpi_gas_t xgpe1_block;
} acpi_fadt_t;

typedef struct __attribute__((packed)) {
    sdt_hdr_t hdr;

    uint32_t lapic_paddr;
    uint32_t flags;
} acpi_madt_t;

typedef struct __attribute__((packed)) {
    uint8_t type;
    uint8_t len;
} acpi_madt_field_hdr_t;

typedef struct __attribute__((packed)) {
    acpi_madt_field_hdr_t hdr;

    uint8_t acpi_proc_id;
    uint8_t apic_id;
    uint32_t flags;
} acpi_madt_lapic_t;

typedef struct __attribute__((packed)) {
    acpi_madt_field_hdr_t hdr;

    uint8_t acpi_ioapic_id;
    uint8_t rsvd;
    uint32_t ioapic_addr;
    uint32_t gsi_base;
} acpi_madt_ioapic_t;

typedef struct __attribute__((packed)) {
    acpi_madt_field_hdr_t hdr;

    uint8_t bus_source;
    uint8_t irq_source;
    uint32_t gsi;
    uint16_t flags;
} acpi_madt_ioapic_override_t;

typedef struct __attribute__((packed)) {
    acpi_madt_field_hdr_t hdr;

    uint8_t nmi_source;
    uint8_t reserved;
    uint16_t flags;
    uint32_t gsi;
} acpi_madt_ioapic_nmi_source_t;

typedef struct __attribute__((packed)) {
    acpi_madt_field_hdr_t hdr;

    uint8_t acpi_proc_id;
    uint16_t flags;
    uint8_t local_int_num;
} acpi_madt_lapic_nmi_t;

typedef struct __attribute__((packed)) {
    acpi_madt_field_hdr_t hdr;

    uint16_t rsvd;
    uint64_t lapic_paddr;
} acpi_madt_lapic_addr_override_t;

typedef struct __attribute__((packed)) {
    acpi_madt_field_hdr_t hdr;

    uint16_t rsvd;
    uint32_t lapic_id;
    uint32_t flags;
    uint32_t acpi_id;
} acpi_madt_lx2apic_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t intr_remap:1;
        uint8_t x2apic_opt_out:1;
        uint8_t dma_ctrl_guarantee:1;
        uint8_t:5;
    };
} acpi_dmar_flags_t;

typedef struct __attribute__((packed)) {
    sdt_hdr_t hdr;

    uint8_t haw;
    acpi_dmar_flags_t flags;

    pad_bytes(10);
} acpi_dmar_t;

typedef struct __attribute__((packed)) {
    paddr_t base;
    uint16_t segment_group_number;
    uint8_t bus_start;
    uint8_t bus_end;

    pad_bytes(4);
} pcie_mmio_descriptor_t;

typedef struct __attribute__((packed)) {
    sdt_hdr_t hdr;

    pad_bytes(8);
    pcie_mmio_descriptor_t pcie_mmio_regions[];
} acpi_mcfg_t;

int ACPI_initialise();
