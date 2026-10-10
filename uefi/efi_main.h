#pragma once

#include <efi.h>
#include <stdint.h>

#define MAX_KERNEL_SPACE_PADDR 0x7fffffff

#define HV_X64_MSR_TSC_FREQUENCY 0x40000022
#define CPUID_CLOCK_FREQUENCY 0x16

#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define MAX_UEFI_PRINTF_LEN 0x1000

typedef struct {
    EFI_MEMORY_DESCRIPTOR* entries;
    size_t num_entries;

    uint64_t descriptor_size;
    uint32_t descriptor_version;
} efi_mmap_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t separate_sync:1;
        uint8_t composite_sync:1;
        uint8_t sync_on_green:1;
        uint8_t:2;
        uint8_t voltage_level:2;
        uint8_t signal_type:1;
    };
} edid_video_input_type_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t:3;
        uint8_t display_type:1;
        uint8_t:1;
        uint8_t active_off_supported:1;
        uint8_t suspend_supported:1;
        uint8_t standby_supported:1;
    };
} edid_dpms_flags_t;

typedef struct __attribute__((packed)) {
    uint8_t green_red_xdyd;
    uint8_t white_blue_xdyd;
    uint8_t red_y;
    uint8_t red_x;
    uint8_t green_y;
    uint8_t green_x;
    uint8_t blue_y;
    uint8_t blue_x;
    uint8_t white_y;
    uint8_t white_x;
} edid_chroma_information_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t:1;
        uint8_t horizontal_sync_polarity:1;
        uint8_t vertical_sync_polarity:1;
        uint8_t sync_type:2;
        uint8_t stereo_mode:1;
        uint8_t interlaced:1;
    };
} edid_display_type_t;

typedef struct __attribute__((packed)) {
    uint8_t horizontal_frequency;
    uint8_t vertical_frequency;

    uint8_t horizontal_active_time;
    uint8_t horizontal_blanking_time;
    uint8_t horizontal_active_hi:4;
    uint8_t horizontal_blanking_hi:4;

    uint8_t vertical_active_time;
    uint8_t vertical_blanking_time;
    uint8_t vertical_active_hi:4;
    uint8_t vertical_blanking_hi:4;

    uint8_t horizontal_sync_offset;
    uint8_t horizontal_sync_pulsewidth;
    uint8_t vertical_sync_offset:4;
    uint8_t vertical_sync_pulsewidth:4;
    uint8_t sync_offset_2:4;
    uint8_t sync_pulsewidth_2:4;

    uint8_t horizontal_image_size_mm;
    uint8_t vertical_image_size_mm;
    uint8_t image_size_extensions;
    uint8_t horizontal_border;
    uint8_t vertical_border;

    edid_display_type_t display_type;
} edid_detailed_timing_descriptor_t;

typedef struct __attribute__((packed)) {
    uint64_t:64;

    uint16_t manufacturer_id;
    uint16_t monitor_edid_id;
    uint32_t serial_number;

    uint8_t manufacture_week;
    uint8_t manufacture_year;

    uint8_t edid_version;
    uint8_t edid_revision;

    edid_video_input_type_t video_input_type;

    uint8_t maximum_horizontal_size;
    uint8_t maximum_vercial_size;
    uint8_t gamma_factor;
    edid_dpms_flags_t dpms_flags;

    edid_chroma_information_t chroma_information;

    uint16_t established_timings;
    uint8_t manufacturer_timing;

    uint16_t standard_timings[8];

    edid_detailed_timing_descriptor_t detailed_timing_description[4];

    uint8_t:8;
    uint8_t checksum;
} edid_t;

typedef struct {
    EFI_SYSTEM_TABLE* system_table;
    efi_mmap_t memory_map;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* gop_mode;

    size_t TSC_base;
    size_t TSC_frequency;

    void* kernel;
    size_t kernel_size;
    size_t kernel_loaded_size;

    void* tls_phdr;

    char* bootloader_log;

    edid_t* display_edid;
    size_t display_edid_size;
} boot_info_t;

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);
