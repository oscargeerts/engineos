#include <efi.h>

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "efi_main.h"

#include "../kernel/debug.h"
#include "../kernel/elf.h"
#include "../kernel/macros.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/apic.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#undef unreachable
#define unreachable __builtin_unreachable

#if ENABLE_LOGGING
#define uefi_log(fmt, ...) ulprintf(L##fmt __VA_OPT__(,) __VA_ARGS__);
#else
#define uefi_log(fmt, ...)
#endif

#undef panicif
#define panicif(exp, fmt, ...) do { \
    if (unlikely(exp)) { \
        uefi_log(fmt __VA_OPT__(,) __VA_ARGS__); \
        bootloader_log_flush(); \
        uputs(L"Fatal error in UEFI bootloader."); \
        for(;;); \
    } \
} while (0)

#undef TIME_UNIQUE
#define TIME_UNIQUE(conversion, id) \
    CONCAT(outer, id): for (size_t CONCAT(start, id), CONCAT(end, id);;) \
        if (1) { \
            CONCAT(start, id) = TSC_read(); \
            goto CONCAT(body, id); \
        } else while (1) \
            if (1) { \
                CONCAT(end, id) = TSC_read(); \
                ulprintf(L"%d", conversion(CONCAT(end, id) - CONCAT(start, id))); \
                break CONCAT(outer, id); \
            } else CONCAT(body, id):

static inline __attribute__((always_inline)) void efi_set_control_registers();
static void efi_map_high_2gb();

void* memset(void* s, int c, size_t n);
void* memmove(void* dst, const void* src, size_t n);
void* memcpy(void* restrict dst, const void* restrict src, size_t n);

static size_t TSC_get_frequency();

static int str16len(const CHAR16* str);

static int uputs(const CHAR16* str);
static void bootloader_log_flush();

static int sputc(CHAR16* buf, const CHAR16 chr);
static int sputs(CHAR16* buf, const CHAR16* str);

static int sprint_hex(CHAR16* buf, uint64_t n);
static int sprint_decimal(CHAR16* buf, uint64_t n);

static int sprintf(CHAR16* buf, const CHAR16* fmt, ...);

static int vsprintf(CHAR16* buf, const CHAR16* fmt, va_list args);

static void ulprintf(const CHAR16* fmt, ...);

static void efi_disable_lapic_interrupts();

static void efi_open_esp(EFI_FILE_HANDLE* esp_root);
static void* efi_read_esp_file(EFI_FILE_HANDLE esp_root, const CHAR16* path, size_t* file_size);
static edid_t* efi_get_display_edid(size_t* edid_size);
static size_t efi_find_best_gop_mode(EFI_GRAPHICS_OUTPUT_PROTOCOL* gop, edid_t* edid);
static EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* efi_get_gop_mode(edid_t* display_edid);
static efi_mmap_t efi_handoff();

static void efi_update_virtual_address_map(efi_mmap_t* mmap);

static elf_phdr_t* elf_load_kernel_tls(void* kernelbuf);
static void* elf_load_kernel(void* kernelbuf, size_t* restrict kernel_loaded_size);

static EFI_HANDLE image_handle;
static EFI_SYSTEM_TABLE* system_table;

boot_info_t* boot_info = (void*)MAX_KERNEL_SPACE_PADDR;

size_t TSC_base;
size_t TSC_frequency;

char* bootloader_log = (char*)MAX_KERNEL_SPACE_PADDR;
size_t bootloader_log_idx;

