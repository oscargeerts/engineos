#include <efi.h>

#include "efi_display.h"
#include "efi_macros.h"
#include "efi_print.h"

#include "../kernel/config.h"

extern EFI_SYSTEM_TABLE* system_table;

edid_t* efi_get_display_edid(size_t* edid_size) {
#if DISPLAY_EDID
    EFI_STATUS status;

    EFI_HANDLE* gop_handles;
    size_t gop_handle_count;
    EFI_GUID gop_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    status = system_table->BootServices->LocateHandleBuffer(ByProtocol, &gop_guid, NULL, &gop_handle_count, &gop_handles);
    panicif(EFI_ERROR(status), "UEFI: Fatal: LocateHandleBuffer failed with status = %x", status);

    for (size_t i = 0; i < gop_handle_count; i++) {
        EFI_GUID edid_guid = EFI_EDID_DISCOVERED_PROTOCOL_GUID;
        EFI_EDID_DISCOVERED_PROTOCOL* edid;
        status = system_table->BootServices->HandleProtocol(gop_handles[i], &edid_guid, (void**)&edid);
        if (EFI_ERROR(status)) continue;

        uefi_log("UEFI: Detected display EDID.");
        *edid_size = edid->SizeOfEdid;
        return (edid_t*)edid->Edid;
    }

    uefi_log("UEFI: Display EDID not found.");
#else
    (void)edid_size;
#endif
    return NULL;
}

size_t efi_find_best_gop_mode(EFI_GRAPHICS_OUTPUT_PROTOCOL* gop, edid_t* edid) {
    EFI_STATUS status;

    size_t display_xres = edid->detailed_timing_description[0].horizontal_active_hi << 4 |
                  edid->detailed_timing_description[0].horizontal_active_time;
    size_t display_yres = edid->detailed_timing_description[0].vertical_active_hi << 4 |
                  edid->detailed_timing_description[0].vertical_active_time;

    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* mode_info;
    size_t mode_info_size = sizeof(*mode_info);
    uint32_t num_modes = gop->Mode->MaxMode;

    for (uint32_t i = 0; i < num_modes; i++) {
        status = gop->QueryMode(gop, i, &mode_info_size, &mode_info);
        panicif(EFI_ERROR(status), "UEFI: Fatal: QueryMode failed with status = %x", status);

        if (mode_info->HorizontalResolution == display_xres &&
            mode_info->VerticalResolution == display_yres)
            return i;
    }

    uefi_log("UEFI: Could not find video mode matching display resolution.  Resorting to mode 0.");
    return 0;
}

EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* efi_get_gop_mode(edid_t* display_edid) {
    EFI_STATUS status;

    EFI_GUID gop_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    EFI_GRAPHICS_OUTPUT_PROTOCOL* gop;
    status = system_table->BootServices->LocateProtocol(&gop_guid, NULL, (void**)&gop);
    panicif(EFI_ERROR(status), "UEFI: Fatal: LocateProtocol failed with status = %x", status);

    // If we have no EDID, just choose Mode 0 which is sometimes native resolution.
    size_t mode = (display_edid == NULL) ? 0 : efi_find_best_gop_mode(gop, display_edid);

    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* mode_info;
    size_t mode_info_size = sizeof(*mode_info);
    status = gop->QueryMode(gop, mode, &mode_info_size, &mode_info);
    panicif(EFI_ERROR(status), "UEFI: Fatal: QueryMode failed with status = %x", status);

    uefi_log("UEFI: Setting video mode to %dx%d (Stride %d, Format %d)",
        mode_info->HorizontalResolution,
        mode_info->VerticalResolution,
        mode_info->PixelsPerScanLine,
        mode_info->PixelFormat
    );

    if (gop->Mode->Mode != mode) {
        status = gop->SetMode(gop, mode);
        panicif(EFI_ERROR(status), "UEFI: Fatal: SetMode failed with status = %x", status);
    }

    return gop->Mode;
}
