#pragma once

#include <stdint.h>

#include "../arch/x86/acpi.h"
#include "../arch/x86/pmm.h"

#define SERIAL_CONFIG_ADDRESS 0x0cf8
#define SERIAL_CONFIG_DATA 0x0cfc

#define PCI_MAX_BARS 6

#define PCI_DEVICE_VENDOR_OFFSET 0x0
#define PCI_STATUS_COMMAND_OFFSET 0x4
#define PCI_CLASS_SUBCLASS_PROG_REV_OFFSET 0x8
#define PCI_BAR0_OFFSET 0x10
#define PCI_BAR1_OFFSET 0x14
#define PCI_BAR2_OFFSET 0x18
#define PCI_BAR3_OFFSET 0x1c
#define PCI_BUSES_OFFSET 0x18

#define PCI_EXP_ROM_OFFSET 0x30
#define PCI_CAP_OFFSET 0x34

#define PCI_BAR_ADDR_MASK (~0xf)

#define PCI_BAR_MEM 0x0
#define PCI_BAR_IO 0x1

#define PCI_MB_TYPE_32BIT 0x0
#define PCI_MB_TYPE_64BIT 0x2

#define PCI_MSI_CAP_ID 0x5
#define PCI_MSI_X_CAP_ID 0x11

#define PCI_MAX_BUSES 0x100
#define PCI_DEV_PER_BUS 0x20
#define PCI_FUNC_PER_DEV 0x8

#define PCI_DEVICE_TYPE(class, subclass, prog_IF) \
    ((class) << 24 | (subclass) << 16 | (prog_IF) << 8)

#define PCI_DEVICE_NONE PCI_DEVICE_TYPE(0xff, 0xff, 0xff)
#define PCI_DEVICE_NVME PCI_DEVICE_TYPE(0x1, 0x8, 0x2)
#define PCI_DEVICE_ETHERNET PCI_DEVICE_TYPE(0x2, 0, 0)
#define PCI_DEVICE_VGA PCI_DEVICE_TYPE(0x3, 0, 0)
#define PCI_DEVICE_AUDIO PCI_DEVICE_TYPE(0x4, 0x3, 0)
#define PCI_DEVICE_HOST_BRIDGE PCI_DEVICE_TYPE(0x6, 0, 0)
#define PCI_DEVICE_BRIDGE PCI_DEVICE_TYPE(0x6, 0x4, 0)
#define PCI_DEVICE_XHCI PCI_DEVICE_TYPE(0xc, 0x3, 0x30)

typedef union {
    void* raw;
    struct {
        uint64_t offset:12;
        uint64_t func:3;
        uint64_t dev:5;
        uint64_t bus:8;
        uint64_t addr:36;
    };
} pci_addr_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t type:1;
        uint64_t:0;
    };
    struct {
        uint64_t:1;
        uint64_t mb_type:2;
        uint64_t mb_prefetchable:1;
        uint64_t mb_addr:60;
    };
    struct {
        uint64_t:2;
        uint64_t iob_addr:62;
    };
} pci_bar_t;

typedef struct {
    paddr_t base;
    size_t size;
    bool is_64bit;
} pci_bar_info_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t id:8;
        uint32_t next:8;
        uint32_t:0;
    };
} pci_cap_hdr_t;

typedef union {
    uint16_t raw;
    struct {
        uint16_t enable:1;
        uint16_t multiple_msg_capable:3;
        uint16_t multiple_msg_enable:3;
        uint16_t supports_64bit:1;
        uint16_t per_vector_masking:1;
        uint16_t:0;
    };
} msi_msg_ctrl_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t xx:2;
        uint64_t dm:1;
        uint64_t rh:1;
        uint64_t:8;
        uint64_t desination_id:8;
        uint64_t:0;
    };
} msi_msg_addr_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t vector:8;
        uint32_t delivery_mode:3;
        uint32_t:3;
        uint32_t level:1;
        uint32_t trigger_mode:1;
        uint32_t:0;
    };
} msi_msg_data_t;

typedef union {
    uint32_t raw[6];
    struct __attribute__((packed)) {
        uint8_t cap_id;
        uint8_t next;

        msi_msg_ctrl_t msg_ctrl;

        msi_msg_addr_t msg_addr;

        msi_msg_data_t msg_data;
        uint16_t:16;

        uint32_t mask;
        uint32_t pending;
    };
} msi_cap_t;

typedef union {
    uint16_t raw;
    struct {
        uint16_t table_size:11;
        uint16_t:3;
        uint16_t function_mask:1;
        uint16_t enable:1;
    };
} msi_x_msg_ctrl_t;

typedef union {
    uint32_t raw[3];
    struct {
        uint8_t cap_id;
        uint8_t next;

        msi_x_msg_ctrl_t msg_ctrl;

        uint32_t bir:3;
        uint32_t table_offset:29;

        uint32_t pending_bit_bir:3;
        uint32_t pending_bit_offset:29;
    };
} msi_x_cap_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t xx:2;
        uint32_t dm:1;
        uint32_t rh:1;
        uint32_t:8;
        uint32_t destination_id:8;
        uint32_t:0;
    };
} msi_x_msg_addr_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t vector:8;
        uint32_t delivery_mode:3;
        uint32_t:3;
        uint32_t level:1;
        uint32_t trigger_mode:1;
        uint32_t:0;
    };
} msi_x_msg_data_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t masked:1;
        uint32_t:0;
    };
} msi_x_vector_ctrl_t;

typedef union {
    uint64_t raw[2];
    struct {
        void* msg_addr;
        uint32_t msg_data;
        msi_x_vector_ctrl_t vector_ctrl;
    };
} msi_x_table_entry_t;

typedef struct {
    pci_addr_t base;
    pci_bar_info_t bars[PCI_MAX_BARS];
} pci_dev_info_t;

typedef union {
    uint32_t raw;
    struct {
        uint8_t revision_id;
        uint8_t prog_IF;
        uint8_t subclass;
        uint8_t class;
    };
} pci_device_type_t;

int PCIe_load_mmio_regions(acpi_mcfg_t* mcfg);

uint32_t PCI_read_at_offset(uint8_t bus, uint8_t dev, uint8_t func, uint8_t offset);
uint32_t PCI_get_device_type(uint8_t bus, uint8_t dev);

void PCI_map_device_bars(void* base, pci_bar_info_t* bars, size_t num_bars);

uint8_t PCI_find_func_with_class_subclass(uint8_t bus, uint8_t dev, uint8_t class, uint8_t subclass);
uint32_t PCI_find_cap_with_id(uint8_t bus, uint8_t dev, uint8_t func, uint8_t id);

int PCI_install_MSI_interrupt(pci_addr_t base, size_t vector);
void* PCI_get_MSI_X_table(pci_addr_t base, pci_bar_info_t* bars);

int PCI_probe_devices(void*);