EFI_STATUS efi_main(EFI_HANDLE i_handle, EFI_SYSTEM_TABLE *s_table) {
    efi_set_control_registers();

    TSC_base = TSC_read();
    TSC_frequency = TSC_get_frequency();

    image_handle = i_handle;
    system_table = s_table;

    EFI_STATUS status;
    status = system_table->BootServices->AllocatePages(AllocateMaxAddress, EfiRuntimeServicesData, 1, (paddr_t*)&bootloader_log);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePages failed with status = %x", status);
    memset(bootloader_log, 0, PAGE_SIZE_4KB);

    status = system_table->BootServices->AllocatePages(AllocateMaxAddress, EfiRuntimeServicesData, num_pages(sizeof(boot_info_t)), (paddr_t*)&boot_info);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePages failed with status = %x", status);

    boot_info->TSC_base = TSC_base;
    boot_info->TSC_frequency = TSC_frequency;

    uefi_log("UEFI: Initialised control registers, log buffer, and Boot TSC.");

    efi_disable_lapic_interrupts();

    EFI_FILE_HANDLE esp_root;
    efi_open_esp(&esp_root);

    boot_info->system_table = system_table;
    boot_info->kernel = efi_read_esp_file(esp_root, L"\\engineos\\kernel.elf", &boot_info->kernel_size);
    boot_info->tls_phdr = elf_load_kernel_tls(boot_info->kernel);
    boot_info->bootloader_log = bootloader_log;
    boot_info->display_edid = efi_get_display_edid(&boot_info->display_edid_size);
    boot_info->gop_mode = efi_get_gop_mode(boot_info->display_edid);

    boot_info->memory_map = efi_handoff();

    //efi_update_virtual_address_map(&boot_info->memory_map);

    efi_map_high_2gb();

    void* kernel_entry = elf_load_kernel(boot_info->kernel, &boot_info->kernel_loaded_size);

    __asm__ volatile(
        "jmp rax;"
        :: "D"(boot_info), "a"(kernel_entry)
    );

    unreachable();
}

static inline __attribute__((always_inline)) void efi_set_control_registers() {
    __asm__ volatile(
        "cli;"

        // Enable PGE, FSGSBASE, PCID, and SSE/AVX exceptions
        "mov rax, cr4;"
        "or eax, 0x70080;"
        "mov cr4, rax;"

        // Enable System Call Extensions
        "mov ecx, 0xc0000080;"
        "rdmsr;"
        "or al, 0x1;"
        "wrmsr;"

        // Set PAT[6] to specify write combining
        "mov ecx, 0x277;"
        "rdmsr;"
        "and edx, 0xff00ffff;"
        "or edx, 0x00010000;"
        "wrmsr;"

        // Enable SSE and AVX
        "xor ecx, ecx;"
        "xgetbv;"
        "or al, 6;"
        "xsetbv;"
    );
}

static void efi_map_high_2gb() {
    static __attribute__((aligned(FRAME_SIZE))) pt_entry_t pml4t[PT_ENTRIES];
    static __attribute__((aligned(FRAME_SIZE))) pt_entry_t high_mem_pdpt[PT_ENTRIES];

    high_mem_pdpt[PT_ENTRIES - 2] = (pt_entry_t){.p = 1, .rw = 1, .ps = 1, .addr = (0) >> 12};
    high_mem_pdpt[PT_ENTRIES - 1] = (pt_entry_t){.p = 1, .rw = 1, .ps = 1, .addr = (PAGE_SIZE_1GB) >> 12};

    pt_entry_t* uefi_pml4t = (void*)get_cr3();

    // We can't place the PDPT at uefi_pml4t[511] as UEFI places its PML4T in read-only pages.
    memmove(pml4t, uefi_pml4t, sizeof(pml4t));
    pml4t[PT_ENTRIES - 1] = (pt_entry_t){.p = 1, .rw = 1, .addr = (size_t)high_mem_pdpt >> 12};

    set_cr3((paddr_t)pml4t);
}

void* memset(void* s, int c, size_t n){
    __asm__ volatile(
        "rep stosb;"
        : "=D"(s), "=c"(n)
        : "0"(s), "a"(c), "1"(n)
        : "memory"
    );

    return s;
}

void* memmove(void* dst, const void* src, size_t n) {
    if ((size_t)src > (size_t)dst) {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
        }
    } else {
        for (size_t i = n; i > 0; i--) {
            ((uint8_t*)dst)[i-1] = ((uint8_t*)src)[i-1];
        }
    }

    return dst;
}

void* memcpy(void* restrict dst, const void* restrict src, size_t n) {
    __asm__ volatile(
        "rep movsb;"
        : "=D"(dst), "=S"(src), "=c"(n)
        : "0"(dst), "1"(src), "2"(n)
        : "memory"
    );

    return dst;
}

static size_t TSC_get_frequency() {
#if QEMU
    size_t freq = MSR_read(HV_X64_MSR_TSC_FREQUENCY);
#else
    size_t freq = cpuid(CPUID_CLOCK_FREQUENCY, 0, eax) * 1000000;
#endif
    return freq ? freq : 1;
}

