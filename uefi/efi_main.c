#include <efi.h>

#include <stdint.h>
#include <stdarg.h>

#include "efi_main.h"

#include "../kernel/debug.h"
#include "../kernel/elf.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/vmm.h"

#if ENABLE_LOGGING
#define uefi_log(fmt, ...) do { \
    ulprintf(L##fmt __VA_OPT__(,) __VA_ARGS__); \
} while (0)
#else
#define uefi_log(fmt, ...)
#endif

#undef panicif
#define panicif(exp, fmt, ...) do { \
    if (!!(exp)) { \
        uefi_log(fmt __VA_OPT__(,) __VA_ARGS__); \
        for(;;); \
    } \
} while (0)

static __attribute__((naked)) void kernel_jump();

static __attribute__((naked)) void efi_set_ctrl_registers();
static void efi_initialise_hm_pdpt();

void* memset(void* s, int c, size_t n);
static void* memmove(void* dst, const void* src, size_t n);

static size_t TSC_frequency();
static size_t system_clock_ms();

static int str16len(const CHAR16* str);

static int uputs(const CHAR16* str);

static int sputc(CHAR16* buf, const CHAR16 chr);
static int sputs(CHAR16* buf, const CHAR16* str);

static int sprint_hex(CHAR16* buf, uint64_t n);
static int sprint_decimal(CHAR16* buf, uint64_t n);

static int sprintf(CHAR16* buf, const CHAR16* fmt, ...);

static int vsprintf(CHAR16* buf, const CHAR16* fmt, va_list args);

static void ulprintf(const CHAR16* fmt, ...);

static void* efi_read_bsp_file(const CHAR16* path, size_t* file_size);
static EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* efi_get_gop_mode();
static efi_mmap_t efi_handoff();

static int elf_load_psegments(void* kernelbuf, elf_hdr_t* hdr, elf_phdr_t* phdrs);
static void* elf_load_kernel(void* kernelbuf);

static EFI_HANDLE image_handle;
static EFI_SYSTEM_TABLE* system_table;

static void* kernel_entry;
static boot_info_t* boot_info = NULL;

EFI_STATUS efi_main(EFI_HANDLE i_handle, EFI_SYSTEM_TABLE *s_table) {
    efi_set_ctrl_registers();

    image_handle = i_handle;
    system_table = s_table;

    EFI_STATUS status = system_table->BootServices->AllocatePool(EfiRuntimeServicesData, sizeof(boot_info_t), (void**)&boot_info);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: AllocatePool failed with status = %x", status);
    boot_info->boot_tsc = TSC_read();
    boot_info->system_table = system_table;
    uefi_log("UEFI: Initialised control registers, Boot TSC, and System Table.");

    boot_info->kernel = efi_read_bsp_file(L"\\engineos\\kernel.elf", &boot_info->kernel_size);
    boot_info->font = efi_read_bsp_file(L"\\engineos\\font\\inconsolata.bin", &boot_info->font_size);

    boot_info->gop_mode = efi_get_gop_mode();

    boot_info->memory_map = efi_handoff();

    efi_initialise_hm_pdpt();

    kernel_entry = elf_load_kernel(boot_info->kernel);

    kernel_jump();

    __builtin_unreachable();
}

static __attribute__((naked)) void kernel_jump() {
    __asm__ volatile(
        "cli;"
        "mov rdi, %0;"
        "mov rax, %1;"
        "jmp rax;"
        :: "m"(boot_info), "m"(kernel_entry)
    );
}

static __attribute__((naked)) void efi_set_ctrl_registers() {
    __asm__ volatile(
        "push rax;"

        // Enable PSE, PAE, PGE, OSXSAVE, FXSAVE/FXRSTOR, and SSE/AVX exceptions
        "mov rax, cr4;"
        "or eax, 0x406b0;"
        "mov cr4, rax;"

        // Enable syscall/sysret, long mode, and NX-pages
        "mov ecx, 0xc0000080;"
        "rdmsr;"
        "or eax, 0x901;"
        "wrmsr;"

        // Set PAT[6] to specify write combining
        "mov ecx, 0x277;"
        "rdmsr;"
        "and edx, 0xff00ffff;"
        "or edx, 0x00010000;"
        "wrmsr;"

        // Enable paging, compatibility mode and SSE
        "mov rax, cr0;"
        "or eax, 0x80010013;"
        "mov cr0, rax;"

        // Enable x87/SSE/AVX
        "xor ecx, ecx;"
        "xgetbv;"
        "or al, 7;"
        "xsetbv;"

        "pop rax;"
        "ret;"
    );
}