static int str16len(const CHAR16* str) {
    size_t i;
    for (i = 0; str[i]; i++);
    return i;
}

static int uputs(const CHAR16* str) {
    EFI_STATUS status = system_table->ConOut->OutputString(system_table->ConOut, (CHAR16*)str);
    panicif(EFI_ERROR(status), "UEFI: Fatal: OutputString failed with status = %x", status);

    return str16len(str);
}

static void ulprintf(const CHAR16* fmt, ...) {
    static CHAR16 buf[MAX_UEFI_PRINTF_LEN];

    va_list args;
    va_start(args, fmt);

    size_t time = system_clock_ms();
    size_t seconds = time / 1000;
    CHAR16 ms_str[4] = {(time / 100 % 10) + L'0', (time / 10 % 10) + L'0', time % 10 + L'0', L'\0'};

    size_t lapic_id = cpuid(1, 0, ebx) >> 24;
    int len = sprintf(buf, L"[T%d][%d.%s] ", lapic_id, seconds, ms_str);
    len += vsprintf(buf + len, fmt, args);
    buf[len] = L'\n';
    buf[len+1] = L'\0';

#if QEMU
    for (size_t i = 0; buf[i]; i++) {
        bootloader_log[bootloader_log_idx++] = buf[i];
    }
#else
    buf[len] = L'\r';
    buf[len+1] = L'\n';
    buf[len+2] = L'\0';
    uputs(buf);
#endif
}

static void bootloader_log_flush() {
#if QEMU
    for (size_t i = 0; i < bootloader_log_idx; i++) {
        outb(QEMU_STDOUT_PORT, bootloader_log[i]);
    }
#endif
}

static int sputc(CHAR16* buf, const CHAR16 chr) {
    *buf = chr;
    return 1;
}

static int sputs(CHAR16* buf, const CHAR16* str) {
    for (int i = 0; str[i]; i++) {
        buf[i] = str[i];
    }
    return str16len(str);
}

static int sprint_hex(CHAR16* buf, uint64_t n) {
    static const CHAR16* chr = (CHAR16*)L"0123456789abcdef";

    CHAR16 strbuf[U64_MAX_HEX_DIGITS + 1];
    memset(strbuf, 0, sizeof(strbuf));
    strbuf[0] = L'0';
    strbuf[1] = L'x';

    for (size_t i = 0; i < U64_MAX_HEX_DIGITS - 2; i++) {
        strbuf[i+2] = chr[n >> (4*(15-i)) & 0xf];
    }

    sputs(buf, strbuf);
    return str16len(strbuf);
}

static int sprint_decimal(CHAR16* buf, uint64_t n) {
    CHAR16 strbuf[U64_MAX_DECIMAL_DIGITS + 1] = {};

    uint8_t is_negative = ((int64_t)n < 0);
    size_t magnitude = is_negative ? (size_t)-n : (size_t)n;

    uint8_t idx = U64_MAX_DECIMAL_DIGITS - 1;
    do {
        strbuf[idx] = L'0' + magnitude % 10;
        magnitude /= 10;
        idx--;
    } while (magnitude);

    if (is_negative) strbuf[idx] = L'-';

    sputs(buf, strbuf + idx + 1);
    return str16len(strbuf + idx + 1);
}

static int sprintf(CHAR16* buf, const CHAR16* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    return vsprintf(buf, fmt, args);
}

static int vsprintf(CHAR16* buf, const CHAR16* fmt, va_list args) {
    if (fmt == NULL) return 0;

    int len = 0;
    for (size_t i = 0; fmt[i] != L'\0'; i++) {
        if (fmt[i] != L'%') {
            len += sputc(buf + len, fmt[i]);
            continue;
        }

        switch (fmt[i + 1]) {
            case L'd': len += sprint_decimal(buf + len, va_arg(args, int64_t)); break;
            case L'x': len += sprint_hex(buf + len, va_arg(args, uint64_t)); break;
            case L's': len += sputs(buf + len, va_arg(args, const CHAR16*)); break;
        }
        i++;
    }

    va_end(args);

    return len;
}

static void efi_disable_lapic_interrupts() {
    MSR_write(MSR_LAPIC_BASE, MSR_read(MSR_LAPIC_BASE) | X2APIC_ENABLED);

    x2apic_write(tpr, 0);
    x2apic_write(sivr, ((lapic_sivr_t){.spurious_vector = SPURIOUS_VECTOR, .apic_enable = 1}.raw));
    x2apic_write(lvt_lint0, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_lint1, ((lapic_lvt_lint_t){.mask = 1}.raw));
    x2apic_write(lvt_timer, ((lapic_lvt_timer_t){.mask = 1}.raw));

    uefi_log("UEFI: Disabled local APIC interrupts.");
}

static void efi_open_esp(EFI_FILE_HANDLE* esp_root) {
    EFI_STATUS status;

    EFI_GUID li_guid = LOADED_IMAGE_PROTOCOL;
    EFI_LOADED_IMAGE_PROTOCOL* loaded_image;
    status = system_table->BootServices->HandleProtocol(image_handle, &li_guid, (void**)&loaded_image);
    panicif(EFI_ERROR(status), "UEFI: Fatal: HandleProtocol failed with status = %x", status);

    EFI_GUID sfs_guid = SIMPLE_FILE_SYSTEM_PROTOCOL;
    EFI_FILE_IO_INTERFACE* file_volume;
    status = system_table->BootServices->HandleProtocol(loaded_image->DeviceHandle, &sfs_guid, (void**)&file_volume);
    panicif(EFI_ERROR(status), "UEFI: Fatal: HandleProtocol failed with status = %x", status);

    status = file_volume->OpenVolume(file_volume, esp_root);
    panicif(EFI_ERROR(status), "UEFI: Fatal: OpenVolume failed with status = %x", status);
}

static void* efi_read_esp_file(EFI_FILE_HANDLE esp_root, const CHAR16* path, size_t* file_size) {
    EFI_STATUS status;

    EFI_FILE_HANDLE file;
    status = esp_root->Open(esp_root, &file, (CHAR16*)path, EFI_FILE_MODE_READ, EFI_FILE_READ_ONLY);
    panicif(EFI_ERROR(status), "UEFI: Fatal: Open failed with status = %x", status);

    // Position at end of file is equal to file size
    status = file->SetPosition(file, -1ull);
    panicif(EFI_ERROR(status), "UEFI: Fatal: SetPosition failed with status = %x", status);
    status = file->GetPosition(file, file_size);
    panicif(EFI_ERROR(status), "UEFI: Fatal: GetPosition failed with status = %x", status);

    paddr_t file_buf = MAX_KERNEL_SPACE_PADDR;
    size_t num_pages = num_pages(*file_size);
    status = system_table->BootServices->AllocatePages(AllocateMaxAddress, EfiRuntimeServicesData, num_pages, &file_buf);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePages failed with status = %x", status);

    status = file->SetPosition(file, 0);
    panicif(EFI_ERROR(status), "UEFI: Fatal: Setposition failed with status = %x", status);
    status = file->Read(file, file_size, (void*)file_buf);
    panicif(EFI_ERROR(status), "UEFI: Fatal: Read failed with status = %x", status);

    uefi_log("UEFI: Read EFI:%s to %x", path, file_buf);
    return (void*)file_buf;
}