static void efi_initialise_hm_pdpt() {
    static volatile __attribute__((aligned(0x1000))) uint64_t pml4t[512];
    static volatile __attribute__((aligned(0x1000))) uint64_t pdpt_hm[512];

    volatile uint64_t* cr3 = NULL;
    __asm__ volatile("mov %0, cr3" : "+r"(cr3));

    pdpt_hm[510] = 0x183;
    pdpt_hm[511] = 0x40000183;
    pml4t[0] = cr3[0];
    pml4t[511] = (uint64_t)pdpt_hm | 0x3;

    __asm__ volatile("mov cr3, %0" :: "r"(pml4t));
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

static void* memmove(void* dst, const void* src, size_t n) {
    if ((uint64_t)src > (uint64_t)dst) {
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

static size_t TSC_frequency() {
#if QEMU
    return MSR_read(HV_X64_MSR_TSC_FREQUENCY);
#else
    uint32_t eax, ebx, ecx, edx;
    cpuid(CPUID_TSC_FREQUENCY, &eax, &ebx, &ecx, &edx);
    return (ecx * ebx) / eax;
#endif
}

static size_t system_clock_ms() {
    return ((TSC_read() - boot_info->boot_tsc) * 1000) / TSC_frequency();
}

static int str16len(const CHAR16* str) {
    uint64_t i;
    for (i = 0; str[i]; i++);
    return i;
}

static int uputs(const CHAR16* str) {
    if (str == NULL) return 0;

    EFI_STATUS status = system_table->ConOut->OutputString(system_table->ConOut, (CHAR16*)str);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: OutputString failed with status = %x", status);

    return str16len(str);
}

static void ulprintf(const CHAR16* fmt, ...) {
    if (*fmt == '\0') return;

    va_list args;
    va_start(args, fmt);

    CHAR16 buf[MAX_PRINTF_LEN] = {0};
    uint64_t time = system_clock_ms();
    uint64_t seconds = time / 1000;
    CHAR16 ms_str[4] = {(time / 100 % 10) + L'0', (time / 10 % 10) + L'0', time % 10 + L'0', L'\0'};

    int len = sprintf(buf, L"[%d.%s] ", seconds, ms_str);
    len += vsprintf(buf + len, fmt, args);
    buf[len] = L'\n';

#if QEMU
    for (int i = 0; buf[i]; i++) {
        outb(QEMU_STDOUT_PORT, buf[i]);
    }
#endif
    buf[len] = L'\r';
    buf[len+1] = L'\n';
    uputs(buf);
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

    for (int i = 0; i < U64_MAX_HEX_DIGITS - 2; i++) {
        strbuf[i+2] = chr[n >> (4*(15-i)) & 0xf];
    }

    sputs(buf, strbuf);
    return str16len(strbuf);
}

static int sprint_decimal(CHAR16* buf, uint64_t n) {
    CHAR16 strbuf[U64_MAX_DECIMAL_DIGITS + 1] = {};

    uint8_t is_negative = ((int64_t)n < 0);
    uint64_t magnitude = is_negative ? (uint64_t)-n : (uint64_t)n;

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
    for (int i = 0; fmt[i] != L'\0'; i++) {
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

static void* efi_read_bsp_file(const CHAR16* path, size_t* file_size) {
    EFI_STATUS status;

    EFI_GUID li_guid = LOADED_IMAGE_PROTOCOL;
    EFI_LOADED_IMAGE_PROTOCOL* loaded_image;
    status = system_table->BootServices->HandleProtocol(image_handle, &li_guid, (void**)&loaded_image);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: HandleProtocol failed with status = %x", status);

    EFI_GUID sfs_guid = SIMPLE_FILE_SYSTEM_PROTOCOL;
    EFI_FILE_IO_INTERFACE* file_volume;
    status = system_table->BootServices->HandleProtocol(loaded_image->DeviceHandle, &sfs_guid, (void**)&file_volume);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: HandleProtocol failed with status = %x", status);

    EFI_FILE_HANDLE esp_root;
    status = file_volume->OpenVolume(file_volume, &esp_root);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: OpenVolume failed with status = %x", status);

    EFI_FILE_HANDLE file;
    status = esp_root->Open(esp_root, &file, (CHAR16*)path, EFI_FILE_MODE_READ, EFI_FILE_READ_ONLY | EFI_FILE_HIDDEN | EFI_FILE_SYSTEM);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: Open failed with status = %x", status);

    EFI_GUID fi_guid = EFI_FILE_INFO_ID;
    size_t file_info_size = 0;
    status = file->GetInfo(file, &fi_guid, &file_info_size, NULL);
    panicif(status != EFI_BUFFER_TOO_SMALL, "UEFI: Fatal: GetInfo failed with status = %x", status);

    EFI_FILE_INFO* file_info;
    system_table->BootServices->AllocatePool(EfiRuntimeServicesData, file_info_size, (void**)&file_info);
    status = file->GetInfo(file, &fi_guid, &file_info_size, file_info);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: GetInfo failed with status = %x", status);
    *file_size = file_info->FileSize;

    void* file_buf = NULL;
    status = system_table->BootServices->AllocatePool(EfiRuntimeServicesData, file_info->FileSize, &file_buf);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: AllocatePool failed with status = %x", status);

    status = file->Read(file, &file_info->FileSize, file_buf);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: Read failed with status = %x", status);

    status = system_table->BootServices->FreePool(file_info);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: FreePool failed with status = %x", status);
    status = file->Close(file);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: Close failed with status = %x", status);

    uefi_log("UEFI: EFI:%s read to %x", path, file_buf);

    return file_buf;
}

static void efi_print_gop_modes(EFI_GRAPHICS_OUTPUT_PROTOCOL* gop) {
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* mode_info;
    size_t mode_info_size = sizeof(*mode_info);
    int num_modes = gop->Mode->MaxMode;

    for (int i = 0; i < num_modes; i++) {
        gop->QueryMode(gop, i, &mode_info_size, &mode_info);
        uefi_log("[= %x = %xx= %x (= %x = %x)] ",
            i,
            mode_info->HorizontalResolution,
            mode_info->VerticalResolution,
            mode_info->PixelFormat,
            mode_info->PixelsPerScanLine
        );
    }
    for(;;);
}

static EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* efi_get_gop_mode() {
    EFI_STATUS status;

    EFI_GUID gop_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    EFI_GRAPHICS_OUTPUT_PROTOCOL* gop;
    status = system_table->BootServices->LocateProtocol(&gop_guid, NULL, (void**)&gop);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: LocateProtocol failed with status = %x", status);

    uint64_t mode = 0; // 3440x1400

    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* mode_info;
    size_t mode_info_size = sizeof(*mode_info);
    status = gop->QueryMode(gop, mode, &mode_info_size, &mode_info);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: LocateProtocol failed with status = %x", status);

    uefi_log("UEFI: Set video mode to %dx%d (Stride %d, Format %d)",
        mode_info->HorizontalResolution,
        mode_info->VerticalResolution,
        mode_info->PixelsPerScanLine,
        mode_info->PixelFormat
    );

    status = gop->SetMode(gop, mode);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: LocateProtocol failed with status = %x", status);

    return gop->Mode;
}

static efi_mmap_t efi_handoff() {
    EFI_STATUS status;
    EFI_MEMORY_DESCRIPTOR* memory_map_entries;
    size_t memory_map_size = 0, map_key = 0, descriptor_size = 0;
    uint32_t descriptor_version = 0;

    status = system_table->BootServices->GetMemoryMap(&memory_map_size, NULL, &map_key, &descriptor_size, &descriptor_version);
    panicif(status != EFI_BUFFER_TOO_SMALL, "UEFI: Fatal: GetMemoryMap failed with status = %x", status);

    do {
        memory_map_size *= 2;

        status = system_table->BootServices->AllocatePool(EfiRuntimeServicesData, memory_map_size, (void**)&memory_map_entries);
        panicif(status != EFI_SUCCESS, "UEFI: Fatal: AllocatePool failed with status = %x", status);

        status = system_table->BootServices->GetMemoryMap(&memory_map_size, memory_map_entries, &map_key, &descriptor_size, &descriptor_version);
    } while (status != EFI_SUCCESS);

    status = system_table->BootServices->ExitBootServices(system_table, map_key);
    panicif(status != EFI_SUCCESS, "UEFI: Fatal: ExitBootServices failed with status = %x", status);

    return (efi_mmap_t){
        .entries = memory_map_entries,
        .num_entries = memory_map_size / descriptor_size,
        .descriptor_size = descriptor_size,
    };
}

static int elf_load_psegments(void* kernelbuf, elf_hdr_t* hdr, elf_phdr_t* phdrs) {
    size_t max_addr = 0;
    elf_phdr_t* curr_phdr;
    for (int i = 0; i < hdr->phdr_num_entries; i++) {
        curr_phdr = phdrs + i;
        if (curr_phdr->type != ELF_PHDR_TYPE_LOAD) continue;

        void* load_addr = curr_phdr->vaddr;
        void* file_addr = kernelbuf + curr_phdr->offset;
        memset(load_addr, 0, curr_phdr->memsz);
        memmove(load_addr, file_addr, curr_phdr->filesz);

        size_t limit = (size_t)load_addr + curr_phdr->memsz - VMM_KERNEL_BASE_ADDR;
        max_addr = (limit > max_addr) ? limit : max_addr;
    }

    boot_info->kernel_loaded_size = max_addr;
    return 0;
}

static void* elf_load_kernel(void* kernelbuf) {
    elf_hdr_t* hdr = (elf_hdr_t*)kernelbuf;
    elf_phdr_t* phdrs = (void*)hdr + (uint64_t)hdr->phdr_offset;

    elf_load_psegments(kernelbuf, hdr, phdrs);

    return (void*)hdr->pentry_offset;
}