static edid_t* efi_get_display_edid(size_t* edid_size) {
#if !QEMU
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

static size_t efi_find_best_gop_mode(EFI_GRAPHICS_OUTPUT_PROTOCOL* gop, edid_t* edid) {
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

static EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* efi_get_gop_mode(edid_t* display_edid) {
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

static efi_mmap_t efi_handoff() {
    EFI_STATUS status;

    size_t mmap_size = 0, map_key = 0;
    uint64_t descriptor_size = 0;
    uint32_t descriptor_version = 0;
    status = system_table->BootServices->GetMemoryMap(&mmap_size, NULL, &map_key, &descriptor_size, &descriptor_version);
    panicif(status != EFI_BUFFER_TOO_SMALL, "UEFI: Fatal: GetMemoryMap failed with status = %x", status);

    EFI_MEMORY_DESCRIPTOR* mmap_entries;
    status = system_table->BootServices->AllocatePages(AllocateAnyPages, EfiRuntimeServicesData, num_pages(2*mmap_size), (paddr_t*)&mmap_entries);
    panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePool failed with status = %x", status);

    status = system_table->BootServices->GetMemoryMap(&mmap_size, mmap_entries, &map_key, &descriptor_size, &descriptor_version);
    panicif(EFI_ERROR(status), "UEFI: Fatal: GetMemoryMap failed with status = %x", status);

    //status = system_table->BootServices->ExitBootServices(system_table, map_key);
    //panicif(EFI_ERROR(status), "UEFI: Fatal: ExitBootServices failed with status = %x", status);

#if QEMU
    uefi_log("UEFI: Exited boot services.");
#endif

    return (efi_mmap_t){
        .entries = mmap_entries,
        .num_entries = mmap_size / descriptor_size,
        .descriptor_size = descriptor_size,
        .descriptor_version = descriptor_version
    };
}

static void efi_update_virtual_address_map(efi_mmap_t* mmap) {
    size_t num_new_entries = 0;
    for (size_t i = 0; i < mmap->num_entries; i++) {
        EFI_MEMORY_DESCRIPTOR* curr_entry = (void*)mmap->entries + i * mmap->descriptor_size;
        EFI_MEMORY_DESCRIPTOR* new_entry = (void*)mmap->entries + num_new_entries * mmap->descriptor_size;

        if (!(curr_entry->Attribute & EFI_MEMORY_RUNTIME)) continue;

        // Found runtime memory region; copy to buffer and update virtual address
        *new_entry = *curr_entry;
        new_entry->VirtualStart = (size_t)new_entry->PhysicalStart | VMM_PHYS_MEM_BASE;
        num_new_entries++;
    }

    EFI_STATUS status = system_table->RuntimeServices->SetVirtualAddressMap(
        num_new_entries * mmap->descriptor_size,
        mmap->descriptor_size,
        mmap->descriptor_version,
        mmap->entries
    );
    panicif(EFI_ERROR(status), "VMM: Error: SetVirtualAddressMap failed with status %x", status);

#if QEMU
    uefi_log("UEFI: Updated virtual address map.");
#endif
}

static elf_phdr_t* elf_load_kernel_tls(void* kernelbuf) {
    EFI_STATUS status;

    elf_hdr_t* hdr = (elf_hdr_t*)kernelbuf;
    elf_phdr_t* phdrs = (void*)hdr + (size_t)hdr->phdr_offset;

    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        if (phdrs[i].type != ELF_PHDR_TYPE_TLS) continue;

        void* load_addr = (void*)MAX_KERNEL_SPACE_PADDR;
        size_t alloc_pages = num_pages(phdrs[i].memsz) + 1;
        status = system_table->BootServices->AllocatePages(AllocateMaxAddress, EfiRuntimeServicesData, alloc_pages, (paddr_t*)&load_addr);
        panicif(EFI_ERROR(status), "UEFI: Fatal: AllocatePages failed with status = %x", status);

        void* file_addr = kernelbuf + phdrs[i].offset;
        memset(load_addr, 0, phdrs[i].memsz);
        memcpy(load_addr, file_addr, phdrs[i].filesz);

        void** tcb = load_addr + phdrs[i].memsz;
        *tcb = get_vaddr_kernel((paddr_t)tcb);
        write_fs_base(*tcb);

        return phdrs + i;
    }

    uefi_log("UEFI: TLS segment not found.");
    return NULL;
}

static void* elf_load_kernel(void* kernelbuf, size_t* restrict kernel_loaded_size) {
    elf_hdr_t* hdr = (elf_hdr_t*)kernelbuf;
    elf_phdr_t* phdrs = (void*)hdr + (size_t)hdr->phdr_offset;

    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        void* load_addr = phdrs[i].vaddr;
        void* file_addr = kernelbuf + phdrs[i].offset;

        size_t limit = (size_t)load_addr + phdrs[i].memsz;
        *kernel_loaded_size = limit & ~(VMM_KERNEL_BASE_ADDR);

        if (phdrs[i].type != ELF_PHDR_TYPE_LOAD) continue;

        memset(load_addr, 0, phdrs[i].memsz);
        memcpy(load_addr, file_addr, phdrs[i].filesz);
    }

#if QEMU
    uefi_log("UEFI: Loaded kernel at %x (entry point at %x).", VMM_KERNEL_BASE_ADDR, hdr->pentry_offset);
#endif

    return (void*)hdr->pentry_offset;
}
